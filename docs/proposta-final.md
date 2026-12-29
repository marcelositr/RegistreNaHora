# Proposta final do RNH

Documento de avaliação pedido por Marcelo em 2026-12-28: revisar tudo o
que foi discutido, descartar o que estiver errado ou torto e apresentar
a proposta de produto profissional — bonito, confiável, seguro,
reprodutível e bem acabado, mesmo sendo uma aplicação simples.

## 1. O problema, sem enfeite

Quem trabalha na rua (leiturista, entregador, técnico, fiscal,
vistoriador) vê coisas que depois precisa provar e achar rápido.
Hoje isso vive em gambiarra: Google Keep, Simplenote, galeria do
celular e memória. Não há endereço estruturado, não há busca por rua,
não há privacidade e compartilhar exige explicar tudo de novo.

O RNH é o **livro de memória cifrado de quem trabalha na rua**:
captura em segundos sem cadastrar nada antes, acha em segundos,
compartilha em dois toques, dado só no aparelho, sem conta e sem nuvem.

Não é sistema da empresa, não é relatório formal, não é rede social.
Cada "não" protege velocidade, privacidade e manutenção.

## 2. O que foi descartado na revisão

- **PWA/web:** descartado. Produto é app instalável; navegador não
  entrega câmera, widget, biometria e arquivo com a mesma confiança.
- **Kotlin puro:** descartado por manutenção. Core em C++20 é língua do
  autor e de qualquer empresa parceira; GUI é cliente substituível.
- **"Sem permissão de internet" absoluto:** corrigido. Android exige
  permissão de rede até para rede local. A promessa honesta é: **sem
  conta, sem nuvem, rede só local e só na carga acionada pela pessoa**.
- **Tipo como termo de tela:** substituído por **Tipo** (proposta
  aguardando aprovação final de Marcelo), junto de Registro, Fotos e
  arquivos, Cópia de segurança e Pendente/Resolvido.
- **Construir tudo de uma vez:** descartado. Fatias verticais testáveis,
  dado real só depois de segurança e cópia de segurança existirem.
- **Criptografia pós-quântica agora:** descartado sem perda. O desenho
  é simétrico (AES-256), que segue aprovado; ML-KEM só entra se um dia
  houver troca de chave com outra pessoa. Formatos versionados desde já.

## 3. Arquitetura

```text
core/    librnh em C++20: domínio, dados, segurança, carga.
         Interface C fina e estável; exceção nunca atravessa a fronteira.
cli/     rnh: cliente completo no terminal. O produto funciona sem GUI.
         O receptor de carga no PC é a própria CLI.
app/     GUI Dart/Flutter (Android, Linux e Windows), Material 3.
         Nenhuma regra de negócio na tela.
docs/    segundo cérebro: decisões, especificação, padrões, plano.
```

- Domínio em POO de verdade: `Registro`, `Endereco`, `TipoDeRegistro`,
  `Carga` com comportamento e invariante, não saco de getters/setters.
- Banco **SQLCipher** (SQLite cifrado, AES-256, licença BSD) atrás de
  interface própria do core, para poder trocar a peça sem reescrever.
- Fotos e arquivos fora do banco: arquivos cifrados **AES-256-GCM**, miniatura
  leve para a lista, original só no detalhe.
- Dependências apontam para o domínio; tela e banco são detalhes.
- Clean Code e comentários no porquê, conforme `padroes-de-codigo.md`.

## 4. Segurança: modelo de ameaça antes do código

Ativos: registros com endereço, nome, telefone, foto de imóvel e talão
de cobrança. Adversários realistas: quem pega o celular desbloqueado,
quem recebe o aparelho para manutenção, outro app curioso, rede local
hostil durante a carga, arquivo de cópia vazado.

### Blue team (defesa por construção)

- Senha ao abrir com **criptografia de verdade**: chave do cofre aleatória
  cifra banco e fotos e arquivos; senha e código de recuperação só destrancam a
  chave, com derivação lenta e forte (Argon2id) e espera crescente
  após erros. Trocar a senha não recifra tudo.
- Sem senha e sem código, não abre. Isso é dito à pessoa no primeiro
  uso, sem letra miúda.
- Bloqueio automático configurável (padrão 5 min), conteúdo escondido
  na lista de apps recentes, biometria opcional destrancando a chave.
- Nome e telefone fora do texto compartilhado por padrão; só entram se
  a pessoa marcar na hora.
- Widget sem dado sensível: só atalho e contagem do dia.
- Pareamento por QR code mostrado no PC e escaneado pelo celular:
  QR só com endereço local, impressão digital da chave do PC e código
  de uso único com validade curta; confirmação mútua na tela e
  revogação em um toque. Carga cifrada com hash de integridade e
  confirmação de recebimento; sincronização incremental por manifesto,
  retomável, sem duplicar e com conflito explícito, nunca silencioso.
- Cópia de segurança em arquivo único cifrado pela senha; restaurar
  mescla sem duplicar; substituir tudo só com confirmação explícita.
- Nenhuma telemetria, analytics ou anúncio. Log local sem dado pessoal,
  para diagnóstico, apagável pela pessoa.

### Red team (ataque antes do usuário)

- Revisão de ameaça a cada fase, com lista de abuso escrita: força
  bruta na senha, extração do banco, foto/arquivo adulterado, carga
  interceptada ou repetida, restauração de cópia forjada, vazamento
  por compartilhar/widget/notificação.
- Testes negativos obrigatórios: senha errada, arquivo corrompido,
  carga duplicada, disco cheio, relógio errado, foto/arquivo gigante.
- Fuzzing dos formatos de arquivo (cópia e carga) e da interface C,
  porque é onde entrada hostil encosta.
- Sanitizers (ASan/UBSan) e análise estática no core em toda entrega;
  memória em C++ é responsabilidade nossa, não da linguagem.
- Dependência nova só com licença compatível, origem conhecida e
  motivo escrito. SBOM gerado a cada release.

## 5. Engenharia de software

- **Fatias verticais:** core → segurança → CLI → captura/organização →
  cópia → carga → GUI. Cada fatia termina usável e testada.
- **Testes em pirâmide:** domínio com teste unitário rápido no Linux,
  integração do core com banco e arquivos reais, tela só nos fluxos
  críticos (captura, bloqueio, compartilhar). Bug corrigido ganha
  teste que reproduz o bug antes da correção.
- **Qualidade automática:** formatação, lint, análise estática,
  sanitizers e testes rodando em CI a cada push; build quebrado não
  mergeia. Cobertura medida no core, sem teatro de número.
- **Build reprodutível:** versões de compilador e dependências fixadas,
  receita de build documentada, artefato com hash publicado; quem
  quiser conferir que o APK veio daquele código, consegue.
- **Release assinada e versionada:** SemVer, changelog legível, APK e
  binários Linux/Windows assinados, migração de banco testada a partir de cada
  versão anterior suportada.
- **Dados com futuro:** formato de banco, cópia e carga versionados;
  id próprio por registro; data de criação imutável e marca de editado;
  lixeira de 30 dias; nada de apagar dado da pessoa em silêncio.
- **Documentação viva:** segundo cérebro atualizado no mesmo commit da
  mudança; decisão nova entra com data e motivo; README só em marcos.

## 6. Produto bem acabado

- Metas medidas: registrar em menos de 30 s, achar em menos de 10 s,
  compartilhar em 2 toques, abrir pronto em menos de 2 s após
  destrancar, em aparelho fraco de empresa (Android 8.0+).
- Tema automático, claro pensado para sol a pino e escuro de verdade,
  testado tela a tela; contraste forte, botão grande, uma mão só,
  fonte do sistema respeitada, acessibilidade (leitor de tela, alvo de
  toque, foco) como critério de aceite, não enfeite.
- Tutorial leve de primeiro uso, área de trabalho gerando tipos
  iniciais enxutos (6 a 8), rua que aprende do histórico com
  normalização anti-duplicidade, número livre ("345 casa 1").
- Erro fala português simples e diz o que fazer; nunca código cru,
  nunca falha calada. Espaço usado visível e aviso antes de encher.
- Identidade visual própria: nome Registre na Hora, sigla RNH no
  celular, frase "Viu, registrou, provou.", ícone e cor definidos
  junto da GUI, tela Sobre com versão, privacidade em linguagem
  simples, licença e link do repositório.

## 7. Pronto para a empresa olhar

Se alguém da empresa ou um parceiro pedir para ver, o que ele encontra:

- Repositório organizado, licença AGPL-3.0 clara, autoria e histórico
  desde o primeiro commit, decisões com motivo, plano com checklist.
- Core portátil e CLI completa: integra por script, roda no PC,
  recebe carga pela rede local sem nuvem e sem conta.
- Segurança explicável em uma página: o que cifra, onde fica a chave,
  o que acontece sem a senha, o que nunca sai do aparelho.
- Build reprodutível, testes verdes, changelog e versão assinada.
- Demonstração de 2 minutos: capturar, achar, compartilhar, enviar
  carga para o PC e restaurar a cópia em outro aparelho.

A AGPL é proteção e posicionamento: quem embutir em produto fechado
precisa negociar com o autor. Isso é decisão comercial consciente,
não acidente.

## 8. Ordem de construção e aceite

1. Core portável com domínio, interface C e testes/CI em Linux e Windows.
2. Segurança: senha, recuperação, banco e fotos e arquivos cifrados.
3. CLI completa sobre o core.
4. Captura e organização no core; foto/print antes de vídeo/arquivo.
5. Cópia de segurança e restauração sem duplicar.
6. Pareamento por QR e carga/sincronização pela rede local.
7. GUI Flutter Android, Linux e Windows, widget, compartilhar, tutorial.
8. Endurecimento: red team, fuzzing, acessibilidade, desempenho em
   aparelho fraco, uso na rota real, correções.
9. Release assinada; decisão de abrir o repositório e publicar.

Aceite de cada fase: testes verdes, documentação atualizada, nenhuma
regressão nas metas da seção 6 e revisão de ameaça da fase registrada.

## 9. Riscos assumidos, sem maquiagem

- C++ exige disciplina de memória; mitigado com RAII, sanitizers,
  análise estática e fronteira fina.
- Flutter é dependência do Google; mitigado porque a GUI é cliente
  descartável do core, não o produto.
- Senha esquecida sem código de recuperação é perda definitiva;
  mitigado com aviso claro e confirmação de guarda no primeiro uso.
- Produto simples tem concorrente de sobra; o diferencial é encaixe
  no trabalho real, privacidade por construção e acabamento, não
  lista de funcionalidades.

## 10. Sincronização online (futuro, fora da v1)

É possível com segurança forte, mas não "sem problemas": online cria
operador, custo, abuso e obrigação legal. O desenho aceitável é
**relay cego com criptografia de ponta a ponta**: o servidor só guarda
e repassa pacotes cifrados que não consegue ler; chaves ficam nos
aparelhos pareados. Mesmo assim ele enxerga metadado (quem sincronizou,
quando, quanto) e vira alvo.

Na LGPD, quem decide o tratamento é controlador e quem trata em nome
dele é operador; há dever de medidas de segurança, comunicação de
incidente relevante à ANPD e aos titulares, direitos do titular,
retenção e descarte. Criptografia reduz o dano de um vazamento, não
apaga a obrigação. Antes de ligar qualquer online: base legal, política
de privacidade, encarregado/DPO, plano de incidente, contratos com
hospedagem e revisão jurídica. Alternativa preferida: relay
auto-hospedável pela própria empresa, para o dado não sair da casa dela.

Decisão atual: v1 sem online. Protocolo de sincronização nasce
independente de transporte, para o relay entrar depois sem redesenho.
