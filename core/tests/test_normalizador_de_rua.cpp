#include "rnh/normalizador_de_rua.hpp"

#include <catch2/catch_test_macros.hpp>

using rnh::NormalizadorDeRua;

TEST_CASE("normalizador reconhece a mesma rua escrita de jeitos diferentes") {
    const NormalizadorDeRua normalizador;

    REQUIRE(normalizador.normalizar("R. DAS FLORES") == "rua das flores");
    REQUIRE(normalizador.normalizar("rua das flores") == "rua das flores");
    REQUIRE(normalizador.normalizar("Rua das Flôres") == "rua das flores");
    REQUIRE(normalizador.normalizar("  Av.   São   José  ") ==
            "avenida sao jose");
}

TEST_CASE("normalizador preserva texto que não conhece") {
    const NormalizadorDeRua normalizador;

    REQUIRE(normalizador.normalizar("Rua Projetada 12") == "rua projetada 12");
    REQUIRE(normalizador.normalizar("") == "");
}
