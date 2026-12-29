#include "rnh/copia_de_seguranca.hpp"

#include <cstdio>
#include <sstream>

namespace rnh {
namespace {

// Campos escapados com barra: formato simples, versionado e legível
// depois de decifrar. Nada de biblioteca de serialização.
std::string escapar(const std::string& texto) {
    std::string resultado;
    for (char caractere : texto) {
        switch (caractere) {
        case '\\':
            resultado += "\\\\";
            break;
        case '\t':
            resultado += "\\t";
            break;
        case '\n':
            resultado += "\\n";
            break;
        default:
            resultado += caractere;
        }
    }
    return resultado;
}

std::string desescapar(const std::string& texto) {
    std::string resultado;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        if (texto[i] == '\\' && i + 1 < texto.size()) {
            const char proximo = texto[++i];
            resultado += proximo == 't'   ? '\t'
                         : proximo == 'n' ? '\n'
                                          : proximo;
        } else {
            resultado += texto[i];
        }
    }
    return resultado;
}

std::vector<std::string> campos(const std::string& linha) {
    std::vector<std::string> resultado;
    std::string atual;
    for (char caractere : linha) {
        if (caractere == '\t') {
            resultado.push_back(desescapar(atual));
            atual.clear();
        } else {
            atual += caractere;
        }
    }
    resultado.push_back(desescapar(atual));
    return resultado;
}

std::string opcional(const std::optional<std::string>& texto) {
    return texto ? escapar(*texto) : "-";
}

std::optional<std::string> lerOpcional(const std::string& campo) {
    if (campo == "-") {
        return std::nullopt;
    }
    return campo;
}

template <typename T>
std::string numeroOpcional(const std::optional<T>& numero) {
    return numero ? std::to_string(*numero) : "-";
}

std::optional<std::int64_t> lerNumeroOpcional(const std::string& campo) {
    if (campo == "-") {
        return std::nullopt;
    }
    return std::stoll(campo);
}

std::string paraHex(const Bytes& bytes) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string texto;
    texto.reserve(bytes.size() * 2);
    for (unsigned char byte : bytes) {
        texto += kHex[byte >> 4];
        texto += kHex[byte & 0x0F];
    }
    return texto;
}

Bytes deHex(const std::string& texto) {
    Bytes bytes;
    for (std::size_t i = 0; i + 1 < texto.size(); i += 2) {
        bytes.push_back(static_cast<unsigned char>(
            std::stoi(texto.substr(i, 2), nullptr, 16)));
    }
    return bytes;
}

} // namespace

std::string serializarDados(const DadosDaCopia& dados) {
    std::string texto = "RNH-DADOS 1\n";
    for (const Tipo& tipo : dados.tipos.listar()) {
        texto += "tipo\t" + escapar(tipo.nome) + "\n";
    }
    for (const Registro& r : dados.registros) {
        texto += "registro\t" + r.id() + "\t" + escapar(r.endereco().rua()) +
                 "\t" + escapar(r.endereco().numero()) + "\t" +
                 escapar(r.tipo()) + "\t" + escapar(r.descricao()) + "\t" +
                 escapar(r.autor()) + "\t" + escapar(r.aparelhoDeOrigem()) +
                 "\t" + std::to_string(r.criadoEm()) + "\t" +
                 opcional(r.bairro()) + "\t" + opcional(r.nome()) + "\t" +
                 opcional(r.telefone()) + "\t";
        if (r.coordenada()) {
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "%.8f\t%.8f",
                r.coordenada()->latitude, r.coordenada()->longitude);
            texto += buffer;
        } else {
            texto += "-\t-";
        }
        texto += "\t" + numeroOpcional(r.editadoEm()) + "\t" +
                 opcional(r.editadoPor()) + "\t" +
                 (r.pendente() ? (*r.pendente() ? "1" : "0") : "-") + "\t" +
                 numeroOpcional(r.foiParaLixeiraEm()) + "\n";
    }
    for (const AnexoComConteudo& item : dados.anexos) {
        const Anexo& a = item.anexo;
        texto += "anexo\t" + a.id() + "\t" + a.registroId() + "\t" +
                 escapar(a.nomeDoArquivo()) + "\t" + escapar(a.tipoMime()) +
                 "\t" + std::to_string(a.criadoEm()) + "\t" +
                 numeroOpcional(a.duracaoEmSegundos()) + "\t" +
                 paraHex(item.conteudo) + "\n";
    }
    return texto;
}

std::optional<DadosDaCopia> desserializarDados(const std::string& texto) {
    std::istringstream linhas(texto);
    std::string linha;
    if (!std::getline(linhas, linha) || linha != "RNH-DADOS 1") {
        return std::nullopt;
    }
    DadosDaCopia dados;
    while (std::getline(linhas, linha)) {
        const std::vector<std::string> campo = campos(linha);
        if (campo.empty()) {
            continue;
        }
        if (campo[0] == "tipo" && campo.size() == 2) {
            dados.tipos.adicionar(campo[1]);
        } else if (campo[0] == "registro" && campo.size() == 18) {
            std::optional<Coordenada> coordenada;
            if (campo[12] != "-") {
                coordenada =
                    Coordenada{ std::stod(campo[12]), std::stod(campo[13]) };
            }
            std::optional<bool> pendente;
            if (campo[16] != "-") {
                pendente = campo[16] == "1";
            }
            dados.registros.push_back(Registro::restaurar(Registro::Completo{
                .id = campo[1],
                .novo =
                    Registro::Novo{
                        .endereco =
                            Endereco(Rua{ campo[2] }, Numero{ campo[3] }),
                        .tipo = campo[4],
                        .descricao = campo[5],
                        .autor = campo[6],
                        .aparelhoDeOrigem = campo[7],
                        .criadoEm = std::stoll(campo[8]),
                        .bairro = lerOpcional(campo[9]),
                        .nome = lerOpcional(campo[10]),
                        .telefone = lerOpcional(campo[11]),
                        .coordenada = coordenada,
                    },
                .editadoEm = lerNumeroOpcional(campo[14]),
                .editadoPor = lerOpcional(campo[15]),
                .pendente = pendente,
                .foiParaLixeiraEm = lerNumeroOpcional(campo[17]),
            }));
        } else if (campo[0] == "anexo" && campo.size() == 8) {
            Bytes conteudo = deHex(campo[7]);
            std::optional<int> duracao;
            if (campo[6] != "-") {
                duracao = std::stoi(campo[6]);
            }
            dados.anexos.push_back(AnexoComConteudo{
                Anexo::restaurar(campo[1],
                    Anexo::Novo{
                        .registroId = campo[2],
                        .nomeDoArquivo = campo[3],
                        .tipoMime = campo[4],
                        .tamanhoEmBytes = conteudo.size(),
                        .criadoEm = std::stoll(campo[5]),
                        .duracaoEmSegundos = duracao,
                    }),
                std::move(conteudo),
            });
        } else {
            return std::nullopt;
        }
    }
    return dados;
}

Bytes criarCopiaDeSeguranca(
    const DadosDaCopia& dados, const std::string& senha) {
    const Bytes sal = gerarSal();
    const std::string claro = serializarDados(dados);
    const Bytes cifrado = cifrarComChaveDoCofre(
        derivarChaveDaSenha(senha, sal), Bytes(claro.begin(), claro.end()));
    const std::string cabecalho = "RNH-COPIA 1\nsal=" + paraHex(sal) + "\n";
    Bytes arquivo(cabecalho.begin(), cabecalho.end());
    arquivo.insert(arquivo.end(), cifrado.begin(), cifrado.end());
    return arquivo;
}

std::optional<DadosDaCopia> abrirCopiaDeSeguranca(
    const Bytes& arquivo, const std::string& senha) {
    const std::string texto(arquivo.begin(), arquivo.end());
    const std::size_t fimCabecalho = texto.find("\n", texto.find("sal="));
    if (!texto.starts_with("RNH-COPIA 1\nsal=") ||
        fimCabecalho == std::string::npos) {
        return std::nullopt;
    }
    const Bytes sal = deHex(texto.substr(16, fimCabecalho - 16));
    const Bytes cifrado(
        arquivo.begin() + static_cast<std::ptrdiff_t>(fimCabecalho + 1),
        arquivo.end());
    const auto claro =
        decifrarComChaveDoCofre(derivarChaveDaSenha(senha, sal), cifrado);
    if (!claro) {
        return std::nullopt;
    }
    return desserializarDados(std::string(claro->begin(), claro->end()));
}

ResultadoDaMescla mesclarCopia(RepositorioDeRegistros& registros,
    RepositorioDeAnexos& anexos,
    const DadosDaCopia& dados) {
    ResultadoDaMescla resultado;
    for (const Registro& registro : dados.registros) {
        if (registros.porId(registro.id())) {
            ++resultado.registrosIgnorados;
        } else {
            registros.salvar(registro);
            ++resultado.registrosAdicionados;
        }
    }
    for (const AnexoComConteudo& item : dados.anexos) {
        bool jaExiste = false;
        for (const Anexo& existente :
            anexos.doRegistro(item.anexo.registroId())) {
            jaExiste = jaExiste || existente.id() == item.anexo.id();
        }
        if (!jaExiste) {
            anexos.salvar(item.anexo);
            ++resultado.anexosAdicionados;
        }
    }
    return resultado;
}

bool precisaLembrarCopia(std::int64_t ultimaCopiaEm,
    std::int64_t agora,
    int registrosDesdeAUltimaCopia) {
    constexpr std::int64_t kSeteDias = 7LL * 24LL * 60LL * 60LL;
    return registrosDesdeAUltimaCopia >= 50 ||
           (registrosDesdeAUltimaCopia > 0 &&
               agora - ultimaCopiaEm >= kSeteDias);
}

} // namespace rnh
