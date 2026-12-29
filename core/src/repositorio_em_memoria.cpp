#include "rnh/repositorio_em_memoria.hpp"

#include <algorithm>
#include <map>

#include "rnh/normalizador_de_rua.hpp"

namespace rnh {
namespace {

constexpr std::int64_t kTrintaDiasEmSegundos = 30LL * 24LL * 60LL * 60LL;

std::string normalizar(const std::string& texto) {
    return NormalizadorDeRua::normalizar(texto);
}

bool contemTexto(
    const Registro& registro, const std::string& buscaNormalizada) {
    if (buscaNormalizada.empty()) {
        return true;
    }
    const std::vector<std::string> campos = {
        registro.endereco().rua(),
        registro.endereco().numero(),
        registro.tipo(),
        registro.descricao(),
        registro.bairro().value_or(""),
        registro.nome().value_or(""),
    };
    return std::any_of(
        campos.begin(), campos.end(), [&](const std::string& campo) {
            return normalizar(campo).find(buscaNormalizada) !=
                   std::string::npos;
        });
}

bool passaNoFiltro(const Registro& registro,
    const FiltroDeBusca& filtro,
    const std::string& buscaNormalizada) {
    if (!filtro.incluirLixeira && registro.naLixeira()) {
        return false;
    }
    if (filtro.tipo &&
        normalizar(registro.tipo()) != normalizar(*filtro.tipo)) {
        return false;
    }
    if (filtro.de && registro.criadoEm() < *filtro.de) {
        return false;
    }
    if (filtro.ate && registro.criadoEm() > *filtro.ate) {
        return false;
    }
    if (filtro.pendente && registro.pendente() != filtro.pendente) {
        return false;
    }
    return contemTexto(registro, buscaNormalizada);
}

void ordenarDoMaisNovo(std::vector<Registro>& registros) {
    std::sort(registros.begin(), registros.end(),
        [](const Registro& a, const Registro& b) {
            return a.criadoEm() > b.criadoEm();
        });
}

} // namespace

void RepositorioEmMemoria::salvar(const Registro& registro) {
    const auto existente = std::find_if(registros_.begin(), registros_.end(),
        [&](const Registro& r) { return r.id() == registro.id(); });
    if (existente != registros_.end()) {
        *existente = registro;
    } else {
        registros_.push_back(registro);
    }
}

std::optional<Registro> RepositorioEmMemoria::porId(
    const std::string& id) const {
    const auto encontrado = std::find_if(registros_.begin(), registros_.end(),
        [&](const Registro& r) { return r.id() == id; });
    if (encontrado == registros_.end()) {
        return std::nullopt;
    }
    return *encontrado;
}

PaginaDeRegistros RepositorioEmMemoria::buscar(
    const FiltroDeBusca& filtro) const {
    const std::string buscaNormalizada = normalizar(filtro.texto);
    std::vector<Registro> localizados;
    for (const Registro& registro : registros_) {
        if (passaNoFiltro(registro, filtro, buscaNormalizada)) {
            localizados.push_back(registro);
        }
    }
    ordenarDoMaisNovo(localizados);
    PaginaDeRegistros pagina;
    pagina.totalLocalizado = localizados.size();
    const std::size_t inicio =
        std::min(filtro.deslocamento, localizados.size());
    const std::size_t fim =
        std::min(inicio + filtro.limite, localizados.size());
    pagina.registros.assign(
        localizados.begin() + static_cast<std::ptrdiff_t>(inicio),
        localizados.begin() + static_cast<std::ptrdiff_t>(fim));
    return pagina;
}

std::vector<std::string> RepositorioEmMemoria::sugerirRuas(
    const std::string& prefixo, std::size_t limite) const {
    const std::string prefixoNormalizado = normalizar(prefixo);
    struct Uso {
        std::string grafia;
        std::size_t vezes = 0;
        std::int64_t ultimoUso = 0;
    };
    std::map<std::string, Uso> porRuaNormalizada;
    for (const Registro& registro : registros_) {
        if (registro.naLixeira()) {
            continue;
        }
        const std::string chave = registro.endereco().ruaNormalizada();
        if (!chave.starts_with(prefixoNormalizado)) {
            continue;
        }
        Uso& uso = porRuaNormalizada[chave];
        ++uso.vezes;
        if (registro.criadoEm() >= uso.ultimoUso) {
            uso.ultimoUso = registro.criadoEm();
            uso.grafia = registro.endereco().rua();
        }
    }
    std::vector<Uso> usos;
    for (const auto& [chave, uso] : porRuaNormalizada) {
        usos.push_back(uso);
    }
    std::sort(usos.begin(), usos.end(), [](const Uso& a, const Uso& b) {
        if (a.vezes != b.vezes) {
            return a.vezes > b.vezes;
        }
        return a.ultimoUso > b.ultimoUso;
    });
    std::vector<std::string> sugestoes;
    for (const Uso& uso : usos) {
        if (sugestoes.size() >= limite) {
            break;
        }
        sugestoes.push_back(uso.grafia);
    }
    return sugestoes;
}

std::vector<Registro> RepositorioEmMemoria::historicoDoEndereco(
    const Endereco& endereco) const {
    std::vector<Registro> historico;
    for (const Registro& registro : registros_) {
        if (registro.naLixeira()) {
            continue;
        }
        if (registro.endereco().ruaNormalizada() == endereco.ruaNormalizada() &&
            normalizar(registro.endereco().numero()) ==
                normalizar(endereco.numero())) {
            historico.push_back(registro);
        }
    }
    ordenarDoMaisNovo(historico);
    return historico;
}

std::size_t RepositorioEmMemoria::expurgarLixeira(std::int64_t agora) {
    const std::size_t antes = registros_.size();
    std::erase_if(registros_, [&](const Registro& registro) {
        return registro.foiParaLixeiraEm() &&
               agora - *registro.foiParaLixeiraEm() > kTrintaDiasEmSegundos;
    });
    return antes - registros_.size();
}

} // namespace rnh
