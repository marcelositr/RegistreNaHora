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
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "rnh/compartilhar.hpp"
#include "rnh/copia_de_seguranca.hpp"
#include "rnh/rede_local.hpp"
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

int parear(Sessao& sessao, const Opcoes& opcoes) {
    RedeLocal rede(sessao.pasta, sessao.chave, sessao.repositorio);
    auto eu = rede.identidade();
    std::cout << "Este aparelho: " << eu.nome()
              << "\nImpressão digital: " << eu.impressaoDigital() << "\n";
    if (opcoes.count("nome") && opcoes.count("impressao")) {
        rede.parear(opcoes.at("nome"), opcoes.at("impressao"));
        std::cout << "Pareado com " << opcoes.at("nome") << ".\n";
    } else {
        std::cout << "Para parear: rnh parear --nome \"PC\" --impressao "
                     "<digital do outro>\n";
        for (const auto& [nome, impressao] : rede.pares()) {
            std::cout << "  pareado: " << nome << " ("
                      << impressao.substr(0, 12) << "...)\n";
        }
    }
    return 0;
}

int central(Sessao& sessao, const Opcoes& opcoes) {
    const int porta =
        opcoes.count("porta") ? std::stoi(opcoes.at("porta")) : 47878;
    RedeLocal rede(sessao.pasta, sessao.chave, sessao.repositorio);
    auto eu = rede.identidade();
    const int escuta = rede.escutar(porta);
    std::thread anuncio([&rede, porta] {
        try {
            rede.responderDescoberta(porta);
        } catch (...) {
        }
    });
    anuncio.detach();
    std::cout << "Central \"" << eu.nome() << "\" escutando na porta " << porta
              << ". No celular: Central e aparelhos > Buscar central. "
                 "Ctrl+C para parar.\n"
              << std::flush;
    while (true) {
        try {
            const auto resultado = rede.atenderUmaVez(
                escuta, [](const std::string& nome, const std::string& codigo) {
                    std::cout
                        << "\nParear com \"" << nome << "\"? Código: " << codigo
                        << "\nConfira se o celular mostra o mesmo código. "
                           "Confirmar? [s/N] "
                        << std::flush;
                    std::string resposta;
                    std::getline(std::cin, resposta);
                    return resposta == "s" || resposta == "S";
                });
            if (resultado.pareamento) {
                std::cout << "Pareado com " << resultado.nomeDoAparelho << ".\n"
                          << std::flush;
            } else {
                std::cout << "Sincronizado com " << resultado.nomeDoAparelho
                          << ": enviei " << resultado.enviados << ", recebi "
                          << resultado.recebidos << " registro(s).\n"
                          << std::flush;
            }
        } catch (const std::exception& erro) {
            std::cerr << "tentativa recusada: " << erro.what() << "\n";
        }
    }
}

int sincronizar(Sessao& sessao, const Opcoes& opcoes) {
    const int porta =
        opcoes.count("porta") ? std::stoi(opcoes.at("porta")) : 47878;
    RedeLocal rede(sessao.pasta, sessao.chave, sessao.repositorio);
    const auto [enviados, recebidos] =
        opcoes.count("endereco")
            ? rede.sincronizarCom(opcoes.at("endereco"), porta)
            : rede.sincronizarAutomatico(porta);
    std::cout << "Sincronizado: enviei " << enviados << ", recebi " << recebidos
              << " registro(s).\n";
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
           "  rnh copia criar <arquivo>   rnh copia restaurar <arquivo>\n"
           "  rnh central                 rnh sincronizar [--endereco IP]\n";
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
