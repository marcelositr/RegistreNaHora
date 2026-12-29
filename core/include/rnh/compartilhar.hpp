#pragma once

#include <string>

#include "rnh/registro.hpp"

namespace rnh {

/*
 * Texto pronto para o grupo: endereço, tipo, data/hora, descrição e
 * link do mapa se houver GPS. Nome e telefone ficam fora por padrão;
 * só entram se a pessoa marcar na hora. A data chega formatada pela
 * borda (fuso e formato são da tela), o core só monta.
 */
std::string textoParaCompartilhar(const Registro& registro,
    const std::string& dataHoraFormatada,
    bool incluirNomeETelefone);

} // namespace rnh
