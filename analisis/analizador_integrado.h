#ifndef ANALIZADOR_INTEGRADO_H
#define ANALIZADOR_INTEGRADO_H

#include "sintactico/contexto_parseo.h"
#include "semantico/contexto_semantico.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ResultadoSemanticoIntegrado {
    ContextoParseo parseo;
    ContextoSemantico semantico;

    int sintaxis_ejecutada;
    int semantica_ejecutada;

    int codigo_sintaxis;
    int codigo_semantica;

    char* ast_texto;
    char* tabla_simbolos_texto;
    char* codigo_intermedio_texto;
} ResultadoSemanticoIntegrado;

int analizar_texto_semantico_integrado(const char* nombre_fuente,
                                       const char* texto,
                                       ResultadoSemanticoIntegrado* out);

void resultado_semantico_integrado_liberar(ResultadoSemanticoIntegrado* r);

#ifdef __cplusplus
}
#endif

#endif
