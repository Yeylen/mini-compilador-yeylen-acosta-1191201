#include "cadenas.h"
#include <stdlib.h>
#include <string.h>

char* cadenas_duplicar(const char* texto)
{
    if (!texto) return NULL;
    size_t n = strlen(texto);
    return cadenas_duplicar_n(texto, n);
}

char* cadenas_duplicar_n(const char* texto, size_t n)
{
    if (!texto) return NULL;

    char* copia = (char*)malloc(n + 1);
    if (!copia) return NULL;

    memcpy(copia, texto, n);
    copia[n] = '\0';
    return copia;
}
