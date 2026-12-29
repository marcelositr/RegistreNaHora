#include <catch2/catch_test_macros.hpp>

#include "rnh/catalogo_de_tipos.hpp"
#include "rnh/repositorio_em_memoria.hpp"

using namespace rnh;

namespace {

Registro registroDe(const std::string& rua,
    const std::string& numero,
    const std::string& tipo,
    const std::string& descricao,
    std::int64_t criadoEm) {
    return Registro::criar(Registro::Novo{
        .endereco = Endereco(Rua{ rua }, Numero{ numero }),
        .tipo = tipo,
        .descricao = descricao,
        .autor = "Marcelo",
        .aparelhoDeOrigem = "celular-1",
        .criadoEm = criadoEm,
    });
}

} // namespace

TEST_CASE("registro nasce com identidade própria e criação imutável") {
    auto registro = registroDe(
        "Rua das Flores", "345 casa 1", "Sem acesso", "portão fechado", 100);
    REQUIRE(registro.id().size() == 36);
    REQUIRE(registro.criadoEm() == 100);
    REQUIRE_FALSE(registro.editadoEm().has_value());

    registro.editar("Imóvel fechado", "ninguém atendeu", "Marcelo", 200);
    REQUIRE(registro.criadoEm() == 100);
    REQUIRE(registro.editadoEm() == 200);
    REQUIRE(registro.editadoPor() == "Marcelo");
}

TEST_CASE("catálogo de tipos não duplica grafia e respeita a ordem da pessoa") {
    CatalogoDeTipos catalogo;
    catalogo.adicionar("Sem acesso");
    catalogo.adicionar("Medidor danificado");
    catalogo.adicionar("sem ÁCESSO");
    REQUIRE(catalogo.listar().size() == 2);

    catalogo.moverParaOrdem("Medidor danificado", 0);
    REQUIRE(catalogo.listar().front().nome == "Medidor danificado");
}

TEST_CASE("busca normalizada acha por rua, tipo e descrição em lotes") {
    RepositorioEmMemoria repositorio;
    repositorio.salvar(
        registroDe("R. DAS FLÔRES", "10", "Sem acesso", "portão", 100));
    repositorio.salvar(registroDe(
        "Rua das Flores", "20", "Autorização", "print do talão", 200));
    repositorio.salvar(
        registroDe("Av. Central", "30", "Sem acesso", "cachorro solto", 300));

    const auto porRua = repositorio.buscar(FiltroDeBusca{ .texto = "flores" });
    REQUIRE(porRua.totalLocalizado == 2);
    REQUIRE(porRua.registros.front().criadoEm() == 200);

    const auto porDescricao =
        repositorio.buscar(FiltroDeBusca{ .texto = "TALAO" });
    REQUIRE(porDescricao.totalLocalizado == 1);

    const auto lote =
        repositorio.buscar(FiltroDeBusca{ .limite = 2, .deslocamento = 2 });
    REQUIRE(lote.totalLocalizado == 3);
    REQUIRE(lote.registros.size() == 1);
}

TEST_CASE("autopreenchimento aprende a rua sem duplicar grafia") {
    RepositorioEmMemoria repositorio;
    repositorio.salvar(
        registroDe("R. das Flores", "10", "Sem acesso", "", 100));
    repositorio.salvar(
        registroDe("Rua das Flores", "20", "Sem acesso", "", 200));
    repositorio.salvar(
        registroDe("Rua do Comércio", "30", "Sem acesso", "", 300));

    const auto sugestoes = repositorio.sugerirRuas("rua das", 5);
    REQUIRE(sugestoes.size() == 1);
    REQUIRE(sugestoes.front() == "Rua das Flores");
}

TEST_CASE("histórico do mesmo endereço e lixeira de 30 dias") {
    RepositorioEmMemoria repositorio;
    auto primeiro =
        registroDe("Rua das Flores", "345 casa 1", "Sem acesso", "", 100);
    auto segundo =
        registroDe("R. DAS FLORES", "345 casa 1", "Autorização", "", 200);
    repositorio.salvar(primeiro);
    repositorio.salvar(segundo);

    const Endereco endereco(Rua{ "rua das flores" }, Numero{ "345 casa 1" });
    REQUIRE(repositorio.historicoDoEndereco(endereco).size() == 2);

    segundo.moverParaLixeira(300);
    repositorio.salvar(segundo);
    REQUIRE(repositorio.buscar(FiltroDeBusca{}).totalLocalizado == 1);
    REQUIRE(repositorio.historicoDoEndereco(endereco).size() == 1);

    constexpr std::int64_t kDia = 24LL * 60LL * 60LL;
    REQUIRE(repositorio.expurgarLixeira(300 + 29 * kDia) == 0);
    REQUIRE(repositorio.expurgarLixeira(300 + 31 * kDia) == 1);
    REQUIRE_FALSE(repositorio.porId(segundo.id()).has_value());
}
