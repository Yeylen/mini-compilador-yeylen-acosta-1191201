#include "contexto_parseo.h"

void contexto_inicializar(ContextoParseo* ctx, const char* nombre_fuente)
{
    if (!ctx) return;

    ctx->nombre_fuente = nombre_fuente;
    ctx->raiz = NULL;
    errores_inicializar(&ctx->errores);
    ctx->max_errores = 25;
}

void contexto_liberar(ContextoParseo* ctx)
{
    if (!ctx) return;

    ast_liberar(ctx->raiz);
    ctx->raiz = NULL;

    errores_liberar(&ctx->errores);
}
