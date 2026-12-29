#include "rnh/rnh.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>

TEST_CASE("ABI informa sua versão") {
    REQUIRE(rnh_abi_version() == RNH_ABI_VERSION);
}

TEST_CASE("ABI normaliza rua e informa tamanho necessário") {
    std::array<char, 64> saida{};
    std::size_t necessario = 0;

    REQUIRE(rnh_normalizar_rua("R. DAS FLORES", saida.data(), saida.size(),
                               &necessario) == RNH_OK);
    REQUIRE(std::string(saida.data()) == "rua das flores");
    REQUIRE(necessario == std::string("rua das flores").size() + 1);
}

TEST_CASE("ABI rejeita argumento inválido e buffer pequeno sem escrever") {
    std::array<char, 4> saida{'x', 'x', 'x', '\0'};
    std::size_t necessario = 0;

    REQUIRE(rnh_normalizar_rua(nullptr, saida.data(), saida.size(),
                               &necessario) == RNH_ERRO_ARGUMENTO_INVALIDO);
    REQUIRE(rnh_normalizar_rua("Rua das Flores", saida.data(), saida.size(),
                               &necessario) == RNH_ERRO_BUFFER_PEQUENO);
    REQUIRE(necessario > saida.size());
    REQUIRE(saida[0] == 'x');
}
