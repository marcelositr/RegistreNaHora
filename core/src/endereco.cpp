#include "rnh/endereco.hpp"

#include "rnh/normalizador_de_rua.hpp"

#include <stdexcept>
#include <string_view>
#include <utility>

namespace rnh {
namespace {

std::string aparar(std::string_view texto) {
    const auto inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) {
        return {};
    }
    const auto fim = texto.find_last_not_of(" \t\r\n");
    return std::string(texto.substr(inicio, fim - inicio + 1));
}

std::string exigirPreenchido(std::string_view texto, const char* campo) {
    std::string aparado = aparar(texto);
    if (aparado.empty()) {
        throw std::invalid_argument(std::string(campo) + " não pode ser vazio");
    }
    return aparado;
}

} // namespace

Endereco::Endereco(std::string rua, std::string numero)
    : rua_(exigirPreenchido(std::move(rua), "rua")),
      numero_(exigirPreenchido(std::move(numero), "número")) {}

const std::string& Endereco::rua() const noexcept {
    return rua_;
}

const std::string& Endereco::numero() const noexcept {
    return numero_;
}

std::string Endereco::ruaNormalizada() const {
    return NormalizadorDeRua::normalizar(rua_);
}

} // namespace rnh
