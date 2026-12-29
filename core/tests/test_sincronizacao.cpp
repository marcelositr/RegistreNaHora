#include <catch2/catch_test_macros.hpp>

#include "rnh/repositorio_em_memoria.hpp"
#include "rnh/sincronizacao.hpp"

using namespace rnh;

namespace {
Registro registroDe(const std::string& rua, std::int64_t criadoEm) {
    return Registro::criar(Registro::Novo{
        .endereco = Endereco(Rua{ rua }, Numero{ "1" }),
        .tipo = "Sem acesso",
        .descricao = "portão fechado",
        .autor = "Marcelo",
        .aparelhoDeOrigem = "celular-1",
        .criadoEm = criadoEm,
    });
}
} // namespace

TEST_CASE("sincronização envia o que falta e não duplica") {
    RepositorioEmMemoria coletor;
    RepositorioEmMemoria central;
    coletor.salvar(registroDe("Rua A", 100));
    coletor.salvar(registroDe("Rua B", 110));

    const auto plano = Sincronizacao::planejar(
        Sincronizacao::manifesto(coletor), Sincronizacao::manifesto(central));
    REQUIRE(plano.enviar.size() == 2);
    REQUIRE(plano.pedir.empty());

    std::vector<Registro> pacote;
    for (const std::string& id : plano.enviar) {
        pacote.push_back(*coletor.porId(id));
    }
    REQUIRE(Sincronizacao::aplicar(central, pacote) == 2);
    // De novo: nada entra, nada duplica.
    REQUIRE(Sincronizacao::aplicar(central, pacote) == 0);
}

TEST_CASE("edição mais nova e lixeira viajam") {
    RepositorioEmMemoria coletor;
    RepositorioEmMemoria central;
    auto registro = registroDe("Rua A", 100);
    coletor.salvar(registro);
    central.salvar(registro);

    registro.editar("Imóvel fechado", "ninguém", "Marcelo", 200);
    coletor.salvar(registro);
    auto plano = Sincronizacao::planejar(
        Sincronizacao::manifesto(coletor), Sincronizacao::manifesto(central));
    REQUIRE(plano.enviar.size() == 1);
    REQUIRE(Sincronizacao::aplicar(central, { *coletor.porId(registro.id()) }) == 1);
    REQUIRE(central.porId(registro.id())->tipo() == "Imóvel fechado");

    registro.moverParaLixeira(300);
    coletor.salvar(registro);
    plano = Sincronizacao::planejar(
        Sincronizacao::manifesto(coletor), Sincronizacao::manifesto(central));
    REQUIRE(plano.enviar.size() == 1);
    REQUIRE(Sincronizacao::aplicar(central, { *coletor.porId(registro.id()) }) == 1);
    REQUIRE(central.porId(registro.id())->naLixeira());
}
