# Estado atual

Atualizado em 2026-12-28.

## Onde estamos

- Produto definido e aprovado por Marcelo (ver `especificacao.md` e
  `proposta-final.md`).
- Repositório privado `marcelositr/RegistreNaHora`, branch `main`.
- Licença AGPL-3.0 aplicada. Segundo cérebro em `docs/` criado e
  auditado em 2026-12-28, com termos e decisões uniformizados.
- Protótipo descartável "Caderno de Campo" serviu para validar o fluxo;
  **não é o produto** e não deve ser compartilhado (dados pessoais).
- Marco 0 iniciado na branch `fase-02-core`: esqueleto do core C++20
  com domínio inicial (`Endereco`, `NormalizadorDeRua`), ABI C pequena,
  testes Catch2 e presets CMake. Testes locais verdes. GitHub Actions
  foi removido por decisão de Marcelo: nada de CI remota enquanto o
  repositório estiver privado.
- Stack fechada e enxugada: core C++20 + CLI completa, GUI Dart/Flutter
  opcional (Android, Linux e Windows no fechamento), SQLCipher,
  OpenSSL 3.5 LTS e CMake/Ninja; papéis coletor/central/ambos,
  pareamento por QR/código e sincronização somente na rede local.
  Matriz de versões e cortes em `versoes.md`. Proposta profissional
  revisada aprovada, com construção em marcos 0 a 3: provas técnicas,
  produto pessoal utilizável, central/sincronização e fechamento.
  Ver decisões 15 a 20.

## Próximo passo

Fechar a fase 2 com verificação local verde e PR aprovado por Marcelo.
CI remota só depois que o repositório ficar público.
Depois, as provas de SQLCipher/OpenSSL, Flutter/FFI e TLS local.

## Pendências de decisão

- Abrir o repositório e publicar (loja/APK): decisão futura de Marcelo.
- Identidade visual (ícone, cor): definir junto da GUI.
- Relay cego auto-hospedável para sincronização online: evolução
  futura fora da v1, só com revisão jurídica/LGPD.
