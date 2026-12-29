#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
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
// Central achada na rede local pela descoberta (UDP broadcast).
struct CentralEncontrada {
    std::string nome;
    std::string endereco;
    std::string impressao;
};

// Pareamento começado e esperando a pessoa conferir o código de
// 6 dígitos nos dois aparelhos (igual parear Bluetooth). Quem
// confirma grava o par dos dois lados; quem cancela fecha tudo.
struct PareamentoEmCurso {
    int soquete = -1;
    std::optional<CanalTls> canal;
    std::string nomeDaCentral;
    std::string impressaoDaCentral;
    std::string codigo;
    std::string resto;
};

// O que a central atendeu: um pareamento novo ou uma sincronização.
struct ResultadoAtendimento {
    bool pareamento = false;
    std::string nomeDoAparelho;
    int enviados = 0;
    int recebidos = 0;
};

class RedeLocal {
public:
    RedeLocal(std::filesystem::path pasta,
        Bytes chave,
        RepositorioSqlCipher& repositorio)
        : pasta_(std::move(pasta)), chave_(std::move(chave)),
          repositorio_(repositorio) {}

    IdentidadeDoAparelho identidade();
    std::map<std::string, std::string> pares();
    void parear(const std::string& nome, const std::string& impressao);

    // Descoberta: pergunta na rede local quem é central. Sem digitar
    // endereço nem impressão digital.
    std::vector<CentralEncontrada> buscarCentrais(int porta);
    // Central: responde à descoberta enquanto escuta (laço, thread própria).
    void responderDescoberta(int porta);

    // Coletor: começa o pareamento com a central achada e devolve o
    // código de 6 dígitos para a pessoa conferir nos dois aparelhos.
    PareamentoEmCurso iniciarPareamento(
        const CentralEncontrada& central, int porta);
    // Pessoa conferiu e confirmou: grava o par dos dois lados.
    void confirmarPareamento(PareamentoEmCurso& pareamento);
    void cancelarPareamento(PareamentoEmCurso& pareamento);

    // Coletor: conecta na central e sincroniza. Devolve {enviados, recebidos}.
    std::pair<int, int> sincronizarCom(const std::string& endereco, int porta);
    // Coletor: acha a central pareada na rede e sincroniza, sem endereço.
    std::pair<int, int> sincronizarAutomatico(int porta);
    // Central: escutar() abre a porta; atenderUmaVez() atende um aparelho,
    // seja pareamento novo (confirmar decide pelo código) ou sincronização.
    int escutar(int porta);
    ResultadoAtendimento atenderUmaVez(int escuta,
        const std::function<bool(
            const std::string& nome, const std::string& codigo)>& confirmar);

private:
    DadosDaCopia dadosParaEnviar(const std::vector<std::string>& ids);
    void aplicarRecebidos(const DadosDaCopia& dados);
    std::pair<int, int> conversar(int soquete, CanalTls& canal);

    std::filesystem::path pasta_;
    Bytes chave_;
    RepositorioSqlCipher& repositorio_;
};

} // namespace rnh
