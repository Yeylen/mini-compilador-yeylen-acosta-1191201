#include "impresor_ast.h"

#include <stdio.h>

static const char* nombre_tipo(TipoNodoAST t)
{
    switch (t) {
    case AST_UNIDAD_TRADUCCION:  return "UNIDAD_TRADUCCION";
    case AST_LISTA_ELEMENTOS:    return "LISTA_ELEMENTOS";

    case AST_FUNCION:            return "FUNCION";
    case AST_LISTA_PARAMETROS:   return "LISTA_PARAMETROS";
    case AST_PARAMETRO:          return "PARAMETRO";

    case AST_DECLARACION:        return "DECLARACION";
    case AST_DECLARADOR_ARREGLO: return "DECLARADOR_ARREGLO";
    case AST_TIPO:               return "TIPO";
    case AST_BLOQUE:             return "BLOQUE";

    case AST_SENTENCIA_IF:       return "IF";
    case AST_SENTENCIA_WHILE:    return "WHILE";
    case AST_SENTENCIA_FOR:      return "FOR";
    case AST_SENTENCIA_RETURN:   return "RETURN";
    case AST_SENTENCIA_BREAK:    return "BREAK";
    case AST_SENTENCIA_CONTINUE: return "CONTINUE";
    case AST_SENTENCIA_EXPR:     return "EXPR_STMT";

    case AST_ASIGNACION:         return "ASIGNACION";
    case AST_BINARIO:            return "BINARIO";
    case AST_UNARIO:             return "UNARIO";
    case AST_LLamada:            return "LLAMADA";
    case AST_LISTA_ARGUMENTOS:   return "LISTA_ARGUMENTOS";
    case AST_SUBINDICE:          return "SUBINDICE";

    case AST_IDENT:              return "IDENT";
    case AST_LITERAL_INT:        return "LIT_INT";
    case AST_LITERAL_FLOAT:      return "LIT_FLOAT";
    case AST_LITERAL_CHAR:       return "LIT_CHAR";
    case AST_LITERAL_STRING:     return "LIT_STRING";

    case AST_VACIO:              return "VACIO";
    default:                     return "(desconocido)";
    }
}

static void imprimir_rec(const NodoAST* n, int nivel)
{
    if (!n) return;

    for (int i = 0; i < nivel; i++) {
        fputs("  ", stdout);
    }

    printf("- %s", nombre_tipo(n->tipo));
    if (n->texto && n->texto[0] != '\0') {
        printf("  [%s]", n->texto);
    }

    printf("  (%d:%d-%d:%d)\n",
           n->ubicacion.linea_inicio,
           n->ubicacion.columna_inicio,
           n->ubicacion.linea_fin,
           n->ubicacion.columna_fin);

    for (size_t i = 0; i < n->cantidad_hijos; i++) {
        imprimir_rec(n->hijos[i], nivel + 1);
    }
}

void ast_imprimir(const NodoAST* nodo)
{
    imprimir_rec(nodo, 0);
}
