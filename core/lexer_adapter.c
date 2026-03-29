#include "lexer_adapter.h"
#include "estado_lexer.h"
#include "resultado_lexico.h"

/* Header generado por FLEX */
#include "lexer_flex.h"

int inicializar_lexer(void)
{
    return 0;
}

int analizar_texto(const char* texto, ResultadoLexico* out_resultado)
{
    if (!texto || !out_resultado) return -1;

    resultado_lexico_inicializar(out_resultado);

    EstadoLexer estado;
    estado.resultado = out_resultado;
    estado.linea = 1;
    estado.columna = 1;

    /*  el tipo correcto es yyscan_t */
    yyscan_t scanner = NULL;

    /* alxlex_init espera yyscan_t* (que es void**) */
    if (alxlex_init(&scanner) != 0) {
        return -2;
    }

    /* extra (EstadoLexer*) */
    alxset_extra(&estado, scanner);

    /*  el tipo correcto es YY_BUFFER_STATE */
    YY_BUFFER_STATE buffer = alx_scan_string(texto, scanner);
    if (!buffer) {
        alxlex_destroy(scanner);
        return -3;
    }

    /* Ejecutar hasta EOF (0) */
    while (alxlex(scanner) != 0) {
        /* las acciones del .l registran tokens/errores */
    }

    alx_delete_buffer(buffer, scanner);
    alxlex_destroy(scanner);

    return 0;
}

void liberar_resultado(ResultadoLexico* resultado)
{
    if (!resultado) return;
    resultado_lexico_liberar(resultado);
}
