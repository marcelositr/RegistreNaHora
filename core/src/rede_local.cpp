#include "rnh/rede_local.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include <openssl/evp.h>
#include <openssl/rand.h>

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

void gravarArquivo(
    const std::filesystem::path& caminho, const Bytes& conteudo) {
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
    gravarArquivo(
        arquivo, cifrarComChaveDoCofre(chave_, Bytes(pem.begin(), pem.end())));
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
        const ssize_t n =
            ::send(soquete, bytes.data() + enviado, bytes.size() - enviado, 0);
        if (n <= 0)
            throw std::runtime_error("conexão caiu ao enviar");
        enviado += static_cast<std::size_t>(n);
    }
}

// Bombeia socket <-> TLS até o handshake fechar.
void bombear(int soquete, CanalTls& canal) {
    while (!canal.handshakeConcluido()) {
        const bool pronto = canal.avancarHandshake();
        enviarTudo(soquete, canal.bytesParaEnviar());
        if (pronto)
            break;
        pollfd pfd{ soquete, POLLIN, 0 };
        if (::poll(&pfd, 1, 30000) <= 0) {
            throw std::runtime_error("tempo esgotado no pareamento");
        }
        std::array<std::uint8_t, 8192> buffer{};
        const ssize_t n = ::recv(soquete, buffer.data(), buffer.size(), 0);
        if (n <= 0)
            throw std::runtime_error("o outro lado fechou");
        canal.receberBytes(std::span<const std::uint8_t>(
            buffer.data(), static_cast<std::size_t>(n)));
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
        if (::poll(&pfd, 1, 120000) <= 0)
            throw std::runtime_error("tempo esgotado");
        std::array<std::uint8_t, 8192> buffer{};
        const ssize_t n = ::recv(soquete, buffer.data(), buffer.size(), 0);
        if (n <= 0)
            throw std::runtime_error("o outro lado fechou");
        canal.receberBytes(std::span<const std::uint8_t>(
            buffer.data(), static_cast<std::size_t>(n)));
        resto += canal.receber();
    };
    while (resto.find('\n') == std::string::npos)
        encher();
    const std::size_t quebra = resto.find('\n');
    const std::size_t tamanho = std::stoul(resto.substr(0, quebra));
    while (resto.size() < quebra + 1 + tamanho)
        encher();
    std::string dado = resto.substr(quebra + 1, tamanho);
    resto.erase(0, quebra + 1 + tamanho);
    return dado;
}

int conectar(const std::string& endereco, int porta) {
    const int soquete = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in destino{};
    destino.sin_family = AF_INET;
    destino.sin_port = htons(static_cast<std::uint16_t>(porta));
    if (::inet_pton(AF_INET, endereco.c_str(), &destino.sin_addr) != 1 ||
        ::connect(soquete, reinterpret_cast<sockaddr*>(&destino),
            sizeof(destino)) != 0) {
        ::close(soquete);
        throw std::runtime_error("não conectei em " + endereco);
    }
    return soquete;
}

// Linha em claro antes do TLS (só o tipo de conversa e, no pareamento,
// nome e impressão de quem chama). Byte a byte para não engolir bytes
// do handshake; o outro lado espera o "ok" antes de começar o TLS.
std::string lerLinhaClara(int soquete) {
    std::string linha;
    while (linha.size() < 512) {
        pollfd pfd{ soquete, POLLIN, 0 };
        if (::poll(&pfd, 1, 30000) <= 0)
            throw std::runtime_error("tempo esgotado");
        char letra = 0;
        if (::recv(soquete, &letra, 1, 0) <= 0)
            throw std::runtime_error("o outro lado fechou");
        if (letra == '\n')
            return linha;
        linha += letra;
    }
    throw std::runtime_error("linha longa demais");
}

void enviarClaro(int soquete, const std::string& texto) {
    enviarTudo(soquete, std::vector<std::uint8_t>(texto.begin(), texto.end()));
}

std::string nonceHex() {
    std::array<unsigned char, 16> bytes{};
    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1) {
        throw std::runtime_error("falha ao gerar aleatoriedade");
    }
    std::string hex;
    char parte[3];
    for (unsigned char byte : bytes) {
        std::snprintf(parte, sizeof(parte), "%02x", byte);
        hex += parte;
    }
    return hex;
}

// Código de confirmação do pareamento: nasce das impressões digitais
// dos dois aparelhos e dos nonces da conversa. Impostor no meio gera
// código diferente em cada lado, e a pessoa vê que não bate.
std::string codigoDeConfirmacao(const std::string& impressaoDoColetor,
    const std::string& impressaoDaCentral,
    const std::string& nonceDoColetor,
    const std::string& nonceDaCentral) {
    const std::string material = impressaoDoColetor + "|" + impressaoDaCentral +
                                 "|" + nonceDoColetor + "|" + nonceDaCentral;
    std::array<unsigned char, EVP_MAX_MD_SIZE> resumo{};
    unsigned int tamanho = 0;
    EVP_Digest(material.data(), material.size(), resumo.data(), &tamanho,
        EVP_sha256(), nullptr);
    const unsigned numero = (static_cast<unsigned>(resumo[0]) << 24 |
                                static_cast<unsigned>(resumo[1]) << 16 |
                                static_cast<unsigned>(resumo[2]) << 8 |
                                static_cast<unsigned>(resumo[3])) %
                            1000000;
    char codigo[16];
    std::snprintf(
        codigo, sizeof(codigo), "%03u %03u", numero / 1000, numero % 1000);
    return codigo;
}

} // namespace

DadosDaCopia RedeLocal::dadosParaEnviar(const std::vector<std::string>& ids) {
    DadosDaCopia dados;
    dados.tipos = repositorio_.carregarTipos();
    for (const std::string& id : ids) {
        auto registro = repositorio_.porId(id);
        if (!registro)
            continue;
        dados.registros.push_back(*registro);
        for (const Anexo& anexo : repositorio_.doRegistro(id)) {
            const std::string cifrado =
                lerArquivo(pasta_ / "anexos" / (anexo.id() + ".cifrado"));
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
        if (!tipos.contem(tipo.nome))
            tipos.adicionar(tipo.nome);
    }
    repositorio_.salvarTipos(tipos);
    for (const AnexoComConteudo& item : dados.anexos) {
        repositorio_.salvar(item.anexo);
        const fs::path destino =
            pasta_ / "anexos" / (item.anexo.id() + ".cifrado");
        if (!fs::exists(destino)) {
            gravarArquivo(
                destino, cifrarComChaveDoCofre(chave_, item.conteudo));
        }
    }
}

// Conversa de sincronização: manifestos trocados, cada lado manda o
// que o outro não tem e aplica o que recebe. Simétrico.
std::pair<int, int> RedeLocal::conversar(int soquete, CanalTls& canal) {
    std::string resto;
    std::string meuManifesto;
    for (const auto& item : Sincronizacao::manifesto(repositorio_)) {
        meuManifesto +=
            item.id + "\t" + std::to_string(item.ultimaMexida) + "\n";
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
    enviarQuadro(
        soquete, canal, serializarDados(dadosParaEnviar(plano.enviar)));
    const std::string recebido = receberQuadro(soquete, canal, resto);
    auto dados = desserializarDados(recebido);
    if (!dados)
        throw std::runtime_error("dados do outro lado quebrados");
    aplicarRecebidos(*dados);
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
    if (lista.empty())
        throw std::runtime_error("nenhum aparelho pareado");
    auto eu = identidade();
    const int soquete = conectar(endereco, porta);
    enviarClaro(soquete, "RNH-SINCRONIZAR 1\n");
    if (lerLinhaClara(soquete) != "ok") {
        ::close(soquete);
        throw std::runtime_error("a central recusou a conversa");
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
    if (::bind(escuta, reinterpret_cast<sockaddr*>(&endereco),
            sizeof(endereco)) != 0 ||
        ::listen(escuta, 4) != 0) {
        ::close(escuta);
        throw std::runtime_error(
            "não consegui escutar na porta " + std::to_string(porta));
    }
    return escuta;
}

ResultadoAtendimento RedeLocal::atenderUmaVez(int escuta,
    const std::function<bool(const std::string&, const std::string&)>&
        confirmar) {
    auto eu = identidade();
    const int cliente = ::accept(escuta, nullptr, nullptr);
    if (cliente < 0)
        throw std::runtime_error("accept falhou");
    try {
        const std::string cabecalho = lerLinhaClara(cliente);
        if (cabecalho.rfind("RNH-PAREAR 1\t", 0) == 0) {
            // Pareamento novo: quem chama diz nome e impressão, o TLS
            // confere a impressão, e a pessoa confirma pelo código.
            const std::string resto = cabecalho.substr(13);
            const auto tab = resto.find('\t');
            if (tab == std::string::npos)
                throw std::runtime_error("pareamento quebrado");
            const std::string nomeDele = resto.substr(0, tab);
            const std::string impressaoDele = resto.substr(tab + 1);
            enviarClaro(cliente, "ok\n");
            auto canal = CanalTls::servidor(eu, impressaoDele);
            bombear(cliente, canal);
            std::string sobra;
            const std::string nonceDele = receberQuadro(cliente, canal, sobra);
            const std::string meuNonce = nonceHex();
            enviarQuadro(cliente, canal, meuNonce);
            const std::string codigo = codigoDeConfirmacao(
                impressaoDele, eu.impressaoDigital(), nonceDele, meuNonce);
            if (!confirmar(nomeDele, codigo)) {
                enviarQuadro(cliente, canal, "recusado");
                ::close(cliente);
                throw std::runtime_error("pareamento recusado aqui");
            }
            if (receberQuadro(cliente, canal, sobra) != "confirmo") {
                ::close(cliente);
                throw std::runtime_error("o outro lado não confirmou");
            }
            parear(nomeDele, impressaoDele);
            enviarQuadro(cliente, canal, "pareado");
            ::close(cliente);
            return { true, nomeDele, 0, 0 };
        }
        if (cabecalho != "RNH-SINCRONIZAR 1") {
            throw std::runtime_error("conversa desconhecida");
        }
        const auto lista = pares();
        if (lista.empty())
            throw std::runtime_error("nenhum aparelho pareado");
        enviarClaro(cliente, "ok\n");
        std::exception_ptr ultimoErro;
        for (const auto& [nome, impressao] : lista) {
            try {
                auto canal = CanalTls::servidor(eu, impressao);
                bombear(cliente, canal);
                auto [enviados, recebidos] = conversar(cliente, canal);
                ::close(cliente);
                return { false, nome, enviados, recebidos };
            } catch (...) {
                ultimoErro = std::current_exception();
            }
        }
        std::rethrow_exception(ultimoErro);
    } catch (...) {
        ::close(cliente);
        throw;
    }
}

// Descoberta na rede local: broadcast UDP na mesma porta da
// sincronização. A central responde nome e impressão; o endereço
// vem de quem respondeu. Nada de dado pessoal no anúncio.
std::vector<CentralEncontrada> RedeLocal::buscarCentrais(int porta) {
    const int soquete = ::socket(AF_INET, SOCK_DGRAM, 0);
    int sim = 1;
    ::setsockopt(soquete, SOL_SOCKET, SO_BROADCAST, &sim, sizeof(sim));
    sockaddr_in destino{};
    destino.sin_family = AF_INET;
    destino.sin_port = htons(static_cast<std::uint16_t>(porta));
    destino.sin_addr.s_addr = INADDR_BROADCAST;
    const std::string pergunta = "RNH-BUSCA 1\n";
    ::sendto(soquete, pergunta.data(), pergunta.size(), 0,
        reinterpret_cast<sockaddr*>(&destino), sizeof(destino));
    std::vector<CentralEncontrada> achadas;
    const std::string minhaImpressao = identidade().impressaoDigital();
    for (;;) {
        pollfd pfd{ soquete, POLLIN, 0 };
        if (::poll(&pfd, 1, 2000) <= 0)
            break;
        std::array<char, 512> buffer{};
        sockaddr_in origem{};
        socklen_t tamanho = sizeof(origem);
        const ssize_t n = ::recvfrom(soquete, buffer.data(), buffer.size(), 0,
            reinterpret_cast<sockaddr*>(&origem), &tamanho);
        if (n <= 0)
            continue;
        const std::string resposta(buffer.data(), static_cast<std::size_t>(n));
        if (resposta.rfind("RNH-CENTRAL 1\t", 0) != 0)
            continue;
        const std::string resto = resposta.substr(14);
        const auto tab = resto.find('\t');
        const auto quebra = resto.find('\n');
        if (tab == std::string::npos || quebra == std::string::npos)
            continue;
        CentralEncontrada central{ resto.substr(0, tab),
            ::inet_ntoa(origem.sin_addr),
            resto.substr(tab + 1, quebra - tab - 1) };
        if (central.impressao == minhaImpressao)
            continue;
        bool repetida = false;
        for (const auto& outra : achadas) {
            repetida = repetida || outra.impressao == central.impressao;
        }
        if (!repetida)
            achadas.push_back(central);
    }
    ::close(soquete);
    return achadas;
}

void RedeLocal::responderDescoberta(int porta) {
    auto eu = identidade();
    const int soquete = ::socket(AF_INET, SOCK_DGRAM, 0);
    int sim = 1;
    ::setsockopt(soquete, SOL_SOCKET, SO_REUSEADDR, &sim, sizeof(sim));
    sockaddr_in endereco{};
    endereco.sin_family = AF_INET;
    endereco.sin_addr.s_addr = INADDR_ANY;
    endereco.sin_port = htons(static_cast<std::uint16_t>(porta));
    if (::bind(soquete, reinterpret_cast<sockaddr*>(&endereco),
            sizeof(endereco)) != 0) {
        ::close(soquete);
        throw std::runtime_error("não consegui anunciar a central");
    }
    for (;;) {
        std::array<char, 512> buffer{};
        sockaddr_in origem{};
        socklen_t tamanho = sizeof(origem);
        const ssize_t n = ::recvfrom(soquete, buffer.data(), buffer.size(), 0,
            reinterpret_cast<sockaddr*>(&origem), &tamanho);
        if (n <= 0)
            continue;
        if (std::string(buffer.data(), static_cast<std::size_t>(n)) !=
            "RNH-BUSCA 1\n") {
            continue;
        }
        const std::string resposta =
            "RNH-CENTRAL 1\t" + eu.nome() + "\t" + eu.impressaoDigital() + "\n";
        ::sendto(soquete, resposta.data(), resposta.size(), 0,
            reinterpret_cast<sockaddr*>(&origem), tamanho);
    }
}

PareamentoEmCurso RedeLocal::iniciarPareamento(
    const CentralEncontrada& central, int porta) {
    auto eu = identidade();
    PareamentoEmCurso pareamento;
    pareamento.soquete = conectar(central.endereco, porta);
    pareamento.nomeDaCentral = central.nome;
    pareamento.impressaoDaCentral = central.impressao;
    try {
        enviarClaro(pareamento.soquete,
            "RNH-PAREAR 1\t" + eu.nome() + "\t" + eu.impressaoDigital() + "\n");
        if (lerLinhaClara(pareamento.soquete) != "ok") {
            throw std::runtime_error("a central recusou o pareamento");
        }
        pareamento.canal = CanalTls::cliente(eu, central.impressao);
        bombear(pareamento.soquete, *pareamento.canal);
        const std::string meuNonce = nonceHex();
        enviarQuadro(pareamento.soquete, *pareamento.canal, meuNonce);
        const std::string nonceDela = receberQuadro(
            pareamento.soquete, *pareamento.canal, pareamento.resto);
        pareamento.codigo = codigoDeConfirmacao(
            eu.impressaoDigital(), central.impressao, meuNonce, nonceDela);
    } catch (...) {
        ::close(pareamento.soquete);
        throw;
    }
    return pareamento;
}

void RedeLocal::confirmarPareamento(PareamentoEmCurso& pareamento) {
    enviarQuadro(pareamento.soquete, *pareamento.canal, "confirmo");
    const std::string resposta =
        receberQuadro(pareamento.soquete, *pareamento.canal, pareamento.resto);
    ::close(pareamento.soquete);
    pareamento.soquete = -1;
    if (resposta != "pareado") {
        throw std::runtime_error("a central não confirmou o pareamento");
    }
    parear(pareamento.nomeDaCentral, pareamento.impressaoDaCentral);
}

void RedeLocal::cancelarPareamento(PareamentoEmCurso& pareamento) {
    if (pareamento.soquete >= 0)
        ::close(pareamento.soquete);
    pareamento.soquete = -1;
    pareamento.canal.reset();
}

std::pair<int, int> RedeLocal::sincronizarAutomatico(int porta) {
    const auto lista = pares();
    if (lista.empty())
        throw std::runtime_error("nenhum aparelho pareado");
    for (const CentralEncontrada& central : buscarCentrais(porta)) {
        for (const auto& [nome, impressao] : lista) {
            if (impressao == central.impressao) {
                return sincronizarCom(central.endereco, porta);
            }
        }
    }
    throw std::runtime_error("central pareada não encontrada na rede");
}

} // namespace rnh
