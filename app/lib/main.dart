// Prova do item 4 do marco 0: Flutter chamando o core C++20 por FFI
// através da ABI C (core/include/rnh/rnh.h). Tela mínima de propósito:
// mostra a versão da ABI e normaliza uma rua usando o core, sem
// nenhuma regra de negócio no Dart.
import 'dart:ffi';

import 'package:ffi/ffi.dart';
import 'package:flutter/material.dart' hide Size;

typedef _AbiVersionNative = Uint32 Function();
typedef _NormalizarNative = Int32 Function(
    Pointer<Utf8>, Pointer<Utf8>, Size, Pointer<Size>);

class CoreRnh {
  CoreRnh() : _lib = DynamicLibrary.open('librnh.so');

  final DynamicLibrary _lib;

  int get versaoDaAbi =>
      _lib.lookupFunction<_AbiVersionNative, int Function()>(
          'rnh_abi_version')();

  String normalizarRua(String rua) {
    final normalizar = _lib.lookupFunction<_NormalizarNative,
        int Function(Pointer<Utf8>, Pointer<Utf8>, int, Pointer<Size>)>(
        'rnh_normalizar_rua');
    final entrada = rua.toNativeUtf8();
    final saida = calloc<Uint8>(256).cast<Utf8>();
    final necessario = calloc<Size>();
    try {
      final status = normalizar(entrada, saida, 256, necessario);
      if (status != 0) {
        return 'erro $status';
      }
      return saida.toDartString();
    } finally {
      calloc.free(entrada);
      calloc.free(saida);
      calloc.free(necessario);
    }
  }
}

void main() {
  final core = CoreRnh();
  runApp(MaterialApp(
    home: Scaffold(
      appBar: AppBar(title: const Text('RNH — prova FFI')),
      body: Center(
        child: Text(
          'ABI v${core.versaoDaAbi}\n'
          'R. DAS FLÔRES -> ${core.normalizarRua('R. DAS FLÔRES')}',
          textAlign: TextAlign.center,
          style: const TextStyle(fontSize: 20),
        ),
      ),
    ),
  ));
}
