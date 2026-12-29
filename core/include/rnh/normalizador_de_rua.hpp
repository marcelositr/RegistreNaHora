#pragma once

#include <string>
#include <string_view>

namespace rnh {

/*
 * Reconhece a mesma rua escrita de jeitos diferentes.
 *
 * "R. DAS FLORES", "rua das flores" e "Rua das Flôres" precisam cair
 * na mesma forma, senão o histórico duplica e o autopreenchimento
 * vira bagunça. A normalização é só para comparação; o texto original
 * continua sendo o que a pessoa digitou.
 */
class NormalizadorDeRua {
public:
    [[nodiscard]] static std::string normalizar(std::string_view rua);
};

} // namespace rnh
