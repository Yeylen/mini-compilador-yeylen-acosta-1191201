/*
  Analizador Sintáctico (C reducido) usando Bison.
  - Parser reentrante (pure).
  - Flex solo tokeniza; el enfoque es el análisis sintáctico.
*/

%define api.pure full
%define parse.error detailed
%define parse.lac full
%locations

%code requires
{
    typedef void* yyscan_t;
    #include "sintactico/contexto_parseo.h"

    typedef struct OpPostfix OpPostfix;
}


%code {
    #include <stdio.h>
    #include <stdlib.h>

    /* Adelantos: Bison necesita conocer yylex() (C11 no permite implícitos) */
    typedef union YYSTYPE YYSTYPE;
    typedef struct YYLTYPE YYLTYPE;

    /* Flex reentrante (bison-bridge + locations) */
    int yylex(YYSTYPE* yylval, YYLTYPE* yylloc, void* scanner);

    /* Bison ya declarará yylex con la firma correcta (por ser pure + locations + lex-param) */

    static Ubicacion ubicacion_desde_yy(YYLTYPE l)
    {
        Ubicacion u;
        u.linea_inicio   = l.first_line;
        u.columna_inicio = l.first_column;
        u.linea_fin      = l.last_line;
        u.columna_fin    = l.last_column;
        return u;
    }

    static Ubicacion ubicacion_vacia(void)
    {
        Ubicacion u = {0, 0, 0, 0};
        return u;
    }

    static NodoAST* crear_tipo(YYLTYPE loc, const char* nombre)
    {
        return ast_crear(AST_TIPO, ubicacion_desde_yy(loc), nombre);
    }

    static NodoAST* crear_ident(YYLTYPE loc, const char* nombre)
    {
        return ast_crear(AST_IDENT, ubicacion_desde_yy(loc), nombre);
    }

    static NodoAST* crear_lit(TipoNodoAST tipo, YYLTYPE loc, const char* valor)
    {
        return ast_crear(tipo, ubicacion_desde_yy(loc), valor);
    }

    static NodoAST* crear_binario(YYLTYPE loc, const char* op, NodoAST* izq, NodoAST* der)
    {
        NodoAST* n = ast_crear(AST_BINARIO, ubicacion_desde_yy(loc), op);
        ast_agregar_hijo(n, izq);
        ast_agregar_hijo(n, der);
        return n;
    }

    static NodoAST* crear_unario(YYLTYPE loc, const char* op, NodoAST* expr)
    {
        NodoAST* n = ast_crear(AST_UNARIO, ubicacion_desde_yy(loc), op);
        ast_agregar_hijo(n, expr);
        return n;
    }

    static NodoAST* crear_asignacion(YYLTYPE loc, NodoAST* izq, NodoAST* der)
    {
        NodoAST* n = ast_crear(AST_ASIGNACION, ubicacion_desde_yy(loc), "=");
        ast_agregar_hijo(n, izq);
        ast_agregar_hijo(n, der);
        return n;
    }

    static NodoAST* crear_declarador_arreglo(YYLTYPE loc, NodoAST* id, NodoAST* tam_opt, NodoAST* init_opt)
    {
        NodoAST* n = ast_crear(AST_DECLARADOR_ARREGLO, ubicacion_desde_yy(loc), NULL);
        ast_agregar_hijo(n, id);
        ast_agregar_hijo(n, tam_opt ? tam_opt : ast_crear(AST_VACIO, ubicacion_vacia(), NULL));
        if (init_opt) {
            ast_agregar_hijo(n, init_opt);
        }
        return n;
    }

    static NodoAST* crear_lista(TipoNodoAST tipo_lista)
    {
        return ast_crear(tipo_lista, ubicacion_vacia(), NULL);
    }

    static void agregar_si(NodoAST* padre, NodoAST* hijo)
    {
        if (padre && hijo) ast_agregar_hijo(padre, hijo);
    }

    /* ===== Cola de operaciones postfix (para eliminar conflictos shift/reduce) ===== */

typedef enum TipoOpPostfix {
    OP_POST_LLAMADA,
    OP_POST_SUBINDICE,
    OP_POST_INC,
    OP_POST_DEC
} TipoOpPostfix;

struct OpPostfix {
    TipoOpPostfix tipo;
    Ubicacion ubicacion;
    NodoAST* args;      /* solo para llamada */
    NodoAST* indice;    /* solo para subíndice */
    struct OpPostfix* sig;
};

static NodoAST* crear_unario_u(Ubicacion u, const char* op, NodoAST* expr)
{
    NodoAST* n = ast_crear(AST_UNARIO, u, op);
    ast_agregar_hijo(n, expr);
    return n;
}

static OpPostfix* op_postfix_nuevo(TipoOpPostfix tipo, YYLTYPE loc)
{
    OpPostfix* op = (OpPostfix*)calloc(1, sizeof(OpPostfix));
    if (!op) return NULL;
    op->tipo = tipo;
    op->ubicacion = ubicacion_desde_yy(loc);
    return op;
}

static OpPostfix* op_postfix_llamada(YYLTYPE loc, NodoAST* args)
{
    OpPostfix* op = op_postfix_nuevo(OP_POST_LLAMADA, loc);
    if (!op) return NULL;
    op->args = args;
    return op;
}

static OpPostfix* op_postfix_subindice(YYLTYPE loc, NodoAST* indice)
{
    OpPostfix* op = op_postfix_nuevo(OP_POST_SUBINDICE, loc);
    if (!op) return NULL;
    op->indice = indice;
    return op;
}

static OpPostfix* op_postfix_inc(YYLTYPE loc)
{
    return op_postfix_nuevo(OP_POST_INC, loc);
}

static OpPostfix* op_postfix_dec(YYLTYPE loc)
{
    return op_postfix_nuevo(OP_POST_DEC, loc);
}

static void op_postfix_liberar_lista(OpPostfix* ops)
{
    while (ops) {
        OpPostfix* sig = ops->sig;

        /* Si el op no llegó a aplicarse, liberamos sus nodos auxiliares */
        if (ops->args)   ast_liberar(ops->args);
        if (ops->indice) ast_liberar(ops->indice);

        free(ops);
        ops = sig;
    }
}

static NodoAST* aplicar_ops_postfix(NodoAST* base, OpPostfix* ops)
{
    NodoAST* expr = base;

    while (ops) {
        OpPostfix* sig = ops->sig;

        switch (ops->tipo) {
            case OP_POST_LLAMADA: {
                NodoAST* n = ast_crear(AST_LLamada, ops->ubicacion, NULL);
                agregar_si(n, expr);
                agregar_si(n, ops->args);
                expr = n;
                ops->args = NULL; /* propiedad pasa al AST */
            } break;

            case OP_POST_SUBINDICE: {
                NodoAST* n = ast_crear(AST_SUBINDICE, ops->ubicacion, NULL);
                agregar_si(n, expr);
                agregar_si(n, ops->indice);
                expr = n;
                ops->indice = NULL; /* propiedad pasa al AST */
            } break;

            case OP_POST_INC:
                expr = crear_unario_u(ops->ubicacion, "post++", expr);
                break;

            case OP_POST_DEC:
                expr = crear_unario_u(ops->ubicacion, "post--", expr);
                break;
        }

        free(ops);
        ops = sig;
    }

    return expr;
}


    /* Error callback (Bison) */
    void yyerror(YYLTYPE* loc, yyscan_t scanner, ContextoParseo* contexto, const char* msg)
{
    /*
      IMPORTANTE:
      No agregamos el mensaje genérico de Bison ("syntax error, unexpected ...").
      Los errores que el usuario ve se agregan en reglas de recuperación
      (falta ';', falta operando, sentencia inválida, etc.)
      para evitar duplicados.
    */
    (void)loc;
    (void)scanner;
    (void)contexto;
    (void)msg;
}

}

%lex-param   { yyscan_t scanner }
%parse-param { yyscan_t scanner } { ContextoParseo* contexto }

%union {
    char* texto;
    NodoAST* nodo;
    OpPostfix* ops;
}


/* ===== Tokens base ===== */
%token <texto> TOK_ID
%token <texto> TOK_LIT_INT TOK_LIT_FLOAT TOK_LIT_CHAR TOK_LIT_STRING
%token <texto> TOK_TOKEN_INVALIDO

/* Palabras reservadas (subset de C) */
%token TOK_IF TOK_ELSE TOK_WHILE TOK_FOR TOK_RETURN TOK_BREAK TOK_CONTINUE

/* Tipos primitivos */
%token TOK_INT TOK_FLOAT TOK_DOUBLE TOK_CHAR TOK_VOID

/* Puntuación */
%token TOK_PYC TOK_COMA
%token TOK_PAR_IZQ TOK_PAR_DER
%token TOK_LLA_IZQ TOK_LLA_DER
%token TOK_COR_IZQ TOK_COR_DER

/* Operadores */
%token TOK_ASIG
%token TOK_MAS TOK_MENOS TOK_POR TOK_DIV TOK_MOD
%token TOK_IGUAL TOK_DIF
%token TOK_MENOR TOK_MAYOR TOK_MENORIG TOK_MAYORIG
%token TOK_Y TOK_O
%token TOK_NOT
%token TOK_INC TOK_DEC

/* Arreglo del dangling-else (el warning shift/reduce) */
%nonassoc SIN_ELSE
%nonassoc TOK_ELSE

/* Precedencias */
%right TOK_ASIG
%left  TOK_O
%left  TOK_Y
%left  TOK_IGUAL TOK_DIF
%left  TOK_MENOR TOK_MAYOR TOK_MENORIG TOK_MAYORIG
%left  TOK_MAS TOK_MENOS
%left  TOK_POR TOK_DIV TOK_MOD
%right TOK_NOT
%right PREC_UNARIO



%type <nodo> unidad_traduccion lista_elementos elemento
%type <nodo> definicion_funcion declaracion_global declaracion_local
%type <nodo> especificador_tipo lista_declaradores declarador
%type <nodo> parametros_opt lista_parametros parametro
%type <nodo> bloque_compuesto lista_items item
%type <nodo> sentencia sentencia_if sentencia_while sentencia_for
%type <nodo> sentencia_return sentencia_break sentencia_continue sentencia_expr
%type <nodo> expr_opt expresion
%type <nodo> asignacion logico_o logico_y igualdad relacional aditiva multiplicativa unaria postfix primaria
%type <nodo> lista_argumentos_opt lista_argumentos
%type <ops> postfix_cola op_postfix

%destructor { free($$); } <texto>
%destructor { op_postfix_liberar_lista($$); } <ops>


%start unidad_traduccion

%%

unidad_traduccion
    : lista_elementos
      {
          NodoAST* raiz = ast_crear(AST_UNIDAD_TRADUCCION, ubicacion_vacia(), NULL);
          agregar_si(raiz, $1);
          contexto->raiz = raiz;
          $$ = raiz;
      }
    ;

lista_elementos
    : /* vacío */
      {
          $$ = ast_crear(AST_LISTA_ELEMENTOS, ubicacion_vacia(), NULL);
      }
    | lista_elementos elemento
      {
          agregar_si($1, $2);
          $$ = $1;
      }
    ;

elemento
    : definicion_funcion { $$ = $1; }
    | declaracion_global { $$ = $1; }
    ;

/* ===== Global ===== */

definicion_funcion
    : especificador_tipo TOK_ID TOK_PAR_IZQ parametros_opt TOK_PAR_DER bloque_compuesto
      {
          NodoAST* n = ast_crear(AST_FUNCION, ubicacion_desde_yy(@$), NULL);
          agregar_si(n, $1);
          agregar_si(n, crear_ident(@2, $2));
          agregar_si(n, $4);
          agregar_si(n, $6);
          $$ = n;
          free($2);
      }
    ;

declaracion_global
    : especificador_tipo lista_declaradores TOK_PYC
      {
          NodoAST* d = ast_crear(AST_DECLARACION, ubicacion_desde_yy(@$), NULL);
          agregar_si(d, $1);
          agregar_si(d, $2);
          $$ = d;
      }
    | especificador_tipo lista_declaradores error
      {
          /* Falta ';' al final */
          errores_agregar(&contexto->errores, ubicacion_desde_yy(@2),
                          "Falta ';' al final de la declaración.");
          NodoAST* d = ast_crear(AST_DECLARACION, ubicacion_desde_yy(@2), "<declaracion_incompleta>");
          agregar_si(d, $1);
          agregar_si(d, $2);
          $$ = d;
          yyerrok;
      }
    ;





/* ===== Local ===== */

declaracion_local
    : especificador_tipo lista_declaradores TOK_PYC
      {
          NodoAST* d = ast_crear(AST_DECLARACION, ubicacion_desde_yy(@$), NULL);
          agregar_si(d, $1);
          agregar_si(d, $2);
          $$ = d;
      }
    | especificador_tipo lista_declaradores error
      {
          /* Falta ';' al final */
          errores_agregar(&contexto->errores, ubicacion_desde_yy(@2),
                          "Falta ';' al final de la declaración.");
          NodoAST* d = ast_crear(AST_DECLARACION, ubicacion_desde_yy(@2), "<declaracion_incompleta>");
          agregar_si(d, $1);
          agregar_si(d, $2);
          $$ = d;
          yyerrok;
      }
    ;





especificador_tipo
    : TOK_INT    { $$ = crear_tipo(@1, "int"); }
    | TOK_FLOAT  { $$ = crear_tipo(@1, "float"); }
    | TOK_DOUBLE { $$ = crear_tipo(@1, "double"); }
    | TOK_CHAR   { $$ = crear_tipo(@1, "char"); }
    | TOK_VOID   { $$ = crear_tipo(@1, "void"); }
    ;

lista_declaradores
    : declarador
      {
          NodoAST* lista = crear_lista(AST_LISTA_ELEMENTOS);
          agregar_si(lista, $1);
          $$ = lista;
      }
    | lista_declaradores TOK_COMA declarador
      {
          agregar_si($1, $3);
          $$ = $1;
      }
    ;

declarador
    : TOK_ID
      {
          $$ = crear_ident(@1, $1);
          free($1);
      }
    | TOK_ID TOK_ASIG expresion
      {
          NodoAST* id = crear_ident(@1, $1);
          NodoAST* asg = crear_asignacion(@$, id, $3);
          $$ = asg;
          free($1);
      }
    | TOK_ID TOK_COR_IZQ TOK_COR_DER
      {
          NodoAST* id = crear_ident(@1, $1);
          $$ = crear_declarador_arreglo(@$, id, NULL, NULL);
          free($1);
      }
    | TOK_ID TOK_COR_IZQ TOK_COR_DER TOK_ASIG expresion
      {
          NodoAST* id = crear_ident(@1, $1);
          $$ = crear_declarador_arreglo(@$, id, NULL, $5);
          free($1);
      }
    | TOK_ID TOK_COR_IZQ expresion TOK_COR_DER
      {
          NodoAST* id = crear_ident(@1, $1);
          $$ = crear_declarador_arreglo(@$, id, $3, NULL);
          free($1);
      }
    | TOK_ID TOK_COR_IZQ expresion TOK_COR_DER TOK_ASIG expresion
      {
          NodoAST* id = crear_ident(@1, $1);
          $$ = crear_declarador_arreglo(@$, id, $3, $6);
          free($1);
      }
    ;

/* ===== Parámetros ===== */

parametros_opt
    : /* vacío */
      {
          $$ = ast_crear(AST_LISTA_PARAMETROS, ubicacion_vacia(), NULL);
      }
    | lista_parametros
      {
          $$ = $1;
      }
    ;

lista_parametros
    : parametro
      {
          NodoAST* lista = ast_crear(AST_LISTA_PARAMETROS, ubicacion_desde_yy(@$), NULL);
          agregar_si(lista, $1);
          $$ = lista;
      }
    | lista_parametros TOK_COMA parametro
      {
          agregar_si($1, $3);
          $$ = $1;
      }
    ;

parametro
    : especificador_tipo TOK_ID
      {
          NodoAST* p = ast_crear(AST_PARAMETRO, ubicacion_desde_yy(@$), NULL);
          agregar_si(p, $1);
          agregar_si(p, crear_ident(@2, $2));
          $$ = p;
          free($2);
      }
    ;

/* ===== Bloques y sentencias ===== */

bloque_compuesto
    : TOK_LLA_IZQ lista_items TOK_LLA_DER
      {
          NodoAST* b = ast_crear(AST_BLOQUE, ubicacion_desde_yy(@$), NULL);
          agregar_si(b, $2);
          $$ = b;
      }
    ;

lista_items
    : /* vacío */
      {
          $$ = crear_lista(AST_LISTA_ELEMENTOS);
      }
    | lista_items item
      {
          agregar_si($1, $2);
          $$ = $1;
      }
    ;

item
    : declaracion_local { $$ = $1; }
    | sentencia         { $$ = $1; }
    ;

sentencia
    : bloque_compuesto   { $$ = $1; }
    | sentencia_if       { $$ = $1; }
    | sentencia_while    { $$ = $1; }
    | sentencia_for      { $$ = $1; }
    | sentencia_return   { $$ = $1; }
    | sentencia_break    { $$ = $1; }
    | sentencia_continue { $$ = $1; }
    | sentencia_expr     { $$ = $1; }

    | TOK_TOKEN_INVALIDO TOK_PYC
  {
      errores_agregar(&contexto->errores,
                      ubicacion_desde_yy(@1),
                      "Token inválido en sentencia.");
      $$ = ast_crear(AST_SENTENCIA_EXPR, ubicacion_desde_yy(@$), "<token_invalido>");
      free($1);
      yyerrok;
  }



    /* Recuperación simple: si algo falla, consume hasta ';' */
    | error TOK_PYC
      {
          errores_agregar(&contexto->errores, ubicacion_desde_yy(@$),
                        "Sentencia inválida o incompleta cerca de ';'.");
          $$ = ast_crear(AST_SENTENCIA_EXPR, ubicacion_desde_yy(@$), "<sentencia_erronea>");
          yyerrok;
      };



sentencia_if
    : TOK_IF TOK_PAR_IZQ expresion TOK_PAR_DER sentencia %prec SIN_ELSE
      {
          NodoAST* n = ast_crear(AST_SENTENCIA_IF, ubicacion_desde_yy(@$), NULL);
          agregar_si(n, $3);
          agregar_si(n, $5);
          $$ = n;
      }
    | TOK_IF TOK_PAR_IZQ expresion TOK_PAR_DER sentencia TOK_ELSE sentencia
      {
          NodoAST* n = ast_crear(AST_SENTENCIA_IF, ubicacion_desde_yy(@$), NULL);
          agregar_si(n, $3);
          agregar_si(n, $5);
          agregar_si(n, $7);
          $$ = n;
      }
    ;

sentencia_while
    : TOK_WHILE TOK_PAR_IZQ expresion TOK_PAR_DER sentencia
      {
          NodoAST* n = ast_crear(AST_SENTENCIA_WHILE, ubicacion_desde_yy(@$), NULL);
          agregar_si(n, $3);
          agregar_si(n, $5);
          $$ = n;
      }
    ;

sentencia_for
    : TOK_FOR TOK_PAR_IZQ expr_opt TOK_PYC expr_opt TOK_PYC expr_opt TOK_PAR_DER sentencia
      {
          NodoAST* n = ast_crear(AST_SENTENCIA_FOR, ubicacion_desde_yy(@$), NULL);

          /* Keep 4 children in order: init, cond, post, body.
             This avoids losing the position of empty expr_opt nodes. */
          NodoAST* init = $3 ? $3 : ast_crear(AST_VACIO, ubicacion_vacia(), NULL);
          NodoAST* cond = $5 ? $5 : ast_crear(AST_VACIO, ubicacion_vacia(), NULL);
          NodoAST* post = $7 ? $7 : ast_crear(AST_VACIO, ubicacion_vacia(), NULL);

          ast_agregar_hijo(n, init);
          ast_agregar_hijo(n, cond);
          ast_agregar_hijo(n, post);
          agregar_si(n, $9);

          $$ = n;
      }
    ;

sentencia_return
    : TOK_RETURN expr_opt TOK_PYC
      {
          NodoAST* n = ast_crear(AST_SENTENCIA_RETURN, ubicacion_desde_yy(@$), NULL);
          agregar_si(n, $2);
          $$ = n;
      }
    ;

sentencia_break
    : TOK_BREAK TOK_PYC
      {
          $$ = ast_crear(AST_SENTENCIA_BREAK, ubicacion_desde_yy(@$), NULL);
      }
    ;

sentencia_continue
    : TOK_CONTINUE TOK_PYC
      {
          $$ = ast_crear(AST_SENTENCIA_CONTINUE, ubicacion_desde_yy(@$), NULL);
      }
    ;

sentencia_expr
    : expr_opt TOK_PYC
      {
          NodoAST* n = ast_crear(AST_SENTENCIA_EXPR, ubicacion_desde_yy(@$), NULL);
          agregar_si(n, $1);
          $$ = n;
      }
    ;

expr_opt
    : /* vacío */ { $$ = NULL; }
    | expresion   { $$ = $1; }
    ;

/* ===== Expresiones ===== */

expresion
    : asignacion { $$ = $1; }
    ;

asignacion
    : logico_o                    { $$ = $1; }
    | postfix TOK_ASIG asignacion { $$ = crear_asignacion(@$, $1, $3); }
    ;

logico_o
    : logico_y                { $$ = $1; }
    | logico_o TOK_O logico_y { $$ = crear_binario(@$, "||", $1, $3); }
    ;

logico_y
    : igualdad                 { $$ = $1; }
    | logico_y TOK_Y igualdad  { $$ = crear_binario(@$, "&&", $1, $3); }
    ;

igualdad
    : relacional                    { $$ = $1; }
    | igualdad TOK_IGUAL relacional { $$ = crear_binario(@$, "==", $1, $3); }
    | igualdad TOK_DIF relacional   { $$ = crear_binario(@$, "!=", $1, $3); }
    ;

relacional
    : aditiva                          { $$ = $1; }
    | relacional TOK_MENOR aditiva     { $$ = crear_binario(@$, "<",  $1, $3); }
    | relacional TOK_MAYOR aditiva     { $$ = crear_binario(@$, ">",  $1, $3); }
    | relacional TOK_MENORIG aditiva   { $$ = crear_binario(@$, "<=", $1, $3); }
    | relacional TOK_MAYORIG aditiva   { $$ = crear_binario(@$, ">=", $1, $3); }
    ;

aditiva
    : multiplicativa                   { $$ = $1; }
    | aditiva TOK_MAS multiplicativa   { $$ = crear_binario(@$, "+", $1, $3); }
    | aditiva TOK_MENOS multiplicativa { $$ = crear_binario(@$, "-", $1, $3); }

    /* Caso típico: x + ;  => falta operando */
    | aditiva TOK_MAS error
      {
          errores_agregar(&contexto->errores, ubicacion_desde_yy(@2),
                          "Falta un operando después del '+'.");
          $$ = $1;   /* recuperamos usando lo que ya había a la izquierda */
          yyerrok;
      }
    | aditiva TOK_MENOS error
      {
          errores_agregar(&contexto->errores, ubicacion_desde_yy(@2),
                          "Falta un operando después del '-'.");
          $$ = $1;
          yyerrok;
      }
    ;


multiplicativa
    : unaria                         { $$ = $1; }
    | multiplicativa TOK_POR unaria  { $$ = crear_binario(@$, "*", $1, $3); }
    | multiplicativa TOK_DIV unaria  { $$ = crear_binario(@$, "/", $1, $3); }
    | multiplicativa TOK_MOD unaria  { $$ = crear_binario(@$, "%", $1, $3); }
    ;

unaria
    : postfix                 { $$ = $1; }
    | TOK_NOT   unaria %prec PREC_UNARIO { $$ = crear_unario(@$, "!",  $2); }
    | TOK_MENOS unaria %prec PREC_UNARIO { $$ = crear_unario(@$, "-",  $2); }
    | TOK_MAS   unaria %prec PREC_UNARIO { $$ = crear_unario(@$, "+",  $2); }
    | TOK_INC   unaria %prec PREC_UNARIO { $$ = crear_unario(@$, "++", $2); }
    | TOK_DEC   unaria %prec PREC_UNARIO { $$ = crear_unario(@$, "--", $2); }
    ;

postfix
    : primaria postfix_cola
      {
          $$ = aplicar_ops_postfix($1, $2);
      }
    ;

postfix_cola
    : /* vacío */        { $$ = NULL; }
    | op_postfix postfix_cola
      {
          if ($1) $1->sig = $2;
          $$ = $1;
      }
    ;

op_postfix
    : TOK_PAR_IZQ lista_argumentos_opt TOK_PAR_DER
      {
          $$ = op_postfix_llamada(@$, $2);
      }
    | TOK_COR_IZQ expresion TOK_COR_DER
      {
          $$ = op_postfix_subindice(@$, $2);
      }
    | TOK_INC
      {
          $$ = op_postfix_inc(@$);
      }
    | TOK_DEC
      {
          $$ = op_postfix_dec(@$);
      }
    ;


lista_argumentos_opt
    : /* vacío */
      {
          $$ = ast_crear(AST_LISTA_ARGUMENTOS, ubicacion_vacia(), NULL);
      }
    | lista_argumentos
      {
          $$ = $1;
      }
    ;

lista_argumentos
    : expresion
      {
          NodoAST* lista = ast_crear(AST_LISTA_ARGUMENTOS, ubicacion_desde_yy(@$), NULL);
          agregar_si(lista, $1);
          $$ = lista;
      }
    | lista_argumentos TOK_COMA expresion
      {
          agregar_si($1, $3);
          $$ = $1;
      }
    ;

primaria
    : TOK_ID
      {
          $$ = crear_ident(@1, $1);
          free($1);
      }
    | TOK_LIT_INT
      {
          $$ = crear_lit(AST_LITERAL_INT, @1, $1);
          free($1);
      }
    | TOK_LIT_FLOAT
      {
          $$ = crear_lit(AST_LITERAL_FLOAT, @1, $1);
          free($1);
      }
    | TOK_LIT_CHAR
      {
          $$ = crear_lit(AST_LITERAL_CHAR, @1, $1);
          free($1);
      }
    | TOK_LIT_STRING
      {
          $$ = crear_lit(AST_LITERAL_STRING, @1, $1);
          free($1);
      }
    | TOK_PAR_IZQ expresion TOK_PAR_DER
      {
          $$ = $2;
      }

    | TOK_TOKEN_INVALIDO
      {
          $$ = ast_crear(AST_VACIO, ubicacion_desde_yy(@1), "<token_invalido>");
          yyerrok;
          free($1);
      }

    ;

%%
