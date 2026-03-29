#ifndef ERRORES_SEMANTICOS_H
#define ERRORES_SEMANTICOS_H

#include <stddef.h>
#include "sintactico/ast.h" /* Ubicacion */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ErrorSemantico {
    Ubicacion ubicacion;
    char* mensaje;
} ErrorSemantico;

typedef struct ListaErroresSemanticos {
    ErrorSemantico* datos;
    size_t cantidad;
    size_t capacidad;
} ListaErroresSemanticos;

void errores_sem_inicializar(ListaErroresSemanticos* lista);
void errores_sem_agregar(ListaErroresSemanticos* lista, Ubicacion ubicacion, const char* mensaje);
void errores_sem_imprimir(const ListaErroresSemanticos* lista);
void errores_sem_liberar(ListaErroresSemanticos* lista);

#ifdef __cplusplus
}
#endif

#endif /* ERRORES_SEMANTICOS_H */
