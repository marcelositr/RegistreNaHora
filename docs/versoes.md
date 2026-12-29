# Versões e enxugamento de tecnologias

Fechado em 2026-12-28, após três checagens pedidas por Marcelo:
necessidade, documentação oficial atual e manutenção. Marcelo reconhece
que esquece de versões; por isso elas moram aqui, não na memória de
ninguém. Versão nova não entra porque saiu: entra em mudança própria,
uma peça por vez, com CI completa em Linux e Windows, testes de
migração de banco/formato quando aplicável e atualização deste arquivo.
Correção de segurança fura a fila; o resto espera janela mensal.

## Stack enxuta do produto

Duas linguagens, duas bibliotecas de runtime e um sistema de build:

- **C++20** — core `librnh` e CLI `rnh`.
- **Dart/Flutter** — somente a GUI, sem regra de negócio.
- **SQLCipher** — banco SQLite cifrado.
- **OpenSSL 3.5 LTS** — toda a criptografia: Argon2id, AES-256-GCM,
  HKDF, X25519/Ed25519, TLS 1.3 com autenticação mútua, aleatoriedade
  e evolução pós-quântica quando o protocolo pedir.
- **CMake + Ninja** — build do core/CLI nas três plataformas.

Catch2, clang-format e clang-tidy são ferramentas de desenvolvimento;
não entram no produto entregue.

## Cortes aprovados

- **Sem “C11 na interface pública”.** Não há código C no projeto. A
  fronteira é uma **ABI C**: header compatível com C, funções
  `extern "C"` implementadas em C++20, handle opaco, versão da ABI e
  erro explícito. Exceção nunca atravessa a fronteira. A interface
  nasce pequena e cresce por necessidade.
- **Sem protocolo de sessão próprio (Noise).** A sincronização local usa
  TLS 1.3 com autenticação mútua do OpenSSL, certificado autoassinado
  por aparelho e impressão digital conferida no pareamento por
  QR/código.
- **Sem biblioteca separada de Argon2.** O OpenSSL 3.5 já implementa
  Argon2id. Parâmetros mínimos de partida: 19 MiB de memória, 2
  iterações e paralelismo 1, calibrados em aparelho fraco sem baixar
  do mínimo.
- **Sem AAR do SQLCipher, Room ou AndroidX SQLite.** O pacote pronto
  comunitário para Android usa outro provedor criptográfico; isso
  colocaria dois provedores no app. O SQLCipher será compilado do
  fonte dentro do core, com OpenSSL em Android, Linux e Windows. No
  início da fase 3, um teste curto precisa provar esse build nas três
  plataformas antes de o banco depender dele.
- **Sem gerenciador de pacotes C++** (vcpkg/Conan), ORM, Boost,
  libcurl, biblioteca de JSON/serialização, log, UUID ou compressão.
  Dependência externa entra fixada por versão exata e hash no CMake.
  Formato de cópia/carga é próprio e versionado.
- **Sem Cppcheck no portão da CI.** Clang-tidy cobre a análise
  estática; duas ferramentas para o mesmo trabalho é manutenção
  dobrada.
- **Sem Doxygen/KDoc.** Comentário explica o porquê no código; na GUI,
  DartDoc quando ajudar. Nenhuma ferramenta de documentação a mais.
- **Sem decidir MSIX e instalador ao mesmo tempo.** Na release Windows
  escolhe-se um pacote assinado, conforme a máquina e a forma de
  distribuição.
- **Plugin Flutter só onde a plataforma exige** (câmera, compartilhar,
  widget, biometria, leitura de QR). Nada de plugin para regra que o
  core já resolve.

## Matriz fixada para começar

### Fase 2 — core

| Peça | Versão/regra |
|---|---|
| C++ | C++20; ABI pública em header compatível com C |
| CMake | mínimo 3.25 no projeto; CI fixada em 3.31.6 |
| Ninja | 1.12.1 |
| GCC/G++ | 14.2 |
| Clang/Clang++ | 19.1.7 |
| clang-format / clang-tidy | 19.1.7 |
| Windows | Visual Studio 2022 / MSVC v143; runner `windows-2022`, nunca `windows-latest` |
| Testes | Catch2 3.16.1, só desenvolvimento |
| GitHub Actions | actions fixadas por SHA completo |
| Dependências | versão exata + hash; nada de `latest`, `main` ou faixa aberta |

### Fase 3 — segurança

| Peça | Versão/regra |
|---|---|
| SQLCipher | 4.22.0 estável; não usar 5.0.0-rc.1 |
| OpenSSL | linha 3.5 LTS, 3.5.10 na data do fechamento |
| Argon2id | implementação do OpenSSL; mínimo 19 MiB, t=2, p=1 |
| Banco | SQLCipher recebe a chave bruta do cofre já destrancada |
| Fotos e arquivos | AES-256-GCM em pedaços, com autenticação |

### Fase 8 — GUI (revalidar e fixar ao começar)

Os números abaixo são a referência conferida em 2026-12-28, não uma
promessa para meses depois. No início da fase 8, revalidar na
documentação oficial, fixar no `.fvmrc` e atualizar esta matriz antes
de escrever a GUI.

| Peça | Referência em 2026-12-28 |
|---|---|
| Flutter / Dart | 3.50.4 / 3.14.4 |
| Android Gradle Plugin | 9.3.1 |
| Gradle | 9.5.0 |
| Kotlin Gradle Plugin | 2.4.20 |
| JDK | 17 |
| Android mínimo | API 26 (Android 8.0) |
| Android NDK | r28 ou maior, para alinhamento de página de 16 KB |
| Material | pacote `material_ui` ou tema próprio; não construir sobre Material embutido depreciado |
| Linux | GTK 3 de desenvolvimento para compilar a GUI |
| Windows | Visual Studio com carga de desenvolvimento C++ |

## Versões que não são das bibliotecas

ABI do core, esquema do banco, formato da cópia de segurança, formato
da carga e protocolo de sincronização têm versão própria. Trocar
biblioteca não muda formato sem migração testada; mudar formato não
exige trocar biblioteca.
