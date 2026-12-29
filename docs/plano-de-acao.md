# Plano de ação

Ordem aprovada na proposta profissional revisada (`proposta-final.md`,
decisão 20): marcos utilizáveis, captura provada antes da central.
Uma branch ativa por fase; `main` sempre apresentável; merge aprovado
por Marcelo.

- [x] 1. Base do repo: README, especificação, decisões, segundo
      cérebro, enxugamento de tecnologias, matriz de versões e
      proposta profissional revisada.

## Marco 0 — provas técnicas

- [x] 2. Core C++20 (`librnh`) mínimo: domínio, ABI C pequena, testes
      e verificação local, nas versões de `versoes.md`. Core
      portável, sem API só POSIX ou só Windows.
- [ ] 3. Provar SQLCipher do fonte com OpenSSL em Android, Linux e
      Windows; banco cifrado abre com a chave certa e rejeita a errada.
      Linux e Android verdes em 2026-12-29 (8/8 no penguin;
      armeabi-v7a no Galaxy A01 de rota); falta Windows.
- [x] 4. Provar Flutter chamando o core por FFI em Android e Linux.
      Verde em 2026-12-29: tela de prova mostrando ABI v1 e rua
      normalizada pelo core no Galaxy A01 de rota (armeabi-v7a) e no
      Linux (Gentoo, GTK com X e Wayland).
- [x] 5. Provar pareamento TLS 1.3 mútuo na rede local, com impressão
      digital conferida. Verde em 2026-12-29 no Gentoo: identidade
      Ed25519 com certificado autoassinado, canal TLS 1.3 mútuo sem
      socket no core, impostor com outra impressão digital rejeitado;
      9/9 testes.

## Marco 1 — produto pessoal utilizável

- [x] 6. Captura e organização no core: rua com autopreenchimento
      normalizado, número livre, tipos ordenáveis, descrição,
      nome/telefone/bairro opcionais, data/hora, GPS opcional,
      foto/print, busca, lista em lotes, histórico do endereço,
      origem/autoria e lixeira. Verde em 2026-12-29: 17/17 testes
      no Gentoo (registro, tipos por área, busca em lotes,
      autopreenchimento, histórico, lixeira 30 dias, anexos com
      limites e texto de compartilhar).
- [x] 7. Segurança: senha com Argon2id do OpenSSL, código de
      recuperação, banco e fotos cifrados, bloqueio configurável.
      Dado real só depois deste item e do próximo. Verde em
      2026-12-29 (19/19): cofre Argon2id + recuperação, banco
      SQLCipher com a chave do cofre, anexo cifrado, bloqueio por
      inatividade e espera crescente.
- [x] 8. Cópia de segurança/restauração cifrada sem duplicar + lembrete.
- [x] 9. CLI `rnh`: novo, buscar, listar, mostrar, tipos, cópia.
- [x] 10. GUI Android: Material 3, captura limpa, menu hambúrguer,
      tema claro/escuro/automático, primeiro uso/tutorial,
      compartilhar, configurações e Sobre.
- [ ] 11. Uso real na rota por duas semanas; corrigir o que atrapalhar
      antes de avançar. Marcelo decidiu em 2026-12-29 avançar sem
      esperar as duas semanas (tudo menos Windows); uso real segue
      valendo como teste contínuo.

## Marco 2 — central e sincronização local

- [x] 12. Pareamento por descoberta na rede + código de 6 dígitos
      conferido nos dois aparelhos (decisão 22; Marcelo rejeitou
      digitar a impressão digital). Validado em 2026-12-29 com o
      Galaxy A01 real pareando na central do PC Gentoo. Papéis
      coletor/central/ambos na tela, permissão por aparelho e
      revogação pela interface ficam como evolução.
- [x] 13. Sincronização somente na rede local: manifesto incremental,
      sem duplicar, edição mais nova vence, exclusão viaja como
      lixeira, TLS 1.3 mútuo com pinning. Validado em 2026-12-29:
      celular enviou 6 registros à central; sincronizações seguintes
      enviaram 0. Pedaços retomáveis e conflito explícito na tela
      ficam como evolução.
- [ ] 14. Central com vários coletores, separada por origem/autoria;
      GUI Linux e CLI como central. Hoje a CLI é a central e aceita
      vários pareados; separação por origem e GUI central faltam.

## Marco 3 — fechamento de produto

- [ ] 15. GUI e CLI Windows; um pacote assinado (MSIX ou instalador,
      não os dois); aviso de firewall documentado.
- [x] 16. Vídeo curto, arquivos, widget e biometria. Adiantarado em
      2026-12-29 por decisão de Marcelo (PRs #11, #12 e #13):
      limites de anexo 3 fotos/1 print/1 vídeo de 30s/1 documento,
      widget "Novo registro" sem dado sensível, biometria opcional
      (teste em uso real pendente; o A01 de rota não tem sensor).
      Excluir/lixeira/restaurar na GUI entrou no PR #10.
- [ ] 17. Endurecimento: revisão red/blue, testes negativos, fuzzing,
      SBOM, acessibilidade, desempenho em aparelho fraco e rota real
      com mais usuários.
- [ ] 18. Release assinada e build reprodutível com hash; decidir
      abertura do repositório e publicação.

Fora da v1: iOS, web, conta, nuvem/sincronização online, relatório
formal, áudio, OCR, mapa embutido, assinatura/pago.
