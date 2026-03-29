#include "tokens.h"

const char* tipo_token_a_cadena(TipoToken tipo)
{
    switch (tipo) {
        case TK_PALABRA_RESERVADA: return "PALABRA_RESERVADA";
        case TK_IDENTIFICADOR:     return "IDENTIFICADOR";
        case TK_ENTERO:            return "ENTERO";
        case TK_DECIMAL:           return "DECIMAL";
        case TK_HEX:               return "HEX";
        case TK_CADENA:            return "CADENA";
        case TK_CARACTER:          return "CARACTER";
        case TK_OPERADOR:          return "OPERADOR";
        case TK_SEPARADOR:         return "SEPARADOR";
        case TK_COMENTARIO:        return "COMENTARIO";
        case TK_ERROR:             return "ERROR";
        default:                   return "DESCONOCIDO";
    }
}
