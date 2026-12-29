# Plano de ação

- [x] 1. Base do repo: README, especificação, decisões, segundo cérebro,
      proposta final profissional.
- [ ] 2. Core C++20 (`librnh`): domínio, interface C, testes e CI em
      Linux e Windows desde o início, com formatação, análise estática
      e sanitizers. Core portável, sem API só POSIX ou só Windows.
- [ ] 3. Segurança no core: senha com Argon2id, código de recuperação,
      banco e fotos e arquivos cifrados, bloqueio configurável.
- [ ] 4. CLI `rnh` completa: novo, buscar, listar, mostrar, tipos, cópia.
- [ ] 5. Captura e organização no core: rua com autopreenchimento
      normalizado, número livre, tipos ordenáveis, descrição,
      nome/telefone/bairro opcionais, data/hora, GPS opcional, fotos e
      arquivos, histórico do endereço, origem/autoria, lixeira.
- [ ] 6. Cópia de segurança/restauração cifrada sem duplicar + lembrete.
- [ ] 7. Papéis coletor/central/ambos, pareamento por QR/código e
      sincronização somente na rede local, com permissão por aparelho,
      manifesto incremental, conflito explícito e confirmação.
- [ ] 8. GUI Flutter (Android, Linux e Windows): Material 3, menu hambúrguer,
      tema, primeiro uso/tutorial, compartilhar, widget, biometria.
- [ ] 9. Configurações, Sobre, espaço usado, pendente/resolvido opcional.
- [ ] 10. Endurecimento: revisão red/blue, testes negativos, fuzzing,
      SBOM, acessibilidade, desempenho em aparelho fraco, rota real.
- [ ] 11. Release assinada e build reprodutível com hash, incluindo
      instalador/MSIX Windows assinado; decidir abertura do
      repositório e publicação.

Fora da v1: iOS, web, conta, nuvem/sincronização online, relatório
formal, áudio, OCR, mapa embutido, assinatura/pago.
