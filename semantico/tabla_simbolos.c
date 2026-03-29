#include "tabla_simbolos.h"

#include <stdlib.h>
#include <string.h>

#include "sintactico/ast.h" /* cadena_dup */

static void ambito_asegurar_capacidad(AmbitoSimbolos* amb, size_t minimo)
{
    if (amb->capacidad >= minimo) return;

    size_t nueva = (amb->capacidad == 0) ? 8 : amb->capacidad * 2;
    while (nueva < minimo) nueva *= 2;

    Simbolo* nuevo = (Simbolo*)realloc(amb->simbolos, nueva * sizeof(Simbolo));
    if (!nuevo) return;

    amb->simbolos = nuevo;
    amb->capacidad = nueva;
}

static void tabla_asegurar_capacidad(TablaSimbolos* tabla, size_t minimo)
{
    if (tabla->capacidad >= minimo) return;

    size_t nueva = (tabla->capacidad == 0) ? 4 : tabla->capacidad * 2;
    while (nueva < minimo) nueva *= 2;

    AmbitoSimbolos* nuevo = (AmbitoSimbolos*)realloc(tabla->ambitos, nueva * sizeof(AmbitoSimbolos));
    if (!nuevo) return;

    tabla->ambitos = nuevo;
    tabla->capacidad = nueva;
}

static void simbolo_liberar(Simbolo* s)
{
    if (!s) return;
    free(s->nombre);
    free(s->tipos_parametros);
    s->nombre = NULL;
    s->tipos_parametros = NULL;
    s->cantidad_parametros = 0;
}

void tabla_simbolos_inicializar(TablaSimbolos* tabla)
{
    if (!tabla) return;
    tabla->ambitos = NULL;
    tabla->profundidad = 0;
    tabla->capacidad = 0;

    tabla_entrar_ambito(tabla);
}

void tabla_simbolos_liberar(TablaSimbolos* tabla)
{
    if (!tabla) return;

    while (tabla->profundidad > 0) {
        tabla_salir_ambito(tabla);
    }

    free(tabla->ambitos);
    tabla->ambitos = NULL;
    tabla->capacidad = 0;
}

void tabla_entrar_ambito(TablaSimbolos* tabla)
{
    if (!tabla) return;
    tabla_asegurar_capacidad(tabla, tabla->profundidad + 1);
    if (tabla->capacidad < tabla->profundidad + 1) return;

    AmbitoSimbolos* amb = &tabla->ambitos[tabla->profundidad++];
    amb->simbolos = NULL;
    amb->cantidad = 0;
    amb->capacidad = 0;
}

void tabla_salir_ambito(TablaSimbolos* tabla)
{
    if (!tabla || tabla->profundidad == 0) return;

    AmbitoSimbolos* amb = &tabla->ambitos[tabla->profundidad - 1];

    for (size_t i = 0; i < amb->cantidad; i++) {
        simbolo_liberar(&amb->simbolos[i]);
    }
    free(amb->simbolos);
    amb->simbolos = NULL;
    amb->cantidad = 0;
    amb->capacidad = 0;

    tabla->profundidad--;
}

Simbolo* tabla_buscar_actual(TablaSimbolos* tabla, const char* nombre)
{
    if (!tabla || !nombre || tabla->profundidad == 0) return NULL;

    AmbitoSimbolos* amb = &tabla->ambitos[tabla->profundidad - 1];
    for (size_t i = 0; i < amb->cantidad; i++) {
        if (amb->simbolos[i].nombre && strcmp(amb->simbolos[i].nombre, nombre) == 0) {
            return &amb->simbolos[i];
        }
    }
    return NULL;
}

Simbolo* tabla_buscar(TablaSimbolos* tabla, const char* nombre)
{
    if (!tabla || !nombre) return NULL;

    for (size_t p = tabla->profundidad; p > 0; p--) {
        AmbitoSimbolos* amb = &tabla->ambitos[p - 1];
        for (size_t i = 0; i < amb->cantidad; i++) {
            if (amb->simbolos[i].nombre && strcmp(amb->simbolos[i].nombre, nombre) == 0) {
                return &amb->simbolos[i];
            }
        }
    }

    return NULL;
}

static int tabla_agregar_variable_interna(TablaSimbolos* tabla, const char* nombre, TipoDato tipo, int es_arreglo_char)
{
    if (!tabla || !nombre || tabla->profundidad == 0) return 0;
    if (tabla_buscar_actual(tabla, nombre) != NULL) return 0;

    AmbitoSimbolos* amb = &tabla->ambitos[tabla->profundidad - 1];
    ambito_asegurar_capacidad(amb, amb->cantidad + 1);
    if (amb->capacidad < amb->cantidad + 1) return 0;

    Simbolo* s = &amb->simbolos[amb->cantidad++];
    memset(s, 0, sizeof(*s));
    s->nombre = cadena_dup(nombre);
    s->clase = SIMBOLO_VARIABLE;
    s->tipo = tipo;
    s->es_arreglo_char = es_arreglo_char;
    s->cantidad_parametros = 0;
    s->tipos_parametros = NULL;
    s->acepta_argumentos_variables = 0;

    return 1;
}

int tabla_agregar_variable(TablaSimbolos* tabla, const char* nombre, TipoDato tipo)
{
    return tabla_agregar_variable_interna(tabla, nombre, tipo, 0);
}

int tabla_agregar_variable_arreglo_char(TablaSimbolos* tabla, const char* nombre)
{
    return tabla_agregar_variable_interna(tabla, nombre, TIPO_CHAR, 1);
}

static int tabla_agregar_funcion_interna(TablaSimbolos* tabla, const char* nombre, TipoDato retorno, const TipoDato* params, size_t n_params, int acepta_varargs)
{
    if (!tabla || !nombre || tabla->profundidad == 0) return 0;
    if (tabla_buscar_actual(tabla, nombre) != NULL) return 0;

    AmbitoSimbolos* amb = &tabla->ambitos[tabla->profundidad - 1];
    ambito_asegurar_capacidad(amb, amb->cantidad + 1);
    if (amb->capacidad < amb->cantidad + 1) return 0;

    Simbolo* s = &amb->simbolos[amb->cantidad++];
    memset(s, 0, sizeof(*s));
    s->nombre = cadena_dup(nombre);
    s->clase = SIMBOLO_FUNCION;
    s->tipo = retorno;
    s->es_arreglo_char = 0;
    s->acepta_argumentos_variables = acepta_varargs;

    s->cantidad_parametros = n_params;
    if (n_params > 0) {
        s->tipos_parametros = (TipoDato*)calloc(n_params, sizeof(TipoDato));
        if (!s->tipos_parametros) {
            s->cantidad_parametros = 0;
            return 1;
        }
        for (size_t i = 0; i < n_params; i++) s->tipos_parametros[i] = params[i];
    }

    return 1;
}

int tabla_agregar_funcion(TablaSimbolos* tabla, const char* nombre, TipoDato retorno, const TipoDato* params, size_t n_params)
{
    return tabla_agregar_funcion_interna(tabla, nombre, retorno, params, n_params, 0);
}

int tabla_agregar_funcion_varargs(TablaSimbolos* tabla, const char* nombre, TipoDato retorno, const TipoDato* params, size_t n_params)
{
    return tabla_agregar_funcion_interna(tabla, nombre, retorno, params, n_params, 1);
}
