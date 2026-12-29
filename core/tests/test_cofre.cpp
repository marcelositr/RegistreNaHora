#include <catch2/catch_test_macros.hpp>

#include "rnh/cofre.hpp"

using namespace rnh;

TEST_CASE("cofre destranca com senha e com código, e só com eles") {
    const CofreCriado criado = Cofre::criar("senha-da-rota");
    REQUIRE(criado.chave.size() == 32);
    REQUIRE(criado.codigoDeRecuperacao.size() == 39);

    REQUIRE(Cofre::destrancarComSenha(criado.arquivo, "senha-da-rota") ==
            criado.chave);
    REQUIRE_FALSE(
        Cofre::destrancarComSenha(criado.arquivo, "errada").has_value());
    REQUIRE(Cofre::destrancarComCodigo(
                criado.arquivo, criado.codigoDeRecuperacao) == criado.chave);
    REQUIRE_FALSE(
        Cofre::destrancarComCodigo(criado.arquivo, "AAAA-AAAA").has_value());
}

TEST_CASE("trocar a senha reembrulha sem mudar a chave nem o código") {
    const CofreCriado criado = Cofre::criar("antiga");
    const auto novoArquivo =
        Cofre::trocarSenha(criado.arquivo, "antiga", "nova");
    REQUIRE(novoArquivo.has_value());
    REQUIRE_FALSE(
        Cofre::destrancarComSenha(*novoArquivo, "antiga").has_value());
    REQUIRE(Cofre::destrancarComSenha(*novoArquivo, "nova") == criado.chave);
    REQUIRE(Cofre::destrancarComCodigo(
                *novoArquivo, criado.codigoDeRecuperacao) == criado.chave);
    REQUIRE_FALSE(
        Cofre::trocarSenha(criado.arquivo, "errada", "nova").has_value());
}

TEST_CASE("anexo cifrado com a chave do cofre só abre com ela") {
    const CofreCriado criado = Cofre::criar("senha");
    const Bytes foto = { 0xFF, 0xD8, 0xFF, 0x00, 0x10, 0x20 };
    const Bytes cifrado = cifrarComChaveDoCofre(criado.chave, foto);
    REQUIRE(cifrado != foto);
    REQUIRE(decifrarComChaveDoCofre(criado.chave, cifrado) == foto);

    Bytes adulterado = cifrado;
    adulterado.back() ^= 0x01;
    REQUIRE_FALSE(
        decifrarComChaveDoCofre(criado.chave, adulterado).has_value());
}
