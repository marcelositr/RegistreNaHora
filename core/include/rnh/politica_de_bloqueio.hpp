#pragma once

#include <cstdint>

namespace rnh {

/*
 * Bloqueio automático e freio de tentativas.
 *
 * Padrão de 5 minutos sem uso, configurável pela pessoa. Senha
 * errada repetida espera cada vez mais: quem pegou o celular na rua
 * não fica testando senha no ritmo do dedo.
 */
class PoliticaDeBloqueio {
public:
    explicit PoliticaDeBloqueio(
        std::int64_t segundosSemUsoParaBloquear = 5 * 60);

    void registrarAtividade(std::int64_t agora);
    [[nodiscard]] bool deveBloquear(std::int64_t agora) const;

    // Devolve quantos segundos esperar antes da próxima tentativa.
    std::int64_t registrarTentativaErrada(std::int64_t agora);
    [[nodiscard]] bool podeTentar(std::int64_t agora) const;
    void registrarSucesso(std::int64_t agora);

private:
    std::int64_t limiteSemUso_;
    std::int64_t ultimaAtividade_ = 0;
    int tentativasErradasSeguidas_ = 0;
    std::int64_t liberadoParaTentarEm_ = 0;
};

} // namespace rnh
