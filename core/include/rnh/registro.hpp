#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "rnh/endereco.hpp"

namespace rnh {

struct Coordenada {
    double latitude;
    double longitude;
};

/*
 * Um registro de campo: o que a pessoa viu, onde e quando.
 *
 * Data/hora de criação é imutável: editar marca "editado em" e quem
 * editou, sem apagar autor nem criação. Prova que muda sem deixar
 * rastro perde valor. Excluir manda para a lixeira por 30 dias.
 */
class Registro {
public:
    struct Novo {
        Endereco endereco;
        std::string tipo;
        std::string descricao;
        std::string autor;
        std::string aparelhoDeOrigem;
        std::int64_t criadoEm = 0;
        std::optional<std::string> bairro;
        std::optional<std::string> nome;
        std::optional<std::string> telefone;
        std::optional<Coordenada> coordenada;
    };

    static Registro criar(Novo novo);

    // Reconstitui do banco/cópia com todos os campos, sem gerar id novo.
    struct Completo {
        std::string id;
        Novo novo;
        std::optional<std::int64_t> editadoEm;
        std::optional<std::string> editadoPor;
        std::optional<bool> pendente;
        std::optional<std::int64_t> foiParaLixeiraEm;
    };
    static Registro restaurar(Completo completo);

    [[nodiscard]] const std::string& id() const noexcept;
    [[nodiscard]] const Endereco& endereco() const noexcept;
    [[nodiscard]] const std::string& tipo() const noexcept;
    [[nodiscard]] const std::string& descricao() const noexcept;
    [[nodiscard]] const std::string& autor() const noexcept;
    [[nodiscard]] const std::string& aparelhoDeOrigem() const noexcept;
    [[nodiscard]] std::int64_t criadoEm() const noexcept;
    [[nodiscard]] const std::optional<std::string>& bairro() const noexcept;
    [[nodiscard]] const std::optional<std::string>& nome() const noexcept;
    [[nodiscard]] const std::optional<std::string>& telefone() const noexcept;
    [[nodiscard]] const std::optional<Coordenada>& coordenada() const noexcept;
    [[nodiscard]] std::optional<std::int64_t> editadoEm() const noexcept;
    [[nodiscard]] const std::optional<std::string>& editadoPor() const noexcept;
    [[nodiscard]] std::optional<bool> pendente() const noexcept;
    [[nodiscard]] bool naLixeira() const noexcept;
    [[nodiscard]] std::optional<std::int64_t> foiParaLixeiraEm() const noexcept;

    void editar(std::string tipo,
        std::string descricao,
        std::string editor,
        std::int64_t quando);
    void marcarPendente(bool pendente);
    void moverParaLixeira(std::int64_t quando);
    void restaurarDaLixeira();

private:
    explicit Registro(Novo novo);

    std::string id_;
    Endereco endereco_;
    std::string tipo_;
    std::string descricao_;
    std::string autor_;
    std::string aparelhoDeOrigem_;
    std::int64_t criadoEm_ = 0;
    std::optional<std::string> bairro_;
    std::optional<std::string> nome_;
    std::optional<std::string> telefone_;
    std::optional<Coordenada> coordenada_;
    std::optional<std::int64_t> editadoEm_;
    std::optional<std::string> editadoPor_;
    std::optional<bool> pendente_;
    std::optional<std::int64_t> foiParaLixeiraEm_;
};

} // namespace rnh
