#include "rnh/registro.hpp"

#include <array>
#include <random>
#include <stdexcept>
#include <utility>

namespace rnh {
namespace {

// UUID versão 4: identidade própria do registro, gerada no aparelho,
// para cópia e sincronização mesclarem sem duplicar.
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

std::string exigirPreenchido(std::string texto, const char* campo) {
    if (texto.empty()) {
        throw std::invalid_argument(std::string(campo) + " não pode ser vazio");
    }
    return texto;
}

} // namespace

Registro Registro::criar(Novo novo) { return Registro(std::move(novo)); }

Registro Registro::restaurar(Completo completo) {
    Registro registro(std::move(completo.novo));
    registro.id_ = std::move(completo.id);
    registro.editadoEm_ = completo.editadoEm;
    registro.editadoPor_ = std::move(completo.editadoPor);
    registro.pendente_ = completo.pendente;
    registro.foiParaLixeiraEm_ = completo.foiParaLixeiraEm;
    return registro;
}

Registro::Registro(Novo novo)
    : id_(gerarId()), endereco_(std::move(novo.endereco)),
      tipo_(exigirPreenchido(std::move(novo.tipo), "tipo")),
      descricao_(std::move(novo.descricao)),
      autor_(exigirPreenchido(std::move(novo.autor), "autor")),
      aparelhoDeOrigem_(std::move(novo.aparelhoDeOrigem)),
      criadoEm_(novo.criadoEm), bairro_(std::move(novo.bairro)),
      nome_(std::move(novo.nome)), telefone_(std::move(novo.telefone)),
      coordenada_(novo.coordenada) {}

const std::string& Registro::id() const noexcept { return id_; }
const Endereco& Registro::endereco() const noexcept { return endereco_; }
const std::string& Registro::tipo() const noexcept { return tipo_; }
const std::string& Registro::descricao() const noexcept { return descricao_; }
const std::string& Registro::autor() const noexcept { return autor_; }
const std::string& Registro::aparelhoDeOrigem() const noexcept {
    return aparelhoDeOrigem_;
}
std::int64_t Registro::criadoEm() const noexcept { return criadoEm_; }
const std::optional<std::string>& Registro::bairro() const noexcept {
    return bairro_;
}
const std::optional<std::string>& Registro::nome() const noexcept {
    return nome_;
}
const std::optional<std::string>& Registro::telefone() const noexcept {
    return telefone_;
}
const std::optional<Coordenada>& Registro::coordenada() const noexcept {
    return coordenada_;
}
std::optional<std::int64_t> Registro::editadoEm() const noexcept {
    return editadoEm_;
}
const std::optional<std::string>& Registro::editadoPor() const noexcept {
    return editadoPor_;
}
std::optional<bool> Registro::pendente() const noexcept { return pendente_; }
bool Registro::naLixeira() const noexcept {
    return foiParaLixeiraEm_.has_value();
}
std::optional<std::int64_t> Registro::foiParaLixeiraEm() const noexcept {
    return foiParaLixeiraEm_;
}

void Registro::editar(std::string tipo,
    std::string descricao,
    std::string editor,
    std::int64_t quando) {
    tipo_ = exigirPreenchido(std::move(tipo), "tipo");
    descricao_ = std::move(descricao);
    editadoPor_ = exigirPreenchido(std::move(editor), "editor");
    editadoEm_ = quando;
}

void Registro::marcarPendente(bool pendente) { pendente_ = pendente; }

void Registro::moverParaLixeira(std::int64_t quando) {
    foiParaLixeiraEm_ = quando;
}

void Registro::restaurarDaLixeira() { foiParaLixeiraEm_.reset(); }

} // namespace rnh
