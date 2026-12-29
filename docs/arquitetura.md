# Arquitetura

## Stack (fechada em 2026-12-28; revisada no mesmo dia)

O produto é o **core + CLI**; a GUI é um cliente opcional dele.

- **`librnh`** — core em **C++20** (POO, Clean Code, ver
  `padroes-de-codigo.md`): regras, normalização de rua, busca,
  criptografia, cópia de segurança e carga. Sem tela, sem Android.
  Expõe interface C fina e estável (`rnh_criar_registro`, `rnh_buscar`,
  `rnh_gerar_carga`...); exceção nunca atravessa essa fronteira.
- **`rnh`** — CLI completa sobre o core: tudo que o app faz, no terminal
  (`novo`, `buscar`, `listar`, `mostrar`, `tipos`, `copia`, `carga`).
  O receptor do PC é a própria CLI (`rnh carga receber`).
- **GUI Dart/Flutter** — Android e Linux com o mesmo código, Material 3,
  chamando o core via FFI. Nenhuma regra de negócio na tela. O que é só
  do Android (widget, compartilhar, câmera, biometria) fica numa parte
  nativa pequena do app.
- SQLite cifrado (SQLCipher) e anexos como arquivos cifrados AES-256-GCM
  na área privada; biometria opcional destranca a chave no aparelho.
- Sem conta, sem nuvem, sem analytics ou anúncio. Rede só local e só
  quando a pessoa aciona o envio de carga (Android exige permissão de
  rede mesmo para rede local).
- Android mínimo 8.0 (API 26). Testes do core no Linux, sem celular.

Motivo da revisão: manutenção por Marcelo e por eventual empresa
parceira. C++20 é língua dele e de qualquer empresa; core independente
de tela sobrevive a troca de GUI. C11 foi descartado pelo custo manual
de memória/string/erro; Rust, pela manutenção por terceiros no Brasil.

## Carga pela rede local

Pareamento simples, ideia de Marcelo: o pacote Linux mostra um **QR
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

Tabelas separadas: ocorrências (metadados), anexos (arquivo cifrado +
miniatura), categorias, configurações/chaves. Anexo é lido sob demanda,
nunca junto da lista. Lista carrega em lotes com total localizado.

Ocorrência: id próprio (UUID), rua, número, bairro opcional, categoria
única, descrição, nome/telefone opcionais, data/hora de criação imutável,
data de edição, GPS opcional, status opcional, anexos, lixeira (30 dias).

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

1. **Chave do cofre** (simétrica, aleatória): cifra banco e anexos
   daquele aparelho. Nunca viaja em claro e nunca é compartilhada.
   Senha (Argon2id) e código de recuperação apenas destrancam uma
   cópia embrulhada dela; biometria idem, via cofre do sistema.
2. **Identidade do aparelho** (par de chaves assimétrico): a privada
   fica guardada cifrada pela chave do cofre; a pública é compartilhada
   no pareamento. Serve para provar "sou o PC/celular que você pareou"
   e assinar o que envia.
3. **Chave de sessão** (efêmera, por sincronização): nasce de troca
   Diffie-Hellman autenticada pelas identidades (padrão Noise), cifra
   o tráfego da rede local e morre no fim da sessão. Gravar o tráfego
   hoje não abre a sessão de amanhã.

No pareamento, o QR leva a impressão digital da chave pública do PC;
o celular só aceita falar com quem provar ter a privada correspondente.
Cada aparelho mantém seu próprio cofre: registro que sincroniza é
decifrado na sessão e recifrado com a chave do cofre de destino.
Revogar um aparelho apaga a pública dele da lista de confiança; o que
ele já recebeu continua lá, e isso é dito à pessoa sem letra miúda.
Troca de chave híbrida com ML-KEM entra como evolução versionada do
protocolo, sem quebrar pareamentos antigos.

## Segurança

Chave-mestra aleatória cifra banco e anexos. Senha e código de recuperação
apenas destrancam a chave (derivação lenta), então trocar a senha não
recifra tudo. Bloqueio automático configurável (padrão 5 min), espera
crescente após erros, conteúdo escondido nos apps recentes.

## Backup

Arquivo único cifrado com a senha do app: registros, categorias,
configurações e anexos. Restaurar mescla sem duplicar pelo id da
ocorrência; substituir tudo só com confirmação explícita. Lembrete
gentil quando acumular registro sem backup.

## Pós-quântico

Banco, anexos, backup e carga usam criptografia simétrica (sem conta,
sem servidor): banco, anexos e backup são cifrados com **AES-256**, que segue
aprovado nas suítes pós-quânticas (CNSA 2.0 mantém AES-256 e troca
RSA/curvas por ML-KEM/ML-DSA). Computador quântico ameaça RSA/ECDH/ECDSA;
contra AES-256, o ganho conhecido apenas reduz a margem, sem quebrar.
O elo fraco real é a senha: derivação lenta e forte, código de recuperação
com entropia alta e espera crescente após erros.
Se um dia houver sincronização ou envio cifrado para outra pessoa, aí sim
entra troca de chave pós-quântica (ML-KEM, FIPS 203), de preferência híbrida.
Formato de backup e do banco são versionados para permitir essa evolução
sem quebrar dados antigos (agilidade criptográfica).
