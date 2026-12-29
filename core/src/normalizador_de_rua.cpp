#include "rnh/normalizador_de_rua.hpp"

#include <array>
#include <cctype>
#include <string>
#include <utility>

namespace rnh {
namespace {

// Remove acentos das letras latinas mais comuns em português.
// A entrada é UTF-8; sequências desconhecidas são preservadas, porque
// normalizar para comparação nunca pode destruir informação em silêncio.
char letraSemAcento(unsigned char segundoByte) {
    // Faixa U+00C0..U+00FF em UTF-8: 0xC3 seguido de 0x80..0xBF.
    if (segundoByte >= 0x80 && segundoByte <= 0x85) return 'a';
    if (segundoByte == 0x87) return 'c';
    if (segundoByte >= 0x88 && segundoByte <= 0x8B) return 'e';
    if (segundoByte >= 0x8C && segundoByte <= 0x8F) return 'i';
    if (segundoByte == 0x91) return 'n';
    if (segundoByte >= 0x92 && segundoByte <= 0x96) return 'o';
    if (segundoByte >= 0x99 && segundoByte <= 0x9C) return 'u';
    if (segundoByte == 0x9D) return 'y';
    if (segundoByte >= 0xA0 && segundoByte <= 0xA5) return 'a';
    if (segundoByte == 0xA7) return 'c';
    if (segundoByte >= 0xA8 && segundoByte <= 0xAB) return 'e';
    if (segundoByte >= 0xAC && segundoByte <= 0xAF) return 'i';
    if (segundoByte == 0xB1) return 'n';
    if (segundoByte >= 0xB2 && segundoByte <= 0xB6) return 'o';
    if (segundoByte >= 0xB9 && segundoByte <= 0xBC) return 'u';
    if (segundoByte == 0xBD || segundoByte == 0xBF) return 'y';
    return '\0';
}

bool ehEspaco(char caractere) {
    return caractere == ' ' || caractere == '\t' || caractere == '\n' ||
           caractere == '\r';
}

std::string expandirAbreviacaoInicial(const std::string& texto) {
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 6>
        abreviacoes{{
            {"r. ", "rua "},
            {"r ", "rua "},
            {"av. ", "avenida "},
            {"av ", "avenida "},
            {"rod. ", "rodovia "},
            {"estr. ", "estrada "},
        }};

    for (const auto& [abreviacao, formaLonga] : abreviacoes) {
        if (texto.starts_with(abreviacao)) {
            return std::string(formaLonga) +
                   texto.substr(abreviacao.size());
        }
    }
    return texto;
}

} // namespace

std::string NormalizadorDeRua::normalizar(std::string_view rua) const {
    std::string resultado;
    resultado.reserve(rua.size());
    bool ultimoFoiEspaco = true; // também remove espaço do começo

    for (std::size_t i = 0; i < rua.size(); ++i) {
        const auto byte = static_cast<unsigned char>(rua[i]);

        if (byte == 0xC3 && i + 1 < rua.size()) {
            const char semAcento =
                letraSemAcento(static_cast<unsigned char>(rua[i + 1]));
            if (semAcento != '\0') {
                resultado.push_back(semAcento);
                ultimoFoiEspaco = false;
                ++i;
                continue;
            }
        }

        const char caractere = rua[i];
        if (ehEspaco(caractere)) {
            if (!ultimoFoiEspaco) {
                resultado.push_back(' ');
                ultimoFoiEspaco = true;
            }
            continue;
        }

        resultado.push_back(static_cast<char>(
            std::tolower(static_cast<unsigned char>(caractere))));
        ultimoFoiEspaco = false;
    }

    if (!resultado.empty() && resultado.back() == ' ') {
        resultado.pop_back();
    }
    return expandirAbreviacaoInicial(resultado);
}

} // namespace rnh
