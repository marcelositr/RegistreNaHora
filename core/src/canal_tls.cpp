#include "rnh/canal_tls.hpp"

#include <openssl/bio.h>
#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

#include <array>
#include <stdexcept>

#include "identidade_interna.hpp"

namespace rnh {
namespace {

void exigir(bool condicao, const char* mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

} // namespace

struct CanalTls::Impl {
    SSL_CTX* contexto = nullptr;
    SSL* sessao = nullptr;
    BIO* leitura = nullptr;
    BIO* escrita = nullptr;
    bool ehServidor = false;
    bool concluido = false;
    std::string impressaoEsperadaDoPar;

    ~Impl() {
        SSL_free(sessao);
        SSL_CTX_free(contexto);
    }
};

CanalTls CanalTls::criar(const IdentidadeDoAparelho& identidade,
    std::string_view impressaoEsperadaDoPar,
    bool ehServidor) {
    auto impl = std::make_unique<CanalTls::Impl>();
    impl->ehServidor = ehServidor;
    impl->impressaoEsperadaDoPar = std::string(impressaoEsperadaDoPar);

    impl->contexto =
        SSL_CTX_new(ehServidor ? TLS_server_method() : TLS_client_method());
    exigir(impl->contexto != nullptr, "falha ao criar contexto TLS");
    // Só TLS 1.3: sessão efêmera sempre, sem negociação para baixo.
    exigir(SSL_CTX_set_min_proto_version(impl->contexto, TLS1_3_VERSION) == 1,
        "falha ao fixar TLS mínimo");
    exigir(SSL_CTX_set_max_proto_version(impl->contexto, TLS1_3_VERSION) == 1,
        "falha ao fixar TLS máximo");
    exigir(SSL_CTX_use_certificate(
               impl->contexto, identidade.impl_->certificado) == 1,
        "falha ao apresentar certificado");
    exigir(SSL_CTX_use_PrivateKey(impl->contexto, identidade.impl_->chave) == 1,
        "falha ao usar chave privada");
    exigir(SSL_CTX_check_private_key(impl->contexto) == 1,
        "chave não combina com certificado");

    // Autenticação mútua: os dois lados exigem certificado do par.
    // O callback aceita qualquer certificado porque a conferência de
    // verdade é a impressão digital combinada no pareamento, feita
    // logo após o handshake e antes de qualquer dado de aplicação.
    SSL_CTX_set_verify(impl->contexto,
        SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT,
        [](int, X509_STORE_CTX*) { return 1; });

    impl->sessao = SSL_new(impl->contexto);
    exigir(impl->sessao != nullptr, "falha ao criar sessão TLS");
    impl->leitura = BIO_new(BIO_s_mem());
    impl->escrita = BIO_new(BIO_s_mem());
    exigir(impl->leitura != nullptr && impl->escrita != nullptr,
        "falha nos buffers TLS");
    SSL_set_bio(impl->sessao, impl->leitura, impl->escrita);
    return CanalTls(std::move(impl));
}

void CanalTls::conferirImpressaoDoPar() {
    X509* certificadoDoPar = SSL_get1_peer_certificate(impl_->sessao);
    exigir(certificadoDoPar != nullptr, "par não apresentou certificado");
    const std::string impressao = impressaoDigitalDe(certificadoDoPar);
    X509_free(certificadoDoPar);
    const bool confere =
        impressao.size() == impl_->impressaoEsperadaDoPar.size() &&
        CRYPTO_memcmp(impressao.data(), impl_->impressaoEsperadaDoPar.data(),
            impressao.size()) == 0;
    exigir(confere, "impressão digital do par não confere com o pareamento");
}

CanalTls CanalTls::servidor(const IdentidadeDoAparelho& identidade,
    std::string_view impressaoEsperadaDoPar) {
    return criar(identidade, impressaoEsperadaDoPar, true);
}

CanalTls CanalTls::cliente(const IdentidadeDoAparelho& identidade,
    std::string_view impressaoEsperadaDoPar) {
    return criar(identidade, impressaoEsperadaDoPar, false);
}

CanalTls::CanalTls(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
CanalTls::~CanalTls() = default;
CanalTls::CanalTls(CanalTls&&) noexcept = default;
CanalTls& CanalTls::operator=(CanalTls&&) noexcept = default;

bool CanalTls::avancarHandshake() {
    if (impl_->concluido) {
        return true;
    }
    const int resultado = impl_->ehServidor ? SSL_accept(impl_->sessao)
                                            : SSL_connect(impl_->sessao);
    if (resultado == 1) {
        conferirImpressaoDoPar();
        impl_->concluido = true;
        return true;
    }
    const int erro = SSL_get_error(impl_->sessao, resultado);
    if (erro == SSL_ERROR_WANT_READ || erro == SSL_ERROR_WANT_WRITE) {
        return false;
    }
    throw std::runtime_error("handshake TLS falhou");
}

bool CanalTls::handshakeConcluido() const noexcept { return impl_->concluido; }

std::vector<std::uint8_t> CanalTls::bytesParaEnviar() {
    std::vector<std::uint8_t> bytes;
    std::array<char, 4096> buffer{};
    int lidos = 0;
    while ((lidos = BIO_read(impl_->escrita, buffer.data(),
                static_cast<int>(buffer.size()))) > 0) {
        bytes.insert(bytes.end(), buffer.begin(), buffer.begin() + lidos);
    }
    return bytes;
}

void CanalTls::receberBytes(std::span<const std::uint8_t> bytes) {
    if (bytes.empty()) {
        return;
    }
    const int escritos =
        BIO_write(impl_->leitura, bytes.data(), static_cast<int>(bytes.size()));
    exigir(escritos == static_cast<int>(bytes.size()),
        "falha ao entregar bytes ao TLS");
}

void CanalTls::enviar(std::string_view dado) {
    exigir(impl_->concluido, "envio antes do handshake concluído");
    const int escritos =
        SSL_write(impl_->sessao, dado.data(), static_cast<int>(dado.size()));
    exigir(escritos == static_cast<int>(dado.size()),
        "falha ao enviar dado pela sessão TLS");
}

std::string CanalTls::receber() {
    exigir(impl_->concluido, "recebimento antes do handshake concluído");
    std::string dado;
    std::array<char, 4096> buffer{};
    int lidos = 0;
    while ((lidos = SSL_read(impl_->sessao, buffer.data(),
                static_cast<int>(buffer.size()))) > 0) {
        dado.append(buffer.data(), static_cast<std::size_t>(lidos));
    }
    return dado;
}

std::string CanalTls::versaoDoProtocolo() const {
    return SSL_get_version(impl_->sessao);
}

} // namespace rnh
