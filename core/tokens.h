#ifndef CORE_TOKENS_H
#define CORE_TOKENS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TipoToken
{
    TK_PALABRA_RESERVADA = 1,
    TK_IDENTIFICADOR,
    TK_ENTERO,
    TK_DECIMAL,
    TK_HEX,
    TK_CADENA,
    TK_CARACTER,
    TK_OPERADOR,
    TK_SEPARADOR,
    TK_COMENTARIO,
    TK_ERROR
} TipoToken;

typedef struct Token
{
    TipoToken tipo;
    char* lexema;
    int linea;
    int columna;
    int longitud;
} Token;

const char* tipo_token_a_cadena(TipoToken tipo);

#ifdef __cplusplus
}
#endif

#endif
