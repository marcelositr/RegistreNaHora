#pragma once

#include <vector>

#include "rnh/repositorio_de_registros.hpp"

namespace rnh {

// Implementação em memória: prova captura, busca e organização sem
// banco. Dado real só entra quando segurança e cópia existirem.
class RepositorioEmMemoria : public RepositorioDeRegistros {
public:
    void salvar(const Registro& registro) override;
    [[nodiscard]] std::optional<Registro> porId(
        const std::string& id) const override;
    [[nodiscard]] PaginaDeRegistros buscar(
        const FiltroDeBusca& filtro) const override;
    [[nodiscard]] std::vector<std::string> sugerirRuas(
        const std::string& prefixo, std::size_t limite) const override;
    [[nodiscard]] std::vector<Registro> historicoDoEndereco(
        const Endereco& endereco) const override;
    std::size_t expurgarLixeira(std::int64_t agora) override;

private:
    std::vector<Registro> registros_;
};

} // namespace rnh
