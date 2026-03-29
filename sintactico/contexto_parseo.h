#ifndef CONTEXTO_PARSEO_H
#define CONTEXTO_PARSEO_H

#include "ast.h"
#include "errores_sintacticos.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ContextoParseo {
    const char* nombre_fuente; /* ej: archivo.c (solo para mostrar) */

    NodoAST* raiz;
    ListaErrores errores;

    int max_errores; /* para no llenar la salida */
} ContextoParseo;

void contexto_inicializar(ContextoParseo* ctx, const char* nombre_fuente);
void contexto_liberar(ContextoParseo* ctx);

#ifdef __cplusplus
}
#endif

#endif /* CONTEXTO_PARSEO_H */
