#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "rnh/repositorio_de_registros.hpp"

namespace rnh {

/*
 * Sincronização local entre coletor e central (marco 2, fatia 1).
 *
 * Sem rede aqui: só o protocolo de decisão. Cada aparelho monta o
 * manifesto (id + última mexida) e o plano diz o que enviar e o que
 * pedir. Quem mexeu por último vence; exclusão viaja como lixeira,
 * nunca como sumiço silencioso. A rede (TLS do item 5) transporta
 * depois, sem mudar esta lógica.
 */
struct ItemDoManifesto {
    std::string id;
    std::int64_t ultimaMexida = 0; // maior entre criação/edição/lixeira
};

struct PlanoDeSincronizacao {
    std::vector<std::string> enviar; // ids que o outro não tem ou tem velho
    std::vector<std::string> pedir;  // ids que eu não tenho ou tenho velho
};

class Sincronizacao {
public:
    [[nodiscard]] static std::vector<ItemDoManifesto> manifesto(
        const RepositorioDeRegistros& repositorio);

    [[nodiscard]] static PlanoDeSincronizacao planejar(
        const std::vector<ItemDoManifesto>& meu,
        const std::vector<ItemDoManifesto>& doOutro);

    // Aplica registros recebidos sem duplicar: só entra o que falta
    // ou o que é mais novo que o local. Devolve quantos entraram.
    static std::size_t aplicar(RepositorioDeRegistros& repositorio,
        const std::vector<Registro>& recebidos);

    [[nodiscard]] static std::int64_t ultimaMexida(const Registro& registro);
};

} // namespace rnh
