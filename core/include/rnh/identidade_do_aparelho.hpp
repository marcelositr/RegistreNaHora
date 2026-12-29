#pragma once

#include <memory>
#include <string>
#include <string_view>

namespace rnh {

/*
 * Identidade do aparelho: par de chaves assimétrico com certificado
 * autoassinado. A privada nunca sai do aparelho; a pública é o que o
 * pareamento compartilha, resumida na impressão digital que vai no QR.
 *
 * Não confundir com a chave do cofre, que cifra banco e fotos e nunca
 * é compartilhada. Esta aqui só prova "sou o aparelho que você pareou".
 */
class IdentidadeDoAparelho {
public:
    // Gera identidade nova com o nome que a pessoa deu ao aparelho.
    static IdentidadeDoAparelho gerar(std::string_view nome);

    ~IdentidadeDoAparelho();
    IdentidadeDoAparelho(IdentidadeDoAparelho&&) noexcept;
    IdentidadeDoAparelho& operator=(IdentidadeDoAparelho&&) noexcept;
    IdentidadeDoAparelho(const IdentidadeDoAparelho&) = delete;
    IdentidadeDoAparelho& operator=(const IdentidadeDoAparelho&) = delete;

    [[nodiscard]] const std::string& nome() const noexcept;

    // SHA-256 do certificado em hexadecimal minúsculo. É o valor que o
    // QR do pareamento carrega e que o outro lado confere na sessão.
    [[nodiscard]] const std::string& impressaoDigital() const noexcept;

    // Guarda e retoma a identidade (PEM chave+certificado). Quem
    // chama cifra antes de gravar: a privada não mora em claro.
    [[nodiscard]] std::string exportar() const;
    static IdentidadeDoAparelho importar(std::string_view nome,
        std::string_view pem);

private:
    struct Impl;
    explicit IdentidadeDoAparelho(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;

    friend class CanalTls;
};

} // namespace rnh
