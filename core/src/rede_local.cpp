#include "rnh/rede_local.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "rnh/copia_de_seguranca.hpp"
#include "rnh/sincronizacao.hpp"

namespace rnh {
namespace {
namespace fs = std::filesystem;

std::string lerArquivo(const std::filesystem::path& caminho) {
    std::ifstream entrada(caminho, std::ios::binary);
    return { std::istreambuf_iterator<char>(entrada),
        std::istreambuf_iterator<char>() };
}

void gravarArquivo(const std::filesystem::path& caminho, const Bytes& conteudo) {
    std::ofstream saida(caminho, std::ios::binary);
    saida.write(reinterpret_cast<const char*>(conteudo.data()),
        static_cast<std::streamsize>(conteudo.size()));
}

// ---- Central e sincronização (marco 2) ----
// Identidade guardada cifrada com a chave do cofre; pares pareados
// em pares.txt (nome, impressão digital). Rede só local, acionada
// pela pessoa: central escuta, coletor conecta.

} // namespace

IdentidadeDoAparelho RedeLocal::identidade() {
    const fs::path arquivo = pasta_ / "identidade.cifrado";
    const std::string nome = lerArquivo(pasta_ / "nome.txt");
    if (fs::exists(arquivo)) {
        const std::string cifrado = lerArquivo(arquivo);
        auto claro = decifrarComChaveDoCofre(
            chave_, Bytes(cifrado.begin(), cifrado.end()));
        if (claro) {
            return IdentidadeDoAparelho::importar(
                nome, std::string(claro->begin(), claro->end()));
        }
    }
    auto nova = IdentidadeDoAparelho::gerar(nome.empty() ? "aparelho" : nome);
    const std::string pem = nova.exportar();
    gravarArquivo(arquivo,
        cifrarComChaveDoCofre(chave_, Bytes(pem.begin(), pem.end())));
    return nova;
}

std::map<std::string, std::string> RedeLocal::pares() {
    std::map<std::string, std::string> lista;
    std::istringstream linhas(lerArquivo(pasta_ / "pares.txt"));
    std::string linha;
    while (std::getline(linhas, linha)) {
        const auto tab = linha.find('\t');
        if (tab != std::string::npos) {
            lista[linha.substr(0, tab)] = linha.substr(tab + 1);
        }
    }
    return lista;
}

namespace {

void enviarTudo(int soquete, const std::vector<std::uint8_t>& bytes) {
    std::size_t enviado = 0;
    while (enviado < bytes.size()) {
        const ssize_t n = ::send(soquete, bytes.data() + enviado,
            bytes.size() - enviado, 0);
        if (n <= 0) throw std::runtime_error("conexão caiu ao enviar");
        enviado += static_cast<std::size_t>(n);
    }
}

// Bombeia socket <-> TLS até o handshake fechar.
void bombear(int soquete, CanalTls& canal) {
    while (!canal.handshakeConcluido()) {
        const bool pronto = canal.avancarHandshake();
        enviarTudo(soquete, canal.bytesParaEnviar());
        if (pronto) break;
        pollfd pfd{ soquete, POLLIN, 0 };
        if (::poll(&pfd, 1, 30000) <= 0) {
            throw std::runtime_error("tempo esgotado no pareamento");
        }
        std::array<std::uint8_t, 8192> buffer{};
        const ssize_t n = ::recv(soquete, buffer.data(), buffer.size(), 0);
        if (n <= 0) throw std::runtime_error("o outro lado fechou");
        canal.receberBytes(
            std::span<const std::uint8_t>(buffer.data(), static_cast<std::size_t>(n)));
    }
    enviarTudo(soquete, canal.bytesParaEnviar());
}

// Quadro com tamanho na frente, dentro da sessão TLS.
void enviarQuadro(int soquete, CanalTls& canal, const std::string& dado) {
    canal.enviar(std::to_string(dado.size()) + "\n" + dado);
    enviarTudo(soquete, canal.bytesParaEnviar());
}

std::string receberQuadro(int soquete, CanalTls& canal, std::string& resto) {
    auto encher = [&]() {
        pollfd pfd{ soquete, POLLIN, 0 };
        if (::poll(&pfd, 1, 60000) <= 0) throw std::runtime_error("tempo esgotado");
        std::array<std::uint8_t, 8192> buffer{};
        const ssize_t n = ::recv(soquete, buffer.data(), buffer.size(), 0);
        if (n <= 0) throw std::runtime_error("o outro lado fechou");
        canal.receberBytes(
            std::span<const std::uint8_t>(buffer.data(), static_cast<std::size_t>(n)));
        resto += canal.receber();
    };
    while (resto.find('\n') == std::string::npos) encher();
    const std::size_t quebra = resto.find('\n');
    const std::size_t tamanho = std::stoul(resto.substr(0, quebra));
    while (resto.size() < quebra + 1 + tamanho) encher();
    std::string dado = resto.substr(quebra + 1, tamanho);
    resto.erase(0, quebra + 1 + tamanho);
    return dado;
}

} // namespace

DadosDaCopia RedeLocal::dadosParaEnviar(const std::vector<std::string>& ids) {
    DadosDaCopia dados;
    dados.tipos = repositorio_.carregarTipos();
    for (const std::string& id : ids) {
        auto registro = repositorio_.porId(id);
        if (!registro) continue;
        dados.registros.push_back(*registro);
        for (const Anexo& anexo : repositorio_.doRegistro(id)) {
            const std::string cifrado = lerArquivo(
                pasta_ / "anexos" / (anexo.id() + ".cifrado"));
            auto conteudo = decifrarComChaveDoCofre(
                chave_, Bytes(cifrado.begin(), cifrado.end()));
            dados.anexos.push_back(
                AnexoComConteudo{ anexo, conteudo.value_or(Bytes{}) });
        }
    }
    return dados;
}

void RedeLocal::aplicarRecebidos(const DadosDaCopia& dados) {
    Sincronizacao::aplicar(repositorio_, dados.registros);
    CatalogoDeTipos tipos = repositorio_.carregarTipos();
    for (const Tipo& tipo : dados.tipos.listar()) {
        if (!tipos.contem(tipo.nome)) tipos.adicionar(tipo.nome);
    }
    repositorio_.salvarTipos(tipos);
    for (const AnexoComConteudo& item : dados.anexos) {
        repositorio_.salvar(item.anexo);
        const fs::path destino =
            pasta_ / "anexos" / (item.anexo.id() + ".cifrado");
        if (!fs::exists(destino)) {
            gravarArquivo(destino,
                cifrarComChaveDoCofre(chave_, item.conteudo));
        }
    }
}

// Conversa de sincronização: manifestos trocados, cada lado manda o
// que o outro não tem e aplica o que recebe. Simétrico.
std::pair<int,int> RedeLocal::conversar(int soquete, CanalTls& canal) {
    std::string resto;
    std::string meuManifesto;
    for (const auto& item : Sincronizacao::manifesto(repositorio_)) {
        meuManifesto += item.id + "\t" + std::to_string(item.ultimaMexida) + "\n";
    }
    enviarQuadro(soquete, canal, meuManifesto);
    const std::string dele = receberQuadro(soquete, canal, resto);
    std::vector<ItemDoManifesto> manifestoDele;
    std::istringstream linhas(dele);
    std::string linha;
    while (std::getline(linhas, linha)) {
        const auto tab = linha.find('\t');
        if (tab != std::string::npos) {
            manifestoDele.push_back(
                { linha.substr(0, tab), std::stoll(linha.substr(tab + 1)) });
        }
    }
    const PlanoDeSincronizacao plano = Sincronizacao::planejar(
        Sincronizacao::manifesto(repositorio_), manifestoDele);
    enviarQuadro(soquete, canal,
        serializarDados(dadosParaEnviar(sessao, plano.enviar)));
    const std::string recebido = receberQuadro(soquete, canal, resto);
    auto dados = desserializarDados(recebido);
    if (!dados) throw std::runtime_error("dados do outro lado quebrados");
    aplicarRecebidos(sessao, *dados);
    return { static_cast<int>(plano.enviar.size()),
             static_cast<int>(dados->registros.size()) };
}


void RedeLocal::parear(const std::string& nome, const std::string& impressao) {
    std::ofstream saida(pasta_ / "pares.txt", std::ios::app);
    saida << nome << "\t" << impressao << "\n";
}

std::pair<int, int> RedeLocal::sincronizarCom(
    const std::string& endereco, int porta) {
    const auto lista = pares();
    if (lista.empty()) throw std::runtime_error("nenhum aparelho pareado");
    auto eu = identidade();
    const int soquete = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in destino{};
    destino.sin_family = AF_INET;
    destino.sin_port = htons(static_cast<std::uint16_t>(porta));
    if (::inet_pton(AF_INET, endereco.c_str(), &destino.sin_addr) != 1 ||
        ::connect(soquete, reinterpret_cast<sockaddr*>(&destino), sizeof(destino)) != 0) {
        ::close(soquete);
        throw std::runtime_error("não conectei em " + endereco);
    }
    const auto& [nome, impressao] = *lista.begin();
    (void)nome;
    auto canal = CanalTls::cliente(eu, impressao);
    bombear(soquete, canal);
    auto resultado = conversar(soquete, canal);
    ::close(soquete);
    return resultado;
}

int RedeLocal::escutar(int porta) {
    const int escuta = ::socket(AF_INET, SOCK_STREAM, 0);
    int sim = 1;
    ::setsockopt(escuta, SOL_SOCKET, SO_REUSEADDR, &sim, sizeof(sim));
    sockaddr_in endereco{};
    endereco.sin_family = AF_INET;
    endereco.sin_addr.s_addr = INADDR_ANY;
    endereco.sin_port = htons(static_cast<std::uint16_t>(porta));
    if (::bind(escuta, reinterpret_cast<sockaddr*>(&endereco), sizeof(endereco)) != 0 ||
        ::listen(escuta, 4) != 0) {
        ::close(escuta);
        throw std::runtime_error("não consegui escutar na porta " + std::to_string(porta));
    }
    return escuta;
}

std::pair<int, int> RedeLocal::atenderUmaVez(int escuta) {
    auto eu = identidade();
    const auto lista = pares();
    if (lista.empty()) throw std::runtime_error("nenhum aparelho pareado");
    const int cliente = ::accept(escuta, nullptr, nullptr);
    if (cliente < 0) throw std::runtime_error("accept falhou");
    std::exception_ptr ultimoErro;
    for (const auto& [nome, impressao] : lista) {
        (void)nome;
        try {
            auto canal = CanalTls::servidor(eu, impressao);
            bombear(cliente, canal);
            auto resultado = conversar(cliente, canal);
            ::close(cliente);
            return resultado;
        } catch (...) {
            ultimoErro = std::current_exception();
        }
    }
    ::close(cliente);
    std::rethrow_exception(ultimoErro);
}

} // namespace rnh
