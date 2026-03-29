#include "tipos_dato.h"

const char* tipo_dato_a_cadena(TipoDato t)
{
    switch (t) {
        case TIPO_INT:    return "int";
        case TIPO_FLOAT:  return "float";
        case TIPO_DOUBLE: return "double";
        case TIPO_CHAR:   return "char";
        case TIPO_VOID:   return "void";
        case TIPO_ERROR:  return "<error>";
        default:          return "<desconocido>";
    }
}

int tipo_es_integral(TipoDato t)
{
    return (t == TIPO_INT || t == TIPO_CHAR);
}

int tipo_es_numerico(TipoDato t)
{
    return (t == TIPO_INT || t == TIPO_CHAR || t == TIPO_FLOAT || t == TIPO_DOUBLE);
}

static TipoDato normalizar_integral(TipoDato t)
{
    if (t == TIPO_CHAR) return TIPO_INT;
    return t;
}

TipoDato tipo_promocion_binaria(TipoDato a, TipoDato b)
{
    if (a == TIPO_ERROR || b == TIPO_ERROR) return TIPO_ERROR;
    if (a == TIPO_VOID || b == TIPO_VOID) return TIPO_ERROR;

    a = normalizar_integral(a);
    b = normalizar_integral(b);

    if (a == TIPO_DOUBLE || b == TIPO_DOUBLE) return TIPO_DOUBLE;
    if (a == TIPO_FLOAT  || b == TIPO_FLOAT)  return TIPO_FLOAT;

    /* ambos integrales => int */
    return TIPO_INT;
}

int tipo_asignable(TipoDato destino, TipoDato fuente)
{
    if (destino == TIPO_ERROR || fuente == TIPO_ERROR) return 1; /* no cascada */
    if (destino == TIPO_VOID || fuente == TIPO_VOID) return 0;

    /* para este subset, permitimos conversión entre numéricos */
    if (tipo_es_numerico(destino) && tipo_es_numerico(fuente)) return 1;

    return 0;
}
