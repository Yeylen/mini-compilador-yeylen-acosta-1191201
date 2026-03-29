#ifndef CORE_RESULTADO_LEXICO_H
#define CORE_RESULTADO_LEXICO_H

#include <stddef.h>
#include "tokens.h"
#include "errores_lexicos.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ResultadoLexico
{
    Token* tokens;
    size_t cantidad_tokens;
    size_t capacidad_tokens;

    ErrorLexico* errores;
    size_t cantidad_errores;
    size_t capacidad_errores;
} ResultadoLexico;

void resultado_lexico_inicializar(ResultadoLexico* res);
void resultado_lexico_liberar(ResultadoLexico* res);

int resultado_lexico_agregar_token(ResultadoLexico* res,
                                   TipoToken tipo,
                                   const char* lexema,
                                   int longitud,
                                   int linea,
                                   int columna);

int resultado_lexico_agregar_error(ResultadoLexico* res,
                                   const char* mensaje,
                                   const char* lexema,
                                   int linea,
                                   int columna);

#ifdef __cplusplus
}
#endif

#endif
