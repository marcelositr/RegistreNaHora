# Interface

Material Design 3 atual (M3 Expressive onde estável), seguindo a
documentação oficial do Android/Compose.

## Nome

Nome completo: **Registre na Hora**. No menu do celular, o app aparece como **RNH**, para não ficar grande.

## Navegação

- **Captura** é a tela principal e limpa: rua, número, categorias em
  botões, descrição, anexos, salvar ao alcance do polegar.
  Nome, telefone, bairro e GPS em "mais detalhes" expansível.
- **Menu hambúrguer** (navigation drawer modal) guarda o resto:
  Registros, Categorias, Backup/Restaurar, Configurações, Tutorial, Sobre.
- **Registros:** busca visível (uso frequente não mora em menu), filtros,
  lista em lotes com total, miniaturas leves.
- **Detalhe:** registro completo, anexos ampliáveis, histórico do mesmo
  endereço, compartilhar, editar, excluir.
- **Sobre:** versão, licença AGPL-3.0, privacidade/sem internet e link
  do repositório (https://github.com/marcelositr/RegistreNaHora).
  Enquanto o repo for privado, o link só abre para quem tem acesso.

## Campo de verdade

Botões grandes, contraste forte para sol na tela, tema claro/escuro/sistema,
fonte do sistema respeitada, uso com uma mão. Quem usa está na rua.

## Widget da tela inicial

Widget Android com atalhos de captura: **Novo registro**, **Foto rápida**
e **Buscar**. Tamanhos pequeno (só novo registro) e médio (três atalhos +
quantidade de registros de hoje). Por privacidade, o widget **não mostra**
endereço, nome, foto nem descrição — só atalho e contagem. Tocar num atalho
abre o app já na ação, passando pela senha se estiver bloqueado.
