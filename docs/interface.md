# Interface

Material Design 3 atual (M3 Expressive onde estável) no Flutter
(Android, Linux e Windows).

## Nome

Nome completo: **Registre na Hora**. No menu do celular, o app aparece como **RNH**, para não ficar grande.

## Navegação

- **Captura** é a tela principal e limpa: rua, número, tipos em
  botões, descrição, fotos e arquivos, salvar ao alcance do polegar.
  Nome, telefone, bairro e GPS em "mais detalhes" expansível.
- **Menu hambúrguer** (navigation drawer modal) guarda o resto:
  Novo registro, Meus registros, Tipos, Central e aparelhos pareados,
  Cópia de segurança, Lixeira, Configurações, Tutorial, Sobre.
- **Registros:** busca visível (uso frequente não mora em menu), filtros,
  lista em lotes com total, miniaturas leves.
- **Detalhe:** registro completo, fotos e arquivos ampliáveis, histórico do mesmo
  endereço, compartilhar, editar, excluir.
- **Sobre:** versão, licença AGPL-3.0, privacidade, sem nuvem e rede só local e link
  do repositório (https://github.com/marcelositr/RegistreNaHora).
  Enquanto o repo for privado, o link só abre para quem tem acesso.

## Campo de verdade

Botões grandes, fonte do sistema respeitada, uso com uma mão.
Quem usa está na rua, com sol a pino: tema é ferramenta de trabalho.

## Tema

- Opção nas configurações: **Automático** (segue o sistema), **Claro** ou
  **Escuro**, escolha da pessoa por cima do automático.
- Claro pensado para sol: fundo claro, texto quase preto, botões e bordas
  com contraste forte. Nada de cinza clarinho decorativo.
- Escuro de verdade, testado tela a tela — tema escuro que quebra componente
  é defeito, não estilo.
- Cores próprias do app por padrão; cor dinâmica do Material You só como
  opção, porque ela pode derrubar o contraste que o sol exige.

## Widget da tela inicial

Widget Android com atalhos de captura: **Novo registro**, **Foto rápida**
e **Buscar**. Tamanhos pequeno (só novo registro) e médio (três atalhos +
quantidade de registros de hoje). Por privacidade, o widget **não mostra**
endereço, nome, foto nem descrição — só atalho e contagem. Tocar num atalho
abre o app já na ação, passando pela senha se estiver bloqueado.
