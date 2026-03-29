#ifndef CORE_ESTADO_LEXER_H
#define CORE_ESTADO_LEXER_H

#include "resultado_lexico.h"

typedef struct EstadoLexer
{
    ResultadoLexico* resultado;
    int linea;
    int columna;
} EstadoLexer;

#endif
