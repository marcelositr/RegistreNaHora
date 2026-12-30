# RegistreNaHora — decisões

Software generalizado de captura rápida de ocorrências em campo.
Repositório: marcelositr/RegistreNaHora (privado por enquanto).
Origem: dor real de Marcelo, leiturista no período da manhã — falta de provas e organização.

## Decidido

1. **Plataforma e dados (2026-12-28, corrigido no mesmo dia):** aplicativo instalável localmente no celular — nada de web app nem navegador. Dados só no aparelho, sem conta e sem servidor. Backup/restauração em arquivo cobre troca de celular. (A decisão inicial de PWA foi revogada por Marcelo.)
   - Endereço como Rua + Número em texto livre (ex.: "345 casa 1").
   - Sem exportação de relatório; botão compartilhar (texto + fotos, ex.: grupo do WhatsApp).
   - Protótipo v0.1 "Caderno de Campo" (espaço privado do Muse) serve de teste de fluxo na rota; não é o produto final.

2. **Captura (2026-12-28):** categoria única por ocorrência, configurável, com padrões de fábrica e criação na hora; a ordem das categorias é editável pela pessoa (arrastar/subir/descer), valendo para botões ou dropdown. Revisar no final se categoria continua sendo o melhor nome/modelo.
   - O cadastro é das categorias, NÃO das ruas. Rua é texto livre; depois da primeira entrada, o app autopreenche a partir do histórico, com normalização na comparação (caixa, espaços, acentos, abreviações tipo R./Av.) para não duplicar por maiúscula, abreviação ou espaço duplo. Nada de cadastrar tudo num menu antes de usar: na rua isso é burocrático e faz a pessoa desistir. O sistema aprende com o uso; gerenciar/renomear/juntar é depois, fora da captura.

3. **Organização (2026-12-28):** status pendente/resolvido é opção nas configurações, desligado por padrão — para Marcelo o app é um livro de memória, ele não precisa voltar e resolver nada; quem precisa de pendência ativa. Lista com busca (rua, número, categoria, descrição), filtros por categoria/período/status e histórico do mesmo endereço ao abrir a ocorrência. A lista carrega em lotes conforme rola para baixo (rolagem infinita), mostrando quantos registros foram localizados no total, sem carregar tudo de uma vez — precisa continuar rápido com anos de registros. Miniaturas leves na lista; foto cheia só no detalhe.

4. **Compartilhar/backup (2026-12-28):** compartilhar manda texto pronto (endereço, categoria, data/hora, descrição e link do mapa se tiver GPS) + fotos. Backup em arquivo único (sem nuvem na v1; protegido pela senha do app, ver decisão 6) com registros, categorias e fotos; restaurar mescla sem duplicar (identidade própria por ocorrência) e só substitui tudo com confirmação explícita.

5. **Licença (2026-12-28):** AGPL-3.0, aplicada no repositório por Muçarelo a pedido de Marcelo. Repositório continua privado/fechado por enquanto; abrir é decisão futura dele.

6. **Segurança e primeiro uso (2026-12-28):** senha ao abrir o app, porque o registro pode conter endereço, nome, telefone, foto do imóvel e foto de talão de cobrança com muita informação pessoal. Nome e telefone da pessoa são campos opcionais da ocorrência. Tutorial leve no primeiro uso (poucas telas, dá para pular e rever nas configurações).
   - A senha não pode ser só uma tela: os dados ficam criptografados no aparelho com chave derivada da senha, com bloqueio automático por inatividade e espera crescente após tentativas erradas. Recuperação por código gerado na primeira abertura e guardado pela pessoa; sem senha nem código, os dados não abrem. O arquivo de backup sai protegido pela mesma senha.

7. **Materiais/anexos (2026-12-28):** fotos/prints, vídeo curto e arquivos na v1; áudio fica para depois. Marcelo precisa de poucas fotos, mas o software generalizado precisa atender outras pessoas (vídeo de vazamento, PDF de autorização/auto, foto de entrega). Desenho: anexos por ocorrência com botões Foto, Galeria/Print, Vídeo e Arquivo; foto comprimida de forma legível (talão precisa continuar legível) com miniatura, opção de manter original nas configurações; vídeo curto com limite de duração/tamanho; tudo criptografado no aparelho junto do registro, com tela de espaço usado e aviso antes de encher. Compartilhar e backup incluem os anexos, respeitando limites do destino (ex.: WhatsApp).

## Armazenamento local (desenho técnico)
- App nativo instalado: banco SQLite e arquivos de anexo na área privada do aplicativo — não vão para a galeria nem ficam visíveis para outros apps; só saem pelo compartilhar/backup que a pessoa aciona.
- Banco local com tabelas separadas: ocorrências (metadados), anexos (foto/vídeo/arquivo e miniatura), categorias e configurações/chaves. Anexo é arquivo cifrado buscado sob demanda, não junto da lista.
- Tudo criptografado em repouso (AES-GCM): uma chave-mestra aleatória cifra os dados; a senha e o código de recuperação apenas destrancam essa chave (derivação lenta tipo PBKDF2/Argon2), com apoio do cofre de chaves do sistema (ex.: Android Keystore) e biometria opcional. Trocar a senha não exige recifrar tudo.
- Busca/autopreenchimento acontecem depois de destrancar, com os metadados descriptografados em memória; índice em texto puro no disco vazaria rua/categoria, então não existe.
- Risco honesto: desinstalar o app ou limpar seus dados apaga o banco local. Mitigações: mostrar espaço usado, lembrar do backup e backup criptografado como rede de segurança de verdade.
- **Só Android** (2026-12-28): empresa de trabalho de campo no Brasil não fornece iPhone, ainda mais pelo preço. Sem versão iOS planejada.

## Stack (fechada em 2026-12-28)
- Kotlin nativo + Jetpack Compose (Material 3), um módulo só, sem framework multiplataforma.
- Room sobre SQLite cifrado (SQLCipher) para metadados; anexos como arquivos cifrados AES-GCM na área privada; Android Keystore + biometria opcional; senha/código destrancam a chave-mestra.
- Câmera, galeria, vídeo e arquivos pelos seletores do próprio Android (menos permissão, menos código); GPS pelo LocationManager da plataforma, sem Google Play Services.
- Compartilhar pelo Intent nativo (WhatsApp etc.) com FileProvider; backup em arquivo único cifrado via seletor de arquivos do sistema.
- Sem permissão de internet, sem Firebase, sem analytics, sem anúncio. Dependência só onde paga o próprio peso.
- Android mínimo proposto: 8.0 (API 26), para rodar em aparelho de empresa antigo; testes unitários + testes de tela.

8. **Interface (2026-12-28):** Material Design 3 atual (M3 Expressive onde estável) seguindo a documentação oficial do Android/Compose. Tela de captura limpa: só rua, número, categorias, descrição, anexos e salvar; nome/telefone/GPS em "mais detalhes" expansível. Menu hambúrguer (navigation drawer modal) guarda o resto: registros, categorias, backup/restauração, configurações, tutorial e Sobre (versão, licença AGPL-3.0, privacidade/sem internet, código-fonte). Busca continua visível na lista, porque é uso frequente; o que é raro sai da frente.


9. **Propostas da análise aprovadas (2026-12-28):** bairro opcional aprendido + cidade nas configurações; nome/telefone fora do texto compartilhado por padrão; área de trabalho no primeiro uso gerando categorias iniciais; bloqueio automático configurável (padrão 5 min); lixeira de 30 dias e marca de "editado"; lembrete de backup. Condição de Marcelo: tudo salvo como segundo cérebro em `docs/`, para qualquer AI acessar e não perder o foco.

10. **Nome (2026-12-28):** nome completo **Registre na Hora**; no menu do celular o app aparece como **RNH**, para não ficar grande. A tela Sobre traz o link do repositório.

11. **Widget (2026-12-28):** widget da tela inicial com atalhos Novo registro, Foto rápida e Buscar, sem exibir dado sensível (só contagem do dia). Marcelo acha widget muito útil e sempre esquece de explorar.

12. **Tema (2026-12-28):** claro, escuro e automático (segue o sistema), com escolha manual nas configurações. Desenho pensado para sol a pino: contraste forte no claro e escuro testado em toda tela. Marcelo usa tema claro porque o app de coleta dele quebra no escuro; aqui isso é defeito inaceitável.

13. **Pós-quântico (2026-12-28):** sem chave pública no app, AES-256 explícito em banco, anexos e backup; foco na força da senha/código de recuperação. ML-KEM só se um dia houver sincronização ou envio cifrado entre pessoas. Formatos versionados para evoluir sem quebrar dados antigos.

14. **Padrões de código (2026-12-28):** Clean Code e POO (Robert C. Martin) do início ao fim, código bem comentado no sentido de `docs/padroes-de-codigo.md`: comentário explica porquê, não narra o óbvio. É critério de avaliação de Marcelo sobre o trabalho das AIs no projeto.

15. **Stack revisada: core + CLI, GUI opcional (2026-12-28):** Marcelo reabriu a stack por manutenção própria e eventual parceria com empresa. Fechado: core `librnh` em **C++20** com interface C estável, **CLI `rnh` completa** (o produto funciona sem GUI), GUI **Dart/Flutter** para Android e Linux como cliente do core, e **carga pela rede local** para o PC (receptor é a própria CLI; escopo ampliado nas decisões 16 e 17). Substitui a stack antiga registrada na decisão de tecnologia (Kotlin puro). C11 descartado pelo custo manual; Rust, pela manutenção por terceiros. "Sem internet" vira "sem nuvem; rede só local e só na carga acionada pela pessoa".

16. **Somente rede local, sem online (2026-12-28):** Marcelo avaliou sincronização via web e decidiu contra. Sincronização só na rede local (ou VPN da própria pessoa/empresa por cima dela), com pareamento por QR/código, papéis coletor/central/ambos escolhidos no primeiro uso e permissão por aparelho pareado. Motivo: sem servidor não há custo, operador, metadado vazando nem obrigação de nuvem na LGPD. Relay cego auto-hospedável fica como evolução futura possível, fora da v1.

17. **Termos de tela aprovados (2026-12-28):** Registro, Tipo, Fotos e arquivos, Cópia de segurança e Pendente/Resolvido. Marcelo aprovou corrigir e uniformizar o repositório inteiro após auditoria; sincronização local com central de vários coletores faz parte da v1, online/nuvem continua fora.

18. **Windows como alvo final (2026-12-28):** Android e Linux vêm primeiro, mas o produto fecha também com Windows, principalmente como central em PC de empresa interessada em testar. Não é porte improvisado no fim: core portável sem API só POSIX ou só Windows, interfaces de plataforma na borda, UTF-8 nas fronteiras, CMake/CI compilando e testando em Linux e Windows desde a fase 2, mesma GUI Flutter e CLI `rnh` no Windows, instalador/MSIX assinado na release. Alvo inicial Windows 10/11 64 bits, a confirmar nas máquinas da empresa antes da release.

19. **Enxugamento de tecnologias e matriz de versões (2026-12-28):** Marcelo apontou que havia tecnologia sem necessidade — o exemplo foi “C11 na interface pública” — e mandou checar tudo três vezes com documentação oficial atualizada antes de começar. Fechado em `docs/versoes.md`: produto com C++20 no core/CLI, Dart/Flutter só na GUI, SQLCipher, OpenSSL 3.5 LTS para toda a criptografia e CMake/Ninja. A fronteira pública é ABI C implementada em C++20, sem código C; sincronização usa TLS 1.3 com autenticação mútua em vez de protocolo de sessão próprio; Argon2id vem do OpenSSL; SQLCipher será compilado do fonte no core com OpenSSL nas três plataformas, sem AAR/Room/AndroidX SQLite; sem gerenciador de pacotes C++, ORM, Boost ou bibliotecas de JSON/log/UUID/compressão; Cppcheck fora do portão da CI; sem Doxygen/KDoc. Versões fixadas por fase e regra de atualização estão em `docs/versoes.md`.

20. **Proposta profissional revisada e marcos de construção (2026-12-28):** Marcelo pediu análise completa em papel de software house/big tech antes de iniciar e aprovou a proposta registrada em `docs/proposta-final.md`. O escopo final não muda; muda a ordem, para não construir tudo de uma vez: marco 0 com provas técnicas (core/CI, SQLCipher do fonte com OpenSSL nas três plataformas, Flutter chamando o core por FFI e pareamento TLS local), marco 1 com produto pessoal utilizável na rota (captura, foto/print, segurança, cópia/restauração, CLI e GUI Android), marco 2 com central e sincronização local de vários coletores e marco 3 com Windows, vídeo/arquivos, widget, biometria, endurecimento e release. Dado real só depois de segurança e cópia/restauração testadas. Uma branch ativa por fase, `main` apresentável e merge aprovado por Marcelo.

21. **Sem GitHub Actions enquanto o repositório estiver privado (2026-12-28):** Marcelo mandou cancelar completamente a CI remota neste projeto. O repositório é privado, ele não coloca dinheiro nesta conta e o workflow não funciona sem isso. Verificação é local até o repositório ficar público; só então, quando Marcelo lembrar/autorizar, GitHub Actions entra. Isso substitui as referências anteriores a CI remota desde a fase 2.

22. **Pareamento por descoberta + código de 6 dígitos (2026-12-29):** Marcelo rejeitou digitar a impressão digital de 64 caracteres na mão ("tem que ser um jeito mais simples") e escolheu, entre QR e código, a descoberta na rede local com código de confirmação estilo Bluetooth: o celular busca a central (broadcast UDP), toca nela, os dois aparelhos mostram o mesmo código de 6 dígitos derivado das impressões digitais e de nonces da conversa, e a pessoa confirma nos dois lados. Sem digitar endereço nem impressão; sincronizar também acha a central pareada sozinho. QR continua possível como evolução, sem dependência nova por enquanto.

23. **Identidade visual azul e ícone Papirus (2026-12-29):** Marcelo escolheu o tema azul do ícone (`#086CD6` como semente do Material 3, widget azul) entre quatro propostas. O ícone é o `standard-notes` do Papirus Icon Theme (GPL-3.0), escolhido por ele sabendo a origem; crédito na tela Sobre e fonte em `app/icone.svg`. Ícone próprio fica para depois, com o tempo — alternativas originais (prancheta, caderno com relógio, pin) já desenhadas se ele quiser trocar.

24. **Release assinada e versão 0.9.0 (2026-12-30):** Marcelo aprovou preparar a primeira release assinada como 0.9.0+1 (ainda falta endurecimento e uso real na rota antes de chamar de 1.0.0). A chave de assinatura é gerada e guardada por Marcelo fora da árvore do repositório: o `key.properties` real e o `.jks` ficam em diretório privado, no projeto só há um link simbólico `app/android/key.properties` ignorado pelo Git, e o backup vai para dois lugares fora do PC de build; sem `key.properties`, o build de release falha com mensagem clara em vez de assinar com a chave debug. O core Android da release é compilado no preset `android-release` (Release, armeabi-v7a), não no `android-debug`, e o APK é restrito a `armeabi-v7a` (`abiFilters`) enquanto o core não tiver outras ABIs, para não instalar onde a `librnh.so` não existe. Restaurar cópia escolhe o arquivo `.rnh` pelo seletor do sistema (a pasta privada do app some ao desinstalar/trocar de aparelho) e abre com a senha do cofre atual, então aparelho novo cria o cofre com a mesma senha da cópia. Perder a chave significa não conseguir mais atualizar o app instalado sem desinstalar. A troca da assinatura debug para a de release impede instalar por cima no A01, como confirmado em 2026-12-30 (`INSTALL_FAILED_UPDATE_INCOMPATIBLE`); Marcelo optou por desinstalar o app antigo com os dados dele, instalar o 0.9.0 assinado, criar o cofre e testar captura/reabertura no A01, aprovado.
