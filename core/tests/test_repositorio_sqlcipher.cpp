#include <filesystem>
#include <fstream>

#include <catch2/catch_test_macros.hpp>

#include "rnh/cofre.hpp"
#include "rnh/repositorio_sqlcipher.hpp"

using namespace rnh;

TEST_CASE("banco cifrado guarda, busca e só abre com a chave do cofre") {
    const auto caminho =
        std::filesystem::temp_directory_path() / "rnh_teste_banco.db";
    std::filesystem::remove(caminho);
    const CofreCriado cofre = Cofre::criar("senha-da-rota");
    std::string idDoRegistro;
    {
        RepositorioSqlCipher banco(caminho.string(), cofre.chave);
        auto registro = Registro::criar(Registro::Novo{
            .endereco =
                Endereco(Rua{ "Rua das Flores" }, Numero{ "345 casa 1" }),
            .tipo = "Sem acesso",
            .descricao = "portão fechado",
            .autor = "Marcelo",
            .aparelhoDeOrigem = "celular-1",
            .criadoEm = 100,
        });
        idDoRegistro = registro.id();
        banco.salvar(registro);
        banco.salvar(Anexo::criar(Anexo::Novo{ .registroId = idDoRegistro,
            .nomeDoArquivo = "talao.jpg",
            .tipoMime = "image/jpeg",
            .tamanhoEmBytes = 2048,
            .criadoEm = 100 }));
        banco.salvarTipos(
            CatalogoDeTipos::comTiposIniciais(AreaDeTrabalho::Leitura));

        REQUIRE(
            banco.buscar(FiltroDeBusca{ .texto = "flores" }).totalLocalizado ==
            1);
        REQUIRE(banco.buscar(FiltroDeBusca{ .tipo = "sem acesso" })
                    .totalLocalizado == 1);
        REQUIRE(banco.sugerirRuas("rua das", 5).front() == "Rua das Flores");
        REQUIRE(banco.doRegistro(idDoRegistro).size() == 1);
        REQUIRE(banco.espacoUsadoEmBytes() == 2048);
        REQUIRE(banco.carregarTipos().contem("Medidor danificado"));
    }
    {
        RepositorioSqlCipher banco(caminho.string(), cofre.chave);
        REQUIRE(banco.porId(idDoRegistro)->endereco().numero() == "345 casa 1");
    }
    const Bytes chaveErrada(32, 0x42);
    REQUIRE_THROWS(RepositorioSqlCipher(caminho.string(), chaveErrada));

    std::ifstream arquivo(caminho, std::ios::binary);
    const std::string conteudo((std::istreambuf_iterator<char>(arquivo)),
        std::istreambuf_iterator<char>());
    REQUIRE(conteudo.find("Flores") == std::string::npos);
    REQUIRE(conteudo.find("portão") == std::string::npos);
    std::filesystem::remove(caminho);
}
