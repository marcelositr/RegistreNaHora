# Estado atual

Atualizado em 2026-12-29.

## Onde estamos

- Produto definido e aprovado por Marcelo (ver `especificacao.md` e
  `proposta-final.md`).
- Repositório privado `marcelositr/RegistreNaHora`, branch `main`.
- Licença AGPL-3.0 aplicada. Segundo cérebro em `docs/` criado e
  auditado em 2026-12-28, com termos e decisões uniformizados.
- Protótipo descartável "Caderno de Campo" serviu para validar o fluxo;
  **não é o produto** e não deve ser compartilhado (dados pessoais).
- Marco 0, item 2 fechado e mergeado na `main` (PR #1, merge
  `dcd17e9`): esqueleto do core
  C++20 com domínio inicial (`Endereco` com tipos próprios `Rua` e
  `Numero`, `NormalizadorDeRua`), ABI C pequena, testes Catch2 e
  presets CMake. Verificação local rodada por Marcelo no `penguin` em
  2026-12-28: 7/7 testes, clang-format e clang-tidy limpos. GitHub
  Actions foi removido por decisão de Marcelo: nada de CI remota
  enquanto o repositório estiver privado.
- Stack fechada e enxugada: core C++20 + CLI completa, GUI Dart/Flutter
  opcional (Android, Linux e Windows no fechamento), SQLCipher,
  OpenSSL 3.5 LTS e CMake/Ninja; papéis coletor/central/ambos,
  pareamento por QR/código e sincronização somente na rede local.
  Matriz de versões e cortes em `versoes.md`. Proposta profissional
  revisada aprovada, com construção em marcos 0 a 3: provas técnicas,
  produto pessoal utilizável, central/sincronização e fechamento.
  Ver decisões 15 a 20.

- Marco 0, item 3: provas Linux e Android verdes e mergeadas na
  `main` (PR #2, merge `460f5e7`) em 2026-12-29: SQLCipher 4.22.0 +
  OpenSSL 3.5.10 estáticos do fonte; Linux 8/8 testes no penguin;
  Android armeabi-v7a com NDK r28c rodando no Galaxy A01 de rota,
  15 asserções, abrindo com a chave certa e rejeitando a errada.
  Falta a prova Windows (MSVC) para fechar o item.
- Marco 0, item 4 fechado na branch `fase-04-flutter` em
  2026-12-29: Flutter 3.50.4 chamando o core por FFI, tela de prova
  mostrando ABI v1 e rua normalizada pelo core no Galaxy A01 de
  rota (armeabi-v7a, APK debug) e no Linux (Gentoo; GTK precisou
  dos backends X e Wayland juntos para linkar o motor Flutter).

- Marco 0, item 4 mergeado na `main` pelo PR #3 (`9eeb217`) e
  item 5 fechado na branch `fase-05-tls` em 2026-12-29: identidade
  do aparelho (Ed25519, certificado autoassinado, impressão digital
  SHA-256) e canal TLS 1.3 mútuo no core, sem socket, com impostor
  de outra impressão digital rejeitado; 9/9 testes no Gentoo.

## Próximo passo

Merge da branch `fase-06-captura` na `main` com aprovação de
Marcelo. Marco 0 fechado e mergeado (PR #4, `dad1004`; resta só a
prova Windows do item 3). Item 6 do marco 1 verde em 2026-12-29
(17/17). Depois, item 7: segurança (Argon2id, recuperação, banco
e fotos cifrados). CI remota só depois que o repositório ficar
público.

## Pendências de decisão

- Abrir o repositório e publicar (loja/APK): decisão futura de Marcelo.
- Identidade visual (ícone, cor): definir junto da GUI.
- Relay cego auto-hospedável para sincronização online: evolução
  futura fora da v1, só com revisão jurídica/LGPD.
