#pragma once

#include <string>
#include <string_view>

namespace rnh {

/*
 * Endereço como a pessoa digita na rua.
 *
 * Rua e número são texto livre de propósito: número pode ser
 * "345 casa 1", "s/n" ou qualquer forma que o mundo real inventar.
 * A invariante é simples: rua e número não podem ser vazios depois de
 * remover espaços das bordas.
 */
class Endereco {
public:
    Endereco(std::string_view rua, std::string_view numero);

    [[nodiscard]] const std::string& rua() const noexcept;
    [[nodiscard]] const std::string& numero() const noexcept;

    // Forma de comparação da rua, para histórico e autopreenchimento.
    [[nodiscard]] std::string ruaNormalizada() const;

private:
    std::string rua_;
    std::string numero_;
};

} // namespace rnh
