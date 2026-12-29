#include <catch2/catch_test_macros.hpp>

#include "rnh/canal_tls.hpp"
#include "rnh/identidade_do_aparelho.hpp"

using rnh::CanalTls;
using rnh::IdentidadeDoAparelho;

namespace {

// Transporta bytes entre os dois lados até o handshake fechar,
// como a rede local faria, sem socket: o canal só produz e consome.
void bombearHandshake(CanalTls& cliente, CanalTls& servidor) {
    for (int rodada = 0; rodada < 100; ++rodada) {
        cliente.avancarHandshake();
        servidor.receberBytes(cliente.bytesParaEnviar());
        servidor.avancarHandshake();
        cliente.receberBytes(servidor.bytesParaEnviar());
        if (cliente.handshakeConcluido() && servidor.handshakeConcluido()) {
            return;
        }
    }
    FAIL("handshake não concluiu");
}

} // namespace

TEST_CASE("TLS 1.3 mútuo com impressão digital conferida troca dado") {
    const auto celular = IdentidadeDoAparelho::gerar("celular do Marcelo");
    const auto central = IdentidadeDoAparelho::gerar("PC central");
    REQUIRE(celular.impressaoDigital().size() == 64);
    REQUIRE(celular.impressaoDigital() != central.impressaoDigital());

    auto cliente = CanalTls::cliente(celular, central.impressaoDigital());
    auto servidor = CanalTls::servidor(central, celular.impressaoDigital());
    bombearHandshake(cliente, servidor);

    REQUIRE(cliente.versaoDoProtocolo() == "TLSv1.3");
    REQUIRE(servidor.versaoDoProtocolo() == "TLSv1.3");

    cliente.enviar("registre na hora");
    servidor.receberBytes(cliente.bytesParaEnviar());
    REQUIRE(servidor.receber() == "registre na hora");

    servidor.enviar("recebido");
    cliente.receberBytes(servidor.bytesParaEnviar());
    REQUIRE(cliente.receber() == "recebido");
}

TEST_CASE("impressão digital diferente da pareada é rejeitada") {
    const auto celular = IdentidadeDoAparelho::gerar("celular do Marcelo");
    const auto central = IdentidadeDoAparelho::gerar("PC central");
    const auto impostor = IdentidadeDoAparelho::gerar("impostor");

    // Cliente espera a central, mas quem responde é o impostor.
    auto cliente = CanalTls::cliente(celular, central.impressaoDigital());
    auto servidor = CanalTls::servidor(impostor, celular.impressaoDigital());
    REQUIRE_THROWS(bombearHandshake(cliente, servidor));
    REQUIRE_FALSE(cliente.handshakeConcluido());
}

TEST_CASE("identidade guardada volta com a mesma impressão digital") {
    const auto original = IdentidadeDoAparelho::gerar("PC central");
    const auto retomada =
        IdentidadeDoAparelho::importar("PC central", original.exportar());
    REQUIRE(retomada.impressaoDigital() == original.impressaoDigital());
}
