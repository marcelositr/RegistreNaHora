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
      antes de avançar.

## Marco 2 — central e sincronização local

- [ ] 12. Papéis coletor/central/ambos, pareamento por QR/código,
      permissão por aparelho e revogação.
- [ ] 13. Sincronização somente na rede local: manifesto incremental,
      pedaços retomáveis, sem duplicar, conflito explícito e
      confirmação de recebimento.
- [ ] 14. Central com vários coletores, separada por origem/autoria;
      GUI Linux e CLI como central.

## Marco 3 — fechamento de produto

- [ ] 15. GUI e CLI Windows; um pacote assinado (MSIX ou instalador,
      não os dois); aviso de firewall documentado.
- [ ] 16. Vídeo curto, arquivos, widget e biometria.
- [ ] 17. Endurecimento: revisão red/blue, testes negativos, fuzzing,
      SBOM, acessibilidade, desempenho em aparelho fraco e rota real
      com mais usuários.
- [ ] 18. Release assinada e build reprodutível com hash; decidir
      abertura do repositório e publicação.

Fora da v1: iOS, web, conta, nuvem/sincronização online, relatório
formal, áudio, OCR, mapa embutido, assinatura/pago.
