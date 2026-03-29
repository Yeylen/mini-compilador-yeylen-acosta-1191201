#ifndef CORE_LEXER_ADAPTER_H
#define CORE_LEXER_ADAPTER_H

#include "resultado_lexico.h"

#ifdef __cplusplus
extern "C" {
#endif

int inicializar_lexer(void);

int analizar_texto(const char* texto, ResultadoLexico* out_resultado);

void liberar_resultado(ResultadoLexico* resultado);

#ifdef __cplusplus
}
#endif

#endif
