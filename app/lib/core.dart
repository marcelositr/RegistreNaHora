// Ponte FFI com o core (librnh.so). Nenhuma regra de negócio aqui.
import 'dart:ffi';

import 'package:ffi/ffi.dart';

typedef _ExisteCofre = Int32 Function(Pointer<Utf8>);
typedef _Iniciar = Int32 Function(Pointer<Utf8>, Pointer<Utf8>, Pointer<Utf8>,
    Pointer<Utf8>, Pointer<Pointer<Utf8>>);
typedef _Abrir = Pointer<Void> Function(Pointer<Utf8>, Pointer<Utf8>);
typedef _Texto = Pointer<Utf8> Function(Pointer<Void>);
typedef _TextoArg = Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>);
typedef _Novo = Int32 Function(
    Pointer<Void>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Pointer<Utf8>,
    Double,
    Double);
typedef _AbrirComCodigo = Pointer<Void> Function(
    Pointer<Utf8>, Pointer<Utf8>, Pointer<Utf8>);
typedef _Exportar = Int32 Function(Pointer<Void>, Pointer<Utf8>, Pointer<Utf8>);
typedef _TipoOcultar = Int32 Function(Pointer<Void>, Pointer<Utf8>, Int32);
typedef _Copia = Int32 Function(Pointer<Void>, Pointer<Utf8>);
typedef _Liberar = Void Function(Pointer<Utf8>);

extension on String {
  T comUtf8<T>(T Function(Pointer<Utf8>) uso) {
    final ponteiro = toNativeUtf8();
    try {
      return uso(ponteiro);
    } finally {
      calloc.free(ponteiro);
    }
  }
}

class Core {
  Core() : _lib = DynamicLibrary.open('librnh.so');

  final DynamicLibrary _lib;
  Pointer<Void> _app = nullptr;

  bool get aberto => _app != nullptr;

  String _ler(Pointer<Utf8> texto) {
    final valor = texto.toDartString();
    _lib.lookupFunction<_Liberar, void Function(Pointer<Utf8>)>(
        'rnh_liberar_texto')(texto);
    return valor;
  }

  bool existeCofre(String pasta) => pasta.comUtf8((p) =>
      _lib.lookupFunction<_ExisteCofre, int Function(Pointer<Utf8>)>(
          'rnh_existe_cofre')(p) ==
      1);

  String? iniciar(String pasta, String nome, String area, String senha) {
    final codigo = calloc<Pointer<Utf8>>();
    final resultado = pasta.comUtf8((p) => nome.comUtf8((n) =>
        area.comUtf8((a) => senha.comUtf8((s) => _lib.lookupFunction<
                _Iniciar,
                int Function(Pointer<Utf8>, Pointer<Utf8>, Pointer<Utf8>,
                    Pointer<Utf8>, Pointer<Pointer<Utf8>>)>('rnh_iniciar')(
            p, n, a, s, codigo)))));
    if (resultado != 0) {
      calloc.free(codigo);
      return null;
    }
    final texto = _ler(codigo.value);
    calloc.free(codigo);
    return texto;
  }

  bool abrir(String pasta, String senha) {
    _app = pasta.comUtf8((p) => senha.comUtf8((s) => _lib.lookupFunction<
            _Abrir, Pointer<Void> Function(Pointer<Utf8>, Pointer<Utf8>)>(
        'rnh_abrir')(p, s)));
    return aberto;
  }

  List<String> tipos() => _ler(_lib
          .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
              'rnh_tipos')(_app))
      .split('\n')
      .where((t) => t.isNotEmpty)
      .toList();

  List<String> sugerirRuas(String prefixo) => prefixo.comUtf8((p) => _ler(_lib
          .lookupFunction<_TextoArg,
              Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>)>(
              'rnh_sugerir_ruas')(_app, p))
      .split('\n')
      .where((r) => r.isNotEmpty)
      .toList());

  bool abrirComCodigo(String pasta, String codigo, String novaSenha) {
    _app = pasta.comUtf8((p) => codigo.comUtf8((c) => novaSenha.comUtf8((n) =>
        _lib.lookupFunction<
                _AbrirComCodigo,
                Pointer<Void> Function(
                    Pointer<Utf8>, Pointer<Utf8>, Pointer<Utf8>)>(
            'rnh_abrir_com_codigo')(p, c, n))));
    return aberto;
  }

  bool novo(String rua, String numero, String tipo, String descricao,
      String bairro, String nome, String telefone, List<String> fotos,
      double latitude, double longitude) {
    final campos = [
      rua,
      numero,
      tipo,
      descricao,
      bairro,
      nome,
      telefone,
      fotos.join('\n')
    ]
        .map((c) => c.toNativeUtf8())
        .toList();
    try {
      final funcao = _lib.lookupFunction<
          _Novo,
          int Function(
              Pointer<Void>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              Pointer<Utf8>,
              double,
              double)>('rnh_novo');
      return funcao(_app, campos[0], campos[1], campos[2], campos[3],
              campos[4], campos[5], campos[6], campos[7], latitude,
              longitude) ==
          0;
    } finally {
      for (final campo in campos) {
        calloc.free(campo);
      }
    }
  }

  List<List<String>> buscar(String texto) => texto.comUtf8((t) => _ler(_lib
          .lookupFunction<_TextoArg,
              Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>)>(
              'rnh_buscar')(_app, t))
      .split('\n')
      .where((l) => l.isNotEmpty)
      .map((l) => l.split('\t'))
      .toList());

  String mostrar(String id) => id.comUtf8((i) => _ler(_lib.lookupFunction<
          _TextoArg, Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>)>(
      'rnh_mostrar')(_app, i)));

  List<List<String>> anexos(String registroId) => registroId.comUtf8((i) =>
      _ler(_lib.lookupFunction<_TextoArg,
              Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>)>(
              'rnh_anexos')(_app, i))
          .split('\n')
          .where((l) => l.isNotEmpty)
          .map((l) => l.split('\t'))
          .toList());

  bool exportarAnexo(String anexoId, String destino) =>
      anexoId.comUtf8((a) => destino.comUtf8((d) => _lib.lookupFunction<
                  _Exportar,
                  int Function(Pointer<Void>, Pointer<Utf8>, Pointer<Utf8>)>(
              'rnh_exportar_anexo')(_app, a, d) ==
          0));

  List<List<String>> tiposDetalhe() => _ler(_lib
          .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
              'rnh_tipos_detalhe')(_app))
      .split('\n')
      .where((l) => l.isNotEmpty)
      .map((l) => l.split('\t'))
      .toList();

  bool tipoAdicionar(String nome) => nome.comUtf8((n) => _lib.lookupFunction<
              _Copia, int Function(Pointer<Void>, Pointer<Utf8>)>(
          'rnh_tipo_adicionar')(_app, n) ==
      0);

  bool tipoRenomear(String atual, String novo) => atual.comUtf8((a) =>
      novo.comUtf8((n) => _lib.lookupFunction<
                  _Exportar,
                  int Function(Pointer<Void>, Pointer<Utf8>, Pointer<Utf8>)>(
              'rnh_tipo_renomear')(_app, a, n) ==
          0));

  // 0 excluiu, 2 está em uso, 1 erro
  int tipoExcluir(String nome) => nome.comUtf8((n) => _lib.lookupFunction<
          _Copia, int Function(Pointer<Void>, Pointer<Utf8>)>(
      'rnh_tipo_excluir')(_app, n));

  bool tipoOcultar(String nome, bool oculto) => nome.comUtf8((n) =>
      _lib.lookupFunction<_TipoOcultar,
              int Function(Pointer<Void>, Pointer<Utf8>, int)>(
          'rnh_tipo_ocultar')(_app, n, oculto ? 1 : 0) ==
      0);

  bool trocarSenha(String atual, String nova) => atual.comUtf8((a) =>
      nova.comUtf8((n) => _lib.lookupFunction<
                  _Exportar,
                  int Function(Pointer<Void>, Pointer<Utf8>, Pointer<Utf8>)>(
              'rnh_trocar_senha')(_app, a, n) ==
          0));

  bool excluir(String id) => id.comUtf8((i) =>
      _lib.lookupFunction<_Copia, int Function(Pointer<Void>, Pointer<Utf8>)>(
          'rnh_excluir')(_app, i) ==
      0);

  bool restaurar(String id) => id.comUtf8((i) =>
      _lib.lookupFunction<_Copia, int Function(Pointer<Void>, Pointer<Utf8>)>(
          'rnh_restaurar')(_app, i) ==
      0);

  List<List<String>> lixeira() => _ler(_lib
          .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
              'rnh_lixeira')(_app))
      .split('\n')
      .where((l) => l.isNotEmpty)
      .map((l) => l.split('\t'))
      .toList();

  bool copiaCriar(String caminho) => caminho.comUtf8((c) =>
      _lib.lookupFunction<_Copia, int Function(Pointer<Void>, Pointer<Utf8>)>(
              'rnh_copia_criar')(_app, c) ==
          0);

  bool copiaRestaurar(String caminho) => caminho.comUtf8((c) =>
      _lib.lookupFunction<_Copia, int Function(Pointer<Void>, Pointer<Utf8>)>(
              'rnh_copia_restaurar')(_app, c) ==
          0);

  String impressao() => _ler(_lib
      .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
          'rnh_impressao')(_app));

  List<List<String>> pares() => _ler(_lib
          .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
              'rnh_pares')(_app))
      .split('\n')
      .where((l) => l.isNotEmpty)
      .map((l) => l.split('\t'))
      .toList();

  bool parear(String nome, String impressao) => nome.comUtf8((n) =>
      impressao.comUtf8((i) => _lib.lookupFunction<_Exportar,
                  int Function(Pointer<Void>, Pointer<Utf8>, Pointer<Utf8>)>(
              'rnh_parear')(_app, n, i) ==
          0));

  String sincronizar(String endereco) => endereco.comUtf8((e) => _ler(_lib
      .lookupFunction<_TextoArg,
          Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>)>(
          'rnh_sincronizar')(_app, e)));

  // Centrais achadas na rede local: [nome, endereço, impressão].
  List<List<String>> buscarCentrais() => _ler(_lib
          .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
              'rnh_buscar_centrais')(_app))
      .split('\n')
      .where((l) => l.isNotEmpty && !l.startsWith('erro'))
      .map((l) => l.split('\t'))
      .where((p) => p.length == 3)
      .toList();

  // Começa o pareamento; devolve o código de 6 dígitos ou "erro: ...".
  String iniciarPareamento(String nome, String endereco, String impressao) =>
      nome.comUtf8((n) => endereco.comUtf8((e) => impressao.comUtf8((i) =>
          _ler(_lib.lookupFunction<
                  Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>,
                      Pointer<Utf8>, Pointer<Utf8>),
                  Pointer<Utf8> Function(Pointer<Void>, Pointer<Utf8>,
                      Pointer<Utf8>, Pointer<Utf8>)>(
              'rnh_iniciar_pareamento')(_app, n, e, i)))));

  String confirmarPareamento() => _ler(_lib
      .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
          'rnh_confirmar_pareamento')(_app));

  void cancelarPareamento() => _lib.lookupFunction<Void Function(Pointer<Void>),
      void Function(Pointer<Void>)>('rnh_cancelar_pareamento')(_app);

  // Acha a central pareada na rede e sincroniza, sem endereço digitado.
  String sincronizarAutomatico() => _ler(_lib
      .lookupFunction<_Texto, Pointer<Utf8> Function(Pointer<Void>)>(
          'rnh_sincronizar_automatico')(_app));
}
