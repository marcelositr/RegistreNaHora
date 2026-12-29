#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "rnh/canal_tls.hpp"
#include "rnh/cofre.hpp"
#include "rnh/copia_de_seguranca.hpp"
#include "rnh/identidade_do_aparelho.hpp"
#include "rnh/repositorio_sqlcipher.hpp"

namespace rnh {

/*
 * Rede local da central/coletor (marco 2): identidade guardada
 * cifrada com a chave do cofre, pares pareados em pares.txt e a
 * conversa de sincronização sobre TLS mútuo. CLI e GUI são só
 * clientes disto; nenhuma regra mora na tela.
 */
class RedeLocal {
public:
    RedeLocal(std::filesystem::path pasta, Bytes chave,
        RepositorioSqlCipher& repositorio)
        : pasta_(std::move(pasta)), chave_(std::move(chave)),
          repositorio_(repositorio) {}

    IdentidadeDoAparelho identidade();
    std::map<std::string, std::string> pares();
    void parear(const std::string& nome, const std::string& impressao);

    // Coletor: conecta na central e sincroniza. Devolve {enviados, recebidos}.
    std::pair<int, int> sincronizarCom(const std::string& endereco, int porta);
    // Central: escutar() abre a porta; atenderUmaVez() coleta de um aparelho.
    int escutar(int porta);
    std::pair<int, int> atenderUmaVez(int escuta);

private:
    DadosDaCopia dadosParaEnviar(const std::vector<std::string>& ids);
    void aplicarRecebidos(const DadosDaCopia& dados);
    std::pair<int, int> conversar(int soquete, CanalTls& canal);

    std::filesystem::path pasta_;
    Bytes chave_;
    RepositorioSqlCipher& repositorio_;
};

} // namespace rnh
