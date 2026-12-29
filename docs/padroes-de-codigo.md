# Padrões de código

Exigência de Marcelo: **Clean Code e POO de verdade, do início ao fim,
com código bem comentado.** Referência: Robert C. Martin (Uncle Bob).
Este documento é o contrato; código que viola isto não entra.

## Clean Code

- Nome revela intenção: `registrosDoMesmoEndereco`, não `lista2` nem `dados`.
  Sem abreviação críptica, sem nome que mente.
- Função pequena, faz uma coisa, um nível de abstração por função.
  Se precisa de "e" para descrever, são duas funções.
- Poucos parâmetros (0–2 ideal, 3 no limite); mais que isso vira objeto.
- Sem duplicação: regra repetida em dois lugares é defeito esperando data.
- Sem número mágico: constante nomeada com o porquê do valor.
- Erro explícito: nada de engolir exceção, retornar nulo escondido ou
  código de retorno mágico. Estado de erro é tipo próprio (sealed).
- Boy Scout Rule: tocou no arquivo, deixa mais limpo do que achou.

## POO de verdade

- Objeto tem **comportamento e invariante**, não é saco de getters/setters.
  Modelo anêmico com regra espalhada em "manager" é proibido.
- Encapsulamento: estado interno privado; mudança só por método que
  preserva a regra do objeto.
- Composição antes de herança. Herança só para relação "é um" verdadeira.
- SOLID com pragmatismo: responsabilidade única, depender de abstração
  nas fronteiras (banco, arquivo, câmera, relógio), interface pequena e
  específica. Nada de interface para cada classe por ritual.
- Imutabilidade por padrão; `val` antes de `var`; estado de tela imutável.
- Tipos do domínio em vez de primitivo solto: `RegistroId`, `Endereco`,
  `TipoDeRegistro` — não `String` para tudo.
- Dependências apontam para o domínio: UI e dados conhecem o domínio;
  o domínio não conhece Android, Flutter nem banco.

## Organização

- `core/` — `librnh` em C++20: domínio, dados, segurança, carga.
  ABI C fina e estável, implementada em C++20; exceção nunca
  atravessa a fronteira.
  Subconjunto disciplinado: sem ponteiro cru dono de memória, sem
  template esperto à toa, RAII para todo recurso.
- `cli/` — `rnh`, cliente completo do core no terminal.
- `app/` — GUI Dart/Flutter (Android, Linux e Windows). Sem regra de negócio.
- `docs/` — segundo cérebro.

Sem overengineering: nada de camada, padrão ou abstração que não pague
o próprio peso num app deste tamanho.

## Comentários: bem comentado, não enfeitado

Código bem comentado **não** é comentário em toda linha. É:

- Comentário de contrato em classe/função pública do core e em toda
  fronteira: o que faz, contrato, o que pode falhar. Na GUI, DartDoc
  quando ajudar. Sem Doxygen/KDoc: nenhuma ferramenta a mais.
- Comentário explica **porquê**: decisão, armadilha, regra do produto,
  motivo de segurança. Ex.: por que nome/telefone ficam fora do compartilhar.
- Comentário **não** narra o óbvio (`// soma um ao contador`), não repete
  o nome da função e não compensa código confuso — código confuso se
  reescreve, não se comenta.
- `TODO` só com contexto e dono do problema; comentário desatualizado é
  defeito e se corrige no mesmo commit que muda o código.
- Comentários em português, linguagem simples, como o resto do projeto.

## Testes

- Regra de domínio nasce com teste unitário. Bug corrigido ganha teste
  que reproduz o bug antes da correção.
- Teste com nome que descreve comportamento, arranjo/ação/verificação
  legíveis. Teste que não pode falhar não é teste.
- Tela crítica (captura, bloqueio, compartilhar) tem teste de tela.
