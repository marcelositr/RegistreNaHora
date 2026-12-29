# Arquitetura

## Stack (fechada em 2026-12-28; revisada no mesmo dia)

O produto é o **core + CLI**; a GUI é um cliente opcional dele.

- **`librnh`** — core em **C++20** (POO, Clean Code, ver
  `padroes-de-codigo.md`): regras, normalização de rua, busca,
  criptografia, cópia de segurança e carga. Sem tela, sem Android.
  Expõe ABI C fina e estável: header compatível com C, funções
  `extern "C"` implementadas em C++20, handle opaco e erro explícito.
  Não há código C no projeto; exceção nunca atravessa essa fronteira.
- **`rnh`** — CLI completa sobre o core: tudo que o app faz, no terminal
  (`novo`, `buscar`, `listar`, `mostrar`, `tipos`, `copia`, `carga`).
  O receptor do PC é a própria CLI (`rnh carga receber`).
- **GUI Dart/Flutter** — Android, Linux e Windows com o mesmo código,
  Material 3, chamando o core via FFI. Nenhuma regra de negócio na tela.
  O que é só de uma plataforma (widget/compartilhar/câmera no Android,
  DPAPI/Windows Hello e instalador no Windows) fica numa parte nativa
  pequena do app.
- SQLite cifrado (SQLCipher compilado do fonte no core) e fotos e
  arquivos como arquivos cifrados AES-256-GCM na área privada;
  OpenSSL 3.5 LTS é o único provedor criptográfico. Biometria
  opcional destranca a chave no aparelho.
- Sem conta, sem nuvem, sem analytics ou anúncio. Rede só local e só
  quando a pessoa aciona a sincronização (Android exige permissão de
  rede mesmo para rede local).
- Android mínimo 8.0 (API 26). Alvo desktop inicial: Linux e
  Windows 10/11 64 bits. Testes do core em Linux e Windows localmente desde
  a fase 2, sem depender de celular.

Motivo da revisão: manutenção por Marcelo e por eventual empresa
parceira. C++20 é língua dele e de qualquer empresa; core independente
de tela sobrevive a troca de GUI. C11 foi descartado pelo custo manual
de memória/string/erro; Rust, pela manutenção por terceiros no Brasil.

## Plataformas: Android e Linux primeiro, Windows no fechamento

Windows não é improviso de última hora: é alvo final do produto,
principalmente como central em PC de empresa. Android e Linux vêm
primeiro na construção; o pacote Windows fecha o ciclo. Para não pagar
porte caro no fim, desde a fase 2:

- Core sem API só POSIX/Linux e sem API só Windows. Sistema de arquivos,
  relógio, aleatoriedade, rede/sockets, armazenamento seguro/biometria e
  abrir/compartilhar arquivos ficam atrás de interfaces próprias, com
  implementação por plataforma na borda.
- UTF-8 nas fronteiras do core; conversão para UTF-16 do Windows só na
  borda. Caminhos com `std::filesystem`; testes com acento, espaço e
  quebra de linha CRLF.
- CMake com presets por plataforma e verificação local compilando e testando o core em
  Linux e Windows (GCC/Clang e MSVC), com avisos tratados como erro.
- Mesma GUI Flutter em Android, Linux e Windows; CLI `rnh` também no
  Windows, inclusive como central/receptor.
- No Windows, a central mostra QR/código para parear, documenta o aviso
  do firewall para rede local e sai em um pacote assinado (MSIX ou
  instalador, decidido na release).
  DPAPI/Windows Hello são o equivalente opcional de cofre/biometria.
- Alvo inicial Windows 10/11 64 bits; confirmar as máquinas da empresa
  interessada antes da release Windows.

## Carga pela rede local

Pareamento simples, ideia de Marcelo: o pacote desktop (Linux ou
Windows) mostra um **QR
code na tela** e a pessoa escaneia com o celular. O QR não carrega
dado pessoal; carrega endereço/porta na rede local, impressão digital
da chave pública do PC, código de pareamento de uso único com validade
curta e versão do protocolo. O celular conecta, os dois lados trocam
chaves e confirmam um código curto na tela; a partir daí ficam
pareados e sincronizam sem escanear de novo. Revogar um aparelho
pareado é um toque, dos dois lados.

A **carga** é o pacote cifrado com os registros do período, hash de
integridade e identidade própria. O PC confirma o recebimento e o app
marca os registros como enviados. Sincronização é incremental: manifesto
com id e hash de cada registro, só viaja o que mudou, em pedaços
retomáveis e sem duplicar. Edição dos dois lados gera conflito
explícito para a pessoa decidir, nunca sobrescrita silenciosa;
exclusão viaja como marca de lixeira, não como sumiço. O receptor usa
o mesmo core, então o formato nunca diverge entre celular e PC.

## Dados

Tabelas separadas: registros (metadados e origem), fotos e arquivos
(arquivo cifrado + miniatura), tipos, aparelhos pareados,
configurações/chaves. Foto/arquivo é lido sob demanda,
nunca junto da lista. Lista carrega em lotes com total localizado.

Registro: id próprio (UUID), autor e aparelho de origem, rua, número,
bairro opcional, tipo único, descrição, nome/telefone opcionais,
data/hora de criação imutável, edição com autor/data, GPS opcional,
pendente/resolvido opcional, fotos e arquivos, lixeira (30 dias).

## Papéis: coletor, central ou ambos

Papel é escolha da pessoa, não do tipo de aparelho. No primeiro uso o
RNH pergunta, em linguagem simples, e dá para mudar depois:

- **Coletor** — captura na rua e envia para uma central pareada.
- **Central** — recebe de vários coletores e guarda tudo num lugar só.
- **Ambos** — coleta e também recebe (caso de quem usa o próprio PC e
  celular de forma independente e sincroniza entre eles).

Cada instalação tem identidade própria: nome da pessoa/aparelho dado
por ela e id gerado pelo sistema, sem cadastro em servidor. Todo
registro carrega quem criou e em qual aparelho nasceu. Na central, os
dados de cada coletor ficam separados por origem: dá para buscar em
tudo ou filtrar por pessoa, sem misturar autoria. Quatro leituristas
enviando no fim do dia para o PC da central é o caso de uso desenhado.

Pareamento é simétrico: quem mostra o QR e quem escaneia é só
conveniência. PC sem câmera mostra QR para o celular escanear; celular
como central mostra QR para outro celular, e PC que coletou pareia
digitando o código curto ou escaneando com webcam. Depois de pareado,
a direção do fluxo é permissão configurável por aparelho pareado:
só enviar, só receber ou sincronizar nos dois sentidos. Central em
celular funciona, mas PC é o recomendado por espaço, bateria e ficar
ligado na rede local.

## Chaves: quem tem o quê

Três chaves diferentes, sem misturar os papéis:

1. **Chave do cofre** (simétrica, aleatória): cifra banco e fotos e arquivos
   daquele aparelho. Nunca viaja em claro e nunca é compartilhada.
   Senha (Argon2id) e código de recuperação apenas destrancam uma
   cópia embrulhada dela; biometria idem, via cofre do sistema.
2. **Identidade do aparelho** (par de chaves assimétrico): a privada
   fica guardada cifrada pela chave do cofre; a pública é compartilhada
   no pareamento. Serve para provar "sou o PC/celular que você pareou"
   e assinar o que envia.
3. **Sessão TLS 1.3** (efêmera, por sincronização): autenticação
   mútua com certificado autoassinado de cada aparelho, impressão
   digital conferida no pareamento. O OpenSSL negocia a sessão e
   cifra o tráfego da rede local; nada de protocolo de sessão próprio.
   Gravar o tráfego hoje não abre a sessão de amanhã.

No pareamento, o QR leva a impressão digital da chave pública do PC;
o celular só aceita falar com quem provar ter a privada correspondente.
Cada aparelho mantém seu próprio cofre: registro que sincroniza é
decifrado na sessão e recifrado com a chave do cofre de destino.
Revogar um aparelho apaga a pública dele da lista de confiança; o que
ele já recebeu continua lá, e isso é dito à pessoa sem letra miúda.
Troca de chave híbrida com ML-KEM entra como evolução versionada do
protocolo, sem quebrar pareamentos antigos.

## Segurança

Chave do cofre aleatória cifra banco e fotos e arquivos. A senha passa
por Argon2id (implementação do OpenSSL) e destranca uma cópia
embrulhada dessa chave; o SQLCipher recebe a chave bruta já
destrancada, sem derivar da senha por conta própria. Código de recuperação destranca outra cópia embrulhada.
Trocar a senha não recifra tudo. Bloqueio automático configurável
(padrão 5 min), espera crescente após erros, conteúdo escondido nos
apps recentes.

## Cópia de segurança

Arquivo único cifrado com a senha do app: registros, tipos,
configurações e fotos e arquivos. Restaurar mescla sem duplicar pelo id da
registro; substituir tudo só com confirmação explícita. Lembrete
gentil quando acumular registro sem cópia de segurança.

## Pós-quântico

Banco, fotos e arquivos, cópia de segurança e carga usam criptografia
simétrica **AES-256**, que segue
aprovado nas suítes pós-quânticas (CNSA 2.0 mantém AES-256 e troca
RSA/curvas por ML-KEM/ML-DSA). Computador quântico ameaça RSA/ECDH/ECDSA;
contra AES-256, o ganho conhecido apenas reduz a margem, sem quebrar.
O elo fraco real é a senha: derivação lenta e forte, código de recuperação
com entropia alta e espera crescente após erros.
A sincronização local já usa identidade assimétrica e troca de sessão;
por isso o protocolo nasce versionado e a troca híbrida com ML-KEM
(FIPS 203) entra como evolução planejada, sem quebrar pareamentos
antigos. Até lá, o risco quântico relevante é gravar tráfego local hoje
para decifrar no futuro, mitigado por sessão efêmera e rede local.
Formatos de banco, cópia e carga são versionados (agilidade
criptográfica).
