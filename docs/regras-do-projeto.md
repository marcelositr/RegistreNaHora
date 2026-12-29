# Regras do projeto

## Princípios inegociáveis

1. Capturar é sagrado: sem cadastro prévio, o sistema aprende com o uso.
2. Dado é da pessoa: só no aparelho, sem conta, sem servidor,
   sem nuvem; rede só local, só na carga acionada pela pessoa.
3. Privado por construção: senha + criptografia real + código de recuperação.
4. Rápido no aparelho fraco: Android 8.0+, lista em lotes, miniatura leve.
5. Achar e mandar em dois toques.
6. Sem burocracia de administrar: cópia de segurança é um arquivo que a pessoa guarda;
   sincronização só na rede local, sem servidor para cuidar.

## Nunca fazer sem ok explícito de Marcelo

- Adicionar sincronização online, conta, nuvem, analytics, anúncio ou assinatura.
- Adicionar iOS/web. Flutter é a GUI aprovada; outra GUI multiplataforma exige ok.
- Usar API só de Linux/POSIX ou só de Windows dentro do core. Diferença de
  plataforma mora na borda, atrás de interface própria.
- Inventar escopo, dependência ou funcionalidade.
- Adicionar tecnologia fora da stack enxuta ou trocar versão fixada
  sem atualizar `versoes.md` e passar a verificação local completa.
- Apagar dados/arquivos, fazer merge, abrir o repositório, publicar.
- Transformar em sistema da empresa ou relatório formal.

## Como decidir

- Uma decisão por vez, com recomendação e consequência honesta.
- Se a ideia tiver problema, apontar o maior primeiro e como resolver.
- Decisão tomada entra em `decisoes.md` com data e motivo.
- Conversa nova com Marcelo vence documento velho; atualizar o documento.

## Metas do produto

- Registrar registro simples: < 30 s.
- Achar registro antigo: < 10 s.
- Compartilhar a partir do registro: 2 toques.
- Abrir e estar pronto após destrancar: < 2 s.
