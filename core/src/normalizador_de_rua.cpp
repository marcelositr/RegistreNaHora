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
    struct Faixa {
        unsigned char inicio;
        unsigned char fim;
        char letra;
    };
    static constexpr std::array<Faixa, 17> faixas{ {
        { 0x80, 0x85, 'a' },
        { 0x87, 0x87, 'c' },
        { 0x88, 0x8B, 'e' },
        { 0x8C, 0x8F, 'i' },
        { 0x91, 0x91, 'n' },
        { 0x92, 0x96, 'o' },
        { 0x99, 0x9C, 'u' },
        { 0x9D, 0x9D, 'y' },
        { 0xA0, 0xA5, 'a' },
        { 0xA7, 0xA7, 'c' },
        { 0xA8, 0xAB, 'e' },
        { 0xAC, 0xAF, 'i' },
        { 0xB1, 0xB1, 'n' },
        { 0xB2, 0xB6, 'o' },
        { 0xB9, 0xBC, 'u' },
        { 0xBD, 0xBD, 'y' },
        { 0xBF, 0xBF, 'y' },
    } };
    for (const Faixa& faixa : faixas) {
        if (segundoByte >= faixa.inicio && segundoByte <= faixa.fim) {
            return faixa.letra;
        }
    }
    return '\0';
}

bool ehEspaco(char caractere) {
    return caractere == ' ' || caractere == '\t' || caractere == '\n' ||
           caractere == '\r';
}

std::string expandirAbreviacaoInicial(const std::string& texto) {
    static constexpr std::array<std::pair<std::string_view, std::string_view>,
        6>
        abreviacoes{ {
            { "r. ", "rua " },
            { "r ", "rua " },
            { "av. ", "avenida " },
            { "av ", "avenida " },
            { "rod. ", "rodovia " },
            { "estr. ", "estrada " },
        } };

    for (const auto& [abreviacao, formaLonga] : abreviacoes) {
        if (texto.starts_with(abreviacao)) {
            return std::string(formaLonga) + texto.substr(abreviacao.size());
        }
    }
    return texto;
}

} // namespace

std::string NormalizadorDeRua::normalizar(std::string_view rua) {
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
