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
- Ainda **não há código do produto**.
- Stack fechada: core C++20 + CLI completa, GUI Dart/Flutter opcional
  (Android, Linux e Windows no fechamento), papéis
  coletor/central/ambos, pareamento por QR/código e sincronização
  somente na rede local. Ver decisões 15 a 18.

## Próximo passo

Fase 2 do plano: core C++20 (`librnh`) portável, com domínio,
interface C, testes e CI em Linux e Windows. CLI completa em seguida;
GUI Flutter depois.

## Pendências de decisão

- Abrir o repositório e publicar (loja/APK): decisão futura de Marcelo.
- Identidade visual (ícone, cor): definir junto da GUI.
- Relay cego auto-hospedável para sincronização online: evolução
  futura fora da v1, só com revisão jurídica/LGPD.
