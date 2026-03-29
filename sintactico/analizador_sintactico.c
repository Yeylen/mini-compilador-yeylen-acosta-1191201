#include "analizador_sintactico.h"
#include "contexto_lexico.h"

#include <stdio.h>
#include <stdlib.h>

/* Importante: primero parser.tab.h, luego lexer.yy.h */
#include "parser.tab.h"
#include "lexer.yy.h"

static void registrar_error_generico_si_hace_falta(ContextoParseo* contexto,
                                                   const ContextoLexico* lex,
                                                   int codigo_parseo)
{
    if (!contexto) return;

    if (codigo_parseo != 0 && contexto->errores.cantidad == 0) {
        Ubicacion u;
        u.linea_inicio   = lex ? lex->linea : 0;
        u.columna_inicio = lex ? lex->columna : 0;
        u.linea_fin      = u.linea_inicio;
        u.columna_fin    = u.columna_inicio;

        errores_agregar(&contexto->errores, u,
                        "Error de sintaxis: estructura incompleta o delimitador faltante (ej: '}', ')', ']').");
    }
}

static int inicializar_scanner_base(yyscan_t* out_scanner,
                                    ContextoLexico** out_lex,
                                    ContextoParseo* contexto)
{
    if (!out_scanner || !out_lex || !contexto) return 2;

    *out_scanner = NULL;
    *out_lex = NULL;

    if (yylex_init(out_scanner) != 0) {
        Ubicacion u = {0, 0, 0, 0};
        errores_agregar(&contexto->errores, u, "No se pudo inicializar el lexer.");
        return 2;
    }

    ContextoLexico* lex = (ContextoLexico*)calloc(1, sizeof(ContextoLexico));
    if (!lex) {
        yylex_destroy(*out_scanner);
        *out_scanner = NULL;
        Ubicacion u = {0, 0, 0, 0};
        errores_agregar(&contexto->errores, u, "Memoria insuficiente para el estado del lexer.");
        return 2;
    }

    lex->linea = 1;
    lex->columna = 1;

    yyset_extra(lex, *out_scanner);

    *out_lex = lex;
    return 0;
}

int analizar_archivo_c(const char* ruta_archivo, ContextoParseo* contexto)
{
    if (!ruta_archivo || !contexto) return 2;

    FILE* f = fopen(ruta_archivo, "rb");
    if (!f) {
        Ubicacion u = {0, 0, 0, 0};
        errores_agregar(&contexto->errores, u, "No se pudo abrir el archivo de entrada.");
        return 2;
    }

    yyscan_t scanner;
    ContextoLexico* lex = NULL;

    int init = inicializar_scanner_base(&scanner, &lex, contexto);
    if (init != 0) {
        fclose(f);
        return init;
    }

    yyset_in(f, scanner);

    int r = yyparse(scanner, contexto);
    registrar_error_generico_si_hace_falta(contexto, lex, r);

    free(lex);
    yylex_destroy(scanner);
    fclose(f);

    return r;
}

int analizar_texto_c(const char* texto, ContextoParseo* contexto)
{
    if (!texto || !contexto) return 2;

    yyscan_t scanner;
    ContextoLexico* lex = NULL;

    int init = inicializar_scanner_base(&scanner, &lex, contexto);
    if (init != 0) {
        return init;
    }

    YY_BUFFER_STATE buffer = yy_scan_string(texto, scanner);
    if (!buffer) {
        free(lex);
        yylex_destroy(scanner);

        Ubicacion u = {0, 0, 0, 0};
        errores_agregar(&contexto->errores, u, "No se pudo crear el buffer de análisis.");
        return 2;
    }

    int r = yyparse(scanner, contexto);
    registrar_error_generico_si_hace_falta(contexto, lex, r);

    yy_delete_buffer(buffer, scanner);
    free(lex);
    yylex_destroy(scanner);

    return r;
}
