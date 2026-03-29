#ifndef TABLA_SIMBOLOS_H
#define TABLA_SIMBOLOS_H

#include <stddef.h>
#include "tipos_dato.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ClaseSimbolo {
    SIMBOLO_VARIABLE,
    SIMBOLO_FUNCION
} ClaseSimbolo;

typedef struct Simbolo {
    char* nombre;
    ClaseSimbolo clase;

    /* Para variable: tipo == tipo de la variable
       Para función:  tipo == tipo de retorno
    */
    TipoDato tipo;

    /* Solo para variables */
    int es_arreglo_char;

    /* Solo para funciones */
    size_t cantidad_parametros;
    TipoDato* tipos_parametros;
    int acepta_argumentos_variables;
} Simbolo;

typedef struct AmbitoSimbolos {
    Simbolo* simbolos;
    size_t cantidad;
    size_t capacidad;
} AmbitoSimbolos;

typedef struct TablaSimbolos {
    AmbitoSimbolos* ambitos; /* pila */
    size_t profundidad;
    size_t capacidad;
} TablaSimbolos;

void tabla_simbolos_inicializar(TablaSimbolos* tabla);
void tabla_simbolos_liberar(TablaSimbolos* tabla);

void tabla_entrar_ambito(TablaSimbolos* tabla);
void tabla_salir_ambito(TablaSimbolos* tabla);

/* Agrega en el ámbito actual. Devuelve 1 si se agregó, 0 si ya existía */
int tabla_agregar_variable(TablaSimbolos* tabla, const char* nombre, TipoDato tipo);
int tabla_agregar_variable_arreglo_char(TablaSimbolos* tabla, const char* nombre);
int tabla_agregar_funcion(TablaSimbolos* tabla, const char* nombre, TipoDato retorno, const TipoDato* params, size_t n_params);
int tabla_agregar_funcion_varargs(TablaSimbolos* tabla, const char* nombre, TipoDato retorno, const TipoDato* params, size_t n_params);

Simbolo* tabla_buscar(TablaSimbolos* tabla, const char* nombre);
Simbolo* tabla_buscar_actual(TablaSimbolos* tabla, const char* nombre);

#ifdef __cplusplus
}
#endif

#endif /* TABLA_SIMBOLOS_H */
