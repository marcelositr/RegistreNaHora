#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "rnh/identidade_do_aparelho.hpp"

namespace rnh {

/*
 * Sessão TLS 1.3 com autenticação mútua entre dois aparelhos pareados.
 *
 * Os dois lados apresentam certificado autoassinado e conferem a
 * impressão digital do par contra a que foi combinada no pareamento
 * (pinning). Certificado de autoridade nenhuma entra aqui: quem manda
 * é a impressão digital conferida pela pessoa no QR.
 *
 * O canal não conhece socket: ele produz e consome bytes, e quem
 * transporta é a borda da plataforma. Assim o core continua portável
 * e a prova roda igual em qualquer sistema.
 */
class CanalTls {
public:
    static CanalTls servidor(const IdentidadeDoAparelho& identidade,
        std::string_view impressaoEsperadaDoPar);
    static CanalTls cliente(const IdentidadeDoAparelho& identidade,
        std::string_view impressaoEsperadaDoPar);

    ~CanalTls();
    CanalTls(CanalTls&&) noexcept;
    CanalTls& operator=(CanalTls&&) noexcept;
    CanalTls(const CanalTls&) = delete;
    CanalTls& operator=(const CanalTls&) = delete;

    // Avança o handshake um passo. Retorna true quando a sessão está
    // pronta e a impressão digital do par conferiu; false quando
    // precisa de mais bytes do outro lado. Lança em erro ou quando a
    // impressão digital não bate: nesse caso nada de dado trafega.
    bool avancarHandshake();

    [[nodiscard]] bool handshakeConcluido() const noexcept;

    // Bytes que precisam ir para o outro lado agora.
    std::vector<std::uint8_t> bytesParaEnviar();

    // Entrega bytes vindos do outro lado.
    void receberBytes(std::span<const std::uint8_t> bytes);

    // Dado de aplicação, só depois do handshake concluído.
    void enviar(std::string_view dado);
    std::string receber();

    [[nodiscard]] std::string versaoDoProtocolo() const;

private:
    struct Impl;
    static CanalTls criar(const IdentidadeDoAparelho& identidade,
        std::string_view impressaoEsperadaDoPar,
        bool ehServidor);
    void conferirImpressaoDoPar();
    explicit CanalTls(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;
};

} // namespace rnh
