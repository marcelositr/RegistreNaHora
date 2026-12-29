#include "rnh/catalogo_de_tipos.hpp"

#include <algorithm>
#include <stdexcept>

#include "rnh/normalizador_de_rua.hpp"

namespace rnh {
namespace {

bool mesmoNome(std::string_view a, std::string_view b) {
    return NormalizadorDeRua::normalizar(a) == NormalizadorDeRua::normalizar(b);
}

} // namespace

CatalogoDeTipos CatalogoDeTipos::comTiposIniciais(AreaDeTrabalho area) {
    CatalogoDeTipos catalogo;
    const std::vector<std::string> iniciais = [&] {
        switch (area) {
        case AreaDeTrabalho::Leitura:
            return std::vector<std::string>{ "Sem acesso", "Imóvel fechado",
                "Medidor danificado", "Autorização", "Cachorro solto",
                "Outro" };
        case AreaDeTrabalho::Entrega:
            return std::vector<std::string>{ "Entregue", "Ausente",
                "Endereço não encontrado", "Recusado", "Portaria", "Outro" };
        case AreaDeTrabalho::Tecnico:
            return std::vector<std::string>{ "Instalação", "Manutenção",
                "Sem acesso", "Peça faltando", "Concluído", "Outro" };
        case AreaDeTrabalho::Fiscal:
            return std::vector<std::string>{ "Irregularidade", "Notificado",
                "Regular", "Sem acesso", "Reincidência", "Outro" };
        case AreaDeTrabalho::Outro:
            return std::vector<std::string>{ "Registro", "Problema",
                "Resolvido", "Outro" };
        }
        return std::vector<std::string>{};
    }();
    for (const std::string& nome : iniciais) {
        catalogo.adicionar(nome);
    }
    return catalogo;
}

Tipo CatalogoDeTipos::adicionar(std::string_view nome) {
    if (NormalizadorDeRua::normalizar(nome).empty()) {
        throw std::invalid_argument("tipo não pode ser vazio");
    }
    for (const Tipo& tipo : tipos_) {
        if (mesmoNome(tipo.nome, nome)) {
            return tipo;
        }
    }
    Tipo novo{ std::string(nome), static_cast<int>(tipos_.size()), false };
    tipos_.push_back(novo);
    return novo;
}

void CatalogoDeTipos::renomear(
    std::string_view atual, std::string_view novoNome) {
    for (Tipo& tipo : tipos_) {
        if (mesmoNome(tipo.nome, atual)) {
            tipo.nome = std::string(novoNome);
            return;
        }
    }
    throw std::invalid_argument("tipo não encontrado para renomear");
}

void CatalogoDeTipos::remover(std::string_view nome) {
    const auto posicao = std::find_if(tipos_.begin(), tipos_.end(),
        [&](const Tipo& tipo) { return mesmoNome(tipo.nome, nome); });
    if (posicao == tipos_.end()) {
        throw std::invalid_argument("tipo não encontrado para remover");
    }
    tipos_.erase(posicao);
}

void CatalogoDeTipos::definirOculto(std::string_view nome, bool oculto) {
    for (Tipo& tipo : tipos_) {
        if (mesmoNome(tipo.nome, nome)) {
            tipo.oculto = oculto;
            return;
        }
    }
    throw std::invalid_argument("tipo não encontrado");
}

void CatalogoDeTipos::moverParaOrdem(std::string_view nome, int novaOrdem) {
    auto ordenados = listar();
    const auto posicao = std::find_if(ordenados.begin(), ordenados.end(),
        [&](const Tipo& tipo) { return mesmoNome(tipo.nome, nome); });
    if (posicao == ordenados.end()) {
        throw std::invalid_argument("tipo não encontrado para mover");
    }
    Tipo movido = *posicao;
    ordenados.erase(posicao);
    const int destino =
        std::clamp(novaOrdem, 0, static_cast<int>(ordenados.size()));
    ordenados.insert(ordenados.begin() + destino, movido);
    for (std::size_t i = 0; i < ordenados.size(); ++i) {
        ordenados[i].ordem = static_cast<int>(i);
    }
    tipos_ = std::move(ordenados);
}

bool CatalogoDeTipos::contem(std::string_view nome) const {
    return std::any_of(tipos_.begin(), tipos_.end(),
        [&](const Tipo& tipo) { return mesmoNome(tipo.nome, nome); });
}

std::vector<Tipo> CatalogoDeTipos::listar() const {
    std::vector<Tipo> ordenados = tipos_;
    std::sort(ordenados.begin(), ordenados.end(),
        [](const Tipo& a, const Tipo& b) { return a.ordem < b.ordem; });
    return ordenados;
}

} // namespace rnh
