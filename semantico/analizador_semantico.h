#ifndef ANALIZADOR_SEMANTICO_H
#define ANALIZADOR_SEMANTICO_H

#include "contexto_semantico.h"
#include "sintactico/ast.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Devuelve 0 si no hay errores semánticos, 1 si hay errores, 2 si falla internamente */
int analizar_semantica(const NodoAST* raiz, ContextoSemantico* ctx);

#ifdef __cplusplus
}
#endif

#endif /* ANALIZADOR_SEMANTICO_H */
