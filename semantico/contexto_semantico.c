#include "contexto_semantico.h"

void contexto_sem_inicializar(ContextoSemantico* ctx, const char* nombre_fuente)
{
    if (!ctx) return;
    ctx->nombre_fuente = nombre_fuente;

    tabla_simbolos_inicializar(&ctx->tabla);
    errores_sem_inicializar(&ctx->errores);

    ctx->max_errores = 25;

    ctx->profundidad_bucle = 0;
    ctx->en_funcion = 0;
    ctx->tipo_retorno_funcion = TIPO_ERROR;
}

void contexto_sem_liberar(ContextoSemantico* ctx)
{
    if (!ctx) return;
    tabla_simbolos_liberar(&ctx->tabla);
    errores_sem_liberar(&ctx->errores);
}
