#include "errores_lexicos.h"
#include <stdlib.h>

void error_lexico_liberar(ErrorLexico* err)
{
    if (!err) return;

    free(err->mensaje);
    err->mensaje = NULL;

    free(err->lexema);
    err->lexema = NULL;
}
