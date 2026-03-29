#ifndef CONTEXTO_SEMANTICO_H
#define CONTEXTO_SEMANTICO_H

#include "tabla_simbolos.h"
#include "errores_semanticos.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ContextoSemantico {
    const char* nombre_fuente;

    TablaSimbolos tabla;
    ListaErroresSemanticos errores;

    size_t max_errores;

    /* Estado del recorrido */
    int profundidad_bucle;
    int en_funcion;
    TipoDato tipo_retorno_funcion;
} ContextoSemantico;

void contexto_sem_inicializar(ContextoSemantico* ctx, const char* nombre_fuente);
void contexto_sem_liberar(ContextoSemantico* ctx);

#ifdef __cplusplus
}
#endif

#endif /* CONTEXTO_SEMANTICO_H */
