#ifndef ERRORES_SINTACTICOS_H
#define ERRORES_SINTACTICOS_H

#include <stddef.h>
#include "ast.h" /* Ubicacion */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ErrorSintactico {
    Ubicacion ubicacion;
    char* mensaje;
} ErrorSintactico;

typedef struct ListaErrores {
    ErrorSintactico* datos;
    size_t cantidad;
    size_t capacidad;
} ListaErrores;

void errores_inicializar(ListaErrores* lista);
void errores_agregar(ListaErrores* lista, Ubicacion ubicacion, const char* mensaje);
void errores_imprimir(const ListaErrores* lista);
void errores_liberar(ListaErrores* lista);

#ifdef __cplusplus
}
#endif

#endif /* ERRORES_SINTACTICOS_H */
