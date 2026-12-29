# Telas do RNH

Descrição de cada tela como ela deve ser. Termos de tela aprovados por
Marcelo em 2026-12-28: **Registro**, **Tipo**, **Fotos e arquivos**,
**Cópia de segurança** e **Pendente/Resolvido**.

## 1. Primeiro uso

Três telas curtas do tutorial (pular fácil), nome da pessoa/aparelho,
escolha do papel (**Coletor**, **Central** ou **Ambos**, mudável depois),
escolha da área de trabalho (leitura, entrega, técnico, fiscal, outro)
que gera os tipos iniciais enxutos, criação da senha e código de
recuperação para guardar, com confirmação. Sem cadastro, e-mail ou conta.

## 2. Bloqueio

Logo RNH, campo de senha grande, botão de biometria se ativada e
"Esqueci a senha" levando ao código de recuperação. Nenhum dado aparece.
Erro mostra espera crescente após tentativas repetidas.

## 3. Novo registro (captura, tela principal)

Topo: menu hambúrguer, título "Novo registro", busca.
Corpo, de cima para baixo:

- **Rua** com autopreenchimento do histórico conforme digita.
- **Número** em texto livre, ao lado ou abaixo da rua.
- **Tipo** em botões grandes na ordem da pessoa, um toque escolhe,
  "+ novo tipo" no fim da fileira.
- **Descrição** curta, multilinha.
- **Fotos e arquivos:** botões Foto, Galeria, Vídeo, Arquivo;
  miniaturas do que já entrou, com remover.
- **Mais detalhes** expansível: nome, telefone, bairro, GPS ligado/desligado.
- Data e hora automáticas, visíveis e discretas.
- **Salvar** grande e fixo embaixo, ao alcance do polegar.

Nada além disso. O que não é captura mora no menu.

## 4. Meus registros

Busca no topo, sempre visível. Filtros por tipo, período e
pendente/resolvido (se ativado). Total localizado ("37 registros").
Lista em lotes conforme rola: miniatura, rua + número, tipo, data/hora e
primeira linha da descrição. Botão flutuante "+ Novo registro".

## 5. Detalhe do registro

Endereço, tipo, data/hora (e "editado em" se houver), descrição,
nome/telefone se existirem, fotos e arquivos ampliáveis, vídeo com play,
link do mapa se houver GPS. Ações: **Compartilhar** em destaque, Editar,
Excluir (vai para a lixeira). Embaixo: **Neste endereço**, histórico dos
outros registros do mesmo lugar.

## 6. Compartilhar

Prévia do texto pronto e das fotos e arquivos que vão junto. Interruptor
"Incluir nome e telefone" desligado por padrão. Botão abre o
compartilhar do Android (WhatsApp etc.).

## 7. Menu hambúrguer

Cabeçalho com RNH e "Registre na Hora". Itens: Novo registro,
Meus registros, Tipos, Central e aparelhos pareados, Cópia de segurança,
Lixeira, Configurações, Tutorial, Sobre.

## 8. Tipos

Lista na ordem da pessoa, arrastar ou subir/descer para ordenar,
criar, renomear e apagar (apagar tipo em uso pede para onde mover).
É manutenção, fora da captura.

## 9. Cópia de segurança

Última cópia (data e quantos registros), espaço usado pelo app,
**Fazer cópia** e **Restaurar cópia** pelo seletor de arquivos.
Restaurar mostra o que encontrou e mescla sem duplicar;
substituir tudo só com confirmação explícita.

## 10. Lixeira

Registros excluídos com dias restantes, restaurar ou apagar de vez.
Some sozinho após 30 dias.

## 11. Configurações

Tema (Automático/Claro/Escuro), bloqueio automático
(imediato/1/5/15 min), biometria, trocar senha, novo código de
recuperação, cidade, pendente/resolvido ligado/desligado,
manter foto original, lembrete de cópia de segurança.

## 12. Sobre

RNH — Registre na Hora, "Viu, registrou, provou.", versão,
privacidade em linguagem simples (sem nuvem; rede só local na
sincronização acionada pela pessoa),
licença AGPL-3.0 e link do repositório:
https://github.com/marcelositr/RegistreNaHora

## 13. Central e aparelhos pareados

Papel atual (Coletor/Central/Ambos), aparelhos pareados com nome,
permissão de cada um (só enviar, só receber ou sincronizar), botão
**Parear aparelho** mostrando QR code ou lendo QR/código, e **Sincronizar
agora** na rede local. Na central, registros separados por coletor de
origem, com busca em tudo ou filtro por pessoa. Revogar aparelho em um
toque, com aviso do que já foi recebido continua lá.

## 14. Widget da tela inicial

Pequeno: botão Novo registro. Médio: Novo registro, Foto rápida,
Buscar e quantidade de registros de hoje. Sem endereço, nome ou foto.
