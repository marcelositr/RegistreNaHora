#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace rnh {

struct Tipo {
    std::string nome;
    int ordem = 0;
    // Oculto não aparece na captura, mas continua existindo.
    bool oculto = false;
};

/*
 * Tipos de registro da pessoa, na ordem dela.
 *
 * Tipo nasce na hora, sem sair da captura, e a ordem é a dos botões:
 * o que ela mais usa fica no topo porque ela colocou lá, não porque
 * o sistema adivinhou. Nome repetido com outra caixa ou acento é o
 * mesmo tipo.
 */
enum class AreaDeTrabalho { Leitura, Entrega, Tecnico, Fiscal, Outro };

class CatalogoDeTipos {
public:
    // Tipos iniciais enxutos da área escolhida no primeiro uso.
    // Tudo editável depois; a área não prende ninguém.
    static CatalogoDeTipos comTiposIniciais(AreaDeTrabalho area);

    // Adiciona no fim da ordem. Se já existe (normalizado), devolve o
    // existente sem duplicar.
    Tipo adicionar(std::string_view nome);
    void renomear(std::string_view atual, std::string_view novoNome);
    void remover(std::string_view nome);
    void definirOculto(std::string_view nome, bool oculto);
    void moverParaOrdem(std::string_view nome, int novaOrdem);
    [[nodiscard]] bool contem(std::string_view nome) const;
    [[nodiscard]] std::vector<Tipo> listar() const;

private:
    std::vector<Tipo> tipos_;
};

} // namespace rnh
