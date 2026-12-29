#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace rnh {

// Limites da v1: vídeo curto e arquivo que o destino aceita receber.
inline constexpr std::size_t kTamanhoMaximoDeArquivo = 25u * 1024u * 1024u;
inline constexpr int kDuracaoMaximaDeVideoSegundos = 60;

/*
 * Foto, print, vídeo curto ou arquivo preso a um registro.
 *
 * Aqui mora só o metadado; os bytes cifrados são arquivo próprio,
 * buscado sob demanda, para a lista nunca carregar foto cheia.
 */
class Anexo {
public:
    struct Novo {
        std::string registroId;
        std::string nomeDoArquivo;
        std::string tipoMime;
        std::size_t tamanhoEmBytes = 0;
        std::int64_t criadoEm = 0;
        std::optional<int> duracaoEmSegundos;
    };

    static Anexo criar(Novo novo);
    static Anexo restaurar(std::string id, Novo novo);

    [[nodiscard]] const std::string& id() const noexcept;
    [[nodiscard]] const std::string& registroId() const noexcept;
    [[nodiscard]] const std::string& nomeDoArquivo() const noexcept;
    [[nodiscard]] const std::string& tipoMime() const noexcept;
    [[nodiscard]] std::size_t tamanhoEmBytes() const noexcept;
    [[nodiscard]] std::int64_t criadoEm() const noexcept;
    [[nodiscard]] std::optional<int> duracaoEmSegundos() const noexcept;
    [[nodiscard]] bool ehFoto() const noexcept;
    [[nodiscard]] bool ehVideo() const noexcept;

private:
    explicit Anexo(Novo novo);

    std::string id_;
    std::string registroId_;
    std::string nomeDoArquivo_;
    std::string tipoMime_;
    std::size_t tamanhoEmBytes_ = 0;
    std::int64_t criadoEm_ = 0;
    std::optional<int> duracaoEmSegundos_;
};

class RepositorioDeAnexos {
public:
    virtual ~RepositorioDeAnexos() = default;
    virtual void salvar(const Anexo& anexo) = 0;
    [[nodiscard]] virtual std::vector<Anexo> doRegistro(
        const std::string& registroId) const = 0;
    [[nodiscard]] virtual std::size_t espacoUsadoEmBytes() const = 0;
};

class AnexosEmMemoria : public RepositorioDeAnexos {
public:
    void salvar(const Anexo& anexo) override;
    [[nodiscard]] std::vector<Anexo> doRegistro(
        const std::string& registroId) const override;
    [[nodiscard]] std::size_t espacoUsadoEmBytes() const override;

private:
    std::vector<Anexo> anexos_;
};

} // namespace rnh
