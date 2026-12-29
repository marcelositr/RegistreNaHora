#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "rnh/anexo.hpp"
#include "rnh/catalogo_de_tipos.hpp"
#include "rnh/cofre.hpp"
#include "rnh/registro.hpp"
#include "rnh/repositorio_de_registros.hpp"

namespace rnh {

struct AnexoComConteudo {
    Anexo anexo;
    Bytes conteudo;
};

struct DadosDaCopia {
    std::vector<Registro> registros;
    std::vector<AnexoComConteudo> anexos;
    CatalogoDeTipos tipos;
};

/*
 * Cópia de segurança em arquivo único, protegida pela senha do app
 * (Argon2id + AES-256-GCM, formato versionado). Restaurar mescla
 * sem duplicar: registro e anexo têm identidade própria, o que já
 * existe é ignorado. Substituir tudo é decisão separada e explícita
 * da tela, nunca efeito colateral da restauração.
 */
// Mesmo formato da cópia, sem cifrar: só para viajar dentro da
// sessão TLS da sincronização, que já cifra o transporte.
std::string serializarDados(const DadosDaCopia& dados);
std::optional<DadosDaCopia> desserializarDados(const std::string& texto);

Bytes criarCopiaDeSeguranca(
    const DadosDaCopia& dados, const std::string& senha);
std::optional<DadosDaCopia> abrirCopiaDeSeguranca(
    const Bytes& arquivo, const std::string& senha);

struct ResultadoDaMescla {
    int registrosAdicionados = 0;
    int registrosIgnorados = 0;
    int anexosAdicionados = 0;
};

ResultadoDaMescla mesclarCopia(RepositorioDeRegistros& registros,
    RepositorioDeAnexos& anexos,
    const DadosDaCopia& dados);

// Lembrete gentil: 7 dias ou 50 registros novos sem cópia.
bool precisaLembrarCopia(std::int64_t ultimaCopiaEm,
    std::int64_t agora,
    int registrosDesdeAUltimaCopia);

} // namespace rnh
