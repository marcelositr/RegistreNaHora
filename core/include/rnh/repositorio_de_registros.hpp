#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "rnh/endereco.hpp"
#include "rnh/registro.hpp"

namespace rnh {

struct FiltroDeBusca {
    std::string texto;
    std::optional<std::string> tipo;
    std::optional<std::int64_t> de;
    std::optional<std::int64_t> ate;
    std::optional<bool> pendente;
    bool incluirLixeira = false;
    std::size_t deslocamento = 0;
    std::size_t limite = 50;
};

struct PaginaDeRegistros {
    std::vector<Registro> registros;
    std::size_t totalLocalizado = 0;
};

/*
 * Onde os registros moram, atrás de interface própria.
 *
 * O domínio não conhece banco: hoje a implementação é em memória para
 * provar captura e busca; no item da segurança entra o SQLCipher
 * atrás desta mesma interface, sem a tela nem a CLI perceberem.
 */
class RepositorioDeRegistros {
public:
    virtual ~RepositorioDeRegistros() = default;

    // Salva novo ou substitui pelo id (edição, lixeira, restauração).
    virtual void salvar(const Registro& registro) = 0;
    [[nodiscard]] virtual std::optional<Registro> porId(
        const std::string& id) const = 0;

    // Busca normalizada em rua, número, tipo, descrição, nome e
    // bairro, do mais novo para o mais antigo, em lotes com total.
    [[nodiscard]] virtual PaginaDeRegistros buscar(
        const FiltroDeBusca& filtro) const = 0;

    // Autopreenchimento de rua a partir do histórico: sem duplicar
    // grafia, mais usada primeiro.
    [[nodiscard]] virtual std::vector<std::string> sugerirRuas(
        const std::string& prefixo, std::size_t limite) const = 0;

    // Registros anteriores do mesmo endereço, fora da lixeira.
    [[nodiscard]] virtual std::vector<Registro> historicoDoEndereco(
        const Endereco& endereco) const = 0;

    // Apaga de vez o que está na lixeira há mais de 30 dias.
    virtual std::size_t expurgarLixeira(std::int64_t agora) = 0;
};

} // namespace rnh
