// RNH — Registre na Hora. A tela é cliente do core: nenhuma regra
// de negócio mora aqui.
import 'dart:io';

// hide Size: o Size da tela colide com o Size do dart:ffi.
import 'package:flutter/material.dart' hide Size;
import 'package:flutter/services.dart';
import 'package:geolocator/geolocator.dart';
import 'package:file_picker/file_picker.dart';
import 'package:image_picker/image_picker.dart';
import 'package:local_auth/local_auth.dart';
import 'package:flutter_secure_storage/flutter_secure_storage.dart';
import 'package:path_provider/path_provider.dart';
import 'package:share_plus/share_plus.dart';

import 'core.dart';

void main() => runApp(const RnhApp());

class RnhApp extends StatefulWidget {
  const RnhApp({super.key});

  @override
  State<RnhApp> createState() => _RnhAppState();
}

class _RnhAppState extends State<RnhApp> {
  ThemeMode _tema = ThemeMode.system;

  @override
  Widget build(BuildContext context) {
    // Contraste forte para sol a pino: nada de cinza clarinho.
    ThemeData tema(Brightness brilho) {
      final cores = ColorScheme.fromSeed(
          seedColor: const Color(0xFF086CD6), brightness: brilho);
      // Um tema só para o app inteiro: campo, botão, chip, diálogo e
      // lista nascem daqui. Tela nenhuma inventa tamanho próprio.
      return ThemeData(
        useMaterial3: true,
        colorScheme: cores,
        inputDecorationTheme: InputDecorationTheme(
          border: OutlineInputBorder(
              borderRadius: BorderRadius.circular(12)),
          contentPadding:
              const EdgeInsets.symmetric(horizontal: 16, vertical: 16),
        ),
        filledButtonTheme: FilledButtonThemeData(
          style: FilledButton.styleFrom(
            minimumSize: const Size(88, 52),
            textStyle:
                const TextStyle(fontSize: 16, fontWeight: FontWeight.w600),
          ),
        ),
        outlinedButtonTheme: OutlinedButtonThemeData(
          style: OutlinedButton.styleFrom(
              minimumSize: const Size(88, 48)),
        ),
        chipTheme: ChipThemeData(
          shape: RoundedRectangleBorder(
              borderRadius: BorderRadius.circular(8)),
        ),
        appBarTheme: AppBarTheme(
          backgroundColor: cores.surface,
          foregroundColor: cores.onSurface,
          titleTextStyle: TextStyle(
              color: cores.onSurface,
              fontSize: 20,
              fontWeight: FontWeight.w600),
        ),
        dialogTheme: DialogThemeData(
          shape: RoundedRectangleBorder(
              borderRadius: BorderRadius.circular(28)),
        ),
        listTileTheme: const ListTileThemeData(
          contentPadding: EdgeInsets.symmetric(horizontal: 16),
          minTileHeight: 56,
        ),
        snackBarTheme: SnackBarThemeData(
          behavior: SnackBarBehavior.floating,
          shape: RoundedRectangleBorder(
              borderRadius: BorderRadius.circular(12)),
        ),
        dividerTheme: DividerThemeData(color: cores.outlineVariant),
      );
    }
    return MaterialApp(
      title: 'RNH',
      theme: tema(Brightness.light),
      darkTheme: tema(Brightness.dark),
      themeMode: _tema,
      home: PortaDeEntrada(
        aoTrocarTema: (tema) => setState(() => _tema = tema),
        temaAtual: _tema,
      ),
    );
  }
}

class PortaDeEntrada extends StatefulWidget {
  const PortaDeEntrada(
      {super.key, required this.aoTrocarTema, required this.temaAtual});

  final void Function(ThemeMode) aoTrocarTema;
  final ThemeMode temaAtual;

  @override
  State<PortaDeEntrada> createState() => _PortaDeEntradaState();
}

class _PortaDeEntradaState extends State<PortaDeEntrada> {
  final _core = Core();
  String? _pasta;
  bool _temCofre = false;
  bool _carregando = true;

  @override
  void initState() {
    super.initState();
    _preparar();
  }

  Future<void> _preparar() async {
    final documentos = await getApplicationDocumentsDirectory();
    _pasta = '${documentos.path}/rnh';
    await Directory(_pasta!).create(recursive: true);
    setState(() {
      _temCofre = _core.existeCofre(_pasta!);
      _carregando = false;
    });
  }

  @override
  Widget build(BuildContext context) {
    if (_carregando) {
      return const Scaffold(body: Center(child: CircularProgressIndicator()));
    }
    if (_core.aberto) {
      return TelaPrincipal(
          core: _core,
          pasta: _pasta!,
          aoTrocarTema: widget.aoTrocarTema,
          temaAtual: widget.temaAtual);
    }
    if (_temCofre) {
      return TelaDeBloqueio(
        aoDestrancar: (senha) {
          if (_core.abrir(_pasta!, senha)) {
            setState(() {});
            return true;
          }
          return false;
        },
        aoDestrancarComCodigo: (codigo, novaSenha) {
          if (_core.abrirComCodigo(_pasta!, codigo, novaSenha)) {
            setState(() {});
            return true;
          }
          return false;
        },
      );
    }
    return TelaDePrimeiroUso(
      aoCriar: (nome, area, senha) async {
        final codigo = _core.iniciar(_pasta!, nome, area, senha);
        if (codigo == null) return null;
        _core.abrir(_pasta!, senha);
        return codigo;
      },
      aoTerminar: () => setState(() => _temCofre = true),
    );
  }
}

class TelaDePrimeiroUso extends StatefulWidget {
  const TelaDePrimeiroUso(
      {super.key, required this.aoCriar, required this.aoTerminar});

  final Future<String?> Function(String, String, String) aoCriar;
  final VoidCallback aoTerminar;

  @override
  State<TelaDePrimeiroUso> createState() => _TelaDePrimeiroUsoState();
}

class _TelaDePrimeiroUsoState extends State<TelaDePrimeiroUso> {
  final _nome = TextEditingController();
  final _senha = TextEditingController();
  final _confirmar = TextEditingController();
  bool _mostrarSenha = false;
  String _area = 'leitura';
  String? _codigo;

  @override
  Widget build(BuildContext context) {
    if (_codigo != null) {
      return Scaffold(
        appBar: AppBar(title: const Text('Guarde este código')),
        body: Padding(
          padding: const EdgeInsets.all(16),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.stretch,
            children: [
              const Text('Se esquecer a senha, só este código abre seus '
                  'registros. Anote num papel e guarde longe do celular.'),
              const SizedBox(height: 24),
              SelectableText(_codigo!,
                  style: Theme.of(context).textTheme.headlineSmall,
                  textAlign: TextAlign.center),
              const SizedBox(height: 24),
              OutlinedButton.icon(
                icon: const Icon(Icons.copy),
                label: const Text('Copiar código'),
                onPressed: () =>
                    Clipboard.setData(ClipboardData(text: _codigo!)),
              ),
              OutlinedButton.icon(
                icon: const Icon(Icons.share),
                label: const Text('Compartilhar código'),
                onPressed: () => SharePlus.instance.share(ShareParams(
                    text: 'Código de recuperação do RNH: $_codigo')),
              ),
              OutlinedButton.icon(
                icon: const Icon(Icons.save),
                label: const Text('Guardar em arquivo .txt'),
                onPressed: () async {
                  final documentos =
                      await getApplicationDocumentsDirectory();
                  final arquivo =
                      File('${documentos.path}/codigo-rnh.txt');
                  await arquivo.writeAsString(
                      'Código de recuperação do RNH\n$_codigo\n');
                  await SharePlus.instance.share(ShareParams(
                      files: [XFile(arquivo.path)],
                      text: 'Código de recuperação do RNH'));
                },
              ),
              const Spacer(),
              FilledButton(
                  onPressed: widget.aoTerminar,
                  child: const Text('Guardei, começar')),
            ],
          ),
        ),
      );
    }
    return Scaffold(
      appBar: AppBar(title: const Text('RNH — Registre na Hora')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          const Text('Viu, registrou, provou. Sem conta, sem nuvem: '
              'seus registros ficam só neste aparelho, cifrados.'),
          const SizedBox(height: 24),
          TextField(
              controller: _nome,
              decoration: const InputDecoration(labelText: 'Seu nome')),
          const SizedBox(height: 16),
          const Text('Sua área de trabalho'),
          Wrap(
            spacing: 8,
            children: [
              for (final (valor, rotulo) in [
                ('leitura', 'Leitura'),
                ('entrega', 'Entrega'),
                ('tecnico', 'Técnico'),
                ('fiscal', 'Fiscal'),
                ('outro', 'Outro'),
              ])
                ChoiceChip(
                  label: Text(rotulo),
                  selected: _area == valor,
                  onSelected: (_) => setState(() => _area = valor),
                ),
            ],
          ),
          const SizedBox(height: 16),
          TextField(
            controller: _senha,
            obscureText: !_mostrarSenha,
            decoration: InputDecoration(
              labelText: 'Senha do app',
              helperText: 'É ela que cifra tudo.',
              suffixIcon: IconButton(
                icon: Icon(_mostrarSenha
                    ? Icons.visibility_off
                    : Icons.visibility),
                onPressed: () =>
                    setState(() => _mostrarSenha = !_mostrarSenha),
              ),
            ),
          ),
          const SizedBox(height: 12),
          TextField(
            controller: _confirmar,
            obscureText: !_mostrarSenha,
            decoration: const InputDecoration(labelText: 'Repita a senha'),
          ),
          const SizedBox(height: 24),
          FilledButton(
            onPressed: () async {
              if (_nome.text.trim().isEmpty || _senha.text.length < 4) {
                ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
                    content: Text('Nome e senha de pelo menos 4 letras.')));
                return;
              }
              if (_senha.text != _confirmar.text) {
                ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
                    content: Text('As senhas não batem. Confere aí.')));
                return;
              }
              final codigo =
                  await widget.aoCriar(_nome.text.trim(), _area, _senha.text);
              if (codigo == null) {
                if (mounted) {
                  ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
                      content: Text('Não deu para criar o cofre.')));
                }
                return;
              }
              setState(() => _codigo = codigo);
            },
            child: const Text('Criar meu cofre'),
          ),
        ],
      ),
    );
  }
}

// Biometria: a senha fica no cofre seguro do Android (Keystore),
// liberada só depois da digital/rosto. Sem biometria no aparelho,
// o recurso simplesmente não aparece.
class Biometria {
  static const _cofre = FlutterSecureStorage();
  static final _auth = LocalAuthentication();

  static Future<bool> disponivel() async {
    try {
      return await _auth.canCheckBiometrics &&
          (await _auth.getAvailableBiometrics()).isNotEmpty;
    } catch (_) {
      return false;
    }
  }

  static Future<bool> ativada() async =>
      (await _cofre.read(key: 'senha_biometria')) != null;

  static Future<bool> ativar(String senha) async {
    try {
      final ok = await _auth.authenticate(
          localizedReason: 'Confirme para ativar a biometria no RNH',
          biometricOnly: true);
      if (!ok) return false;
      await _cofre.write(key: 'senha_biometria', value: senha);
      return true;
    } catch (_) {
      return false;
    }
  }

  static Future<void> desativar() =>
      _cofre.delete(key: 'senha_biometria');

  static Future<String?> destrancar() async {
    try {
      final ok = await _auth.authenticate(
          localizedReason: 'Destrancar o RNH', biometricOnly: true);
      if (!ok) return null;
      return _cofre.read(key: 'senha_biometria');
    } catch (_) {
      return null;
    }
  }
}

class TelaDeBloqueio extends StatefulWidget {
  const TelaDeBloqueio(
      {super.key,
      required this.aoDestrancar,
      required this.aoDestrancarComCodigo});

  final bool Function(String) aoDestrancar;
  final bool Function(String, String) aoDestrancarComCodigo;

  @override
  State<TelaDeBloqueio> createState() => _TelaDeBloqueioState();
}

class _TelaDeBloqueioState extends State<TelaDeBloqueio> {
  final _senha = TextEditingController();
  final _codigo = TextEditingController();
  final _novaSenha = TextEditingController();
  final _confirmarNova = TextEditingController();
  bool _errada = false;
  bool _mostrarSenha = false;
  int _errosDeSenha = 0;
  int _errosDeCodigo = 0;
  bool _soCodigo = false;
  bool _biometria = false;

  // A contagem mora em arquivo: fechar e abrir o app não zera nada.
  Future<File> _arquivoDeTentativas() async {
    final documentos = await getApplicationDocumentsDirectory();
    return File('${documentos.path}/rnh/tentativas.txt');
  }

  @override
  void initState() {
    super.initState();
    _carregarTentativas();
    Biometria.ativada().then((v) { if (mounted) setState(() => _biometria = v); });
  }

  Future<void> _carregarTentativas() async {
    final arquivo = await _arquivoDeTentativas();
    if (await arquivo.exists()) {
      final erros = int.tryParse((await arquivo.readAsString()).trim()) ?? 0;
      setState(() {
        _errosDeSenha = erros;
        _soCodigo = erros >= 5;
      });
    }
  }

  Future<void> _gravarTentativas(int erros) async {
    final arquivo = await _arquivoDeTentativas();
    await arquivo.writeAsString('$erros');
  }

  void _tentar() {
    if (_soCodigo) return;
    if (widget.aoDestrancar(_senha.text)) {
      _gravarTentativas(0);
      return;
    }
    setState(() {
      _errada = true;
      _errosDeSenha++;
      if (_errosDeSenha >= 5) _soCodigo = true;
    });
    _gravarTentativas(_errosDeSenha);
  }

  void _tentarCodigo() {
    if (_novaSenha.text.length < 4 || _novaSenha.text != _confirmarNova.text) {
      ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
          content: Text('Nova senha de pelo menos 4 letras, repetida igual.')));
      return;
    }
    if (widget.aoDestrancarComCodigo(_codigo.text.trim(), _novaSenha.text)) {
      _gravarTentativas(0);
      return;
    }
    setState(() => _errosDeCodigo++);
    ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
        content: Text('Código errado. Confere o papel e tenta de novo.')));
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          const SizedBox(height: 48),
          Text('RNH',
                style: Theme.of(context).textTheme.displayMedium,
                textAlign: TextAlign.center),
            const Text('Registre na Hora', textAlign: TextAlign.center),
            const SizedBox(height: 32),
            TextField(
              controller: _senha,
              enabled: !_soCodigo,
              obscureText: !_mostrarSenha,
              autofocus: true,
              onSubmitted: (_) => _tentar(),
              decoration: InputDecoration(
                labelText: 'Senha',
                errorText: _errada ? 'Senha errada' : null,
                suffixIcon: IconButton(
                  icon: Icon(_mostrarSenha
                      ? Icons.visibility_off
                      : Icons.visibility),
                  onPressed: () =>
                      setState(() => _mostrarSenha = !_mostrarSenha),
                ),
              ),
            ),
            if (_errosDeSenha > 0)
              Padding(
                padding: const EdgeInsets.only(top: 8),
                child: Text(
                    _soCodigo
                        ? 'Senha bloqueada. Agora só o código de recuperação abre.'
                        : 'Senha errada. Faltam ${5 - _errosDeSenha} '
                            'tentativa(s)${_errosDeSenha >= 3 ? ' — ou use o código abaixo' : ''}.',
                    textAlign: TextAlign.center),
              ),
            const SizedBox(height: 16),
            if (!_soCodigo)
              FilledButton(onPressed: _tentar, child: const Text('Abrir')),
            if (_biometria && !_soCodigo) ...[
              const SizedBox(height: 12),
              OutlinedButton(
                onPressed: () async {
                  final senha = await Biometria.destrancar();
                  if (senha != null && widget.aoDestrancar(senha)) {
                    _gravarTentativas(0);
                  }
                },
                child: const Text('Usar biometria'),
              ),
            ],
            if (_errosDeSenha >= 3 || _soCodigo) ...[
              const SizedBox(height: 24),
              const Divider(),
              const Text('Entrar com o código de recuperação',
                  textAlign: TextAlign.center),
              TextField(
                controller: _codigo,
                decoration: const InputDecoration(
                    labelText: 'Código de recuperação'),
              ),
              TextField(
                controller: _novaSenha,
                obscureText: !_mostrarSenha,
                decoration: const InputDecoration(labelText: 'Nova senha'),
              ),
              TextField(
                controller: _confirmarNova,
                obscureText: !_mostrarSenha,
                decoration:
                    const InputDecoration(labelText: 'Repita a nova senha'),
              ),
              const SizedBox(height: 12),
              FilledButton(
                  onPressed: _tentarCodigo,
                  child: const Text('Redefinir senha e abrir')),
            ],
        ],
      ),
    );
  }
}

class TelaPrincipal extends StatefulWidget {
  const TelaPrincipal(
      {super.key,
      required this.core,
      required this.pasta,
      required this.aoTrocarTema,
      required this.temaAtual});

  final Core core;
  final String pasta;
  final void Function(ThemeMode) aoTrocarTema;
  final ThemeMode temaAtual;

  @override
  State<TelaPrincipal> createState() => _TelaPrincipalState();
}

class _TelaPrincipalState extends State<TelaPrincipal> {
  int _aba = 0;

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar:
          AppBar(title: Text(_aba == 0 ? 'Novo registro' : 'Meus registros')),
      drawer: Drawer(
        child: ListView(
          children: [
            DrawerHeader(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                mainAxisAlignment: MainAxisAlignment.end,
                children: [
                  Text('RNH',
                      style: Theme.of(context).textTheme.headlineMedium),
                  Text('Registre na Hora',
                      style: Theme.of(context).textTheme.bodyMedium),
                ],
              ),
            ),
            ListTile(
              leading: const Icon(Icons.add),
              title: const Text('Novo registro'),
              onTap: () {
                setState(() => _aba = 0);
                Navigator.pop(context);
              },
            ),
            ListTile(
              leading: const Icon(Icons.list),
              title: const Text('Meus registros'),
              onTap: () {
                setState(() => _aba = 1);
                Navigator.pop(context);
              },
            ),
            ListTile(
              leading: const Icon(Icons.label),
              title: const Text('Tipos'),
              onTap: () {
                Navigator.pop(context);
                _mostrarTexto(
                    context, 'Tipos', widget.core.tipos().join('\n'));
              },
            ),
            ListTile(
              leading: const Icon(Icons.delete_outline),
              title: const Text('Lixeira'),
              onTap: () {
                Navigator.pop(context);
                Navigator.push(
                    context,
                    MaterialPageRoute<void>(
                        builder: (_) => TelaDaLixeira(core: widget.core)));
              },
            ),
            ListTile(
              leading: const Icon(Icons.sync),
              title: const Text('Central e aparelhos'),
              onTap: () {
                Navigator.pop(context);
                Navigator.push(
                    context,
                    MaterialPageRoute<void>(
                        builder: (_) => TelaDaCentral(core: widget.core)));
              },
            ),
            ListTile(
              leading: const Icon(Icons.settings),
              title: const Text('Configurações'),
              onTap: () {
                Navigator.pop(context);
                Navigator.push(
                  context,
                  MaterialPageRoute<void>(
                    builder: (context) => TelaDeConfiguracoes(
                      core: widget.core,
                      pasta: widget.pasta,
                      aoTrocarTema: widget.aoTrocarTema,
                      temaAtual: widget.temaAtual,
                    ),
                  ),
                );
              },
            ),
            ListTile(
              leading: const Icon(Icons.info),
              title: const Text('Sobre'),
              onTap: () {
                Navigator.pop(context);
                _mostrarTexto(
                    context,
                    'Sobre',
                    'RNH — Registre na Hora\nViu, registrou, provou.\n\n'
                        'Sem conta e sem nuvem. Seus registros ficam cifrados '
                        'neste aparelho e só saem quando você compartilha ou '
                        'faz cópia de segurança.\n\n'
                        'Licença AGPL-3.0\n'
                        'github.com/marcelositr/RegistreNaHora\n\n'
                        'Ícone: Papirus Icon Theme (GPL-3.0), '
                        'github.com/PapirusDevelopmentTeam/papirus-icon-theme');
              },
            ),
          ],
        ),
      ),
      body: _aba == 0
          ? TelaDeCaptura(core: widget.core)
          : TelaDeRegistros(core: widget.core),
    );
  }

  void _mostrarTexto(BuildContext context, String titulo, String texto) {
    showDialog<void>(
      context: context,
      builder: (context) => AlertDialog(
        title: Text(titulo),
        content: SingleChildScrollView(child: SelectableText(texto)),
        actions: [
          TextButton(
              onPressed: () => Navigator.pop(context),
              child: const Text('Fechar')),
        ],
      ),
    );
  }

  Future<void> _copia(BuildContext context) async {
    final caminho = '${widget.pasta}/copia.rnh';
    final escolha = await showDialog<String>(
      context: context,
      builder: (context) => SimpleDialog(
        title: const Text('Cópia de segurança'),
        children: [
          SimpleDialogOption(
              onPressed: () => Navigator.pop(context, 'criar'),
              child: const Text('Criar cópia e compartilhar')),
          SimpleDialogOption(
              onPressed: () => Navigator.pop(context, 'restaurar'),
              child: const Text('Restaurar de copia.rnh na pasta do app')),
        ],
      ),
    );
    if (!context.mounted || escolha == null) return;
    if (escolha == 'criar') {
      if (widget.core.copiaCriar(caminho)) {
        await SharePlus.instance.share(ShareParams(
            files: [XFile(caminho)], text: 'Cópia de segurança do RNH'));
      }
    } else {
      final ok = widget.core.copiaRestaurar(caminho);
      if (context.mounted) {
        ScaffoldMessenger.of(context).showSnackBar(SnackBar(
            content: Text(ok
                ? 'Cópia restaurada, sem duplicar.'
                : 'Não abriu a cópia. Confira o arquivo.')));
      }
    }
  }
}

class TelaDeCaptura extends StatefulWidget {
  const TelaDeCaptura({super.key, required this.core});

  final Core core;

  @override
  State<TelaDeCaptura> createState() => _TelaDeCapturaState();
}

class _TelaDeCapturaState extends State<TelaDeCaptura> {
  final _rua = TextEditingController();
  final _numero = TextEditingController();
  final _descricao = TextEditingController();
  final _bairro = TextEditingController();
  final _nome = TextEditingController();
  final _telefone = TextEditingController();
  String? _tipo;
  late final List<String> _tipos = widget.core.tipos();
  final List<String> _fotos = [];
  final List<String> _galeria = [];
  final List<String> _video = [];
  final List<String> _arquivo = [];
  List<String> get _anexos => [..._fotos, ..._galeria, ..._video, ..._arquivo];
  double _latitude = 0;
  double _longitude = 0;
  List<String> _sugestoes = [];

  @override
  Widget build(BuildContext context) {
    return ListView(
      padding: const EdgeInsets.all(16),
      children: [
        TextField(
          controller: _rua,
          decoration: const InputDecoration(labelText: 'Logradouro (Rua, Av., Pça...)'),
          onChanged: (texto) =>
              setState(() => _sugestoes = widget.core.sugerirRuas(texto)),
        ),
        for (final sugestao in _sugestoes)
          ListTile(
            dense: true,
            leading: const Icon(Icons.history),
            title: Text(sugestao),
            onTap: () => setState(() {
              _rua.text = sugestao;
              _sugestoes = [];
            }),
          ),
        const SizedBox(height: 12),
        TextField(
            controller: _numero,
            decoration:
                const InputDecoration(labelText: 'Número (ex.: 345 casa 1)')),
        const SizedBox(height: 16),
        Wrap(
          spacing: 8,
          runSpacing: 8,
          children: [
            for (final tipo in _tipos)
              ChoiceChip(
                label: Text(tipo),
                selected: _tipo == tipo,
                onSelected: (_) => setState(() => _tipo = tipo),
              ),
          ],
        ),
        const SizedBox(height: 12),
        TextField(
            controller: _descricao,
            maxLines: 3,
            decoration: const InputDecoration(labelText: 'Descrição')),
        const SizedBox(height: 12),
        Row(
          children: [
            Expanded(
              child: OutlinedButton.icon(
                icon: const Icon(Icons.photo_camera),
                label: Text('Foto (${_fotos.length}/3)'),
                onPressed: _fotos.length >= 3
                    ? null
                    : () async {
                  try {
                    final imagem = await ImagePicker().pickImage(
                        source: ImageSource.camera,
                        maxWidth: 1024,
                        imageQuality: 60,
                        requestFullMetadata: false);
                    if (imagem != null) setState(() => _fotos.add(imagem.path));
                  } catch (_) {
                    if (mounted) {
                      ScaffoldMessenger.of(context).showSnackBar(
                          const SnackBar(
                              content: Text('A câmera não respondeu.')));
                    }
                  }
                },
              ),
            ),
            const SizedBox(width: 8),
            Expanded(
              child: OutlinedButton.icon(
                icon: const Icon(Icons.photo_library),
                label: Text('Galeria/Print (${_galeria.length}/1)'),
                onPressed: _galeria.isNotEmpty
                    ? null
                    : () async {
                  try {
                    final imagem = await ImagePicker().pickImage(
                        source: ImageSource.gallery,
                        maxWidth: 1024,
                        imageQuality: 60,
                        requestFullMetadata: false);
                    if (imagem != null) setState(() => _galeria.add(imagem.path));
                  } catch (_) {
                    if (mounted) {
                      ScaffoldMessenger.of(context).showSnackBar(
                          const SnackBar(
                              content: Text('A galeria não respondeu.')));
                    }
                  }
                },
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: OutlinedButton.icon(
                icon: const Icon(Icons.videocam),
                label: Text('Vídeo (${_video.length}/1)'),
                onPressed: _video.isNotEmpty
                    ? null
                    : () async {
                  try {
                    final video = await ImagePicker().pickVideo(
                        source: ImageSource.camera,
                        maxDuration: const Duration(seconds: 30));
                    if (video != null) {
                      setState(() => _video.add(video.path));
                    }
                  } catch (_) {
                    if (mounted) {
                      ScaffoldMessenger.of(context).showSnackBar(
                          const SnackBar(
                              content: Text('A câmera não respondeu.')));
                    }
                  }
                },
              ),
            ),
            const SizedBox(width: 8),
            Expanded(
              child: OutlinedButton.icon(
                icon: const Icon(Icons.attach_file),
                label: Text('Arquivo (${_arquivo.length}/1)'),
                onPressed: _arquivo.isNotEmpty
                    ? null
                    : () async {
                  final arquivo = await FilePicker.pickFile(
                      type: FileType.custom,
                      allowedExtensions: [
                        'pdf', 'doc', 'docx', 'xls', 'xlsx', 'txt', 'odt'
                      ]);
                  final caminho = arquivo?.path;
                  if (caminho != null) {
                    setState(() => _arquivo.add(caminho));
                  }
                },
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        OutlinedButton.icon(
          icon: const Icon(Icons.my_location),
          label: Text(_latitude == 0 && _longitude == 0
              ? 'Marcar GPS'
              : 'GPS ✓ ${_latitude.toStringAsFixed(5)}, '
                  '${_longitude.toStringAsFixed(5)}'),
          onPressed: () async {
            var permissao = await Geolocator.checkPermission();
            if (permissao == LocationPermission.denied) {
              permissao = await Geolocator.requestPermission();
            }
            if (permissao == LocationPermission.denied ||
                permissao == LocationPermission.deniedForever) {
              if (mounted) {
                ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
                    content: Text('Sem permissão de localização.')));
              }
              return;
            }
            final posicao = await Geolocator.getCurrentPosition();
            setState(() {
              _latitude = posicao.latitude;
              _longitude = posicao.longitude;
            });
          },
        ),
        if (_anexos.isNotEmpty)
          Wrap(
            spacing: 8,
            children: [
              for (var i = 0; i < _fotos.length; i++)
                Chip(
                  label: Text('Foto ${i + 1}'),
                  onDeleted: () => setState(() => _fotos.removeAt(i)),
                ),
              for (var i = 0; i < _galeria.length; i++)
                Chip(
                  label: const Text('Print'),
                  onDeleted: () => setState(() => _galeria.removeAt(i)),
                ),
              for (var i = 0; i < _video.length; i++)
                Chip(
                  label: const Text('Vídeo'),
                  onDeleted: () => setState(() => _video.removeAt(i)),
                ),
              for (var i = 0; i < _arquivo.length; i++)
                Chip(
                  label: Text(_arquivo[i].split('/').last),
                  onDeleted: () => setState(() => _arquivo.removeAt(i)),
                ),
            ],
          ),
        ExpansionTile(
          title: const Text('Mais detalhes'),
          children: [
            TextField(
                controller: _bairro,
                decoration: const InputDecoration(labelText: 'Bairro')),
            TextField(
                controller: _nome,
                decoration: const InputDecoration(labelText: 'Nome da pessoa')),
            TextField(
                controller: _telefone,
                keyboardType: TextInputType.phone,
                decoration: const InputDecoration(labelText: 'Telefone')),
          ],
        ),
        const SizedBox(height: 16),
        FilledButton(
          onPressed: _salvar,
          child: const Text('Salvar registro'),
        ),
      ],
    );
  }

  void _salvar() {
    if (_rua.text.trim().isEmpty ||
        _numero.text.trim().isEmpty ||
        _tipo == null) {
      ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(content: Text('Logradouro, número e tipo são o mínimo.')));
      return;
    }
    final ok = widget.core.novo(
        _rua.text.trim(),
        _numero.text.trim(),
        _tipo!,
        _descricao.text,
        _bairro.text,
        _nome.text,
        _telefone.text,
        _anexos,
        _latitude,
        _longitude);
    ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(ok ? 'Registrado ✓' : 'Não salvou.')));
    if (ok) {
      setState(() {
        _rua.clear();
        _numero.clear();
        _descricao.clear();
        _bairro.clear();
        _nome.clear();
        _telefone.clear();
        _fotos.clear();
        _galeria.clear();
        _video.clear();
        _arquivo.clear();
        _latitude = 0;
        _longitude = 0;
        _sugestoes = [];
      });
    }
  }
}

class TelaDeRegistros extends StatefulWidget {
  const TelaDeRegistros({super.key, required this.core});

  final Core core;

  @override
  State<TelaDeRegistros> createState() => _TelaDeRegistrosState();
}

class _TelaDeRegistrosState extends State<TelaDeRegistros> {
  String _busca = '';
  List<List<String>>? _resultados;

  @override
  Widget build(BuildContext context) {
    final registros = _resultados ??= widget.core.buscar(_busca);
    return Column(
      children: [
        Padding(
          padding: const EdgeInsets.all(16),
          child: SearchBar(
            hintText: 'Buscar logradouro, número, tipo...',
            onChanged: (texto) {
              _busca = texto;
              Future.delayed(const Duration(milliseconds: 300), () {
                if (mounted && _busca == texto) {
                  setState(() => _resultados = widget.core.buscar(texto));
                }
              });
            },
          ),
        ),
        Expanded(
          child: registros.isEmpty
              ? Center(
                  child: Column(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      Icon(Icons.inbox_outlined,
                          size: 48,
                          color: Theme.of(context).colorScheme.outline),
                      const SizedBox(height: 8),
                      const Text('Nada por aqui ainda.'),
                    ],
                  ),
                )
              : ListView.builder(
                  itemCount: registros.length,
                  itemBuilder: (context, indice) {
                    final r = registros[indice];
                    return Column(
                      children: [
                        ListTile(
                      title: Text('${r[2]}, ${r[3]}'),
                      subtitle: Text('${r[1]} · ${r[4]}\n${r[5]}'),
                      isThreeLine: true,
                          onTap: () => _detalhe(context, r[0]),
                        ),
                        const Divider(height: 1),
                      ],
                    );
                  },
                ),
        ),
      ],
    );
  }

  Future<List<String>> _exportarAnexos(String id) async {
    final temporaria = await getTemporaryDirectory();
    final caminhos = <String>[];
    for (final anexo in widget.core.anexos(id)) {
      final destino = '${temporaria.path}/${anexo[1]}';
      if (widget.core.exportarAnexo(anexo[0], destino)) {
        caminhos.add(destino);
      }
    }
    return caminhos;
  }

  void _detalhe(BuildContext context, String id) {
    final texto = widget.core.mostrar(id);
    final anexos = widget.core.anexos(id);
    showDialog<void>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Registro'),
        content: SingleChildScrollView(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            mainAxisSize: MainAxisSize.min,
            children: [
              SelectableText(texto),
              if (anexos.isNotEmpty) ...[
                const SizedBox(height: 12),
                Text('Fotos e arquivos (${anexos.length})',
                    style: Theme.of(context).textTheme.titleSmall),
                for (final anexo in anexos)
                  ListTile(
                    dense: true,
                    leading: const Icon(Icons.image),
                    title: Text(anexo[1]),
                    trailing: const Icon(Icons.visibility),
                    onTap: () async {
                      final caminhos = await _exportarAnexos(id);
                      final caminho = caminhos.firstWhere(
                          (c) => c.endsWith(anexo[1]),
                          orElse: () => '');
                      if (caminho.isEmpty || !context.mounted) return;
                      showDialog<void>(
                        context: context,
                        builder: (context) => Dialog(
                          child: InteractiveViewer(
                              child: Image.file(File(caminho))),
                        ),
                      );
                    },
                  ),
              ],
            ],
          ),
        ),
        actions: [
          TextButton(
            onPressed: () {
              widget.core.excluir(id);
              Navigator.pop(context);
              setState(() => _resultados = null);
              ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
                  content: Text('Foi pra lixeira (30 dias).')));
            },
            child: const Text('Excluir'),
          ),
          TextButton(
            onPressed: () {
              Clipboard.setData(ClipboardData(text: texto));
              Navigator.pop(context);
            },
            child: const Text('Copiar'),
          ),
          FilledButton(
            onPressed: () async {
              Navigator.pop(context);
              final caminhos = await _exportarAnexos(id);
              await SharePlus.instance.share(ShareParams(
                text: texto,
                files: caminhos.map((c) => XFile(c)).toList(),
              ));
            },
            child: const Text('Compartilhar'),
          ),
        ],
      ),
    );
  }
}

class TelaDeConfiguracoes extends StatefulWidget {
  const TelaDeConfiguracoes(
      {super.key,
      required this.core,
      required this.pasta,
      required this.aoTrocarTema,
      required this.temaAtual});

  final Core core;
  final String pasta;
  final void Function(ThemeMode) aoTrocarTema;
  final ThemeMode temaAtual;

  @override
  State<TelaDeConfiguracoes> createState() => _TelaDeConfiguracoesState();
}

class _TelaDeConfiguracoesState extends State<TelaDeConfiguracoes> {
  final _atual = TextEditingController();
  final _nova = TextEditingController();
  final _confirmar = TextEditingController();
  bool _mostrar = false;

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Configurações')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          const Divider(height: 32),
          Text('Mudar senha',
              style: Theme.of(context).textTheme.titleMedium),
          TextField(
            controller: _atual,
            obscureText: !_mostrar,
            decoration: InputDecoration(
              labelText: 'Senha atual',
              suffixIcon: IconButton(
                icon: Icon(
                    _mostrar ? Icons.visibility_off : Icons.visibility),
                onPressed: () => setState(() => _mostrar = !_mostrar),
              ),
            ),
          ),
          TextField(
            controller: _nova,
            obscureText: !_mostrar,
            decoration: const InputDecoration(labelText: 'Nova senha'),
          ),
          TextField(
            controller: _confirmar,
            obscureText: !_mostrar,
            decoration:
                const InputDecoration(labelText: 'Repita a nova senha'),
          ),
          const SizedBox(height: 12),
          FilledButton(
            onPressed: () {
              if (_nova.text.length < 4 || _nova.text != _confirmar.text) {
                ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
                    content: Text(
                        'Nova senha de pelo menos 4 letras, repetida igual.')));
                return;
              }
              final ok = widget.core.trocarSenha(_atual.text, _nova.text);
              ScaffoldMessenger.of(context).showSnackBar(SnackBar(
                  content: Text(ok
                      ? 'Senha mudada ✓'
                      : 'Senha atual errada. Não mudou nada.')));
              if (ok) {
                _atual.clear();
                _nova.clear();
                _confirmar.clear();
              }
            },
            child: const Text('Mudar senha'),
          ),
          const Divider(height: 32),
          FutureBuilder<bool>(
            future: Biometria.disponivel(),
            builder: (context, disponivel) {
              if (disponivel.data != true) {
                return const ListTile(
                  leading: Icon(Icons.fingerprint),
                  title: Text('Biometria'),
                  subtitle: Text('Este aparelho não tem biometria cadastrada.'),
                );
              }
              return FutureBuilder<bool>(
                future: Biometria.ativada(),
                builder: (context, ativada) => SwitchListTile(
                  secondary: const Icon(Icons.fingerprint),
                  title: const Text('Destrancar com biometria'),
                  subtitle: const Text(
                      'A senha continua valendo; a digital só acelera.'),
                  value: ativada.data ?? false,
                  onChanged: (ligar) async {
                    if (!ligar) {
                      await Biometria.desativar();
                    } else {
                      final senha = await showDialog<String>(
                        context: context,
                        builder: (context) {
                          final campo = TextEditingController();
                          return AlertDialog(
                            title: const Text('Digite sua senha'),
                            content: TextField(
                                controller: campo, obscureText: true),
                            actions: [
                              TextButton(
                                  onPressed: () => Navigator.pop(context),
                                  child: const Text('Cancelar')),
                              FilledButton(
                                  onPressed: () =>
                                      Navigator.pop(context, campo.text),
                                  child: const Text('Ativar')),
                            ],
                          );
                        },
                      );
                      if (senha != null && senha.isNotEmpty) {
                        await Biometria.ativar(senha);
                      }
                    }
                    if (context.mounted) setState(() {});
                  },
                ),
              );
            },
          ),
          const Divider(height: 32),
          ListTile(
            leading: const Icon(Icons.label),
            title: const Text('Tipos de registro'),
            subtitle: const Text(
                'Cadastrar, editar, excluir e mostrar/ocultar na captura'),
            onTap: () => Navigator.push(
              context,
              MaterialPageRoute<void>(
                  builder: (context) => TelaDeTipos(core: widget.core)),
            ),
          ),
          ListTile(
            leading: const Icon(Icons.backup),
            title: const Text('Cópia de segurança'),
            subtitle: const Text('Criar e compartilhar, ou restaurar'),
            onTap: () async {
              final caminho = '${widget.pasta}/copia.rnh';
              final escolha = await showDialog<String>(
                context: context,
                builder: (context) => SimpleDialog(
                  title: const Text('Cópia de segurança'),
                  children: [
                    SimpleDialogOption(
                        onPressed: () => Navigator.pop(context, 'criar'),
                        child: const Text('Criar cópia e compartilhar')),
                    SimpleDialogOption(
                        onPressed: () => Navigator.pop(context, 'restaurar'),
                        child: const Text(
                            'Restaurar de copia.rnh na pasta do app')),
                  ],
                ),
              );
              if (!context.mounted || escolha == null) return;
              if (escolha == 'criar') {
                if (widget.core.copiaCriar(caminho)) {
                  await SharePlus.instance.share(ShareParams(
                      files: [XFile(caminho)],
                      text: 'Cópia de segurança do RNH'));
                }
              } else {
                final ok = widget.core.copiaRestaurar(caminho);
                if (context.mounted) {
                  ScaffoldMessenger.of(context).showSnackBar(SnackBar(
                      content: Text(ok
                          ? 'Cópia restaurada, sem duplicar.'
                          : 'Não abriu a cópia. Confira o arquivo.')));
                }
              }
            },
          ),
          ListTile(
            leading: const Icon(Icons.brightness_6),
            title: const Text('Tema'),
            subtitle: Text(switch (widget.temaAtual) {
              ThemeMode.system => 'Automático',
              ThemeMode.light => 'Claro (sol)',
              ThemeMode.dark => 'Escuro',
            }),
            onTap: () => widget.aoTrocarTema(switch (widget.temaAtual) {
              ThemeMode.system => ThemeMode.light,
              ThemeMode.light => ThemeMode.dark,
              ThemeMode.dark => ThemeMode.system,
            }),
          ),
          ListTile(
            leading: const Icon(Icons.school),
            title: const Text('Tutorial'),
            onTap: () => showDialog<void>(
              context: context,
              builder: (context) => AlertDialog(
                title: const Text('Tutorial'),
                content: const SingleChildScrollView(
                  child: Text('1. Logradouro, número e tipo: salvou.\n'
                      '2. Foto do talão ou do portão entra no registro.\n'
                      '3. Para achar depois, busque pelo logradouro.\n'
                      '4. Compartilhar manda texto e fotos pro WhatsApp.\n'
                      '5. Faça cópia de segurança de vez em quando.'),
                ),
                actions: [
                  TextButton(
                      onPressed: () => Navigator.pop(context),
                      child: const Text('Fechar')),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }
}

class TelaDeTipos extends StatefulWidget {
  const TelaDeTipos({super.key, required this.core});

  final Core core;

  @override
  State<TelaDeTipos> createState() => _TelaDeTiposState();
}

class _TelaDeTiposState extends State<TelaDeTipos> {
  final _novo = TextEditingController();

  @override
  Widget build(BuildContext context) {
    final tipos = widget.core.tiposDetalhe();
    return Scaffold(
      appBar: AppBar(title: const Text('Tipos de registro')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Row(
            children: [
              Expanded(
                child: TextField(
                  controller: _novo,
                  decoration:
                      const InputDecoration(labelText: 'Novo tipo'),
                ),
              ),
              FilledButton(
                onPressed: () {
                  if (_novo.text.trim().isEmpty) return;
                  widget.core.tipoAdicionar(_novo.text.trim());
                  _novo.clear();
                  setState(() {});
                },
                child: const Text('Cadastrar'),
              ),
            ],
          ),
          const SizedBox(height: 16),
          for (final tipo in tipos)
            ListTile(
              title: Text(tipo[0]),
              subtitle: Text(
                  '${tipo[2]} registro(s)${tipo[1] == '1' ? ' · oculto na captura' : ''}'),
              trailing: Row(
                mainAxisSize: MainAxisSize.min,
                children: [
                  IconButton(
                    icon: Icon(tipo[1] == '1'
                        ? Icons.visibility_off
                        : Icons.visibility),
                    tooltip: tipo[1] == '1' ? 'Mostrar' : 'Ocultar',
                    onPressed: () {
                      widget.core.tipoOcultar(tipo[0], tipo[1] != '1');
                      setState(() {});
                    },
                  ),
                  IconButton(
                    icon: const Icon(Icons.edit),
                    tooltip: 'Editar',
                    onPressed: () => _editar(tipo[0]),
                  ),
                  IconButton(
                    icon: const Icon(Icons.delete),
                    tooltip: 'Excluir',
                    onPressed: () {
                      final resultado = widget.core.tipoExcluir(tipo[0]);
                      ScaffoldMessenger.of(context).showSnackBar(SnackBar(
                          content: Text(resultado == 0
                              ? 'Tipo excluído.'
                              : resultado == 2
                                  ? 'Tem registro usando esse tipo. '
                                      'Oculta ele em vez de excluir.'
                                  : 'Não deu para excluir.')));
                      setState(() {});
                    },
                  ),
                ],
              ),
            ),
        ],
      ),
    );
  }

  Future<void> _editar(String atual) async {
    final controlador = TextEditingController(text: atual);
    final novo = await showDialog<String>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Editar tipo'),
        content: TextField(controller: controlador, autofocus: true),
        actions: [
          TextButton(
              onPressed: () => Navigator.pop(context),
              child: const Text('Cancelar')),
          FilledButton(
              onPressed: () => Navigator.pop(context, controlador.text),
              child: const Text('Salvar')),
        ],
      ),
    );
    if (novo != null && novo.trim().isNotEmpty) {
      widget.core.tipoRenomear(atual, novo.trim());
      setState(() {});
    }
  }
}


class TelaDaLixeira extends StatefulWidget {
  const TelaDaLixeira({super.key, required this.core});

  final Core core;

  @override
  State<TelaDaLixeira> createState() => _TelaDaLixeiraState();
}

class _TelaDaLixeiraState extends State<TelaDaLixeira> {
  @override
  Widget build(BuildContext context) {
    final itens = widget.core.lixeira();
    return Scaffold(
      appBar: AppBar(title: const Text('Lixeira')),
      body: itens.isEmpty
          ? const Center(child: Text('Lixeira vazia.'))
          : ListView(
              children: [
                for (final item in itens)
                  ListTile(
                    title: Text(item[1]),
                    subtitle: Text(item[2]),
                    trailing: IconButton(
                      icon: const Icon(Icons.restore_from_trash),
                      tooltip: 'Restaurar',
                      onPressed: () {
                        widget.core.restaurar(item[0]);
                        setState(() {});
                      },
                    ),
                  ),
              ],
            ),
    );
  }
}


// Central e aparelhos pareados: parear uma vez, sincronizar num toque.
class TelaDaCentral extends StatefulWidget {
  const TelaDaCentral({super.key, required this.core});
  final Core core;
  @override
  State<TelaDaCentral> createState() => _TelaDaCentralState();
}

class _TelaDaCentralState extends State<TelaDaCentral> {
  String _resultado = '';
  List<List<String>> _centrais = [];
  bool _buscando = false;
  bool _sincronizando = false;

  Future<void> _buscar() async {
    setState(() {
      _buscando = true;
      _resultado = 'Procurando a central na rede...';
    });
    final achadas = await Future(() => widget.core.buscarCentrais());
    if (!mounted) return;
    setState(() {
      _buscando = false;
      _centrais = achadas;
      _resultado = achadas.isEmpty
          ? 'Nenhuma central encontrada. No PC, rode "rnh central" e '
              'confira se os dois estão na mesma rede Wi-Fi.'
          : 'Toque na central para parear:';
    });
  }

  Future<void> _parear(List<String> central) async {
    setState(() => _resultado = 'Conectando em ${central[0]}...');
    final codigo = await Future(() =>
        widget.core.iniciarPareamento(central[0], central[1], central[2]));
    if (!mounted) return;
    if (codigo.startsWith('erro')) {
      setState(() => _resultado = codigo);
      return;
    }
    final confirmar = await showDialog<bool>(
      context: context,
      barrierDismissible: false,
      builder: (context) => AlertDialog(
        title: Text('Parear com ${central[0]}'),
        content: Text(
            'Código: $codigo\n\nConfira se o PC mostra o mesmo código. '
            'Se bater, confirme nos dois aparelhos.'),
        actions: [
          TextButton(
              onPressed: () => Navigator.pop(context, false),
              child: const Text('Cancelar')),
          FilledButton(
              onPressed: () => Navigator.pop(context, true),
              child: const Text('O código bate')),
        ],
      ),
    );
    if (!mounted) return;
    if (confirmar != true) {
      widget.core.cancelarPareamento();
      setState(() => _resultado = 'Pareamento cancelado.');
      return;
    }
    setState(() => _resultado =
        'Confirme também no PC (tecle s e Enter) para fechar o pareamento...');
    final resultado = await Future(() => widget.core.confirmarPareamento());
    if (!mounted) return;
    setState(() => _resultado = resultado == 'ok'
        ? 'Pareado com ${central[0]} ✓ Agora é só sincronizar.'
        : resultado);
  }

  Future<void> _sincronizar() async {
    setState(() {
      _sincronizando = true;
      _resultado = 'Procurando a central e sincronizando...';
    });
    final resultado =
        await Future(() => widget.core.sincronizarAutomatico());
    if (!mounted) return;
    setState(() {
      _sincronizando = false;
      _resultado = resultado.startsWith('erro')
          ? resultado
          : 'Sincronizado: enviei ${resultado.split(' ')[0]}, '
              'recebi ${resultado.split(' ')[1]} registro(s).';
    });
  }

  @override
  Widget build(BuildContext context) {
    final pares = widget.core.pares();
    return Scaffold(
      appBar: AppBar(title: const Text('Central e aparelhos')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text('Aparelhos pareados',
              style: Theme.of(context).textTheme.titleMedium),
          if (pares.isEmpty)
            const Text('Nenhum ainda. Busque a central para parear.'),
          for (final par in pares)
            ListTile(
              leading: const Icon(Icons.devices),
              title: Text(par[0]),
              subtitle: const Text('Pareado'),
            ),
          const SizedBox(height: 12),
          FilledButton.icon(
            onPressed: _buscando ? null : _buscar,
            icon: const Icon(Icons.wifi_find),
            label: const Text('Buscar central'),
          ),
          for (final central in _centrais)
            ListTile(
              leading: const Icon(Icons.computer),
              title: Text(central[0]),
              subtitle: Text(central[1]),
              trailing: const Icon(Icons.chevron_right),
              onTap: () => _parear(central),
            ),
          const Divider(height: 32),
          FilledButton.icon(
            onPressed: _sincronizando || pares.isEmpty ? null : _sincronizar,
            icon: const Icon(Icons.sync),
            label: const Text('Sincronizar agora'),
          ),
          if (_resultado.isNotEmpty) ...[
            const SizedBox(height: 16),
            Text(_resultado),
          ],
        ],
      ),
    );
  }
}
