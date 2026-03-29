#ifndef CORE_ERRORES_LEXICOS_H
#define CORE_ERRORES_LEXICOS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ErrorLexico
{
    char* mensaje;
    char* lexema;
    int linea;
    int columna;
} ErrorLexico;

void error_lexico_liberar(ErrorLexico* err);

#ifdef __cplusplus
}
#endif

#endif
