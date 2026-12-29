# RegistreNaHora — especificação do produto

> Síntese de tudo que Marcelo definiu em 2026-12-28, cruzado e analisado.
> As propostas da análise foram aprovadas por Marcelo em 2026-12-28,
> com a condição de tudo ficar salvo neste segundo cérebro (docs/).

## 1. O produto em uma frase

**Viu, registrou, provou.** Um produto para quem trabalha na rua guardar,
em segundos, o que aconteceu num endereço — com foto, vídeo ou documento —
e achar isso depois sem cavar galeria nem conversa de WhatsApp.

Não é sistema da empresa, não é relatório, não é rede social, não é nuvem.
É o **livro de memória** de quem trabalha em campo, com senha na capa.

## 2. Para quem

- **[decidido]** Leituristas, entregadores, técnicos, fiscais, vistoriadores —
  qualquer pessoa de campo no Brasil, com Android de entrada, muitas vezes
  aparelho da empresa.
- **[decidido]** Celular só Android (empresa de campo no Brasil não fornece
  iPhone); PC Linux/Windows entra como central e cliente pela CLI/GUI.
- **[aprovado]** No primeiro uso, a pessoa escolhe a área de trabalho
  (leitura/entrega/técnico/fiscal/outro) e recebe tipos iniciais enxutos daquela
  área. Tudo editável depois. Isso resolve "generalizado" sem tela genérica:
  o app nasce falando a língua da pessoa, mas não prende ninguém nela.

## 3. Princípios (a alma do produto)

1. **Capturar é sagrado.** Se cadastrar antes de usar, a pessoa desiste.
   O sistema aprende com o uso; organização fina é depois, fora da rua.
2. **Dado é da pessoa.** No aparelho, sem conta, sem nuvem. Rede só
   local e só quando a pessoa aciona a sincronização com aparelho pareado.
3. **Privado por construção.** Registro pode ter endereço, nome, telefone,
   foto do imóvel e talão de cobrança: senha ao abrir e criptografia de
   verdade, não senha de teatro.
4. **Rápido no aparelho fraco.** Android 8.0+, lista em lotes, miniatura leve,
   foto/arquivo só quando abrir. Anos de registro sem travar.
5. **Achar e mandar em dois toques.** Buscou, achou, compartilhou no grupo,
   sem explicar nada.
6. **Sem burocracia de administrar.** Nada de servidor, conta, assinatura
   ou dependência desnecessária. Cópia de segurança é um arquivo que a pessoa guarda.

## 4. Metas mensuráveis [aprovado]

- Registrar registro simples (endereço + tipo + 1 foto): **< 30 s**.
- Achar um registro antigo pela busca: **< 10 s**.
- Compartilhar no WhatsApp a partir do registro aberto: **2 toques**.
- Abrir o app e estar pronto para capturar: **< 2 s** após destrancar.

## 5. Telas e navegação

Material Design 3 atual no Flutter (Android, Linux e Windows). **[decidido]**

- **Captura (tela principal, limpa):** rua, número, tipos em botões,
  descrição, fotos e arquivos, salvar fixo ao alcance do polegar.
  Nome, telefone, bairro e GPS em "mais detalhes" expansível.
- **Registros:** lista em lotes com total localizado, busca visível,
  filtros por tipo, período e pendente/resolvido, miniaturas leves.
- **Detalhe:** tudo do registro, fotos e arquivos ampliáveis, histórico do mesmo
  endereço, compartilhar, editar, excluir.
- **Menu hambúrguer (drawer):** Novo registro, Meus registros, Tipos,
  Central e aparelhos pareados, Cópia de segurança, Lixeira,
  Configurações, Tutorial, **Sobre**. O raro sai da frente.
- **[aprovado]** Botões grandes, contraste forte para sol na tela,
  tema claro/escuro/sistema e fonte do sistema respeitada. Quem usa
  está na rua, às vezes de luva, com uma mão só.

## 6. Captura

- **[decidido]** Rua em texto livre com autopreenchimento do histórico e
  normalização anti-duplicidade (caixa, acento, espaço, abreviação R./Av.).
  Número em texto livre ("345 casa 1").
- **[aprovado]** Bairro opcional, também aprendido do histórico, dentro de
  "mais detalhes": rua com mesmo nome em bairro diferente é armadilha real
  de busca. Cidade fica nas configurações (uma só, raramente muda).
- **[decidido]** Tipo único por registro, botões ordenáveis pela
  pessoa, criação na hora sem sair da captura.
- **[decidido]** Descrição livre; nome e telefone opcionais.
- **[decidido]** Data/hora automáticas; GPS opcional.
- **[aprovado]** Registro nasce com data/hora de criação imutável; editar
  depois marca "editado em". Prova que muda sem deixar rastro perde valor.
- **[aprovado]** Excluir vai para lixeira por 30 dias antes de sumir de vez:
  apagar prova sem querer, com o dedo na rua, é acidente previsível.

## 7. Fotos e arquivos

- **[decidido]** Foto, print/galeria, vídeo curto e arquivo (PDF etc.) na v1;
  áudio depois.
- **[decidido]** Foto comprimida de forma legível (talão precisa ler),
  miniatura para a lista, opção de manter original nas configurações.
- **[aprovado]** Limites claros e avisados: vídeo até 60 s, arquivo até
  25 MB, sem limite prático de fotos por registro. Tela de espaço usado
  com aviso antes de encher o aparelho.
- Fotos e arquivos vivem cifrados na área privada do app; não aparecem na galeria.

## 8. Organização e busca

- **[decidido]** Busca por rua, número, tipo, descrição (e nome).
- **[decidido]** Lista em lotes conforme rola, com total de registros
  localizados; filtros por tipo, período e pendente/resolvido.
- **[decidido]** Pendente/resolvido é opção desligada por padrão:
  para Marcelo é livro de memória; quem tem pendência, ativa.
- **[decidido]** Histórico do mesmo endereço ao abrir a registro
  ("já deu problema aqui 3 vezes").

## 9. Compartilhar

- **[decidido]** Texto pronto + fotos e arquivos pelo compartilhar nativo do Android:
  endereço, tipo, data/hora, descrição e link do mapa se houver GPS.
- **[aprovado]** Nome e telefone **não** vão no texto por padrão; entram só
  se a pessoa marcar na hora de compartilhar. O grupo do WhatsApp não precisa
  do telefone do morador para entender a registro, e dado de terceiro
  espalhado é problema de verdade (LGPD e bom senso).
- **[aprovado]** Se o destino recusar foto/arquivo grande, o app oferece mandar
  sem o foto/arquivo pesado em vez de falhar calado.

## 10. Segurança e privacidade

- **[decidido]** Senha ao abrir; dados criptografados no aparelho
  (SQLCipher + fotos e arquivos AES-GCM); chave do cofre destrancada pela senha ou pelo
  **código de recuperação** guardado pela pessoa; bloqueio automático por
  inatividade; espera crescente após erros; biometria opcional.
- **[aprovado]** Tempo de bloqueio automático configurável (imediato/1/5/15 min):
  senha a cada captura mata a velocidade, que é o produto. O equilíbrio é
  da pessoa, com padrão sensato de 5 minutos.
- **[decidido]** Sem conta, nuvem, analytics ou anúncio. Rede só local
  na sincronização acionada pela pessoa (Android exige permissão de rede
  mesmo assim). Permissões só as do uso: câmera/seletores, rede local e
  localização opcional.
- **[aprovado]** Tela de bloqueio esconde o conteúdo na lista de apps recentes.

## 11. Cópia de segurança e restauração

- **[decidido]** Arquivo único cifrado com a senha do app: registros,
  tipos, configurações e fotos e arquivos. Restaurar mescla sem duplicar
  (identidade própria por registro); substituir tudo só com confirmação.
- **[aprovado]** Lembrete gentil de cópia de segurança quando passar X dias ou Y registros
  novos sem cópia de segurança. Celular de empresa volta para atualização, quebra, some:
  cópia de segurança esquecido é o maior risco real do produto.
- **[aprovado]** Restaurar em aparelho novo pede a senha do cópia de segurança e já
  configura o app a partir dele.

## 12. Primeiro uso

- **[decidido]** Tutorial leve: poucas telas, pular fácil, rever no menu.
- **[aprovado]** Fluxo: 1) o que é (3 telas), 2) nome da pessoa/aparelho,
  3) papel coletor/central/ambos, 4) área de trabalho → tipos iniciais
  enxutos, 5) criar senha, 6) guardar código de recuperação (com
  confirmação de que guardou), 7) primeira captura guiada opcional.
  Nada de cadastro, e-mail ou conta.

## 13. Tecnologia [decidido]

- Core `librnh` em C++20 com ABI C estável (sem código C); CLI `rnh` completa
  (produto funciona sem GUI); GUI Dart/Flutter opcional para Android,
  Linux e Windows. Android/Linux primeiro; Windows fecha o produto,
  com core portável e verificação local desde a fase 2.
- SQLite cifrado (SQLCipher do fonte no core); OpenSSL 3.5 LTS para
  toda a criptografia; fotos e arquivos AES-256-GCM; biometria
  opcional. Stack enxuta e versões em `versoes.md`.
- Câmera/galeria/vídeo/arquivos pelos seletores do Android;
  GPS pelo sistema, sem Google Play Services.
- Compartilhar nativo; cópia de segurança em arquivo; pareamento por
  QR/código e sincronização cifrada somente pela rede local, com papéis
  coletor/central/ambos e permissão por aparelho pareado.
- Android mínimo 8.0 (API 26); desktop Linux e Windows 10/11 64 bits.
  Testes do core em Linux/Windows e de tela na GUI.
- Licença AGPL-3.0; repositório privado por enquanto, abrir é decisão futura.

## 14. Fora da v1 (de propósito)

- iOS, web, conta, nuvem/sincronização online, relatório para empresa,
  áudio, OCR, mapa embutido, assinatura/pago. Central com vários
  coletores na rede local está dentro da v1.
- Cada "não" aqui protege velocidade, privacidade e manutenção zero.

## 15. Riscos e como o desenho responde

| Risco | Resposta |
|---|---|
| Aparelho fraco da empresa | Android 8+, lista em lotes, miniaturas, sem framework pesado |
| Celular perdido/roubado | Senha + criptografia + bloqueio automático |
| Esqueceu a senha | Código de recuperação guardado pela pessoa |
| Celular quebrou/foi para a empresa | Cópia de segurança cifrado + lembrete de cópia de segurança |
| Rua duplicada por digitação | Autopreenchimento + normalização |
| Dado de terceiro vazando no grupo | Nome/telefone fora do compartilhar por padrão |
| Vídeo comendo o armazenamento | Limite de duração/tamanho + tela de espaço |
| Pessoa desiste por burocracia | Captura sem cadastro prévio; sistema aprende com o uso |
| Empresa só tem Windows na central | Windows é alvo final; core portável e verificação local desde a fase 2 |

## 16. Ordem de construção

1. Base do repo e segundo cérebro.
2. Core C++20 com domínio, ABI C e testes locais.
3. Segurança: senha, código de recuperação, banco e arquivos cifrados.
4. CLI completa; captura e organização no core.
5. Cópia de segurança/restauração + lembrete.
6. Pareamento por QR/código e sincronização só na rede local.
7. GUI Flutter Android/Linux/Windows, compartilhar, widget, tutorial.
8. Endurecimento red/blue, acessibilidade, desempenho, rota real.
9. Release assinada e reprodutível; decidir abertura/publicação.

## 17. Decisões da análise aprovadas por Marcelo (2026-12-28)

1. Bairro opcional aprendido + cidade nas configurações.
2. Nome/telefone fora do texto compartilhado por padrão.
3. Área de trabalho no primeiro uso gerando tipos iniciais enxutos.
4. Bloqueio automático configurável (padrão 5 min).
5. Lixeira de 30 dias e marca de "editado".
6. Lembrete de cópia de segurança.
