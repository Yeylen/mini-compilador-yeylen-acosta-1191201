#ifndef AST_H
#define AST_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Ubicacion {
    int linea_inicio;
    int columna_inicio;
    int linea_fin;
    int columna_fin;
} Ubicacion;

typedef enum TipoNodoAST {
    AST_UNIDAD_TRADUCCION,
    AST_LISTA_ELEMENTOS,

    AST_FUNCION,
    AST_LISTA_PARAMETROS,
    AST_PARAMETRO,

    AST_DECLARACION,
    AST_DECLARADOR_ARREGLO,
    AST_TIPO,
    AST_BLOQUE,

    AST_SENTENCIA_IF,
    AST_SENTENCIA_WHILE,
    AST_SENTENCIA_FOR,
    AST_SENTENCIA_RETURN,
    AST_SENTENCIA_BREAK,
    AST_SENTENCIA_CONTINUE,
    AST_SENTENCIA_EXPR,

    AST_ASIGNACION,
    AST_BINARIO,
    AST_UNARIO,
    AST_LLamada,
    AST_LISTA_ARGUMENTOS,
    AST_SUBINDICE,

    AST_IDENT,
    AST_LITERAL_INT,
    AST_LITERAL_FLOAT,
    AST_LITERAL_CHAR,
    AST_LITERAL_STRING,

    AST_VACIO
} TipoNodoAST;

typedef struct NodoAST {
    TipoNodoAST tipo;
    Ubicacion ubicacion;

    /* Texto opcional: nombre de identificador, literal, operador, etc. */
    char* texto;

    struct NodoAST** hijos;
    size_t cantidad_hijos;
    size_t capacidad_hijos;
} NodoAST;

NodoAST* ast_crear(TipoNodoAST tipo, Ubicacion ubicacion, const char* texto_opt);
void     ast_agregar_hijo(NodoAST* padre, NodoAST* hijo);
void     ast_liberar(NodoAST* nodo);

/* Utilidad: dup portable (evita problemas con strdup en algunos entornos) */
char* cadena_dup(const char* s);

#ifdef __cplusplus
}
#endif

#endif /* AST_H */
