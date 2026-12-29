#include "rnh/compartilhar.hpp"

#include <cstdio>

namespace rnh {

std::string textoParaCompartilhar(const Registro& registro,
    const std::string& dataHoraFormatada,
    bool incluirNomeETelefone) {
    std::string texto =
        registro.endereco().rua() + ", " + registro.endereco().numero();
    if (registro.bairro()) {
        texto += " - " + *registro.bairro();
    }
    texto += "\n" + registro.tipo() + " - " + dataHoraFormatada;
    if (!registro.descricao().empty()) {
        texto += "\n" + registro.descricao();
    }
    if (incluirNomeETelefone && registro.nome()) {
        texto += "\n" + *registro.nome();
        if (registro.telefone()) {
            texto += " - " + *registro.telefone();
        }
    }
    if (registro.coordenada()) {
        char link[128];
        std::snprintf(link, sizeof(link),
            "\nhttps://maps.google.com/?q=%.6f,%.6f",
            registro.coordenada()->latitude, registro.coordenada()->longitude);
        texto += link;
    }
    return texto;
}

} // namespace rnh
