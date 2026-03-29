#ifndef CONTEXTO_LEXICO_H
#define CONTEXTO_LEXICO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Solo lo que el lexer necesita para llevar línea/columna */
typedef struct ContextoLexico {
    int linea;
    int columna;
} ContextoLexico;

#ifdef __cplusplus
}
#endif

#endif /* CONTEXTO_LEXICO_H */
