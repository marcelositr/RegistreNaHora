#include "rnh/identidade_do_aparelho.hpp"

#include <openssl/asn1.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include <array>
#include <stdexcept>

#include "identidade_interna.hpp"

namespace rnh {
namespace {

// Validade longa de propósito: identidade de aparelho pareado não pode
// vencer no meio do uso e quebrar a sincronização. Revogar é decisão
// da pessoa, não do calendário.
constexpr long kValidadeEmSegundos = 10L * 365L * 24L * 60L * 60L;

void exigir(bool condicao, const char* mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

} // namespace

std::string impressaoDigitalDe(X509* certificado) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> resumo{};
    unsigned int tamanho = 0;
    exigir(X509_digest(certificado, EVP_sha256(), resumo.data(), &tamanho) == 1,
        "falha ao calcular impressão digital do certificado");
    static constexpr char kHex[] = "0123456789abcdef";
    std::string impressao;
    impressao.reserve(tamanho * 2);
    for (unsigned int i = 0; i < tamanho; ++i) {
        impressao += kHex[resumo[i] >> 4];
        impressao += kHex[resumo[i] & 0x0F];
    }
    return impressao;
}

IdentidadeDoAparelho IdentidadeDoAparelho::gerar(std::string_view nome) {
    auto impl = std::make_unique<Impl>();
    impl->nome = std::string(nome);

    // Ed25519: chave pequena, assinatura rápida em aparelho fraco e
    // sem parâmetro para errar. A sessão em si é TLS 1.3 do OpenSSL.
    impl->chave = EVP_PKEY_Q_keygen(nullptr, nullptr, "ED25519");
    exigir(impl->chave != nullptr, "falha ao gerar chave do aparelho");

    impl->certificado = X509_new();
    exigir(impl->certificado != nullptr, "falha ao criar certificado");
    X509* certificado = impl->certificado;
    exigir(X509_set_version(certificado, X509_VERSION_3) == 1,
        "falha na versão do certificado");
    exigir(ASN1_INTEGER_set(X509_get_serialNumber(certificado), 1) == 1,
        "falha no serial do certificado");
    exigir(X509_gmtime_adj(X509_get_notBefore(certificado), 0) != nullptr,
        "falha no início da validade");
    exigir(X509_gmtime_adj(
               X509_get_notAfter(certificado), kValidadeEmSegundos) != nullptr,
        "falha no fim da validade");
    exigir(X509_set_pubkey(certificado, impl->chave) == 1,
        "falha na chave pública");

    X509_NAME* nomeCertificado = X509_get_subject_name(certificado);
    exigir(X509_NAME_add_entry_by_txt(nomeCertificado, "CN", MBSTRING_UTF8,
               reinterpret_cast<const unsigned char*>(impl->nome.data()),
               static_cast<int>(impl->nome.size()), -1, 0) == 1,
        "falha no nome do certificado");
    // Autoassinado: emissor é o próprio aparelho.
    exigir(X509_set_issuer_name(certificado, nomeCertificado) == 1,
        "falha no emissor");
    exigir(X509_sign(certificado, impl->chave, nullptr) != 0,
        "falha ao assinar certificado");

    impl->impressaoDigital = impressaoDigitalDe(certificado);
    return IdentidadeDoAparelho(std::move(impl));
}

IdentidadeDoAparelho::IdentidadeDoAparelho(std::unique_ptr<Impl> impl)
    : impl_(std::move(impl)) {}
IdentidadeDoAparelho::~IdentidadeDoAparelho() = default;
IdentidadeDoAparelho::IdentidadeDoAparelho(
    IdentidadeDoAparelho&&) noexcept = default;
IdentidadeDoAparelho& IdentidadeDoAparelho::operator=(
    IdentidadeDoAparelho&&) noexcept = default;

const std::string& IdentidadeDoAparelho::nome() const noexcept {
    return impl_->nome;
}

const std::string& IdentidadeDoAparelho::impressaoDigital() const noexcept {
    return impl_->impressaoDigital;
}

std::string IdentidadeDoAparelho::exportar() const {
    BIO* bio = BIO_new(BIO_s_mem());
    exigir(bio != nullptr, "falha ao exportar identidade");
    PEM_write_bio_PrivateKey(bio, impl_->chave, nullptr, nullptr, 0, nullptr, nullptr);
    PEM_write_bio_X509(bio, impl_->certificado);
    char* dados = nullptr;
    const long tamanho = BIO_get_mem_data(bio, &dados);
    std::string pem(dados, static_cast<std::size_t>(tamanho));
    BIO_free(bio);
    return pem;
}

IdentidadeDoAparelho IdentidadeDoAparelho::importar(
    std::string_view nome, std::string_view pem) {
    BIO* bio = BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size()));
    exigir(bio != nullptr, "falha ao importar identidade");
    auto impl = std::make_unique<Impl>();
    impl->nome = std::string(nome);
    impl->chave = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr);
    impl->certificado = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    exigir(impl->chave != nullptr && impl->certificado != nullptr,
        "identidade guardada está quebrada");
    impl->impressaoDigital = impressaoDigitalDe(impl->certificado);
    return IdentidadeDoAparelho(std::move(impl));
}

} // namespace rnh
