#include "ast.h"

#include <stdlib.h>
#include <string.h>

char* cadena_dup(const char* s)
{
    if (!s) return NULL;
    size_t n = strlen(s);
    char* out = (char*)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n + 1);
    return out;
}

static void asegurar_capacidad(NodoAST* padre, size_t minimo)
{
    if (padre->capacidad_hijos >= minimo) return;

    size_t nueva_cap = (padre->capacidad_hijos == 0) ? 4 : padre->capacidad_hijos * 2;
    while (nueva_cap < minimo) nueva_cap *= 2;

    NodoAST** nuevo = (NodoAST**)realloc(padre->hijos, nueva_cap * sizeof(NodoAST*));
    if (!nuevo) return; /* si no hay memoria, se queda como estaba */

    padre->hijos = nuevo;
    padre->capacidad_hijos = nueva_cap;
}

NodoAST* ast_crear(TipoNodoAST tipo, Ubicacion ubicacion, const char* texto_opt)
{
    NodoAST* n = (NodoAST*)calloc(1, sizeof(NodoAST));
    if (!n) return NULL;

    n->tipo = tipo;
    n->ubicacion = ubicacion;
    n->texto = cadena_dup(texto_opt);

    return n;
}

void ast_agregar_hijo(NodoAST* padre, NodoAST* hijo)
{
    if (!padre || !hijo) return;

    asegurar_capacidad(padre, padre->cantidad_hijos + 1);
    if (padre->capacidad_hijos < padre->cantidad_hijos + 1) {
        return;
    }

    padre->hijos[padre->cantidad_hijos++] = hijo;
}

void ast_liberar(NodoAST* nodo)
{
    if (!nodo) return;

    for (size_t i = 0; i < nodo->cantidad_hijos; i++) {
        ast_liberar(nodo->hijos[i]);
    }

    free(nodo->hijos);
    free(nodo->texto);
    free(nodo);
}
