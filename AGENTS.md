# AGENTS.md — instruções para qualquer AI neste repositório

Você está trabalhando no **RegistreNaHora (RNH)**, captura rápida de
registros em campo: core C++20 + CLI, GUI Flutter opcional. Antes de escrever código ou propor qualquer coisa,
leia nesta ordem:

1. `docs/estado-atual.md` — onde o projeto está e qual é o próximo passo.
2. `docs/especificacao.md` — o produto inteiro, já cruzado e aprovado.
3. `docs/decisoes.md` — o que Marcelo decidiu, com datas e motivos.
4. `docs/regras-do-projeto.md` — o que nunca fazer e como decidir.
5. `docs/plano-de-acao.md` — fases e checklist de construção.
6. `docs/padroes-de-codigo.md` — Clean Code, POO e comentários. Contrato.
7. `docs/proposta-final.md` — proposta profissional: segurança red/blue,
   engenharia, reprodutibilidade e acabamento.
8. `docs/versoes.md` — stack enxuta e versões fixadas; não adicione
   tecnologia fora da matriz sem ok de Marcelo.

## Foco (não perder)

- Produto: livro de memória cifrado de quem trabalha na rua.
  Captura em segundos, busca em segundos, compartilhar em dois toques.
- Produto = core C++20 (`librnh`) + CLI `rnh` completa; GUI Dart/Flutter
  (Android, Linux e Windows) é cliente opcional, sem regra de negócio na tela.
- Dados no aparelho, sem conta, sem nuvem, sem analytics/anúncio. Rede
  só local e só no envio de carga acionado pela pessoa.
- Captura sem cadastro prévio: o sistema aprende com o uso.
- Tela de captura limpa; o resto mora no menu hambúrguer.
- Segurança real: senha + criptografia + código de recuperação.
- Windows é alvo final desde o desenho: core portável e verificação
  local em Linux e Windows desde a fase 2; nada de API só POSIX no core.
- **Nunca usar GitHub Actions enquanto o repositório estiver privado.**
  Marcelo não paga por isso nesta conta. CI remota só depois que o
  repositório ficar público e ele lembrar/autorizar.
- Stack enxuta: C++20, Dart/Flutter só na GUI, SQLCipher, OpenSSL e
  CMake/Ninja. ABI C não é código C. Ver `docs/versoes.md`.

## Como trabalhar

- Não invente escopo, dependência ou funcionalidade. Se valer a pena,
  proponha e espere o ok de Marcelo.
- Decisões de apagar, fazer merge, abrir o repositório ou mudar o rumo
  são de Marcelo: prepare tudo e pergunte antes.
- Uma pergunta de decisão por vez, sempre com recomendação.
- Código completo e testável; testes junto de cada etapa.
- Ao terminar uma etapa, atualize `docs/estado-atual.md` e o checklist de
  `docs/plano-de-acao.md` no mesmo commit. Decisão nova entra em
  `docs/decisoes.md` com data e motivo.
- Se algo aqui contradisser uma conversa nova com Marcelo, a conversa
  nova vence — e você atualiza estes documentos para refletir isso.

## Regras aprendidas na marra (2026-12-29)

- Toda edição por replace confere que pegou (assert/contagem) antes do push: replace que não casa já quebrou GPS e lixeira em silêncio.
- Plugin/API nova: conferir a documentação oficial da versão que o pub resolveu antes de escrever a chamada (file_picker v12+ mudou a API).
- Antes de empurrar GUI que chama função nova do core, conferir símbolo a símbolo: o que o Dart chama existe no C++.
