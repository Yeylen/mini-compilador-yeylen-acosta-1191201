#ifndef UTILIDADES_CADENAS_H
#define UTILIDADES_CADENAS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

char* cadenas_duplicar(const char* texto);
char* cadenas_duplicar_n(const char* texto, size_t n);

#ifdef __cplusplus
}
#endif

#endif
