#pragma once

// Detalhe interno: só os .cpp do core veem tipos do OpenSSL.
// A interface pública esconde tudo atrás de pimpl para a GUI e a CLI
// nunca dependerem de header de criptografia.

#include <openssl/evp.h>
#include <openssl/x509.h>

#include <string>

#include "rnh/identidade_do_aparelho.hpp"

namespace rnh {

struct IdentidadeDoAparelho::Impl {
    EVP_PKEY* chave = nullptr;
    X509* certificado = nullptr;
    std::string nome;
    std::string impressaoDigital;

    ~Impl() {
        EVP_PKEY_free(chave);
        X509_free(certificado);
    }
};

// SHA-256 do certificado em hexadecimal minúsculo.
std::string impressaoDigitalDe(X509* certificado);

} // namespace rnh
