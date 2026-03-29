#ifndef GENERADOR_CODIGO_INTERMEDIO_H
#define GENERADOR_CODIGO_INTERMEDIO_H

#include "sintactico/ast.h"

#ifdef __cplusplus
extern "C" {
#endif

char* generar_codigo_intermedio(const NodoAST* raiz);

#ifdef __cplusplus
}
#endif

#endif
