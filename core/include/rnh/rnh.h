#ifndef RNH_RNH_H
#define RNH_RNH_H

/*
 * ABI pública do core do Registre na Hora.
 *
 * Este header é compatível com C para que Dart FFI, CLI e qualquer
 * cliente futuro chamem o core sem conhecer C++. Não há código C no
 * projeto: a implementação é C++20 e exceção nunca atravessa esta
 * fronteira.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RNH_ABI_VERSION 1u

typedef enum rnh_status {
    RNH_OK = 0,
    RNH_ERRO_ARGUMENTO_INVALIDO = 1,
    RNH_ERRO_BUFFER_PEQUENO = 2,
    RNH_ERRO_INTERNO = 3
} rnh_status;

/* Versão da ABI compilada no core. */
uint32_t rnh_abi_version(void);

/*
 * Normaliza uma rua para comparação e autopreenchimento.
 *
 * A entrada é UTF-8. A saída também é UTF-8, sem acento, em minúsculas,
 * com espaços colapsados e abreviações comuns expandidas ("r." vira
 * "rua", "av." vira "avenida"). O texto original da pessoa não é
 * alterado; esta forma serve só para reconhecer a mesma rua.
 *
 * Se `saida` for NULL ou `capacidade` for insuficiente, retorna
 * RNH_ERRO_BUFFER_PEQUENO e grava em `tamanho_necessario` o número de
 * bytes necessário, incluindo o terminador NUL.
 */
rnh_status rnh_normalizar_rua(const char* entrada,
                              char* saida,
                              size_t capacidade,
                              size_t* tamanho_necessario);

#ifdef __cplusplus
}
#endif

#endif
