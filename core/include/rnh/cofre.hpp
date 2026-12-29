#pragma once

#include <optional>
#include <string>
#include <vector>

namespace rnh {

using Bytes = std::vector<unsigned char>;

/*
 * Cofre do aparelho: chave aleatória de 32 bytes que cifra banco e
 * anexos. Ela nunca viaja e nunca é compartilhada.
 *
 * Senha e código de recuperação não cifram dado nenhum: cada um
 * destranca uma cópia embrulhada da chave (Argon2id do OpenSSL,
 * 19 MiB/t=2/p=1, + AES-256-GCM). Trocar a senha reembrulha a cópia,
 * sem recifrar o banco. Sem senha e sem código, não abre — sem
 * exceção e sem porta dos fundos.
 */
struct CofreCriado {
    std::string codigoDeRecuperacao;
    std::string arquivo;
    Bytes chave;
};

class Cofre {
public:
    static CofreCriado criar(const std::string& senha);

    [[nodiscard]] static std::optional<Bytes> destrancarComSenha(
        const std::string& arquivo, const std::string& senha);
    [[nodiscard]] static std::optional<Bytes> destrancarComCodigo(
        const std::string& arquivo, const std::string& codigo);

    // Devolve o arquivo novo, ou nada se a senha atual não destranca.
    // Código certo redefine a senha esquecida, sem recifrar nada.
    [[nodiscard]] static std::optional<std::string> redefinirSenhaComCodigo(
        const std::string& arquivo,
        const std::string& codigo,
        const std::string& novaSenha);

    [[nodiscard]] static std::optional<std::string> trocarSenha(
        const std::string& arquivo,
        const std::string& senhaAtual,
        const std::string& novaSenha);
};

// Argon2id com os parâmetros do cofre; a cópia de segurança usa a
// mesma derivação a partir da senha do app.
Bytes derivarChaveDaSenha(const std::string& senha, const Bytes& sal);
Bytes gerarSal();

// Anexo cifrado com a chave do cofre: nonce + etiqueta + conteúdo.
Bytes cifrarComChaveDoCofre(const Bytes& chave, const Bytes& claro);
std::optional<Bytes> decifrarComChaveDoCofre(
    const Bytes& chave, const Bytes& cifrado);

} // namespace rnh
