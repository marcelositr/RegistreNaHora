#include "rnh/cofre.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>

#include <openssl/core_names.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/params.h>
#include <openssl/rand.h>

namespace rnh {
namespace {

// Mínimo OWASP calibrado no aparelho real: 19 MiB/t=2 leva ~1,5 s no
// Galaxy A01 da rota. Não baixar daqui.
constexpr std::uint32_t kMemoriaKiB = 19456;
constexpr std::uint32_t kIteracoes = 2;
constexpr std::uint32_t kPistas = 1;
constexpr std::size_t kTamanhoDaChave = 32;
constexpr std::size_t kTamanhoDoSal = 16;
constexpr std::size_t kTamanhoDoNonce = 12;
constexpr std::size_t kTamanhoDaEtiqueta = 16;

Bytes aleatorios(std::size_t quantidade) {
    Bytes bytes(quantidade);
    if (RAND_bytes(bytes.data(), static_cast<int>(quantidade)) != 1) {
        throw std::runtime_error("falha ao gerar aleatoriedade");
    }
    return bytes;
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
    bytes.reserve(texto.size() / 2);
    for (std::size_t i = 0; i + 1 < texto.size(); i += 2) {
        bytes.push_back(static_cast<unsigned char>(
            std::stoi(texto.substr(i, 2), nullptr, 16)));
    }
    return bytes;
}

Bytes derivarComArgon2id(const std::string& segredo, const Bytes& sal) {
    using KdfPtr = std::unique_ptr<EVP_KDF, decltype(&EVP_KDF_free)>;
    using CtxPtr = std::unique_ptr<EVP_KDF_CTX, decltype(&EVP_KDF_CTX_free)>;
    KdfPtr kdf(EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr), &EVP_KDF_free);
    if (!kdf) {
        throw std::runtime_error("OpenSSL sem Argon2id");
    }
    CtxPtr contexto(EVP_KDF_CTX_new(kdf.get()), &EVP_KDF_CTX_free);
    std::uint32_t memoria = kMemoriaKiB;
    std::uint32_t iteracoes = kIteracoes;
    std::uint32_t pistas = kPistas;
    std::array<OSSL_PARAM, 6> params{};
    params[0] = OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_PASSWORD,
        const_cast<char*>(segredo.data()), segredo.size());
    params[1] = OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_SALT,
        const_cast<unsigned char*>(sal.data()), sal.size());
    params[2] = OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ITER, &iteracoes);
    params[3] =
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_MEMCOST, &memoria);
    params[4] =
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_LANES, &pistas);
    params[5] = OSSL_PARAM_construct_end();
    Bytes chave(kTamanhoDaChave);
    if (EVP_KDF_derive(
            contexto.get(), chave.data(), chave.size(), params.data()) != 1) {
        throw std::runtime_error("falha no Argon2id");
    }
    return chave;
}

Bytes cifrarAesGcm(const Bytes& chave,
    const Bytes& nonce,
    const Bytes& claro,
    Bytes& etiqueta) {
    using CtxPtr =
        std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;
    CtxPtr contexto(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
    Bytes cifrado(claro.size());
    int tamanho = 0;
    if (EVP_EncryptInit_ex(contexto.get(), EVP_aes_256_gcm(), nullptr, nullptr,
            nullptr) != 1 ||
        EVP_CIPHER_CTX_ctrl(contexto.get(), EVP_CTRL_GCM_SET_IVLEN,
            static_cast<int>(nonce.size()), nullptr) != 1 ||
        EVP_EncryptInit_ex(contexto.get(), nullptr, nullptr, chave.data(),
            nonce.data()) != 1 ||
        EVP_EncryptUpdate(contexto.get(), cifrado.data(), &tamanho,
            claro.data(), static_cast<int>(claro.size())) != 1 ||
        EVP_EncryptFinal_ex(
            contexto.get(), cifrado.data() + tamanho, &tamanho) != 1) {
        throw std::runtime_error("falha ao cifrar");
    }
    etiqueta.assign(kTamanhoDaEtiqueta, 0);
    if (EVP_CIPHER_CTX_ctrl(contexto.get(), EVP_CTRL_GCM_GET_TAG,
            static_cast<int>(etiqueta.size()), etiqueta.data()) != 1) {
        throw std::runtime_error("falha ao etiquetar");
    }
    return cifrado;
}

std::optional<Bytes> decifrarAesGcm(const Bytes& chave,
    const Bytes& nonce,
    const Bytes& cifrado,
    const Bytes& etiqueta) {
    using CtxPtr =
        std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;
    CtxPtr contexto(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
    Bytes claro(cifrado.size());
    int tamanho = 0;
    if (EVP_DecryptInit_ex(contexto.get(), EVP_aes_256_gcm(), nullptr, nullptr,
            nullptr) != 1 ||
        EVP_CIPHER_CTX_ctrl(contexto.get(), EVP_CTRL_GCM_SET_IVLEN,
            static_cast<int>(nonce.size()), nullptr) != 1 ||
        EVP_DecryptInit_ex(contexto.get(), nullptr, nullptr, chave.data(),
            nonce.data()) != 1 ||
        EVP_DecryptUpdate(contexto.get(), claro.data(), &tamanho,
            cifrado.data(), static_cast<int>(cifrado.size())) != 1 ||
        EVP_CIPHER_CTX_ctrl(contexto.get(), EVP_CTRL_GCM_SET_TAG,
            static_cast<int>(etiqueta.size()),
            const_cast<unsigned char*>(etiqueta.data())) != 1 ||
        EVP_DecryptFinal_ex(contexto.get(), claro.data() + tamanho, &tamanho) !=
            1) {
        return std::nullopt;
    }
    return claro;
}

struct Embrulho {
    Bytes sal;
    Bytes nonce;
    Bytes conteudo; // etiqueta + chave cifrada
};

Embrulho embrulhar(const std::string& segredo, const Bytes& chaveDoCofre) {
    Embrulho embrulho;
    embrulho.sal = aleatorios(kTamanhoDoSal);
    embrulho.nonce = aleatorios(kTamanhoDoNonce);
    Bytes etiqueta;
    const Bytes cifrado =
        cifrarAesGcm(derivarComArgon2id(segredo, embrulho.sal), embrulho.nonce,
            chaveDoCofre, etiqueta);
    embrulho.conteudo = etiqueta;
    embrulho.conteudo.insert(
        embrulho.conteudo.end(), cifrado.begin(), cifrado.end());
    return embrulho;
}

std::optional<Bytes> desembrulhar(
    const std::string& segredo, const Embrulho& embrulho) {
    if (embrulho.conteudo.size() <= kTamanhoDaEtiqueta) {
        return std::nullopt;
    }
    const Bytes etiqueta(embrulho.conteudo.begin(),
        embrulho.conteudo.begin() +
            static_cast<std::ptrdiff_t>(kTamanhoDaEtiqueta));
    const Bytes cifrado(embrulho.conteudo.begin() +
                            static_cast<std::ptrdiff_t>(kTamanhoDaEtiqueta),
        embrulho.conteudo.end());
    return decifrarAesGcm(derivarComArgon2id(segredo, embrulho.sal),
        embrulho.nonce, cifrado, etiqueta);
}

std::string campo(const std::string& arquivo,
    const std::string& linha,
    const std::string& nome) {
    const std::size_t inicioLinha = arquivo.find(linha + " ");
    if (inicioLinha == std::string::npos) {
        return {};
    }
    const std::size_t inicio = arquivo.find(nome + "=", inicioLinha);
    if (inicio == std::string::npos) {
        return {};
    }
    const std::size_t valor = inicio + nome.size() + 1;
    const std::size_t fim = arquivo.find_first_of(" \n", valor);
    return arquivo.substr(valor, fim - valor);
}

Embrulho lerEmbrulho(const std::string& arquivo, const std::string& linha) {
    return Embrulho{ deHex(campo(arquivo, linha, "sal")),
        deHex(campo(arquivo, linha, "nonce")),
        deHex(campo(arquivo, linha, "embrulho")) };
}

std::string linhaDoEmbrulho(const std::string& nome, const Embrulho& embrulho) {
    return nome + " sal=" + paraHex(embrulho.sal) +
           " nonce=" + paraHex(embrulho.nonce) +
           " embrulho=" + paraHex(embrulho.conteudo) + "\n";
}

std::string montarArquivo(const Embrulho& senha, const Embrulho& recuperacao) {
    return "RNH-COFRE 1\nargon2id mem=19456 iter=2 lanes=1\n" +
           linhaDoEmbrulho("senha", senha) +
           linhaDoEmbrulho("recuperacao", recuperacao);
}

// Código de recuperação: 160 bits em base32 legível, grupos de 4.
std::string gerarCodigoDeRecuperacao() {
    static constexpr char kAlfabeto[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    const Bytes aleatorio = aleatorios(20);
    std::string codigo;
    std::uint32_t acumulador = 0;
    int bits = 0;
    for (unsigned char byte : aleatorio) {
        acumulador = (acumulador << 8) | byte;
        bits += 8;
        while (bits >= 5) {
            bits -= 5;
            codigo += kAlfabeto[(acumulador >> bits) & 0x1F];
        }
    }
    std::string agrupado;
    for (std::size_t i = 0; i < codigo.size(); ++i) {
        if (i > 0 && i % 4 == 0) {
            agrupado += '-';
        }
        agrupado += codigo[i];
    }
    return agrupado;
}

std::string normalizarCodigo(const std::string& codigo) {
    std::string limpo;
    for (char caractere : codigo) {
        if (caractere == '-' || caractere == ' ') {
            continue;
        }
        limpo += static_cast<char>(
            std::toupper(static_cast<unsigned char>(caractere)));
    }
    return limpo;
}

} // namespace

CofreCriado Cofre::criar(const std::string& senha) {
    if (senha.empty()) {
        throw std::invalid_argument("senha não pode ser vazia");
    }
    CofreCriado criado;
    criado.chave = aleatorios(kTamanhoDaChave);
    criado.codigoDeRecuperacao = gerarCodigoDeRecuperacao();
    criado.arquivo = montarArquivo(embrulhar(senha, criado.chave),
        embrulhar(normalizarCodigo(criado.codigoDeRecuperacao), criado.chave));
    return criado;
}

std::optional<Bytes> Cofre::destrancarComSenha(
    const std::string& arquivo, const std::string& senha) {
    return desembrulhar(senha, lerEmbrulho(arquivo, "senha"));
}

std::optional<Bytes> Cofre::destrancarComCodigo(
    const std::string& arquivo, const std::string& codigo) {
    return desembrulhar(
        normalizarCodigo(codigo), lerEmbrulho(arquivo, "recuperacao"));
}

std::optional<std::string> Cofre::trocarSenha(const std::string& arquivo,
    const std::string& senhaAtual,
    const std::string& novaSenha) {
    const auto chave = destrancarComSenha(arquivo, senhaAtual);
    if (!chave || novaSenha.empty()) {
        return std::nullopt;
    }
    return montarArquivo(
        embrulhar(novaSenha, *chave), lerEmbrulho(arquivo, "recuperacao"));
}

std::optional<std::string> Cofre::redefinirSenhaComCodigo(
    const std::string& arquivo,
    const std::string& codigo,
    const std::string& novaSenha) {
    const auto chave = destrancarComCodigo(arquivo, codigo);
    if (!chave || novaSenha.empty()) {
        return std::nullopt;
    }
    return montarArquivo(
        embrulhar(novaSenha, *chave), lerEmbrulho(arquivo, "recuperacao"));
}

Bytes derivarChaveDaSenha(const std::string& senha, const Bytes& sal) {
    return derivarComArgon2id(senha, sal);
}

Bytes gerarSal() { return aleatorios(kTamanhoDoSal); }

Bytes cifrarComChaveDoCofre(const Bytes& chave, const Bytes& claro) {
    const Bytes nonce = aleatorios(kTamanhoDoNonce);
    Bytes etiqueta;
    const Bytes cifrado = cifrarAesGcm(chave, nonce, claro, etiqueta);
    Bytes resultado = nonce;
    resultado.insert(resultado.end(), etiqueta.begin(), etiqueta.end());
    resultado.insert(resultado.end(), cifrado.begin(), cifrado.end());
    return resultado;
}

std::optional<Bytes> decifrarComChaveDoCofre(
    const Bytes& chave, const Bytes& cifrado) {
    if (cifrado.size() < kTamanhoDoNonce + kTamanhoDaEtiqueta) {
        return std::nullopt;
    }
    const Bytes nonce(cifrado.begin(),
        cifrado.begin() + static_cast<std::ptrdiff_t>(kTamanhoDoNonce));
    const Bytes etiqueta(
        cifrado.begin() + static_cast<std::ptrdiff_t>(kTamanhoDoNonce),
        cifrado.begin() +
            static_cast<std::ptrdiff_t>(kTamanhoDoNonce + kTamanhoDaEtiqueta));
    const Bytes conteudo(
        cifrado.begin() +
            static_cast<std::ptrdiff_t>(kTamanhoDoNonce + kTamanhoDaEtiqueta),
        cifrado.end());
    return decifrarAesGcm(chave, nonce, conteudo, etiqueta);
}

} // namespace rnh
