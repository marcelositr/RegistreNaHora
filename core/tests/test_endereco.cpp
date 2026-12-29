#include "rnh/endereco.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

TEST_CASE("endereço aceita número em texto livre") {
    const rnh::Endereco endereco(
        rnh::Rua{ "Rua das Flores" }, rnh::Numero{ "345 casa 1" });

    REQUIRE(endereco.rua() == "Rua das Flores");
    REQUIRE(endereco.numero() == "345 casa 1");
    REQUIRE(endereco.ruaNormalizada() == "rua das flores");
}

TEST_CASE("endereço rejeita rua ou número vazio") {
    REQUIRE_THROWS_AS(rnh::Endereco(rnh::Rua{ "  " }, rnh::Numero{ "10" }),
        std::invalid_argument);
    REQUIRE_THROWS_AS(rnh::Endereco(rnh::Rua{ "Rua A" }, rnh::Numero{ "" }),
        std::invalid_argument);
}
