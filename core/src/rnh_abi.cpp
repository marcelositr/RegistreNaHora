#include "rnh/rnh.h"

#include "rnh/normalizador_de_rua.hpp"

#include <cstring>
#include <string>

extern "C" {

uint32_t rnh_abi_version(void) {
    return RNH_ABI_VERSION;
}

rnh_status rnh_normalizar_rua(const char* entrada,
                              char* saida,
                              size_t capacidade,
                              size_t* tamanho_necessario) {
    if (entrada == nullptr || tamanho_necessario == nullptr) {
        return RNH_ERRO_ARGUMENTO_INVALIDO;
    }

    try {
        const std::string normalizada =
            rnh::NormalizadorDeRua{}.normalizar(entrada);
        const std::size_t necessario = normalizada.size() + 1;
        *tamanho_necessario = necessario;

        if (saida == nullptr || capacidade < necessario) {
            return RNH_ERRO_BUFFER_PEQUENO;
        }
        std::memcpy(saida, normalizada.c_str(), necessario);
        return RNH_OK;
    } catch (...) {
        // Exceção de C++ nunca atravessa a ABI: cliente em Dart ou C
        // recebe código de erro, não um processo abortado.
        return RNH_ERRO_INTERNO;
    }
}

} // extern "C"
