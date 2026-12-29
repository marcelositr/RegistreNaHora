#pragma once

#include <string>

#include "rnh/anexo.hpp"
#include "rnh/catalogo_de_tipos.hpp"
#include "rnh/cofre.hpp"
#include "rnh/repositorio_de_registros.hpp"

struct sqlite3;

namespace rnh {

/*
 * Registros, anexos (metadado) e tipos no banco SQLCipher, aberto
 * com a chave bruta do cofre já destrancada. Senha errada nem abre:
 * quem destranca é o cofre, o banco só recebe a chave.
 *
 * Colunas normalizadas de busca vivem dentro do banco cifrado, nunca
 * em índice em texto puro no disco.
 */
class RepositorioSqlCipher : public RepositorioDeRegistros,
                             public RepositorioDeAnexos {
public:
    RepositorioSqlCipher(
        const std::string& caminhoDoBanco, const Bytes& chaveDoCofre);
    ~RepositorioSqlCipher() override;
    RepositorioSqlCipher(const RepositorioSqlCipher&) = delete;
    RepositorioSqlCipher& operator=(const RepositorioSqlCipher&) = delete;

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

    void salvar(const Anexo& anexo) override;
    [[nodiscard]] std::vector<Anexo> doRegistro(
        const std::string& registroId) const override;
    [[nodiscard]] std::size_t espacoUsadoEmBytes() const override;

    void salvarTipos(const CatalogoDeTipos& catalogo);
    [[nodiscard]] CatalogoDeTipos carregarTipos() const;

private:
    sqlite3* banco_ = nullptr;
};

} // namespace rnh
