#include <catch2/catch_test_macros.hpp>

#include "rnh/copia_de_seguranca.hpp"
#include "rnh/repositorio_em_memoria.hpp"

using namespace rnh;

TEST_CASE("cópia cifrada abre com a senha e mescla sem duplicar") {
    DadosDaCopia dados;
    dados.tipos = CatalogoDeTipos::comTiposIniciais(AreaDeTrabalho::Leitura);
    auto registro = Registro::criar(Registro::Novo{
        .endereco = Endereco(Rua{ "Rua das Flores" }, Numero{ "345 casa 1" }),
        .tipo = "Sem acesso",
        .descricao = "portão\tfechado\ncom aviso",
        .autor = "Marcelo",
        .aparelhoDeOrigem = "celular-1",
        .criadoEm = 100,
        .nome = "Fulano",
    });
    dados.registros.push_back(registro);
    dados.anexos.push_back(AnexoComConteudo{
        Anexo::criar(Anexo::Novo{ .registroId = registro.id(),
            .nomeDoArquivo = "talao.jpg",
            .tipoMime = "image/jpeg",
            .tamanhoEmBytes = 4,
            .criadoEm = 100 }),
        Bytes{ 0xFF, 0xD8, 0x00, 0x10 },
    });

    const Bytes arquivo = criarCopiaDeSeguranca(dados, "senha-da-rota");
    const std::string conteudo(arquivo.begin(), arquivo.end());
    REQUIRE(conteudo.find("Flores") == std::string::npos);
    REQUIRE_FALSE(abrirCopiaDeSeguranca(arquivo, "errada").has_value());

    const auto aberto = abrirCopiaDeSeguranca(arquivo, "senha-da-rota");
    REQUIRE(aberto.has_value());
    REQUIRE(
        aberto->registros.front().descricao() == "portão\tfechado\ncom aviso");
    REQUIRE(aberto->anexos.front().conteudo == Bytes{ 0xFF, 0xD8, 0x00, 0x10 });
    REQUIRE(aberto->tipos.contem("Sem acesso"));

    RepositorioEmMemoria registros;
    AnexosEmMemoria anexos;
    const auto primeira = mesclarCopia(registros, anexos, *aberto);
    REQUIRE(primeira.registrosAdicionados == 1);
    REQUIRE(primeira.anexosAdicionados == 1);
    const auto segunda = mesclarCopia(registros, anexos, *aberto);
    REQUIRE(segunda.registrosAdicionados == 0);
    REQUIRE(segunda.registrosIgnorados == 1);
    REQUIRE(segunda.anexosAdicionados == 0);
}

TEST_CASE("lembrete de cópia por tempo ou acúmulo") {
    constexpr std::int64_t kDia = 24LL * 60LL * 60LL;
    REQUIRE_FALSE(precisaLembrarCopia(0, 6 * kDia, 10));
    REQUIRE(precisaLembrarCopia(0, 7 * kDia, 1));
    REQUIRE(precisaLembrarCopia(0, kDia, 50));
    REQUIRE_FALSE(precisaLembrarCopia(0, 30 * kDia, 0));
}
