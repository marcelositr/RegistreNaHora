#include "rnh/repositorio_sqlcipher.hpp"

#include <memory>
#include <stdexcept>

#include <sqlite3.h>

#include "rnh/normalizador_de_rua.hpp"

namespace rnh {
namespace {

using Comando = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

void exigir(int resultado, sqlite3* banco, const char* oQue) {
    if (resultado != SQLITE_OK && resultado != SQLITE_DONE &&
        resultado != SQLITE_ROW) {
        throw std::runtime_error(
            std::string(oQue) + ": " + sqlite3_errmsg(banco));
    }
}

Comando preparar(sqlite3* banco, const char* sql) {
    sqlite3_stmt* comando = nullptr;
    exigir(sqlite3_prepare_v2(banco, sql, -1, &comando, nullptr), banco,
        "preparar comando");
    return Comando(comando, &sqlite3_finalize);
}

void ligarTexto(sqlite3_stmt* comando, int posicao, const std::string& texto) {
    sqlite3_bind_text(comando, posicao, texto.c_str(),
        static_cast<int>(texto.size()), SQLITE_TRANSIENT);
}

void ligarOpcional(sqlite3_stmt* comando,
    int posicao,
    const std::optional<std::string>& texto) {
    if (texto) {
        ligarTexto(comando, posicao, *texto);
    } else {
        sqlite3_bind_null(comando, posicao);
    }
}

template <typename T>
void ligarOpcionalNumero(
    sqlite3_stmt* comando, int posicao, const std::optional<T>& numero) {
    if (numero) {
        sqlite3_bind_int64(
            comando, posicao, static_cast<sqlite3_int64>(*numero));
    } else {
        sqlite3_bind_null(comando, posicao);
    }
}

std::string colunaTexto(sqlite3_stmt* comando, int coluna) {
    const unsigned char* texto = sqlite3_column_text(comando, coluna);
    return texto ? reinterpret_cast<const char*>(texto) : "";
}

std::optional<std::string> colunaOpcional(sqlite3_stmt* comando, int coluna) {
    if (sqlite3_column_type(comando, coluna) == SQLITE_NULL) {
        return std::nullopt;
    }
    return colunaTexto(comando, coluna);
}

std::optional<std::int64_t> colunaOpcionalNumero(
    sqlite3_stmt* comando, int coluna) {
    if (sqlite3_column_type(comando, coluna) == SQLITE_NULL) {
        return std::nullopt;
    }
    return sqlite3_column_int64(comando, coluna);
}

std::string normalizar(const std::string& texto) {
    return NormalizadorDeRua::normalizar(texto);
}

std::string textoDeBusca(const Registro& registro) {
    return normalizar(
        registro.endereco().rua() + " " + registro.endereco().numero() + " " +
        registro.tipo() + " " + registro.descricao() + " " +
        registro.bairro().value_or("") + " " + registro.nome().value_or(""));
}

constexpr const char* kColunasDoRegistro =
    "id, rua, numero, tipo, descricao, autor, aparelho, criado_em, bairro, "
    "nome, telefone, "
    "latitude, longitude, editado_em, editado_por, pendente, lixeira_em";

Registro registroDaLinha(sqlite3_stmt* comando) {
    std::optional<Coordenada> coordenada;
    if (sqlite3_column_type(comando, 11) != SQLITE_NULL) {
        coordenada = Coordenada{ sqlite3_column_double(comando, 11),
            sqlite3_column_double(comando, 12) };
    }
    std::optional<bool> pendente;
    if (sqlite3_column_type(comando, 15) != SQLITE_NULL) {
        pendente = sqlite3_column_int(comando, 15) != 0;
    }
    return Registro::restaurar(Registro::Completo{
        .id = colunaTexto(comando, 0),
        .novo =
            Registro::Novo{
                .endereco = Endereco(Rua{ colunaTexto(comando, 1) },
                    Numero{ colunaTexto(comando, 2) }),
                .tipo = colunaTexto(comando, 3),
                .descricao = colunaTexto(comando, 4),
                .autor = colunaTexto(comando, 5),
                .aparelhoDeOrigem = colunaTexto(comando, 6),
                .criadoEm = sqlite3_column_int64(comando, 7),
                .bairro = colunaOpcional(comando, 8),
                .nome = colunaOpcional(comando, 9),
                .telefone = colunaOpcional(comando, 10),
                .coordenada = coordenada,
            },
        .editadoEm = colunaOpcionalNumero(comando, 13),
        .editadoPor = colunaOpcional(comando, 14),
        .pendente = pendente,
        .foiParaLixeiraEm = colunaOpcionalNumero(comando, 16),
    });
}

} // namespace

RepositorioSqlCipher::RepositorioSqlCipher(
    const std::string& caminhoDoBanco, const Bytes& chaveDoCofre) {
    exigir(
        sqlite3_open(caminhoDoBanco.c_str(), &banco_), banco_, "abrir banco");
    static constexpr char kHex[] = "0123456789abcdef";
    std::string chaveHex;
    for (unsigned char byte : chaveDoCofre) {
        chaveHex += kHex[byte >> 4];
        chaveHex += kHex[byte & 0x0F];
    }
    const std::string pragma = "PRAGMA key = \"x'" + chaveHex + "'\";";
    char* erro = nullptr;
    if (sqlite3_exec(banco_, pragma.c_str(), nullptr, nullptr, &erro) !=
        SQLITE_OK) {
        throw std::runtime_error("aplicar chave do cofre no banco");
    }
    const char* esquema =
        "CREATE TABLE IF NOT EXISTS registros ("
        " id TEXT PRIMARY KEY, rua TEXT NOT NULL, numero TEXT NOT NULL,"
        " rua_norm TEXT NOT NULL, numero_norm TEXT NOT NULL, tipo TEXT NOT "
        "NULL,"
        " descricao TEXT NOT NULL, tipo_norm TEXT NOT NULL, autor TEXT NOT "
        "NULL, aparelho TEXT NOT NULL,"
        " criado_em INTEGER NOT NULL, bairro TEXT, nome TEXT, telefone TEXT,"
        " latitude REAL, longitude REAL, editado_em INTEGER, editado_por TEXT,"
        " pendente INTEGER, lixeira_em INTEGER, busca_norm TEXT NOT NULL);"
        "CREATE INDEX IF NOT EXISTS registros_criado ON registros(criado_em "
        "DESC);"
        "CREATE INDEX IF NOT EXISTS registros_endereco ON registros(rua_norm, "
        "numero_norm);"
        "CREATE TABLE IF NOT EXISTS anexos ("
        " id TEXT PRIMARY KEY, registro_id TEXT NOT NULL, nome TEXT NOT NULL,"
        " mime TEXT NOT NULL, tamanho INTEGER NOT NULL, criado_em INTEGER NOT "
        "NULL,"
        " duracao INTEGER);"
        "CREATE TABLE IF NOT EXISTS tipos (nome TEXT PRIMARY KEY, ordem "
        "INTEGER NOT NULL, oculto INTEGER NOT NULL DEFAULT 0);";
    // Chave errada aparece aqui: o SQLCipher não lê o esquema.
    if (sqlite3_exec(banco_, esquema, nullptr, nullptr, &erro) != SQLITE_OK) {
        const std::string mensagem =
            erro ? erro : "chave do cofre não abre o banco";
        sqlite3_free(erro);
        sqlite3_close(banco_);
        banco_ = nullptr;
        throw std::runtime_error(mensagem);
    }
    // Banco de versão anterior ganha a coluna; se já existe, ignora.
    sqlite3_exec(banco_,
        "ALTER TABLE tipos ADD COLUMN oculto INTEGER NOT NULL DEFAULT 0",
        nullptr, nullptr, nullptr);
}

RepositorioSqlCipher::~RepositorioSqlCipher() { sqlite3_close(banco_); }

void RepositorioSqlCipher::salvar(const Registro& registro) {
    Comando comando = preparar(banco_,
        "INSERT OR REPLACE INTO registros (id, rua, numero, rua_norm, "
        "numero_norm, tipo,"
        " descricao, tipo_norm, autor, aparelho, criado_em, bairro, nome, "
        "telefone, latitude, longitude,"
        " editado_em, editado_por, pendente, lixeira_em, busca_norm)"
        " VALUES "
        "(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,?15,?16,?17,?18,?19,?"
        "20,?21)");
    sqlite3_stmt* c = comando.get();
    ligarTexto(c, 1, registro.id());
    ligarTexto(c, 2, registro.endereco().rua());
    ligarTexto(c, 3, registro.endereco().numero());
    ligarTexto(c, 4, registro.endereco().ruaNormalizada());
    ligarTexto(c, 5, normalizar(registro.endereco().numero()));
    ligarTexto(c, 6, registro.tipo());
    ligarTexto(c, 7, registro.descricao());
    ligarTexto(c, 8, normalizar(registro.tipo()));
    ligarTexto(c, 9, registro.autor());
    ligarTexto(c, 10, registro.aparelhoDeOrigem());
    sqlite3_bind_int64(c, 11, registro.criadoEm());
    ligarOpcional(c, 12, registro.bairro());
    ligarOpcional(c, 13, registro.nome());
    ligarOpcional(c, 14, registro.telefone());
    if (registro.coordenada()) {
        sqlite3_bind_double(c, 15, registro.coordenada()->latitude);
        sqlite3_bind_double(c, 16, registro.coordenada()->longitude);
    } else {
        sqlite3_bind_null(c, 15);
        sqlite3_bind_null(c, 16);
    }
    ligarOpcionalNumero(c, 17, registro.editadoEm());
    ligarOpcional(c, 18, registro.editadoPor());
    if (registro.pendente()) {
        sqlite3_bind_int(c, 19, *registro.pendente() ? 1 : 0);
    } else {
        sqlite3_bind_null(c, 19);
    }
    ligarOpcionalNumero(c, 20, registro.foiParaLixeiraEm());
    ligarTexto(c, 21, textoDeBusca(registro));
    exigir(sqlite3_step(c), banco_, "salvar registro");
}

std::optional<Registro> RepositorioSqlCipher::porId(
    const std::string& id) const {
    const std::string sql = std::string("SELECT ") + kColunasDoRegistro +
                            " FROM registros WHERE id = ?1";
    Comando comando = preparar(banco_, sql.c_str());
    ligarTexto(comando.get(), 1, id);
    if (sqlite3_step(comando.get()) != SQLITE_ROW) {
        return std::nullopt;
    }
    return registroDaLinha(comando.get());
}

PaginaDeRegistros RepositorioSqlCipher::buscar(
    const FiltroDeBusca& filtro) const {
    std::string onde = " WHERE 1=1";
    if (!filtro.incluirLixeira) {
        onde += " AND lixeira_em IS NULL";
    }
    if (!normalizar(filtro.texto).empty()) {
        onde += " AND busca_norm LIKE '%' || ?1 || '%'";
    } else {
        onde += " AND (?1 = '' OR 1=1)";
    }
    onde += " AND (?2 IS NULL OR tipo_norm = ?2)";
    onde += " AND (?3 IS NULL OR criado_em >= ?3)";
    onde += " AND (?4 IS NULL OR criado_em <= ?4)";
    onde += " AND (?5 IS NULL OR pendente = ?5)";

    auto ligarFiltro = [&](sqlite3_stmt* c) {
        ligarTexto(c, 1, normalizar(filtro.texto));
        if (filtro.tipo) {
            ligarTexto(c, 2, normalizar(*filtro.tipo));
        } else {
            sqlite3_bind_null(c, 2);
        }
        ligarOpcionalNumero(c, 3, filtro.de);
        ligarOpcionalNumero(c, 4, filtro.ate);
        if (filtro.pendente) {
            sqlite3_bind_int(c, 5, *filtro.pendente ? 1 : 0);
        } else {
            sqlite3_bind_null(c, 5);
        }
    };

    PaginaDeRegistros pagina;
    {
        Comando contagem =
            preparar(banco_, ("SELECT COUNT(*) FROM registros" + onde).c_str());
        ligarFiltro(contagem.get());
        exigir(sqlite3_step(contagem.get()), banco_, "contar registros");
        pagina.totalLocalizado =
            static_cast<std::size_t>(sqlite3_column_int64(contagem.get(), 0));
    }
    const std::string sql = std::string("SELECT ") + kColunasDoRegistro +
                            " FROM registros" + onde +
                            " ORDER BY criado_em DESC LIMIT ?6 OFFSET ?7";
    Comando comando = preparar(banco_, sql.c_str());
    ligarFiltro(comando.get());
    sqlite3_bind_int64(
        comando.get(), 6, static_cast<sqlite3_int64>(filtro.limite));
    sqlite3_bind_int64(
        comando.get(), 7, static_cast<sqlite3_int64>(filtro.deslocamento));
    while (sqlite3_step(comando.get()) == SQLITE_ROW) {
        pagina.registros.push_back(registroDaLinha(comando.get()));
    }
    return pagina;
}

std::vector<std::string> RepositorioSqlCipher::sugerirRuas(
    const std::string& prefixo, std::size_t limite) const {
    Comando comando = preparar(banco_,
        "SELECT rua, COUNT(*) AS vezes, MAX(criado_em) AS ultimo FROM registros"
        " WHERE lixeira_em IS NULL AND rua_norm LIKE '%' || ?1 || '%'"
        " GROUP BY rua_norm ORDER BY vezes DESC, ultimo DESC LIMIT ?2");
    ligarTexto(comando.get(), 1, normalizar(prefixo));
    sqlite3_bind_int64(comando.get(), 2, static_cast<sqlite3_int64>(limite));
    std::vector<std::string> sugestoes;
    while (sqlite3_step(comando.get()) == SQLITE_ROW) {
        sugestoes.push_back(colunaTexto(comando.get(), 0));
    }
    return sugestoes;
}

std::vector<Registro> RepositorioSqlCipher::historicoDoEndereco(
    const Endereco& endereco) const {
    const std::string sql =
        std::string("SELECT ") + kColunasDoRegistro +
        " FROM registros WHERE lixeira_em IS NULL AND rua_norm = ?1"
        " AND numero_norm = ?2 ORDER BY criado_em DESC";
    Comando comando = preparar(banco_, sql.c_str());
    ligarTexto(comando.get(), 1, endereco.ruaNormalizada());
    ligarTexto(comando.get(), 2, normalizar(endereco.numero()));
    std::vector<Registro> historico;
    while (sqlite3_step(comando.get()) == SQLITE_ROW) {
        historico.push_back(registroDaLinha(comando.get()));
    }
    return historico;
}

std::size_t RepositorioSqlCipher::expurgarLixeira(std::int64_t agora) {
    Comando comando = preparar(banco_, "DELETE FROM registros WHERE lixeira_em "
                                       "IS NOT NULL AND ?1 - lixeira_em > ?2");
    sqlite3_bind_int64(comando.get(), 1, agora);
    sqlite3_bind_int64(comando.get(), 2, 30LL * 24LL * 60LL * 60LL);
    exigir(sqlite3_step(comando.get()), banco_, "expurgar lixeira");
    return static_cast<std::size_t>(sqlite3_changes(banco_));
}

void RepositorioSqlCipher::salvar(const Anexo& anexo) {
    Comando comando =
        preparar(banco_, "INSERT OR REPLACE INTO anexos (id, registro_id, "
                         "nome, mime, tamanho, criado_em, duracao)"
                         " VALUES (?1,?2,?3,?4,?5,?6,?7)");
    sqlite3_stmt* c = comando.get();
    ligarTexto(c, 1, anexo.id());
    ligarTexto(c, 2, anexo.registroId());
    ligarTexto(c, 3, anexo.nomeDoArquivo());
    ligarTexto(c, 4, anexo.tipoMime());
    sqlite3_bind_int64(
        c, 5, static_cast<sqlite3_int64>(anexo.tamanhoEmBytes()));
    sqlite3_bind_int64(c, 6, anexo.criadoEm());
    ligarOpcionalNumero(c, 7, anexo.duracaoEmSegundos());
    exigir(sqlite3_step(c), banco_, "salvar anexo");
}

std::vector<Anexo> RepositorioSqlCipher::doRegistro(
    const std::string& registroId) const {
    Comando comando = preparar(banco_,
        "SELECT id, registro_id, nome, mime, tamanho, criado_em, duracao"
        " FROM anexos WHERE registro_id = ?1 ORDER BY criado_em");
    ligarTexto(comando.get(), 1, registroId);
    std::vector<Anexo> anexos;
    while (sqlite3_step(comando.get()) == SQLITE_ROW) {
        sqlite3_stmt* c = comando.get();
        std::optional<int> duracao;
        if (sqlite3_column_type(c, 6) != SQLITE_NULL) {
            duracao = sqlite3_column_int(c, 6);
        }
        anexos.push_back(Anexo::restaurar(colunaTexto(c, 0),
            Anexo::Novo{
                .registroId = colunaTexto(c, 1),
                .nomeDoArquivo = colunaTexto(c, 2),
                .tipoMime = colunaTexto(c, 3),
                .tamanhoEmBytes =
                    static_cast<std::size_t>(sqlite3_column_int64(c, 4)),
                .criadoEm = sqlite3_column_int64(c, 5),
                .duracaoEmSegundos = duracao,
            }));
    }
    return anexos;
}

std::size_t RepositorioSqlCipher::espacoUsadoEmBytes() const {
    Comando comando =
        preparar(banco_, "SELECT COALESCE(SUM(tamanho), 0) FROM anexos");
    exigir(sqlite3_step(comando.get()), banco_, "somar espaço");
    return static_cast<std::size_t>(sqlite3_column_int64(comando.get(), 0));
}

void RepositorioSqlCipher::salvarTipos(const CatalogoDeTipos& catalogo) {
    char* erro = nullptr;
    sqlite3_exec(banco_, "BEGIN; DELETE FROM tipos;", nullptr, nullptr, &erro);
    Comando comando = preparar(
        banco_, "INSERT INTO tipos (nome, ordem, oculto) VALUES (?1, ?2, ?3)");
    for (const Tipo& tipo : catalogo.listar()) {
        sqlite3_reset(comando.get());
        ligarTexto(comando.get(), 1, tipo.nome);
        sqlite3_bind_int(comando.get(), 2, tipo.ordem);
        sqlite3_bind_int(comando.get(), 3, tipo.oculto ? 1 : 0);
        exigir(sqlite3_step(comando.get()), banco_, "salvar tipo");
    }
    sqlite3_exec(banco_, "COMMIT;", nullptr, nullptr, &erro);
}

CatalogoDeTipos RepositorioSqlCipher::carregarTipos() const {
    Comando comando =
        preparar(banco_, "SELECT nome, oculto FROM tipos ORDER BY ordem");
    CatalogoDeTipos catalogo;
    while (sqlite3_step(comando.get()) == SQLITE_ROW) {
        const std::string nome = colunaTexto(comando.get(), 0);
        catalogo.adicionar(nome);
        catalogo.definirOculto(nome, sqlite3_column_int(comando.get(), 1) != 0);
    }
    return catalogo;
}

} // namespace rnh
