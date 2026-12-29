# RNH — proposta profissional revisada

Avaliação pedida por Marcelo em 2026-12-28, depois do enxugamento de
tecnologias e da matriz de versões. Papo reto de software house: o que
está certo, o que está grande demais, onde quebra e em que ordem
construir para virar produto, não só projeto bonito no papel.

## Veredito

**Aprovar e construir, com três condições.**

1. Cortar a v1 em marcos utilizáveis. O escopo fechado é bom como
   destino, mas grande demais como primeira entrega: core, CLI,
   segurança, Android, Linux, Windows, central com vários coletores,
   vídeo, arquivos, widget e sincronização bidirecional. Quem tenta
   entregar tudo junto descobre tarde demais se a captura presta.
2. Provar as peças arriscadas antes de apostar nelas: SQLCipher do
   fonte com OpenSSL no Android, Flutter chamando o core por FFI,
   câmera/compartilhar no aparelho real e pareamento TLS na rede local.
3. Dado real só depois de segurança, cópia de segurança e restauração
   testadas. Antes disso, dado de mentira.

O produto está certo porque nasceu de dor real. O risco não é falta de
funcionalidade; é demorar para ter algo na mão na rota.

## Produto

**Posicionamento:** livro de memória cifrado de quem trabalha na rua.
Captura em segundos sem cadastrar nada antes, acha em segundos,
compartilha em dois toques. Sem conta, sem nuvem, sem servidor.

**Usuário inicial:** Marcelo, na rota, com aparelho fraco, sol na tela
e pressa. Se funcionar para ele sem atrapalhar, generaliza para
leiturista, entregador, técnico, fiscal e vistoriador.

**Não é:** sistema da empresa, relatório formal, rede social, nuvem,
plataforma de formulários. Cada “não” protege velocidade, privacidade
e manutenção.

**Métrica de sucesso da primeira versão utilizável:**

- registrar ocorrência simples em menos de 30 segundos;
- achar registro antigo em menos de 10 segundos;
- compartilhar em 2 toques a partir do registro aberto;
- abrir e estar pronto em menos de 2 segundos após destrancar;
- zero perda de registro em teste de cópia/restauração;
- Marcelo usar na rota por duas semanas sem voltar ao Keep/Simplenote
  para o que o RNH cobre.

Sem telemetria: medição é teste de campo e relato do usuário, não
analytics escondido.

## Escopo em marcos

### Marco 0 — provas técnicas

Objetivo: matar incerteza antes de construir em cima dela.

- Core mínimo compilando e testando localmente.
- SQLCipher do fonte com OpenSSL compilando para Android, Linux e
  Windows; banco cifrado abre com chave bruta e rejeita chave errada.
- Flutter chamando uma função do core por FFI em Android e Linux.
- Pareamento TLS 1.3 mútuo entre dois processos na rede local, com
  impressão digital conferida.

Aceite: as quatro provas verdes. Se uma falhar, muda o desenho agora,
não depois de meses.

### Marco 1 — produto pessoal utilizável

Objetivo: Marcelo usar de verdade na rota.

- Core com registro, tipo, rua com autopreenchimento normalizado,
  número livre, descrição, nome/telefone/bairro opcionais, foto/print.
- Senha com Argon2id, código de recuperação, banco e fotos cifrados,
  bloqueio automático.
- Busca, lista em lotes, detalhe, histórico do endereço, lixeira.
- Compartilhar texto + fotos, nome/telefone fora por padrão.
- Cópia de segurança cifrada e restauração sem duplicar.
- GUI Android com tema claro para sol, escuro e automático; tutorial
  leve; menu hambúrguer; tela Sobre.
- CLI com novo, buscar, listar, mostrar, tipos e cópia.

Fora deste marco: central, sincronização, vídeo, arquivo genérico,
widget, GUI Windows. Não porque sejam ruins; porque não provam a dor
principal.

### Marco 2 — central e sincronização local

- Papéis coletor, central e ambos.
- Pareamento por QR/código, permissão por aparelho, revogação.
- Sincronização incremental, retomável, sem duplicar, conflito
  explícito e exclusão como marca de lixeira.
- Central recebendo de vários coletores, separada por origem/autoria.
- GUI Linux e CLI como central.

### Marco 3 — fechamento de produto

- GUI e CLI Windows, um pacote assinado, aviso de firewall documentado.
- Vídeo curto e arquivos, widget, biometria.
- Endurecimento: fuzzing, sanitizers, SBOM, acessibilidade,
  desempenho em aparelho fraco, rota real com mais usuários.
- Release assinada, changelog, hash do artefato e decisão de abrir o
  repositório/publicar.

Isso não apaga o escopo fechado; coloca o escopo em ordem de risco.
Sincronização continua no produto, mas depois de a captura provar
valor. Empresa nenhuma compra central bonita se o coletor atrapalha
na rua.

## Arquitetura

```text
core/  librnh em C++20: domínio, dados, segurança, cópia, sincronização
cli/   rnh: cliente completo no terminal e central sem GUI
app/   GUI Dart/Flutter: Android, Linux e Windows, sem regra de negócio
docs/  segundo cérebro: decisões, especificação, versões, plano
```

Stack enxuta fechada em `docs/versoes.md`: C++20, Dart/Flutter só na
GUI, SQLCipher, OpenSSL 3.5 LTS e CMake/Ninja. ABI C pequena
implementada em C++20; nenhum código C, nenhum protocolo de sessão
próprio, nenhuma biblioteca separada de Argon2.

Regras de arquitetura:

- Domínio não conhece Android, Flutter, banco nem rede.
- Banco, arquivos, relógio, aleatoriedade, rede e cofre do sistema
  ficam atrás de interfaces próprias, com implementação na borda.
- GUI chama o core; CLI chama o mesmo core. Regra duplicada na tela é
  defeito.
- Formato de banco, cópia, carga e protocolo têm versão própria.
- Dependência nova só com motivo escrito, licença compatível, versão
  exata e hash.

## Dados

Registro com identidade própria, autor e aparelho de origem, data/hora
de criação imutável, revisão, marca de editado e estado de lixeira.
Foto e arquivo fora do banco, cifrados em pedaços com AES-256-GCM,
hash de integridade e miniatura leve para lista.

Busca e autopreenchimento acontecem depois de destrancar. Nada de
índice em texto puro no disco vazando rua, tipo ou nome.

Restaurar mescla por identidade e revisão, sem duplicar. Substituir
tudo só com confirmação explícita. Excluir é lixeira por 30 dias;
apagar de vez é ação separada e confirmada.

## Segurança

Ativos: endereço, nome, telefone, foto de imóvel, talão de cobrança,
autorização e histórico de trabalho. Adversários realistas: quem pega
o celular, manutenção do aparelho, outro app, rede local hostil,
cópia vazada e aparelho pareado revogado.

Defesa:

- Chave do cofre aleatória por aparelho cifra banco e fotos/arquivos.
- Senha passa por Argon2id do OpenSSL e destranca cópia embrulhada da
  chave; código de recuperação destranca outra cópia.
- SQLCipher recebe a chave bruta já destrancada.
- Bloqueio automático configurável, espera crescente após erros,
  conteúdo escondido nos apps recentes.
- Nome/telefone fora do compartilhar por padrão; widget sem dado
  sensível; log local sem dado pessoal e apagável.
- Pareamento confere impressão digital do certificado; sincronização
  usa TLS 1.3 com autenticação mútua; revogar remove a confiança.
- Sem senha e sem código de recuperação, não abre. Isso é dito no
  primeiro uso, sem letra miúda.

Ataque antes do usuário: testes negativos de senha errada, arquivo
adulterado, cópia forjada, carga repetida, disco cheio, relógio
errado, foto gigante e restauração duplicada. Fuzzing de cópia, carga
e ABI C no endurecimento. Sanitizers e análise estática no core.

Pós-quântico: AES-256 segue aprovado; o risco está em troca de chave
e assinatura. Protocolo versionado permite evolução híbrida com
ML-KEM sem quebrar pareamento antigo. Não entra agora por moda.

## Rede local

Sem servidor, sem nuvem e sem conta. QR/código carrega endereço local,
impressão digital do certificado, código de uso único com validade
curta e versão do protocolo. Nunca carrega dado pessoal.

Engenharia de rede que precisa estar no desenho:

- funcionar com IP manual quando descoberta falhar;
- lidar com firewall do Windows e isolamento de cliente no Wi-Fi,
  dizendo o problema em português simples;
- IPv4 e IPv6 sem presumir a rede da empresa;
- manifesto incremental com id, revisão e hash; só viaja o que mudou;
- envio em pedaços retomáveis, confirmação de recebimento e
  idempotência: repetir não duplica;
- conflito de edição dos dois lados aparece para a pessoa decidir;
- relógio errado não apaga nem sobrescreve registro;
- permissão por aparelho: só enviar, só receber ou ambos;
- revogação imediata para sessões futuras, sem prometer apagar o que
  o outro aparelho já recebeu.

Online continua fora da v1. Relay cego auto-hospedável é evolução
futura com revisão jurídica/LGPD, não atalho escondido.

## Engenharia e qualidade

- Uma branch ativa por fase, `main` sempre apresentável, PR com
  verificação local verde e merge aprovado por Marcelo.
- Testes de domínio rápidos, integração com banco/arquivos reais e
  teste de tela só nos fluxos críticos: captura, bloqueio,
  compartilhar e restauração.
- Formatação, clang-tidy, sanitizers e testes locais. GitHub Actions
  só depois que o repositório ficar público, por decisão de Marcelo.
- Versões fixadas em `docs/versoes.md`; atualização em mudança
  própria, uma peça por vez. Segurança fura a fila.
- Migração de banco e formato testada a partir de cada versão
  suportada. Build reprodutível com hash na release.
- Erro em português simples, dizendo o que fazer. Falha calada é
  defeito.
- Acessibilidade como aceite: contraste, alvo de toque, fonte do
  sistema, leitor de tela e uso com uma mão.

## Produto e acabamento

Tema claro pensado para sol a pino, escuro testado tela a tela e
automático seguindo o sistema. Captura limpa; o raro mora no menu
hambúrguer. Tipos iniciais enxutos por área de trabalho, rua que
aprende do histórico e número livre como “345 casa 1”.

Identidade: Registre na Hora, RNH no celular, “Viu, registrou,
provou.” Ícone, cor e tela Sobre fecham junto da GUI. Demonstração de
empresa em dois minutos: capturar, achar, compartilhar, restaurar a
cópia e, no marco da central, sincronizar com o PC.

## Riscos principais

| Risco | Resposta |
|---|---|
| Escopo grande atrasa uso real | Marcos utilizáveis; captura antes da central |
| SQLCipher/OpenSSL no Android complica | Prova técnica no marco 0 |
| Flutter muda rápido | GUI descartável; core e CLI são o produto |
| C++ cobra disciplina de memória | RAII, fronteira fina, sanitizers, análise estática |
| Senha e código perdidos | Aviso claro e confirmação de guarda no primeiro uso |
| Rede da empresa bloqueia sincronização | IP manual, diagnóstico simples, cópia em arquivo continua existindo |
| Empresa quer produto fechado | AGPL-3.0 protege autoria; parceria é negociação consciente |
| Concorrente genérico já existe | Diferencial é encaixe na rua, privacidade e acabamento |

## Decisão pedida

Aprovar esta ordem de marcos como proposta de construção, sem apagar
o escopo final já fechado. Se aprovar, ela substitui a proposta final
anterior no repositório e o plano de ação passa a seguir os marcos
0 a 3. Depois disso, começa a fase 2 na branch `fase-02-core`.
