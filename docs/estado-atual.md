# Estado atual

Atualizado em 2026-12-29.

## Onde estamos

- Produto definido e aprovado por Marcelo (ver `especificacao.md` e
  `proposta-final.md`). Repositório privado, licença AGPL-3.0.
  Protótipo descartável "Caderno de Campo" validou o fluxo; não é o
  produto e não deve ser compartilhado.
- Stack fechada e enxugada (`versoes.md`): core C++20 + CLI completa,
  GUI Dart/Flutter opcional (Android, Linux e Windows no fechamento),
  SQLCipher e OpenSSL 3.5 LTS compilados do fonte, CMake/Ninja.
  Papéis coletor/central/ambos, pareamento por QR/código e
  sincronização somente na rede local. Sem GitHub Actions enquanto o
  repositório estiver privado; testes locais quem roda é Marcelo.
- **Marco 0 fechado** (resta só a prova Windows do item 3, quando
  houver máquina com Visual Studio):
  - Item 2, core mínimo: PR #1 (`dcd17e9`), 7/7, format/tidy limpos.
  - Item 3, SQLCipher 4.22.0 + OpenSSL 3.5.10 do fonte: PR #2
    (`460f5e7`); Linux 8/8 e Android armeabi-v7a no Galaxy A01 de
    rota (NDK r28c, 15 asserções).
  - Item 4, Flutter chamando o core por FFI: PR #3 (`9eeb217`);
    verde no A01 e no Linux (Gentoo, GTK X+Wayland).
  - Item 5, identidade Ed25519 + canal TLS 1.3 mútuo com impressão
    digital conferida e impostor rejeitado: PR #4 (`dad1004`), 9/9.
- **Marco 1 fechado** (uso real na rota por duas semanas antes do
  marco 2):
  - Item 10, GUI Android: validada por Marcelo no Galaxy A01 em
    2026-12-29, em build release com largeHeap (debug estourava a
    memória ao abrir a câmera: signal 9). Primeiro uso, bloqueio com
    5 tentativas permanentes e código de recuperação, captura com
    GPS e fotos múltiplas, tipos gerenciáveis em Configurações,
    compartilhar em linhas com fotos, tema Material 3 central.
  - Item 6, captura e organização no core: PR #5 (`3722e91`), 17/17.
    Registro, tipos por área, repositório atrás de interface (em
    memória), busca normalizada em lotes, autopreenchimento de rua,
    histórico do endereço, lixeira de 30 dias, anexos com limites e
    texto de compartilhar.
  - Item 7, segurança, fechado na branch `fase-07-seguranca` em
    2026-12-29 (19/19): cofre com chave aleatória embrulhada por
    senha e código de recuperação via Argon2id do OpenSSL
    (19 MiB/t=2/p=1) + AES-256-GCM, troca de senha sem recifrar,
    repositório de registros/anexos/tipos sobre SQLCipher com a
    chave do cofre, anexo cifrado, bloqueio por inatividade
    (5 min padrão) e espera crescente nas tentativas.

## Ambientes de validação

- Chromebook `penguin` (Crostini Debian 13): ambiente descartável do
  projeto; adb só com USB compartilhado pelo ChromeOS e servidor
  como root (conserto definitivo: regra udev + grupo plugdev).
- PC Gentoo `gentoo-btw`: ambiente principal atual, Flutter/JDK 17/
  NDK r28c na home; adb no A01 só por Wi-Fi (controlador USB EHCI
  derruba transferência grande). Celular de rota: Galaxy A01
  (SM-A015M), Android 12, armeabi-v7a.

## Próximo passo

Itens 6 a 9 mergeados na `main` (PRs #5 a #8). CLI `rnh` provada de
ponta a ponta em 2026-12-29: iniciar, novo, buscar e cópia. Próximo
item 10, GUI Android com Material 3; depois uso real na rota.

## Pendências de decisão

- Abrir o repositório e publicar (loja/APK): decisão futura de Marcelo.
- Identidade visual (ícone, cor): definir junto da GUI.
- Relay cego auto-hospedável para sincronização online: evolução
  futura fora da v1, só com revisão jurídica/LGPD.
