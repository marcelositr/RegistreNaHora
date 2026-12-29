#include "rnh/politica_de_bloqueio.hpp"

#include <algorithm>
#include <array>

namespace rnh {

PoliticaDeBloqueio::PoliticaDeBloqueio(std::int64_t segundosSemUsoParaBloquear)
    : limiteSemUso_(segundosSemUsoParaBloquear) {}

void PoliticaDeBloqueio::registrarAtividade(std::int64_t agora) {
    ultimaAtividade_ = agora;
}

bool PoliticaDeBloqueio::deveBloquear(std::int64_t agora) const {
    return limiteSemUso_ > 0 && agora - ultimaAtividade_ >= limiteSemUso_;
}

std::int64_t PoliticaDeBloqueio::registrarTentativaErrada(std::int64_t agora) {
    ++tentativasErradasSeguidas_;
    // Duas primeiras são dedo escorregando; depois a espera dobra
    // até um teto, sem trancar o dono para sempre.
    static constexpr std::array<std::int64_t, 6> kEsperas = { 0, 0, 5, 15, 30,
        60 };
    const std::size_t indice =
        std::min(static_cast<std::size_t>(tentativasErradasSeguidas_ - 1),
            kEsperas.size() - 1);
    const std::int64_t espera = kEsperas[indice];
    liberadoParaTentarEm_ = agora + espera;
    return espera;
}

bool PoliticaDeBloqueio::podeTentar(std::int64_t agora) const {
    return agora >= liberadoParaTentarEm_;
}

void PoliticaDeBloqueio::registrarSucesso(std::int64_t agora) {
    tentativasErradasSeguidas_ = 0;
    liberadoParaTentarEm_ = 0;
    ultimaAtividade_ = agora;
}

} // namespace rnh
