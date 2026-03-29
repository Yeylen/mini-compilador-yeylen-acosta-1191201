#include "errores_semanticos.h"

#include <stdio.h>
#include <stdlib.h>

static void asegurar_capacidad(ListaErroresSemanticos* lista, size_t minimo)
{
    if (lista->capacidad >= minimo) return;

    size_t nueva_cap = (lista->capacidad == 0) ? 8 : lista->capacidad * 2;
    while (nueva_cap < minimo) nueva_cap *= 2;

    ErrorSemantico* nuevo = (ErrorSemantico*)realloc(lista->datos, nueva_cap * sizeof(ErrorSemantico));
    if (!nuevo) return;

    lista->datos = nuevo;
    lista->capacidad = nueva_cap;
}

void errores_sem_inicializar(ListaErroresSemanticos* lista)
{
    if (!lista) return;
    lista->datos = NULL;
    lista->cantidad = 0;
    lista->capacidad = 0;
}

void errores_sem_agregar(ListaErroresSemanticos* lista, Ubicacion ubicacion, const char* mensaje)
{
    if (!lista) return;

    asegurar_capacidad(lista, lista->cantidad + 1);
    if (lista->capacidad < lista->cantidad + 1) return;

    ErrorSemantico* e = &lista->datos[lista->cantidad++];
    e->ubicacion = ubicacion;
    e->mensaje = cadena_dup(mensaje);
}

void errores_sem_imprimir(const ListaErroresSemanticos* lista)
{
    if (!lista || lista->cantidad == 0) return;

    for (size_t i = 0; i < lista->cantidad; i++) {
        const ErrorSemantico* e = &lista->datos[i];
        fprintf(stderr,
                "[Error Semántico %zu] Línea %d:%d - %s\n",
                i + 1,
                e->ubicacion.linea_inicio,
                e->ubicacion.columna_inicio,
                e->mensaje ? e->mensaje : "(sin mensaje)");
    }
}

void errores_sem_liberar(ListaErroresSemanticos* lista)
{
    if (!lista) return;

    for (size_t i = 0; i < lista->cantidad; i++) {
        free(lista->datos[i].mensaje);
    }

    free(lista->datos);
    lista->datos = NULL;
    lista->cantidad = 0;
    lista->capacidad = 0;
}
