#include "rnh/sincronizacao.hpp"

#include <algorithm>
#include <unordered_map>

namespace rnh {

std::int64_t Sincronizacao::ultimaMexida(const Registro& registro) {
    std::int64_t maior = registro.criadoEm();
    if (registro.editadoEm()) {
        maior = std::max(maior, *registro.editadoEm());
    }
    if (registro.foiParaLixeiraEm()) {
        maior = std::max(maior, *registro.foiParaLixeiraEm());
    }
    return maior;
}

std::vector<ItemDoManifesto> Sincronizacao::manifesto(
    const RepositorioDeRegistros& repositorio) {
    FiltroDeBusca filtro;
    filtro.incluirLixeira = true;
    filtro.limite = 100000;
    std::vector<ItemDoManifesto> itens;
    for (const Registro& registro : repositorio.buscar(filtro).registros) {
        itens.push_back({registro.id(), ultimaMexida(registro)});
    }
    return itens;
}

PlanoDeSincronizacao Sincronizacao::planejar(
    const std::vector<ItemDoManifesto>& meu,
    const std::vector<ItemDoManifesto>& doOutro) {
    std::unordered_map<std::string, std::int64_t> meuPorId;
    for (const auto& item : meu) {
        meuPorId[item.id] = item.ultimaMexida;
    }
    std::unordered_map<std::string, std::int64_t> outroPorId;
    for (const auto& item : doOutro) {
        outroPorId[item.id] = item.ultimaMexida;
    }
    PlanoDeSincronizacao plano;
    for (const auto& item : meu) {
        const auto achado = outroPorId.find(item.id);
        if (achado == outroPorId.end() || item.ultimaMexida > achado->second) {
            plano.enviar.push_back(item.id);
        }
    }
    for (const auto& item : doOutro) {
        const auto achado = meuPorId.find(item.id);
        if (achado == meuPorId.end() || item.ultimaMexida > achado->second) {
            plano.pedir.push_back(item.id);
        }
    }
    return plano;
}

std::size_t Sincronizacao::aplicar(RepositorioDeRegistros& repositorio,
    const std::vector<Registro>& recebidos) {
    std::size_t aplicados = 0;
    for (const Registro& recebido : recebidos) {
        const auto local = repositorio.porId(recebido.id());
        if (!local || ultimaMexida(recebido) > ultimaMexida(*local)) {
            repositorio.salvar(recebido);
            ++aplicados;
        }
    }
    return aplicados;
}

} // namespace rnh
