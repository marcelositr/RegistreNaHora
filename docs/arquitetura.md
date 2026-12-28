# Arquitetura

## Stack (fechada em 2026-12-28)

- Kotlin nativo + Jetpack Compose (Material 3), módulo único.
- Room sobre SQLite cifrado (SQLCipher); anexos como arquivos cifrados
  AES-GCM na área privada do app; Android Keystore; biometria opcional.
- Câmera, galeria, vídeo e arquivos pelos seletores do Android;
  GPS pelo LocationManager, sem Google Play Services.
- Compartilhar por Intent nativo com FileProvider; backup em arquivo
  único cifrado via seletor de arquivos do sistema.
- Sem permissão de internet, Firebase, analytics ou anúncio.
- Android mínimo 8.0 (API 26). Testes unitários e de tela.

## Dados

Tabelas separadas: ocorrências (metadados), anexos (arquivo cifrado +
miniatura), categorias, configurações/chaves. Anexo é lido sob demanda,
nunca junto da lista. Lista carrega em lotes com total localizado.

Ocorrência: id próprio (UUID), rua, número, bairro opcional, categoria
única, descrição, nome/telefone opcionais, data/hora de criação imutável,
data de edição, GPS opcional, status opcional, anexos, lixeira (30 dias).

## Segurança

Chave-mestra aleatória cifra banco e anexos. Senha e código de recuperação
apenas destrancam a chave (derivação lenta), então trocar a senha não
recifra tudo. Bloqueio automático configurável (padrão 5 min), espera
crescente após erros, conteúdo escondido nos apps recentes.

## Backup

Arquivo único cifrado com a senha do app: registros, categorias,
configurações e anexos. Restaurar mescla sem duplicar pelo id da
ocorrência; substituir tudo só com confirmação explícita. Lembrete
gentil quando acumular registro sem backup.
