#include "rnh/compartilhar.hpp"

#include <cstdio>

namespace rnh {

std::string textoParaCompartilhar(const Registro& registro,
    const std::string& dataHoraFormatada,
    bool incluirNomeETelefone) {
    std::string texto = "Logradouro: " + registro.endereco().rua() +
                        "\nNúmero: " + registro.endereco().numero();
    if (registro.bairro()) {
        texto += "\nBairro: " + *registro.bairro();
    }
    texto += "\nTipo: " + registro.tipo();
    texto += "\nData/hora: " + dataHoraFormatada;
    if (!registro.descricao().empty()) {
        texto += "\nDescrição: " + registro.descricao();
    }
    if (incluirNomeETelefone && registro.nome()) {
        texto += "\nNome: " + *registro.nome();
        if (registro.telefone()) {
            texto += "\nTelefone: " + *registro.telefone();
        }
    }
    if (registro.coordenada()) {
        char link[128];
        std::snprintf(link, sizeof(link),
            "\nLocal: https://maps.google.com/?q=%.6f,%.6f",
            registro.coordenada()->latitude, registro.coordenada()->longitude);
        texto += link;
    }
    return texto;
}

} // namespace rnh
