// Prova do item 3 do marco 0: banco cifrado pelo SQLCipher compilado
// do fonte, com OpenSSL 3.5.10 também do fonte e ligação estática.
// Abre com a chave bruta certa, rejeita a errada e confere quem é o
// provedor criptográfico de verdade.
#include <catch2/catch_test_macros.hpp>

#include <sqlite3.h>

#include <cstdio>
#include <filesystem>
#include <string>

namespace {

// Chave bruta de teste: 32 bytes em hexadecimal, no formato que o
// SQLCipher aceita sem derivação. No produto, quem entrega a chave
// é o cofre destrancado pela senha; aqui é só prova de build.
constexpr const char* kChaveCerta = "x'00112233445566778899aabbccddeeff"
                                    "00112233445566778899aabbccddeeff'";
constexpr const char* kChaveErrada = "x'ffeeddccbbaa99887766554433221100"
                                     "ffeeddccbbaa99887766554433221100'";

std::filesystem::path caminhoDoBanco() {
    return std::filesystem::temp_directory_path() / "rnh_prova_sqlcipher.db";
}

sqlite3* abrirBanco(const std::filesystem::path& caminho) {
    sqlite3* banco = nullptr;
    const int resultado = sqlite3_open(caminho.string().c_str(), &banco);
    REQUIRE(resultado == SQLITE_OK);
    REQUIRE(banco != nullptr);
    return banco;
}

void executar(sqlite3* banco, const std::string& sql) {
    char* erro = nullptr;
    const int resultado =
        sqlite3_exec(banco, sql.c_str(), nullptr, nullptr, &erro);
    if (erro != nullptr) {
        sqlite3_free(erro);
    }
    REQUIRE(resultado == SQLITE_OK);
}

std::string consultarTexto(sqlite3* banco, const std::string& sql) {
    sqlite3_stmt* consulta = nullptr;
    REQUIRE(sqlite3_prepare_v2(banco, sql.c_str(), -1, &consulta, nullptr) ==
            SQLITE_OK);
    REQUIRE(sqlite3_step(consulta) == SQLITE_ROW);
    const unsigned char* texto = sqlite3_column_text(consulta, 0);
    std::string valor =
        texto != nullptr ? reinterpret_cast<const char*>(texto) : "";
    sqlite3_finalize(consulta);
    return valor;
}

} // namespace

TEST_CASE("SQLCipher abre com a chave certa e rejeita a errada") {
    const auto caminho = caminhoDoBanco();
    std::filesystem::remove(caminho);

    sqlite3* banco = abrirBanco(caminho);
    executar(banco, std::string("PRAGMA key = \"") + kChaveCerta + "\";");
    executar(banco, "CREATE TABLE prova (valor TEXT);");
    executar(banco, "INSERT INTO prova VALUES ('registre na hora');");

    // Quem cifra é o OpenSSL da matriz, não o do sistema.
    const std::string provedor =
        consultarTexto(banco, "PRAGMA cipher_provider_version;");
    REQUIRE(provedor.find("3.5.10") != std::string::npos);
    REQUIRE(consultarTexto(banco, "SELECT valor FROM prova;") ==
            "registre na hora");
    sqlite3_close(banco);

    banco = abrirBanco(caminho);
    executar(banco, std::string("PRAGMA key = \"") + kChaveErrada + "\";");
    sqlite3_stmt* consulta = nullptr;
    const int resultado = sqlite3_prepare_v2(
        banco, "SELECT valor FROM prova;", -1, &consulta, nullptr);
    const int passo =
        resultado == SQLITE_OK ? sqlite3_step(consulta) : resultado;
    REQUIRE(passo == SQLITE_NOTADB);
    sqlite3_finalize(consulta);
    sqlite3_close(banco);

    std::filesystem::remove(caminho);
}
