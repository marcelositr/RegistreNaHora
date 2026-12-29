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
        repositorio.buscar(FiltroDeBusca{ .deslocamento = 2, .limite = 2 });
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

#include "rnh/anexo.hpp"
#include "rnh/compartilhar.hpp"

TEST_CASE("anexo respeita limites e soma espaço usado") {
    AnexosEmMemoria anexos;
    anexos.salvar(Anexo::criar(Anexo::Novo{ .registroId = "r1",
        .nomeDoArquivo = "talao.jpg",
        .tipoMime = "image/jpeg",
        .tamanhoEmBytes = 1000,
        .criadoEm = 100 }));
    REQUIRE(anexos.doRegistro("r1").front().ehFoto());
    REQUIRE(anexos.espacoUsadoEmBytes() == 1000);
    REQUIRE_THROWS(Anexo::criar(Anexo::Novo{ .registroId = "r1",
        .nomeDoArquivo = "video.mp4",
        .tipoMime = "video/mp4",
        .tamanhoEmBytes = 1000,
        .criadoEm = 100,
        .duracaoEmSegundos = 61 }));
}

TEST_CASE("texto de compartilhar esconde nome e telefone por padrão") {
    auto registro = Registro::criar(Registro::Novo{
        .endereco = Endereco(Rua{ "Rua das Flores" }, Numero{ "345 casa 1" }),
        .tipo = "Sem acesso",
        .descricao = "portão fechado",
        .autor = "Marcelo",
        .aparelhoDeOrigem = "celular-1",
        .criadoEm = 100,
        .nome = "Fulano",
        .telefone = "11999990000",
        .coordenada = Coordenada{ -23.5, -46.6 },
    });
    const std::string texto =
        textoParaCompartilhar(registro, "29/12/2026 08:00", false);
    REQUIRE(texto.find("Logradouro: Rua das Flores") != std::string::npos);
    REQUIRE(texto.find("Número: 345 casa 1") != std::string::npos);
    REQUIRE(texto.find("Fulano") == std::string::npos);
    REQUIRE(texto.find("maps.google.com") != std::string::npos);
    REQUIRE(textoParaCompartilhar(registro, "29/12/2026 08:00", true)
                .find("Fulano") != std::string::npos);
}

TEST_CASE("tipos iniciais por área são enxutos e editáveis") {
    auto catalogo = CatalogoDeTipos::comTiposIniciais(AreaDeTrabalho::Leitura);
    REQUIRE(catalogo.contem("Sem acesso"));
    REQUIRE(catalogo.listar().size() == 6);
    catalogo.adicionar("Leitura impedida");
    REQUIRE(catalogo.listar().size() == 7);
}

#include "rnh/politica_de_bloqueio.hpp"

TEST_CASE("bloqueio por inatividade e espera crescente nas tentativas") {
    PoliticaDeBloqueio politica;
    politica.registrarSucesso(1000);
    REQUIRE_FALSE(politica.deveBloquear(1000 + 299));
    REQUIRE(politica.deveBloquear(1000 + 300));

    REQUIRE(politica.registrarTentativaErrada(2000) == 0);
    REQUIRE(politica.registrarTentativaErrada(2000) == 0);
    REQUIRE(politica.registrarTentativaErrada(2000) == 5);
    REQUIRE_FALSE(politica.podeTentar(2004));
    REQUIRE(politica.podeTentar(2005));
    REQUIRE(politica.registrarTentativaErrada(2005) == 15);

    politica.registrarSucesso(3000);
    REQUIRE(politica.registrarTentativaErrada(3000) == 0);
}
