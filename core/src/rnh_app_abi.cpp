/*
 * ABI do app: a GUI é cliente do core, sem regra de negócio na tela.
 * Texto que volta é alocado aqui e liberado com rnh_liberar_texto.
 * Mesmo formato de arquivos da CLI: cofre.txt, banco.db, anexos/.
 */
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>

#include "rnh/compartilhar.hpp"
#include "rnh/copia_de_seguranca.hpp"
#include "rnh/rede_local.hpp"
#include "rnh/repositorio_sqlcipher.hpp"

namespace fs = std::filesystem;
using namespace rnh;

namespace {

struct App {
    fs::path pasta;
    Bytes chave;
    std::string senha;
    RepositorioSqlCipher repositorio;
    std::optional<PareamentoEmCurso> pareamento;

    App(fs::path pasta_, Bytes chave_, std::string senha_)
        : pasta(std::move(pasta_)), chave(std::move(chave_)),
          senha(std::move(senha_)),
          repositorio((pasta / "banco.db").string(), chave) {}
};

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

char* duplicar(const std::string& texto) {
    char* copia = static_cast<char*>(std::malloc(texto.size() + 1));
    std::memcpy(copia, texto.c_str(), texto.size() + 1);
    return copia;
}

std::string campo(const char* texto) { return texto ? texto : ""; }

std::optional<std::string> campoOpcional(const char* texto) {
    std::string valor = campo(texto);
    return valor.empty() ? std::nullopt : std::optional<std::string>(valor);
}

std::string dataHora(std::int64_t quando) {
    char buffer[32];
    const std::time_t tempo = static_cast<std::time_t>(quando);
    std::strftime(
        buffer, sizeof(buffer), "%d/%m/%Y %H:%M", std::localtime(&tempo));
    return buffer;
}

} // namespace

extern "C" {

int rnh_existe_cofre(const char* pasta) {
    return fs::exists(fs::path(campo(pasta)) / "cofre.txt") ? 1 : 0;
}

int rnh_iniciar(const char* pasta,
    const char* nome,
    const char* area,
    const char* senha,
    char** codigo_de_recuperacao) {
    try {
        const fs::path destino = campo(pasta);
        fs::create_directories(destino / "anexos");
        const CofreCriado cofre = Cofre::criar(campo(senha));
        gravarArquivo(destino / "cofre.txt",
            Bytes(cofre.arquivo.begin(), cofre.arquivo.end()));
        RepositorioSqlCipher repositorio(
            (destino / "banco.db").string(), cofre.chave);
        const std::string escolhida = campo(area);
        repositorio.salvarTipos(CatalogoDeTipos::comTiposIniciais(
            escolhida == "entrega"   ? AreaDeTrabalho::Entrega
            : escolhida == "tecnico" ? AreaDeTrabalho::Tecnico
            : escolhida == "fiscal"  ? AreaDeTrabalho::Fiscal
            : escolhida == "outro"   ? AreaDeTrabalho::Outro
                                     : AreaDeTrabalho::Leitura));
        const std::string autor = campo(nome);
        gravarArquivo(destino / "nome.txt", Bytes(autor.begin(), autor.end()));
        *codigo_de_recuperacao = duplicar(cofre.codigoDeRecuperacao);
        return 0;
    } catch (...) {
        return 1;
    }
}

void* rnh_abrir(const char* pasta, const char* senha) {
    try {
        const fs::path destino = campo(pasta);
        auto chave = Cofre::destrancarComSenha(
            lerArquivo(destino / "cofre.txt"), campo(senha));
        if (!chave) {
            return nullptr;
        }
        return new App(destino, *chave, campo(senha));
    } catch (...) {
        return nullptr;
    }
}

void* rnh_abrir_com_codigo(
    const char* pasta, const char* codigo, const char* nova_senha) {
    try {
        const fs::path destino = campo(pasta);
        const std::string arquivo = lerArquivo(destino / "cofre.txt");
        auto novoArquivo = Cofre::redefinirSenhaComCodigo(
            arquivo, campo(codigo), campo(nova_senha));
        if (!novoArquivo) {
            return nullptr;
        }
        gravarArquivo(destino / "cofre.txt",
            Bytes(novoArquivo->begin(), novoArquivo->end()));
        auto chave = Cofre::destrancarComSenha(*novoArquivo, campo(nova_senha));
        return new App(destino, *chave, campo(nova_senha));
    } catch (...) {
        return nullptr;
    }
}

void rnh_fechar(void* app) { delete static_cast<App*>(app); }

void rnh_liberar_texto(char* texto) { std::free(texto); }

char* rnh_tipos(void* app) {
    auto* sessao = static_cast<App*>(app);
    std::string texto;
    for (const Tipo& tipo : sessao->repositorio.carregarTipos().listar()) {
        if (!tipo.oculto) {
            texto += tipo.nome + "\n";
        }
    }
    return duplicar(texto);
}

// nome, oculto (0/1), quantos registros usam
char* rnh_tipos_detalhe(void* app) {
    auto* sessao = static_cast<App*>(app);
    const auto registros =
        sessao->repositorio
            .buscar(FiltroDeBusca{ .incluirLixeira = true, .limite = 100000 })
            .registros;
    std::string texto;
    for (const Tipo& tipo : sessao->repositorio.carregarTipos().listar()) {
        int usos = 0;
        for (const Registro& registro : registros) {
            if (registro.tipo() == tipo.nome) {
                ++usos;
            }
        }
        texto += tipo.nome + "\t" + (tipo.oculto ? "1" : "0") + "\t" +
                 std::to_string(usos) + "\n";
    }
    return duplicar(texto);
}

int rnh_tipo_adicionar(void* app, const char* nome) {
    try {
        auto* sessao = static_cast<App*>(app);
        CatalogoDeTipos tipos = sessao->repositorio.carregarTipos();
        tipos.adicionar(campo(nome));
        sessao->repositorio.salvarTipos(tipos);
        return 0;
    } catch (...) {
        return 1;
    }
}

int rnh_tipo_renomear(void* app, const char* atual, const char* novo_nome) {
    try {
        auto* sessao = static_cast<App*>(app);
        CatalogoDeTipos tipos = sessao->repositorio.carregarTipos();
        tipos.renomear(campo(atual), campo(novo_nome));
        sessao->repositorio.salvarTipos(tipos);
        return 0;
    } catch (...) {
        return 1;
    }
}

// Só exclui se nenhum registro usa; em uso, devolve 2 para a tela
// sugerir ocultar em vez de excluir.
int rnh_tipo_excluir(void* app, const char* nome) {
    try {
        auto* sessao = static_cast<App*>(app);
        const auto registros =
            sessao->repositorio
                .buscar(
                    FiltroDeBusca{ .incluirLixeira = true, .limite = 100000 })
                .registros;
        for (const Registro& registro : registros) {
            if (registro.tipo() == campo(nome)) {
                return 2;
            }
        }
        CatalogoDeTipos tipos = sessao->repositorio.carregarTipos();
        tipos.remover(campo(nome));
        sessao->repositorio.salvarTipos(tipos);
        return 0;
    } catch (...) {
        return 1;
    }
}

int rnh_tipo_ocultar(void* app, const char* nome, int oculto) {
    try {
        auto* sessao = static_cast<App*>(app);
        CatalogoDeTipos tipos = sessao->repositorio.carregarTipos();
        tipos.definirOculto(campo(nome), oculto != 0);
        sessao->repositorio.salvarTipos(tipos);
        return 0;
    } catch (...) {
        return 1;
    }
}

char* rnh_sugerir_ruas(void* app, const char* prefixo) {
    auto* sessao = static_cast<App*>(app);
    std::string texto;
    for (const std::string& rua :
        sessao->repositorio.sugerirRuas(campo(prefixo), 5)) {
        texto += rua + "\n";
    }
    return duplicar(texto);
}

int rnh_novo(void* app,
    const char* rua,
    const char* numero,
    const char* tipo,
    const char* descricao,
    const char* bairro,
    const char* nome,
    const char* telefone,
    const char* caminhos_das_fotos,
    double latitude,
    double longitude) {
    try {
        auto* sessao = static_cast<App*>(app);
        const std::string autor = lerArquivo(sessao->pasta / "nome.txt");
        auto registro = Registro::criar(Registro::Novo{
            .endereco = Endereco(Rua{ campo(rua) }, Numero{ campo(numero) }),
            .tipo = campo(tipo),
            .descricao = campo(descricao),
            .autor = autor.empty() ? "eu" : autor,
            .aparelhoDeOrigem = "app",
            .criadoEm = static_cast<std::int64_t>(std::time(nullptr)),
            .bairro = campoOpcional(bairro),
            .nome = campoOpcional(nome),
            .telefone = campoOpcional(telefone),
            .coordenada = (latitude != 0.0 || longitude != 0.0)
                              ? std::optional<Coordenada>(
                                    Coordenada{ latitude, longitude })
                              : std::nullopt,
        });
        sessao->repositorio.salvar(registro);
        CatalogoDeTipos tipos = sessao->repositorio.carregarTipos();
        if (!tipos.contem(campo(tipo))) {
            tipos.adicionar(campo(tipo));
            sessao->repositorio.salvarTipos(tipos);
        }
        std::string restantes = campo(caminhos_das_fotos);
        while (!restantes.empty()) {
            const std::size_t quebra = restantes.find('\n');
            const std::string caminho = restantes.substr(0, quebra);
            restantes =
                quebra == std::string::npos ? "" : restantes.substr(quebra + 1);
            if (caminho.empty()) {
                continue;
            }
            const fs::path foto = caminho;
            const std::string conteudo = lerArquivo(foto);
            if (conteudo.empty()) {
                continue;
            }
            auto anexo = Anexo::criar(Anexo::Novo{
                .registroId = registro.id(),
                .nomeDoArquivo = foto.filename().string(),
                .tipoMime = "image/jpeg",
                .tamanhoEmBytes = conteudo.size(),
                .criadoEm = registro.criadoEm(),
            });
            sessao->repositorio.salvar(anexo);
            gravarArquivo(sessao->pasta / "anexos" / (anexo.id() + ".cifrado"),
                cifrarComChaveDoCofre(
                    sessao->chave, Bytes(conteudo.begin(), conteudo.end())));
        }
        return 0;
    } catch (...) {
        return 1;
    }
}

// Uma linha por registro: id, data, rua, número, tipo, descrição.
char* rnh_buscar(void* app, const char* texto) {
    auto* sessao = static_cast<App*>(app);
    const PaginaDeRegistros pagina = sessao->repositorio.buscar(
        FiltroDeBusca{ .texto = campo(texto), .limite = 100 });
    std::string resultado;
    for (const Registro& r : pagina.registros) {
        resultado += r.id() + "\t" + dataHora(r.criadoEm()) + "\t" +
                     r.endereco().rua() + "\t" + r.endereco().numero() + "\t" +
                     r.tipo() + "\t" + r.descricao() + "\n";
    }
    return duplicar(resultado);
}

char* rnh_mostrar(void* app, const char* id) {
    auto* sessao = static_cast<App*>(app);
    auto registro = sessao->repositorio.porId(campo(id));
    if (!registro) {
        return duplicar("");
    }
    std::string texto =
        textoParaCompartilhar(*registro, dataHora(registro->criadoEm()), false);
    for (const Anexo& anexo : sessao->repositorio.doRegistro(registro->id())) {
        texto += "Foto: " + anexo.nomeDoArquivo() + "\n";
    }
    return duplicar(texto);
}

char* rnh_anexos(void* app, const char* registro_id) {
    auto* sessao = static_cast<App*>(app);
    std::string texto;
    for (const Anexo& anexo :
        sessao->repositorio.doRegistro(campo(registro_id))) {
        texto += anexo.id() + "\t" + anexo.nomeDoArquivo() + "\n";
    }
    return duplicar(texto);
}

// Decifra o anexo para um arquivo temporário que a tela pode mostrar
// e compartilhar. Quem chama apaga depois.
int rnh_exportar_anexo(void* app, const char* anexo_id, const char* destino) {
    try {
        auto* sessao = static_cast<App*>(app);
        const std::string cifrado = lerArquivo(
            sessao->pasta / "anexos" / (campo(anexo_id) + ".cifrado"));
        auto conteudo = decifrarComChaveDoCofre(
            sessao->chave, Bytes(cifrado.begin(), cifrado.end()));
        if (!conteudo) {
            return 1;
        }
        gravarArquivo(campo(destino), *conteudo);
        return 0;
    } catch (...) {
        return 1;
    }
}

int rnh_trocar_senha(
    void* app, const char* senha_atual, const char* nova_senha) {
    try {
        auto* sessao = static_cast<App*>(app);
        const std::string arquivo = lerArquivo(sessao->pasta / "cofre.txt");
        auto novoArquivo =
            Cofre::trocarSenha(arquivo, campo(senha_atual), campo(nova_senha));
        if (!novoArquivo) {
            return 1;
        }
        gravarArquivo(sessao->pasta / "cofre.txt",
            Bytes(novoArquivo->begin(), novoArquivo->end()));
        sessao->senha = campo(nova_senha);
        return 0;
    } catch (...) {
        return 1;
    }
}

int rnh_excluir(void* app, const char* id) {
    auto* sessao = static_cast<App*>(app);
    auto registro = sessao->repositorio.porId(id);
    if (!registro) {
        return 1;
    }
    registro->moverParaLixeira(static_cast<std::int64_t>(std::time(nullptr)));
    sessao->repositorio.salvar(*registro);
    return 0;
}

int rnh_restaurar(void* app, const char* id) {
    auto* sessao = static_cast<App*>(app);
    auto registro = sessao->repositorio.porId(id);
    if (!registro) {
        return 1;
    }
    registro->restaurarDaLixeira();
    sessao->repositorio.salvar(*registro);
    return 0;
}

char* rnh_lixeira(void* app) {
    auto* sessao = static_cast<App*>(app);
    sessao->repositorio.expurgarLixeira(
        static_cast<std::int64_t>(std::time(nullptr)));
    const auto pagina = sessao->repositorio.buscar(
        FiltroDeBusca{ .incluirLixeira = true, .limite = 1000 });
    std::string texto;
    for (const Registro& registro : pagina.registros) {
        if (!registro.naLixeira()) {
            continue;
        }
        texto += registro.id() + "\t" + registro.endereco().rua() + ", " +
                 registro.endereco().numero() + "\t" + registro.tipo() + "\n";
    }
    return duplicar(texto);
}

int rnh_copia_criar(void* app, const char* caminho) {
    try {
        auto* sessao = static_cast<App*>(app);
        DadosDaCopia dados;
        dados.tipos = sessao->repositorio.carregarTipos();
        dados.registros = sessao->repositorio
                              .buscar(FiltroDeBusca{
                                  .incluirLixeira = true, .limite = 100000 })
                              .registros;
        for (const Registro& registro : dados.registros) {
            for (const Anexo& anexo :
                sessao->repositorio.doRegistro(registro.id())) {
                const std::string cifrado = lerArquivo(
                    sessao->pasta / "anexos" / (anexo.id() + ".cifrado"));
                auto conteudo = decifrarComChaveDoCofre(
                    sessao->chave, Bytes(cifrado.begin(), cifrado.end()));
                dados.anexos.push_back(
                    AnexoComConteudo{ anexo, conteudo.value_or(Bytes{}) });
            }
        }
        gravarArquivo(
            campo(caminho), criarCopiaDeSeguranca(dados, sessao->senha));
        return 0;
    } catch (...) {
        return 1;
    }
}

int rnh_copia_restaurar(void* app, const char* caminho) {
    try {
        auto* sessao = static_cast<App*>(app);
        const std::string conteudo = lerArquivo(campo(caminho));
        auto dados = abrirCopiaDeSeguranca(
            Bytes(conteudo.begin(), conteudo.end()), sessao->senha);
        if (!dados) {
            return 1;
        }
        mesclarCopia(sessao->repositorio, sessao->repositorio, *dados);
        for (const AnexoComConteudo& item : dados->anexos) {
            const fs::path destino =
                sessao->pasta / "anexos" / (item.anexo.id() + ".cifrado");
            if (!fs::exists(destino)) {
                gravarArquivo(destino,
                    cifrarComChaveDoCofre(sessao->chave, item.conteudo));
            }
        }
        return 0;
    } catch (...) {
        return 1;
    }
}

char* rnh_impressao(void* app) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        return duplicar(rede.identidade().impressaoDigital());
    } catch (...) {
        return duplicar("");
    }
}

char* rnh_pares(void* app) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        std::string texto;
        for (const auto& [nome, impressao] : rede.pares()) {
            texto += nome + "\t" + impressao + "\n";
        }
        return duplicar(texto);
    } catch (...) {
        return duplicar("");
    }
}

int rnh_parear(void* app, const char* nome, const char* impressao) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        rede.parear(campo(nome), campo(impressao));
        return 0;
    } catch (...) {
        return 1;
    }
}

// Devolve "enviados recebidos" ou "erro: mensagem".
char* rnh_sincronizar(void* app, const char* endereco) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        const auto [enviados, recebidos] =
            rede.sincronizarCom(campo(endereco), 47878);
        return duplicar(
            std::to_string(enviados) + " " + std::to_string(recebidos));
    } catch (const std::exception& erro) {
        return duplicar(std::string("erro: ") + erro.what());
    }
}

// Centrais achadas na rede: linhas nome, endereço, impressão.
char* rnh_buscar_centrais(void* app) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        std::string texto;
        for (const CentralEncontrada& central : rede.buscarCentrais(47878)) {
            texto += central.nome + "\t" + central.endereco + "\t" +
                     central.impressao + "\n";
        }
        return duplicar(texto);
    } catch (const std::exception& erro) {
        return duplicar(std::string("erro: ") + erro.what());
    }
}

// Começa o pareamento e devolve o código de 6 dígitos (ou "erro: ...").
char* rnh_iniciar_pareamento(
    void* app, const char* nome, const char* endereco, const char* impressao) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        sessao->pareamento = rede.iniciarPareamento(
            { campo(nome), campo(endereco), campo(impressao) }, 47878);
        return duplicar(sessao->pareamento->codigo);
    } catch (const std::exception& erro) {
        return duplicar(std::string("erro: ") + erro.what());
    }
}

char* rnh_confirmar_pareamento(void* app) {
    try {
        auto* sessao = static_cast<App*>(app);
        if (!sessao->pareamento)
            return duplicar("erro: nenhum pareamento em curso");
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        rede.confirmarPareamento(*sessao->pareamento);
        sessao->pareamento.reset();
        return duplicar("ok");
    } catch (const std::exception& erro) {
        static_cast<App*>(app)->pareamento.reset();
        return duplicar(std::string("erro: ") + erro.what());
    }
}

void rnh_cancelar_pareamento(void* app) {
    auto* sessao = static_cast<App*>(app);
    if (sessao->pareamento) {
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        rede.cancelarPareamento(*sessao->pareamento);
        sessao->pareamento.reset();
    }
}

// Acha a central pareada na rede e sincroniza, sem endereço digitado.
char* rnh_sincronizar_automatico(void* app) {
    try {
        auto* sessao = static_cast<App*>(app);
        RedeLocal rede(sessao->pasta, sessao->chave, sessao->repositorio);
        const auto [enviados, recebidos] = rede.sincronizarAutomatico(47878);
        return duplicar(
            std::to_string(enviados) + " " + std::to_string(recebidos));
    } catch (const std::exception& erro) {
        return duplicar(std::string("erro: ") + erro.what());
    }
}

} // extern "C"
