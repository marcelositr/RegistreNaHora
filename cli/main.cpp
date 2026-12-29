/*
 * CLI rnh: o produto funciona sem GUI.
 *
 * Dados em $RNH_DADOS ou ~/.local/share/rnh: cofre.txt, banco.db
 * (SQLCipher) e anexos/ com um arquivo cifrado por anexo.
 * Senha em $RNH_SENHA (script) ou digitada na entrada.
 */
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <string>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "rnh/canal_tls.hpp"
#include "rnh/compartilhar.hpp"
#include "rnh/sincronizacao.hpp"
#include "rnh/copia_de_seguranca.hpp"
#include "rnh/repositorio_sqlcipher.hpp"

namespace fs = std::filesystem;
using namespace rnh;

namespace {

fs::path pastaDeDados() {
    if (const char* env = std::getenv("RNH_DADOS")) {
        return env;
    }
    const char* home = std::getenv("HOME");
    return fs::path(home ? home : ".") / ".local/share/rnh";
}

std::string lerArquivo(const fs::path& caminho) {
    std::ifstream entrada(caminho, std::ios::binary);
    return { std::istreambuf_iterator<char>(entrada),
        std::istreambuf_iterator<char>() };
}

void gravarArquivo(const fs::path& caminho, const Bytes& conteudo) {
    std::ofstream saida(caminho, std::ios::binary);
    saida.write(reinterpret_cast<const char*>(conteudo.data()),
        static_cast<std::streamsize>(conteudo.size()));
}

std::string senha() {
    if (const char* env = std::getenv("RNH_SENHA")) {
        return env;
    }
    std::cerr << "Senha: ";
    std::string digitada;
    std::getline(std::cin, digitada);
    return digitada;
}

std::int64_t agora() { return static_cast<std::int64_t>(std::time(nullptr)); }

std::string dataHora(std::int64_t quando) {
    char buffer[32];
    const std::time_t tempo = static_cast<std::time_t>(quando);
    std::strftime(
        buffer, sizeof(buffer), "%d/%m/%Y %H:%M", std::localtime(&tempo));
    return buffer;
}

struct Sessao {
    fs::path pasta;
    Bytes chave;
    std::string senhaDoApp;
    RepositorioSqlCipher repositorio;

    Sessao(fs::path pasta_, Bytes chave_, std::string senha_)
        : pasta(std::move(pasta_)), chave(std::move(chave_)),
          senhaDoApp(std::move(senha_)),
          repositorio((pasta / "banco.db").string(), chave) {}
};

Sessao abrir() {
    const fs::path pasta = pastaDeDados();
    const std::string arquivoDoCofre = lerArquivo(pasta / "cofre.txt");
    if (arquivoDoCofre.empty()) {
        throw std::runtime_error(
            "cofre não existe; rode: rnh iniciar --nome \"Seu nome\"");
    }
    std::string senhaDoApp = senha();
    auto chave = Cofre::destrancarComSenha(arquivoDoCofre, senhaDoApp);
    if (!chave) {
        throw std::runtime_error("senha errada");
    }
    return Sessao(pasta, *chave, std::move(senhaDoApp));
}

using Opcoes = std::map<std::string, std::string>;

Opcoes lerOpcoes(const std::vector<std::string>& args, std::size_t inicio) {
    Opcoes opcoes;
    for (std::size_t i = inicio; i < args.size(); ++i) {
        if (args[i].starts_with("--") && i + 1 < args.size()) {
            const std::string nome = args[i].substr(2);
            opcoes[nome] = args[++i];
        } else {
            opcoes["_"] += (opcoes["_"].empty() ? "" : " ") + args[i];
        }
    }
    return opcoes;
}

std::string exigir(const Opcoes& opcoes, const std::string& nome) {
    auto it = opcoes.find(nome);
    if (it == opcoes.end() || it->second.empty()) {
        throw std::runtime_error("falta --" + nome);
    }
    return it->second;
}

void imprimirRegistro(const Registro& registro) {
    std::cout << registro.id().substr(0, 8) << "  "
              << dataHora(registro.criadoEm()) << "  "
              << registro.endereco().rua() << ", "
              << registro.endereco().numero() << "  [" << registro.tipo()
              << "]  " << registro.descricao() << "\n";
}

int iniciar(const Opcoes& opcoes) {
    const fs::path pasta = pastaDeDados();
    fs::create_directories(pasta / "anexos");
    if (fs::exists(pasta / "cofre.txt")) {
        throw std::runtime_error("já existe cofre em " + pasta.string());
    }
    const std::string nome = exigir(opcoes, "nome");
    const CofreCriado cofre = Cofre::criar(senha());
    gravarArquivo(
        pasta / "cofre.txt", Bytes(cofre.arquivo.begin(), cofre.arquivo.end()));

    RepositorioSqlCipher repositorio(
        (pasta / "banco.db").string(), cofre.chave);
    const std::string area =
        opcoes.count("area") ? opcoes.at("area") : "leitura";
    const AreaDeTrabalho escolhida =
        area == "entrega"   ? AreaDeTrabalho::Entrega
        : area == "tecnico" ? AreaDeTrabalho::Tecnico
        : area == "fiscal"  ? AreaDeTrabalho::Fiscal
        : area == "outro"   ? AreaDeTrabalho::Outro
                            : AreaDeTrabalho::Leitura;
    repositorio.salvarTipos(CatalogoDeTipos::comTiposIniciais(escolhida));
    // O nome fica num registro-semente? Não: fica em arquivo simples,
    // não é segredo, é só autoria dos registros.
    gravarArquivo(pasta / "nome.txt", Bytes(nome.begin(), nome.end()));

    std::cout << "Cofre criado para " << nome << ".\n"
              << "Guarde o código de recuperação, ele é a única saída se "
                 "esquecer a senha:\n"
              << cofre.codigoDeRecuperacao << "\n";
    return 0;
}

int novo(Sessao& sessao, const Opcoes& opcoes) {
    const std::string autor = lerArquivo(sessao.pasta / "nome.txt");
    auto opcional = [&opcoes](const char* nome) -> std::optional<std::string> {
        return opcoes.count(nome) ? std::optional<std::string>(opcoes.at(nome))
                                  : std::nullopt;
    };
    const std::string tipo = exigir(opcoes, "tipo");
    Registro::Novo dados{
        .endereco = Endereco(
            Rua{ exigir(opcoes, "rua") }, Numero{ exigir(opcoes, "numero") }),
        .tipo = tipo,
        .descricao = opcoes.count("descricao") ? opcoes.at("descricao") : "",
        .autor = autor.empty() ? "eu" : autor,
        .aparelhoDeOrigem = "cli",
        .criadoEm = agora(),
        .bairro = opcional("bairro"),
        .nome = opcional("nome"),
        .telefone = opcional("telefone"),
    };
    auto registro = Registro::criar(dados);
    sessao.repositorio.salvar(registro);

    // Tipo novo nasce na hora, sem cadastro prévio.
    CatalogoDeTipos tipos = sessao.repositorio.carregarTipos();
    if (!tipos.contem(tipo)) {
        tipos.adicionar(tipo);
        sessao.repositorio.salvarTipos(tipos);
    }

    if (opcoes.count("foto")) {
        const fs::path foto = opcoes.at("foto");
        const std::string conteudo = lerArquivo(foto);
        if (conteudo.empty()) {
            throw std::runtime_error("não li a foto " + foto.string());
        }
        auto anexo = Anexo::criar(Anexo::Novo{
            .registroId = registro.id(),
            .nomeDoArquivo = foto.filename().string(),
            .tipoMime = "image/jpeg",
            .tamanhoEmBytes = conteudo.size(),
            .criadoEm = agora(),
        });
        sessao.repositorio.salvar(anexo);
        gravarArquivo(sessao.pasta / "anexos" / (anexo.id() + ".cifrado"),
            cifrarComChaveDoCofre(
                sessao.chave, Bytes(conteudo.begin(), conteudo.end())));
    }
    imprimirRegistro(registro);
    return 0;
}

int listar(Sessao& sessao, const Opcoes& opcoes) {
    FiltroDeBusca filtro;
    filtro.texto = opcoes.count("_") ? opcoes.at("_") : "";
    filtro.limite = 50;
    const PaginaDeRegistros pagina = sessao.repositorio.buscar(filtro);
    for (const Registro& registro : pagina.registros) {
        imprimirRegistro(registro);
    }
    std::cout << pagina.totalLocalizado << " registro(s) localizado(s)\n";
    return 0;
}

int mostrar(Sessao& sessao, const Opcoes& opcoes) {
    const std::string prefixo = exigir(opcoes, "_");
    const PaginaDeRegistros todos = sessao.repositorio.buscar(
        FiltroDeBusca{ .incluirLixeira = true, .limite = 100000 });
    for (const Registro& registro : todos.registros) {
        if (registro.id().starts_with(prefixo)) {
            std::cout << textoParaCompartilhar(
                registro, dataHora(registro.criadoEm()), true);
            for (const Anexo& anexo :
                sessao.repositorio.doRegistro(registro.id())) {
                std::cout << "Anexo: " << anexo.nomeDoArquivo() << " ("
                          << anexo.tamanhoEmBytes() << " bytes)\n";
            }
            return 0;
        }
    }
    throw std::runtime_error("registro não encontrado: " + prefixo);
}

int tipos(Sessao& sessao) {
    for (const Tipo& tipo : sessao.repositorio.carregarTipos().listar()) {
        std::cout << tipo.nome << "\n";
    }
    return 0;
}

int copia(Sessao& sessao, const std::vector<std::string>& args) {
    if (args.size() < 3) {
        throw std::runtime_error("uso: rnh copia criar|restaurar <arquivo>");
    }
    const fs::path arquivo = args[2];
    if (args[1] == "criar") {
        DadosDaCopia dados;
        dados.tipos = sessao.repositorio.carregarTipos();
        dados.registros = sessao.repositorio
                              .buscar(FiltroDeBusca{
                                  .incluirLixeira = true, .limite = 100000 })
                              .registros;
        for (const Registro& registro : dados.registros) {
            for (const Anexo& anexo :
                sessao.repositorio.doRegistro(registro.id())) {
                const std::string cifrado = lerArquivo(
                    sessao.pasta / "anexos" / (anexo.id() + ".cifrado"));
                auto conteudo = decifrarComChaveDoCofre(
                    sessao.chave, Bytes(cifrado.begin(), cifrado.end()));
                dados.anexos.push_back(
                    AnexoComConteudo{ anexo, conteudo.value_or(Bytes{}) });
            }
        }
        gravarArquivo(arquivo, criarCopiaDeSeguranca(dados, sessao.senhaDoApp));
        std::cout << "Cópia gravada em " << arquivo << " ("
                  << dados.registros.size() << " registros)\n";
        return 0;
    }
    if (args[1] == "restaurar") {
        const std::string conteudo = lerArquivo(arquivo);
        auto dados = abrirCopiaDeSeguranca(
            Bytes(conteudo.begin(), conteudo.end()), sessao.senhaDoApp);
        if (!dados) {
            throw std::runtime_error(
                "cópia não abriu: senha ou arquivo errado");
        }
        const ResultadoDaMescla resultado =
            mesclarCopia(sessao.repositorio, sessao.repositorio, *dados);
        for (const AnexoComConteudo& item : dados->anexos) {
            const fs::path destino =
                sessao.pasta / "anexos" / (item.anexo.id() + ".cifrado");
            if (!fs::exists(destino)) {
                gravarArquivo(destino,
                    cifrarComChaveDoCofre(sessao.chave, item.conteudo));
            }
        }
        std::cout << resultado.registrosAdicionados << " registro(s) novo(s), "
                  << resultado.registrosIgnorados << " já existia(m)\n";
        return 0;
    }
    throw std::runtime_error("uso: rnh copia criar|restaurar <arquivo>");
}


// ---- Central e sincronização (marco 2) ----
// Identidade guardada cifrada com a chave do cofre; pares pareados
// em pares.txt (nome, impressão digital). Rede só local, acionada
// pela pessoa: central escuta, coletor conecta.

IdentidadeDoAparelho identidade(Sessao& sessao) {
    const fs::path arquivo = sessao.pasta / "identidade.cifrado";
    const std::string nome = lerArquivo(sessao.pasta / "nome.txt");
    if (fs::exists(arquivo)) {
        const std::string cifrado = lerArquivo(arquivo);
        auto claro = decifrarComChaveDoCofre(
            sessao.chave, Bytes(cifrado.begin(), cifrado.end()));
        if (claro) {
            return IdentidadeDoAparelho::importar(
                nome, std::string(claro->begin(), claro->end()));
        }
    }
    auto nova = IdentidadeDoAparelho::gerar(nome.empty() ? "aparelho" : nome);
    const std::string pem = nova.exportar();
    gravarArquivo(arquivo,
        cifrarComChaveDoCofre(sessao.chave, Bytes(pem.begin(), pem.end())));
    return nova;
}

std::map<std::string, std::string> pares(Sessao& sessao) {
    std::map<std::string, std::string> lista;
    std::istringstream linhas(lerArquivo(sessao.pasta / "pares.txt"));
    std::string linha;
    while (std::getline(linhas, linha)) {
        const auto tab = linha.find('\t');
        if (tab != std::string::npos) {
            lista[linha.substr(0, tab)] = linha.substr(tab + 1);
        }
    }
    return lista;
}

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

DadosDaCopia dadosParaEnviar(Sessao& sessao, const std::vector<std::string>& ids) {
    DadosDaCopia dados;
    dados.tipos = sessao.repositorio.carregarTipos();
    for (const std::string& id : ids) {
        auto registro = sessao.repositorio.porId(id);
        if (!registro) continue;
        dados.registros.push_back(*registro);
        for (const Anexo& anexo : sessao.repositorio.doRegistro(id)) {
            const std::string cifrado = lerArquivo(
                sessao.pasta / "anexos" / (anexo.id() + ".cifrado"));
            auto conteudo = decifrarComChaveDoCofre(
                sessao.chave, Bytes(cifrado.begin(), cifrado.end()));
            dados.anexos.push_back(
                AnexoComConteudo{ anexo, conteudo.value_or(Bytes{}) });
        }
    }
    return dados;
}

void aplicarRecebidos(Sessao& sessao, const DadosDaCopia& dados) {
    Sincronizacao::aplicar(sessao.repositorio, dados.registros);
    CatalogoDeTipos tipos = sessao.repositorio.carregarTipos();
    for (const Tipo& tipo : dados.tipos.listar()) {
        if (!tipos.contem(tipo.nome)) tipos.adicionar(tipo.nome);
    }
    sessao.repositorio.salvarTipos(tipos);
    for (const AnexoComConteudo& item : dados.anexos) {
        sessao.repositorio.salvar(item.anexo);
        const fs::path destino =
            sessao.pasta / "anexos" / (item.anexo.id() + ".cifrado");
        if (!fs::exists(destino)) {
            gravarArquivo(destino,
                cifrarComChaveDoCofre(sessao.chave, item.conteudo));
        }
    }
}

// Conversa de sincronização: manifestos trocados, cada lado manda o
// que o outro não tem e aplica o que recebe. Simétrico.
void conversar(Sessao& sessao, int soquete, CanalTls& canal) {
    std::string resto;
    std::string meuManifesto;
    for (const auto& item : Sincronizacao::manifesto(sessao.repositorio)) {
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
        Sincronizacao::manifesto(sessao.repositorio), manifestoDele);
    enviarQuadro(soquete, canal,
        serializarDados(dadosParaEnviar(sessao, plano.enviar)));
    const std::string recebido = receberQuadro(soquete, canal, resto);
    auto dados = desserializarDados(recebido);
    if (!dados) throw std::runtime_error("dados do outro lado quebrados");
    aplicarRecebidos(sessao, *dados);
    std::cout << "Sincronizado: enviei " << plano.enviar.size()
              << ", recebi " << dados->registros.size() << " registro(s).\n";
}

int parear(Sessao& sessao, const Opcoes& opcoes) {
    auto eu = identidade(sessao);
    std::cout << "Este aparelho: " << eu.nome() << "\nImpressão digital: "
              << eu.impressaoDigital() << "\n";
    if (opcoes.count("nome") && opcoes.count("impressao")) {
        std::ofstream saida(sessao.pasta / "pares.txt", std::ios::app);
        saida << opcoes.at("nome") << "\t" << opcoes.at("impressao") << "\n";
        std::cout << "Pareado com " << opcoes.at("nome") << ".\n";
    } else {
        std::cout << "Para parear: rnh parear --nome \"PC\" --impressao <digital do outro>\n";
        for (const auto& [nome, impressao] : pares(sessao)) {
            std::cout << "  pareado: " << nome << " (" << impressao.substr(0, 12) << "...)\n";
        }
    }
    return 0;
}

int central(Sessao& sessao, const Opcoes& opcoes) {
    const int porta = opcoes.count("porta") ? std::stoi(opcoes.at("porta")) : 47878;
    auto eu = identidade(sessao);
    const auto lista = pares(sessao);
    if (lista.empty()) throw std::runtime_error("nenhum aparelho pareado; rode rnh parear");
    const int escuta = ::socket(AF_INET, SOCK_STREAM, 0);
    int sim = 1;
    ::setsockopt(escuta, SOL_SOCKET, SO_REUSEADDR, &sim, sizeof(sim));
    sockaddr_in endereco{};
    endereco.sin_family = AF_INET;
    endereco.sin_addr.s_addr = INADDR_ANY;
    endereco.sin_port = htons(static_cast<std::uint16_t>(porta));
    if (::bind(escuta, reinterpret_cast<sockaddr*>(&endereco), sizeof(endereco)) != 0 ||
        ::listen(escuta, 4) != 0) {
        throw std::runtime_error("não consegui escutar na porta " + std::to_string(porta));
    }
    std::cout << "Central escutando na porta " << porta
              << " (impressão " << eu.impressaoDigital().substr(0, 12)
              << "...). Ctrl+C para parar.\n";
    while (true) {
        const int cliente = ::accept(escuta, nullptr, nullptr);
        if (cliente < 0) continue;
        for (const auto& [nome, impressao] : lista) {
            try {
                auto canal = CanalTls::servidor(eu, impressao);
                bombear(cliente, canal);
                std::cout << "Coletando de " << nome << "...\n";
                conversar(sessao, cliente, canal);
                break;
            } catch (const std::exception& erro) {
                std::cerr << "tentativa recusada: " << erro.what() << "\n";
            }
        }
        ::close(cliente);
    }
}

int sincronizar(Sessao& sessao, const Opcoes& opcoes) {
    const std::string endereco = exigir(opcoes, "endereco");
    const int porta = opcoes.count("porta") ? std::stoi(opcoes.at("porta")) : 47878;
    const auto lista = pares(sessao);
    if (lista.empty()) throw std::runtime_error("nenhum aparelho pareado; rode rnh parear");
    auto eu = identidade(sessao);
    const int soquete = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in destino{};
    destino.sin_family = AF_INET;
    destino.sin_port = htons(static_cast<std::uint16_t>(porta));
    if (::inet_pton(AF_INET, endereco.c_str(), &destino.sin_addr) != 1 ||
        ::connect(soquete, reinterpret_cast<sockaddr*>(&destino), sizeof(destino)) != 0) {
        throw std::runtime_error("não conectei em " + endereco);
    }
    const auto& [nome, impressao] = *lista.begin();
    auto canal = CanalTls::cliente(eu, impressao);
    bombear(soquete, canal);
    std::cout << "Conectado na central " << nome << ".\n";
    conversar(sessao, soquete, canal);
    ::close(soquete);
    return 0;
}

void ajuda() {
    std::cout
        << "RNH — Registre na Hora\n"
           "  rnh iniciar --nome \"Seu nome\" [--area "
           "leitura|entrega|tecnico|fiscal|outro]\n"
           "  rnh novo --rua \"Rua das Flores\" --numero \"345 casa 1\" --tipo "
           "\"Sem acesso\""
           " [--descricao \"...\"] [--foto arquivo.jpg] [--bairro X] [--nome X]"
           " [--telefone X]\n"
           "  rnh listar [texto]     rnh buscar <texto>\n"
           "  rnh mostrar <id>       rnh tipos\n"
           "  rnh copia criar <arquivo>   rnh copia restaurar <arquivo>\n";
}

} // namespace

int main(int argc, char** argv) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    try {
        if (args.empty() || args[0] == "ajuda" || args[0] == "--help") {
            ajuda();
            return 0;
        }
        if (args[0] == "iniciar") {
            return iniciar(lerOpcoes(args, 1));
        }
        Sessao sessao = abrir();
        if (args[0] == "novo") {
            return novo(sessao, lerOpcoes(args, 1));
        }
        if (args[0] == "listar" || args[0] == "buscar") {
            return listar(sessao, lerOpcoes(args, 1));
        }
        if (args[0] == "mostrar") {
            return mostrar(sessao, lerOpcoes(args, 1));
        }
        if (args[0] == "tipos") {
            return tipos(sessao);
        }
        if (args[0] == "copia") {
            return copia(sessao, args);
        }
        if (args[0] == "parear") {
            return parear(sessao, lerOpcoes(args, 1));
        }
        if (args[0] == "central") {
            return central(sessao, lerOpcoes(args, 1));
        }
        if (args[0] == "sincronizar") {
            return sincronizar(sessao, lerOpcoes(args, 1));
        }
        ajuda();
        return 1;
    } catch (const std::exception& erro) {
        std::cerr << "rnh: " << erro.what() << "\n";
        return 1;
    }
}
