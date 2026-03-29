#ifndef REPORTE_TABLA_SIMBOLOS_H
#define REPORTE_TABLA_SIMBOLOS_H

#include "sintactico/ast.h"

#ifdef __cplusplus
extern "C" {
#endif

char* reporte_tabla_simbolos_generar_desde_ast(const NodoAST* raiz);

#ifdef __cplusplus
}
#endif

#endif /* REPORTE_TABLA_SIMBOLOS_H */
