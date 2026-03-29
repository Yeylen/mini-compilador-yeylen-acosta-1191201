#include "resultado_lexico.h"
#include "utilidades/cadenas.h"
#include <stdlib.h>

static int asegurar_capacidad_tokens(ResultadoLexico* res)
{
    if (res->cantidad_tokens < res->capacidad_tokens) return 0;

    size_t nueva = (res->capacidad_tokens == 0) ? 64 : (res->capacidad_tokens * 2);
    Token* tmp = (Token*)realloc(res->tokens, nueva * sizeof(Token));
    if (!tmp) return -1;

    res->tokens = tmp;
    res->capacidad_tokens = nueva;
    return 0;
}

static int asegurar_capacidad_errores(ResultadoLexico* res)
{
    if (res->cantidad_errores < res->capacidad_errores) return 0;

    size_t nueva = (res->capacidad_errores == 0) ? 16 : (res->capacidad_errores * 2);
    ErrorLexico* tmp = (ErrorLexico*)realloc(res->errores, nueva * sizeof(ErrorLexico));
    if (!tmp) return -1;

    res->errores = tmp;
    res->capacidad_errores = nueva;
    return 0;
}

void resultado_lexico_inicializar(ResultadoLexico* res)
{
    if (!res) return;
    res->tokens = NULL;
    res->cantidad_tokens = 0;
    res->capacidad_tokens = 0;

    res->errores = NULL;
    res->cantidad_errores = 0;
    res->capacidad_errores = 0;
}

void resultado_lexico_liberar(ResultadoLexico* res)
{
    if (!res) return;

    for (size_t i = 0; i < res->cantidad_tokens; i++) {
        free(res->tokens[i].lexema);
        res->tokens[i].lexema = NULL;
    }
    free(res->tokens);
    res->tokens = NULL;
    res->cantidad_tokens = 0;
    res->capacidad_tokens = 0;

    for (size_t i = 0; i < res->cantidad_errores; i++) {
        error_lexico_liberar(&res->errores[i]);
    }
    free(res->errores);
    res->errores = NULL;
    res->cantidad_errores = 0;
    res->capacidad_errores = 0;
}

int resultado_lexico_agregar_token(ResultadoLexico* res,
                                   TipoToken tipo,
                                   const char* lexema,
                                   int longitud,
                                   int linea,
                                   int columna)
{
    if (!res || !lexema || longitud < 0) return -1;
    if (asegurar_capacidad_tokens(res) != 0) return -2;

    Token* t = &res->tokens[res->cantidad_tokens++];
    t->tipo = tipo;
    t->lexema = cadenas_duplicar_n(lexema, (size_t)longitud);
    t->linea = linea;
    t->columna = columna;
    t->longitud = longitud;

    if (!t->lexema) return -3;
    return 0;
}

int resultado_lexico_agregar_error(ResultadoLexico* res,
                                   const char* mensaje,
                                   const char* lexema,
                                   int linea,
                                   int columna)
{
    if (!res || !mensaje) return -1;
    if (asegurar_capacidad_errores(res) != 0) return -2;

    ErrorLexico* e = &res->errores[res->cantidad_errores++];
    e->mensaje = cadenas_duplicar(mensaje);
    e->lexema = lexema ? cadenas_duplicar(lexema) : cadenas_duplicar("");
    e->linea = linea;
    e->columna = columna;

    if (!e->mensaje || !e->lexema) return -3;
    return 0;
}
