#include "rnh/anexo.hpp"

#include <algorithm>
#include <array>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>

namespace rnh {
namespace {

std::string gerarId() {
    std::random_device fonte;
    std::array<unsigned char, 16> bytes{};
    for (auto& byte : bytes) {
        byte = static_cast<unsigned char>(fonte());
    }
    bytes[6] = static_cast<unsigned char>((bytes[6] & 0x0F) | 0x40);
    bytes[8] = static_cast<unsigned char>((bytes[8] & 0x3F) | 0x80);
    static constexpr char kHex[] = "0123456789abcdef";
    std::string id;
    id.reserve(36);
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            id += '-';
        }
        id += kHex[bytes[i] >> 4];
        id += kHex[bytes[i] & 0x0F];
    }
    return id;
}

} // namespace

Anexo Anexo::criar(Novo novo) {
    if (novo.registroId.empty() || novo.nomeDoArquivo.empty()) {
        throw std::invalid_argument(
            "anexo precisa de registro e nome de arquivo");
    }
    if (novo.tamanhoEmBytes > kTamanhoMaximoDeArquivo) {
        throw std::invalid_argument("arquivo passa do limite de 25 MB");
    }
    if (novo.duracaoEmSegundos &&
        *novo.duracaoEmSegundos > kDuracaoMaximaDeVideoSegundos) {
        throw std::invalid_argument("vídeo passa do limite de 60 segundos");
    }
    return Anexo(std::move(novo));
}

Anexo Anexo::restaurar(std::string id, Novo novo) {
    Anexo anexo(std::move(novo));
    anexo.id_ = std::move(id);
    return anexo;
}

Anexo::Anexo(Novo novo)
    : id_(gerarId()), registroId_(std::move(novo.registroId)),
      nomeDoArquivo_(std::move(novo.nomeDoArquivo)),
      tipoMime_(std::move(novo.tipoMime)), tamanhoEmBytes_(novo.tamanhoEmBytes),
      criadoEm_(novo.criadoEm), duracaoEmSegundos_(novo.duracaoEmSegundos) {}

const std::string& Anexo::id() const noexcept { return id_; }
const std::string& Anexo::registroId() const noexcept { return registroId_; }
const std::string& Anexo::nomeDoArquivo() const noexcept {
    return nomeDoArquivo_;
}
const std::string& Anexo::tipoMime() const noexcept { return tipoMime_; }
std::size_t Anexo::tamanhoEmBytes() const noexcept { return tamanhoEmBytes_; }
std::int64_t Anexo::criadoEm() const noexcept { return criadoEm_; }
std::optional<int> Anexo::duracaoEmSegundos() const noexcept {
    return duracaoEmSegundos_;
}
bool Anexo::ehFoto() const noexcept { return tipoMime_.starts_with("image/"); }
bool Anexo::ehVideo() const noexcept { return tipoMime_.starts_with("video/"); }

void AnexosEmMemoria::salvar(const Anexo& anexo) { anexos_.push_back(anexo); }

std::vector<Anexo> AnexosEmMemoria::doRegistro(
    const std::string& registroId) const {
    std::vector<Anexo> resultado;
    std::copy_if(anexos_.begin(), anexos_.end(), std::back_inserter(resultado),
        [&](const Anexo& anexo) { return anexo.registroId() == registroId; });
    return resultado;
}

std::size_t AnexosEmMemoria::espacoUsadoEmBytes() const {
    return std::accumulate(anexos_.begin(), anexos_.end(), std::size_t{ 0 },
        [](std::size_t total, const Anexo& anexo) {
            return total + anexo.tamanhoEmBytes();
        });
}

} // namespace rnh
