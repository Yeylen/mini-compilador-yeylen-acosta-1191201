#include "analizador_semantico.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* =========================
   Helpers de errores
   ========================= */

static void agregar_error(ContextoSemantico* ctx, Ubicacion u, const char* fmt, ...)
{
    if (!ctx) return;
    if (ctx->errores.cantidad >= ctx->max_errores) return;

    char buffer[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    errores_sem_agregar(&ctx->errores, u, buffer);
}

/* =========================
   Helpers de tipos
   ========================= */

static TipoDato tipo_desde_texto(const char* texto)
{
    if (!texto) return TIPO_ERROR;
    if (strcmp(texto, "int") == 0) return TIPO_INT;
    if (strcmp(texto, "float") == 0) return TIPO_FLOAT;
    if (strcmp(texto, "double") == 0) return TIPO_DOUBLE;
    if (strcmp(texto, "char") == 0) return TIPO_CHAR;
    if (strcmp(texto, "void") == 0) return TIPO_VOID;
    return TIPO_ERROR;
}

static TipoDato tipo_de_nodo_tipo(const NodoAST* nodo_tipo)
{
    if (!nodo_tipo || nodo_tipo->tipo != AST_TIPO) return TIPO_ERROR;
    return tipo_desde_texto(nodo_tipo->texto);
}

static TipoExpr tipoexpr_escalar(TipoDato t)
{
    TipoExpr r;
    r.categoria = (t == TIPO_ERROR) ? CAT_ERROR : CAT_ESCALAR;
    r.escalar = t;
    return r;
}

static TipoExpr tipoexpr_error(void)
{
    TipoExpr r;
    r.categoria = CAT_ERROR;
    r.escalar = TIPO_ERROR;
    return r;
}

static TipoExpr tipoexpr_cadena(void)
{
    TipoExpr r;
    r.categoria = CAT_CADENA;
    r.escalar = TIPO_CHAR;
    return r;
}

static TipoExpr tipoexpr_funcion(void)
{
    TipoExpr r;
    r.categoria = CAT_FUNCION;
    r.escalar = TIPO_ERROR;
    return r;
}

static TipoDato promocion_unaria(TipoDato t)
{
    if (t == TIPO_CHAR) return TIPO_INT;
    return t;
}

/* =========================
   Predicados / utilidades
   ========================= */

static int nodo_es_sentencia(const NodoAST* n)
{
    if (!n) return 0;

    switch (n->tipo) {
        case AST_BLOQUE:
        case AST_SENTENCIA_IF:
        case AST_SENTENCIA_WHILE:
        case AST_SENTENCIA_FOR:
        case AST_SENTENCIA_RETURN:
        case AST_SENTENCIA_BREAK:
        case AST_SENTENCIA_CONTINUE:
        case AST_SENTENCIA_EXPR:
            return 1;
        default:
            return 0;
    }
}

static int es_lvalue(const NodoAST* n)
{
    if (!n) return 0;
    if (n->tipo == AST_IDENT) return 1;
    if (n->tipo == AST_SUBINDICE) return 1;
    /* En este subset no hay *ptr, ., ->, etc. */
    return 0;
}

/* =========================
   Inferencia de tipos
   ========================= */

static TipoExpr inferir_expresion(ContextoSemantico* ctx, const NodoAST* expr);

static TipoExpr inferir_ident(ContextoSemantico* ctx, const NodoAST* n)
{
    if (!n || n->tipo != AST_IDENT) return tipoexpr_error();

    const char* nombre = n->texto;
    Simbolo* s = tabla_buscar(&ctx->tabla, nombre);
    if (!s) {
        agregar_error(ctx, n->ubicacion, "Identificador no declarado: '%s'.", nombre ? nombre : "(null)");
        return tipoexpr_error();
    }

    if (s->clase == SIMBOLO_FUNCION) {
        return tipoexpr_funcion();
    }

    if (s->es_arreglo_char) {
        return tipoexpr_cadena();
    }

    return tipoexpr_escalar(s->tipo);
}

static TipoExpr inferir_llamada(ContextoSemantico* ctx, const NodoAST* n)
{
    /* AST_LLamada: hijos[0]=callee, hijos[1]=lista args */
    if (!n || n->tipo != AST_LLamada) return tipoexpr_error();

    const NodoAST* callee = (n->cantidad_hijos >= 1) ? n->hijos[0] : NULL;
    const NodoAST* args   = (n->cantidad_hijos >= 2) ? n->hijos[1] : NULL;

    if (!callee) {
        agregar_error(ctx, n->ubicacion, "Llamada inválida: falta el nombre de la función.");
        return tipoexpr_error();
    }

    if (callee->tipo != AST_IDENT) {
        agregar_error(ctx, callee->ubicacion, "La llamada debe hacerse a un identificador de función (subset)." );
        return tipoexpr_error();
    }

    const char* nombre = callee->texto;
    Simbolo* s = tabla_buscar(&ctx->tabla, nombre);
    if (!s) {
        agregar_error(ctx, callee->ubicacion, "Función no declarada: '%s'.", nombre ? nombre : "(null)");
        return tipoexpr_error();
    }

    if (s->clase != SIMBOLO_FUNCION) {
        agregar_error(ctx, callee->ubicacion, "'%s' no es una función.", nombre ? nombre : "(null)");
        return tipoexpr_error();
    }

    size_t n_args = 0;
    if (args && args->tipo == AST_LISTA_ARGUMENTOS) {
        n_args = args->cantidad_hijos;
    }

    if (!s->acepta_argumentos_variables && n_args != s->cantidad_parametros) {
        agregar_error(ctx, n->ubicacion,
                     "Cantidad de argumentos inválida en '%s': se esperaban %zu, se recibieron %zu.",
                     nombre ? nombre : "(null)",
                     s->cantidad_parametros,
                     n_args);
    }

    if (s->acepta_argumentos_variables && n_args < s->cantidad_parametros) {
        agregar_error(ctx, n->ubicacion,
                     "Cantidad de argumentos inválida en '%s': se esperaban al menos %zu, se recibieron %zu.",
                     nombre ? nombre : "(null)",
                     s->cantidad_parametros,
                     n_args);
    }

    /* Chequeo de tipos por posición (hasta el mínimo para no desbordar) */
    size_t n_min = (n_args < s->cantidad_parametros) ? n_args : s->cantidad_parametros;
    for (size_t i = 0; i < n_min; i++) {
        const NodoAST* arg = args->hijos[i];
        TipoExpr t_arg = inferir_expresion(ctx, arg);

        if (s->acepta_argumentos_variables && i == 0) {
            if (t_arg.categoria != CAT_CADENA) {
                agregar_error(ctx, arg ? arg->ubicacion : n->ubicacion,
                             "El primer argumento de '%s' debe ser una cadena de formato.", nombre ? nombre : "(null)");
            }
            continue;
        }

        if (t_arg.categoria != CAT_ESCALAR) {
            agregar_error(ctx, arg ? arg->ubicacion : n->ubicacion,
                         "Tipo de argumento %zu inválido en '%s'.", i + 1, nombre ? nombre : "(null)");
            continue;
        }
        if (!tipo_asignable(s->tipos_parametros[i], t_arg.escalar)) {
            agregar_error(ctx, arg->ubicacion,
                         "Argumento %zu de '%s' incompatible: se esperaba %s y se recibió %s.",
                         i + 1,
                         nombre ? nombre : "(null)",
                         tipo_dato_a_cadena(s->tipos_parametros[i]),
                         tipo_dato_a_cadena(t_arg.escalar));
        }
    }

    return tipoexpr_escalar(s->tipo);
}

static TipoExpr inferir_subindice(ContextoSemantico* ctx, const NodoAST* n)
{
    /* AST_SUBINDICE: hijos[0]=base, hijos[1]=indice */
    if (!n || n->tipo != AST_SUBINDICE) return tipoexpr_error();

    const NodoAST* base = (n->cantidad_hijos >= 1) ? n->hijos[0] : NULL;
    const NodoAST* ind  = (n->cantidad_hijos >= 2) ? n->hijos[1] : NULL;

    if (!base || !ind) {
        agregar_error(ctx, n->ubicacion, "Subíndice inválido: falta base o índice.");
        return tipoexpr_error();
    }

    TipoExpr t_base = inferir_expresion(ctx, base);
    TipoExpr t_ind  = inferir_expresion(ctx, ind);

    if (t_ind.categoria != CAT_ESCALAR || !tipo_es_integral(t_ind.escalar)) {
        agregar_error(ctx, ind->ubicacion, "El índice debe ser de tipo integral (int/char)." );
    }

    if (t_base.categoria == CAT_CADENA) {
        return tipoexpr_escalar(TIPO_CHAR);
    }

    agregar_error(ctx, base->ubicacion, "Se intenta indexar una expresión no indexable (solo cadenas en este subset)." );
    return tipoexpr_error();
}

static TipoExpr inferir_binario(ContextoSemantico* ctx, const NodoAST* n)
{
    if (!n || n->tipo != AST_BINARIO) return tipoexpr_error();

    const char* op = n->texto ? n->texto : "";
    const NodoAST* izq = (n->cantidad_hijos >= 1) ? n->hijos[0] : NULL;
    const NodoAST* der = (n->cantidad_hijos >= 2) ? n->hijos[1] : NULL;

    if (!izq || !der) {
        agregar_error(ctx, n->ubicacion, "Expresión binaria inválida: falta operando." );
        return tipoexpr_error();
    }

    TipoExpr t_izq = inferir_expresion(ctx, izq);
    TipoExpr t_der = inferir_expresion(ctx, der);

    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 || strcmp(op, "*") == 0 || strcmp(op, "/") == 0 || strcmp(op, "%") == 0) {
        if (t_izq.categoria == CAT_CADENA || t_der.categoria == CAT_CADENA) {
            const char* tipo_izq = (t_izq.categoria == CAT_CADENA) ? "cadena" : tipo_dato_a_cadena(t_izq.escalar);
            const char* tipo_der = (t_der.categoria == CAT_CADENA) ? "cadena" : tipo_dato_a_cadena(t_der.escalar);
            agregar_error(ctx, n->ubicacion, "No se puede aplicar '%s' entre %s y %s.", op, tipo_izq, tipo_der);
            return tipoexpr_error();
        }
    }

    if (t_izq.categoria != CAT_ESCALAR || t_der.categoria != CAT_ESCALAR) {
        agregar_error(ctx, n->ubicacion, "Operación '%s' requiere operandos escalares.", op);
        return tipoexpr_error();
    }

    TipoDato a = t_izq.escalar;
    TipoDato b = t_der.escalar;

    /* Lógicos */
    if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
        if (!tipo_es_numerico(a) || !tipo_es_numerico(b)) {
            agregar_error(ctx, n->ubicacion, "Operación lógica '%s' requiere operandos numéricos.", op);
        }
        return tipoexpr_escalar(TIPO_INT);
    }

    /* Igualdad */
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        if (!tipo_es_numerico(a) || !tipo_es_numerico(b)) {
            agregar_error(ctx, n->ubicacion, "Comparación '%s' requiere operandos numéricos.", op);
        }
        return tipoexpr_escalar(TIPO_INT);
    }

    /* Relacionales */
    if (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 || strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
        if (!tipo_es_numerico(a) || !tipo_es_numerico(b)) {
            agregar_error(ctx, n->ubicacion, "Comparación '%s' requiere operandos numéricos.", op);
        }
        return tipoexpr_escalar(TIPO_INT);
    }

    /* Aritméticos */
    if (strcmp(op, "%") == 0) {
        if (!tipo_es_integral(a) || !tipo_es_integral(b)) {
            agregar_error(ctx, n->ubicacion, "El operador '%%' requiere operandos integrales (int/char)." );
        }
        return tipoexpr_escalar(TIPO_INT);
    }

    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 || strcmp(op, "*") == 0 || strcmp(op, "/") == 0) {
        if (!tipo_es_numerico(a) || !tipo_es_numerico(b)) {
            agregar_error(ctx, n->ubicacion, "La operación '%s' requiere operandos numéricos.", op);
            return tipoexpr_error();
        }
        return tipoexpr_escalar(tipo_promocion_binaria(a, b));
    }

    /* Desconocido */
    agregar_error(ctx, n->ubicacion, "Operador binario desconocido: '%s'.", op);
    return tipoexpr_error();
}

static TipoExpr inferir_unario(ContextoSemantico* ctx, const NodoAST* n)
{
    if (!n || n->tipo != AST_UNARIO) return tipoexpr_error();

    const char* op = n->texto ? n->texto : "";
    const NodoAST* expr = (n->cantidad_hijos >= 1) ? n->hijos[0] : NULL;

    if (!expr) {
        agregar_error(ctx, n->ubicacion, "Expresión unaria inválida: falta operando." );
        return tipoexpr_error();
    }

    TipoExpr t = inferir_expresion(ctx, expr);

    /* ++/-- (prefijo o postfijo) */
    if (strcmp(op, "++") == 0 || strcmp(op, "--") == 0 || strcmp(op, "post++") == 0 || strcmp(op, "post--") == 0) {
        if (!es_lvalue(expr)) {
            agregar_error(ctx, expr->ubicacion, "El operador '%s' requiere un lvalue (variable o subíndice).", op);
        }
        if (t.categoria != CAT_ESCALAR || !tipo_es_numerico(t.escalar) || t.escalar == TIPO_VOID) {
            agregar_error(ctx, expr->ubicacion, "El operador '%s' requiere un operando numérico no-void.", op);
            return tipoexpr_error();
        }
        return tipoexpr_escalar(t.escalar);
    }

    /* ! */
    if (strcmp(op, "!") == 0) {
        if (t.categoria != CAT_ESCALAR || !tipo_es_numerico(t.escalar)) {
            agregar_error(ctx, expr->ubicacion, "El operador '!' requiere un operando numérico." );
        }
        return tipoexpr_escalar(TIPO_INT);
    }

    /* + / - */
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0) {
        if (t.categoria != CAT_ESCALAR || !tipo_es_numerico(t.escalar)) {
            agregar_error(ctx, expr->ubicacion, "El operador unario '%s' requiere un operando numérico.", op);
            return tipoexpr_error();
        }
        return tipoexpr_escalar(promocion_unaria(t.escalar));
    }

    agregar_error(ctx, n->ubicacion, "Operador unario desconocido: '%s'.", op);
    return tipoexpr_error();
}

static TipoExpr inferir_asignacion(ContextoSemantico* ctx, const NodoAST* n)
{
    if (!n || n->tipo != AST_ASIGNACION) return tipoexpr_error();

    const NodoAST* izq = (n->cantidad_hijos >= 1) ? n->hijos[0] : NULL;
    const NodoAST* der = (n->cantidad_hijos >= 2) ? n->hijos[1] : NULL;

    if (!izq || !der) {
        agregar_error(ctx, n->ubicacion, "Asignación inválida: falta operando." );
        return tipoexpr_error();
    }

    if (!es_lvalue(izq)) {
        agregar_error(ctx, izq->ubicacion, "El lado izquierdo de una asignación debe ser un lvalue." );
    }

    TipoExpr t_izq = inferir_expresion(ctx, izq);
    TipoExpr t_der = inferir_expresion(ctx, der);

    if (t_izq.categoria != CAT_ESCALAR) {
        agregar_error(ctx, izq->ubicacion, "El lado izquierdo de una asignación debe ser escalar." );
        return tipoexpr_error();
    }

    if (t_izq.escalar == TIPO_VOID) {
        agregar_error(ctx, izq->ubicacion, "No se puede asignar a un tipo void." );
        return tipoexpr_error();
    }

    if (t_der.categoria != CAT_ESCALAR) {
        agregar_error(ctx, der->ubicacion, "El lado derecho de una asignación debe ser escalar." );
        return tipoexpr_error();
    }

    if (!tipo_asignable(t_izq.escalar, t_der.escalar)) {
        agregar_error(ctx, n->ubicacion,
                     "Asignación incompatible: no se puede convertir de %s a %s.",
                     tipo_dato_a_cadena(t_der.escalar),
                     tipo_dato_a_cadena(t_izq.escalar));
    }

    return tipoexpr_escalar(t_izq.escalar);
}

static TipoExpr inferir_expresion(ContextoSemantico* ctx, const NodoAST* expr)
{
    if (!expr) return tipoexpr_error();

    switch (expr->tipo) {
        case AST_IDENT:
            return inferir_ident(ctx, expr);

        case AST_LITERAL_INT:
            return tipoexpr_escalar(TIPO_INT);
        case AST_LITERAL_FLOAT:
            return tipoexpr_escalar(TIPO_FLOAT);
        case AST_LITERAL_CHAR:
            return tipoexpr_escalar(TIPO_CHAR);
        case AST_LITERAL_STRING:
            return tipoexpr_cadena();

        case AST_ASIGNACION:
            return inferir_asignacion(ctx, expr);

        case AST_BINARIO:
            return inferir_binario(ctx, expr);

        case AST_UNARIO:
            return inferir_unario(ctx, expr);

        case AST_LLamada:
            return inferir_llamada(ctx, expr);

        case AST_SUBINDICE:
            return inferir_subindice(ctx, expr);

        case AST_VACIO:
            return tipoexpr_error();

        default:
            /* Nodos no esperados como expresión */
            agregar_error(ctx, expr->ubicacion, "Nodo no válido en expresión (tipo AST=%d).", (int)expr->tipo);
            return tipoexpr_error();
    }
}

/* =========================
   Análisis de declaraciones
   ========================= */

static void analizar_declaracion(ContextoSemantico* ctx, const NodoAST* decl, int agregar_simbolos)
{
    if (!ctx || !decl || decl->tipo != AST_DECLARACION) return;

    const NodoAST* nodo_tipo = (decl->cantidad_hijos >= 1) ? decl->hijos[0] : NULL;
    const NodoAST* lista_decl = (decl->cantidad_hijos >= 2) ? decl->hijos[1] : NULL;

    TipoDato tipo = tipo_de_nodo_tipo(nodo_tipo);
    if (tipo == TIPO_ERROR) {
        agregar_error(ctx, decl->ubicacion, "Tipo de declaración inválido." );
        return;
    }

    if (!lista_decl || lista_decl->tipo != AST_LISTA_ELEMENTOS) {
        agregar_error(ctx, decl->ubicacion, "Declaración inválida: falta lista de declaradores." );
        return;
    }

    for (size_t i = 0; i < lista_decl->cantidad_hijos; i++) {
        const NodoAST* d = lista_decl->hijos[i];
        if (!d) continue;

        const NodoAST* id = NULL;
        const NodoAST* init = NULL;
        const NodoAST* tam = NULL;
        int es_arreglo_char = 0;

        if (d->tipo == AST_IDENT) {
            id = d;
        } else if (d->tipo == AST_ASIGNACION) {
            id = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
            init = (d->cantidad_hijos >= 2) ? d->hijos[1] : NULL;
        } else if (d->tipo == AST_DECLARADOR_ARREGLO) {
            id = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
            tam = (d->cantidad_hijos >= 2) ? d->hijos[1] : NULL;
            init = (d->cantidad_hijos >= 3) ? d->hijos[2] : NULL;
            es_arreglo_char = 1;
        } else {
            agregar_error(ctx, d->ubicacion, "Declarador inválido (tipo AST=%d).", (int)d->tipo);
            continue;
        }

        if (!id || id->tipo != AST_IDENT) {
            agregar_error(ctx, d->ubicacion, "Declaración inválida: falta identificador." );
            continue;
        }

        const char* nombre = id->texto;

        if (es_arreglo_char && tipo != TIPO_CHAR) {
            agregar_error(ctx, d->ubicacion,
                         "En este subset solo se permiten arreglos de char; '%s' no puede declararse como arreglo de %s.",
                         nombre ? nombre : "(null)",
                         tipo_dato_a_cadena(tipo));
        }

        if (tam && tam->tipo != AST_VACIO) {
            TipoExpr t_tam = inferir_expresion(ctx, tam);
            if (t_tam.categoria == CAT_ESCALAR && !tipo_es_integral(t_tam.escalar)) {
                agregar_error(ctx, tam->ubicacion, "El tamaño del arreglo '%s' debe ser integral.", nombre ? nombre : "(null)");
            }
        }

        if (agregar_simbolos) {
            int agregado = es_arreglo_char
                ? tabla_agregar_variable_arreglo_char(&ctx->tabla, nombre)
                : tabla_agregar_variable(&ctx->tabla, nombre, tipo);
            if (!agregado) {
                agregar_error(ctx, id->ubicacion, "Identificador ya declarado en este ámbito: '%s'.", nombre ? nombre : "(null)");
            }
        }

        if (init) {
            TipoExpr t_init = inferir_expresion(ctx, init);

            if (t_init.categoria == CAT_ERROR) {
                continue;
            }

            if (es_arreglo_char) {
                if (t_init.categoria != CAT_CADENA) {
                    agregar_error(ctx, init->ubicacion,
                                 "Inicializador inválido para '%s': un char[] debe inicializarse con una cadena.",
                                 nombre ? nombre : "(null)");
                }
                continue;
            }

            if (t_init.categoria != CAT_ESCALAR) {
                agregar_error(ctx, init->ubicacion, "Inicializador inválido para '%s'.", nombre ? nombre : "(null)");
                continue;
            }
            if (!tipo_asignable(tipo, t_init.escalar)) {
                agregar_error(ctx, init->ubicacion,
                             "Inicialización incompatible en '%s': no se puede convertir de %s a %s.",
                             nombre ? nombre : "(null)",
                             tipo_dato_a_cadena(t_init.escalar),
                             tipo_dato_a_cadena(tipo));
            }
        }

        if (!es_arreglo_char && tipo == TIPO_VOID) {
            agregar_error(ctx, id->ubicacion, "No se puede declarar la variable '%s' como void.", nombre ? nombre : "(null)");
        }
    }
}

/* =========================
   Análisis de sentencias
   ========================= */

static void analizar_sentencia(ContextoSemantico* ctx, const NodoAST* s);

static void analizar_bloque(ContextoSemantico* ctx, const NodoAST* bloque)
{
    if (!ctx || !bloque || bloque->tipo != AST_BLOQUE) return;

    tabla_entrar_ambito(&ctx->tabla);

    const NodoAST* lista = (bloque->cantidad_hijos >= 1) ? bloque->hijos[0] : NULL;
    if (lista && lista->tipo == AST_LISTA_ELEMENTOS) {
        for (size_t i = 0; i < lista->cantidad_hijos; i++) {
            const NodoAST* item = lista->hijos[i];
            if (!item) continue;

            if (item->tipo == AST_DECLARACION) {
                analizar_declaracion(ctx, item, 1);
            } else {
                analizar_sentencia(ctx, item);
            }
        }
    }

    tabla_salir_ambito(&ctx->tabla);
}

static void analizar_sentencia_if(ContextoSemantico* ctx, const NodoAST* s)
{
    const NodoAST* cond = (s->cantidad_hijos >= 1) ? s->hijos[0] : NULL;
    const NodoAST* entonces = (s->cantidad_hijos >= 2) ? s->hijos[1] : NULL;
    const NodoAST* sino = (s->cantidad_hijos >= 3) ? s->hijos[2] : NULL;

    if (cond) {
        TipoExpr t = inferir_expresion(ctx, cond);
        if (t.categoria != CAT_ESCALAR || t.escalar == TIPO_VOID) {
            agregar_error(ctx, cond->ubicacion, "La condición del if debe ser una expresión escalar no-void." );
        }
    }

    if (entonces) analizar_sentencia(ctx, entonces);
    if (sino) analizar_sentencia(ctx, sino);
}

static void analizar_sentencia_while(ContextoSemantico* ctx, const NodoAST* s)
{
    const NodoAST* cond = (s->cantidad_hijos >= 1) ? s->hijos[0] : NULL;
    const NodoAST* cuerpo = (s->cantidad_hijos >= 2) ? s->hijos[1] : NULL;

    if (cond) {
        TipoExpr t = inferir_expresion(ctx, cond);
        if (t.categoria != CAT_ESCALAR || t.escalar == TIPO_VOID) {
            agregar_error(ctx, cond->ubicacion, "La condición del while debe ser una expresión escalar no-void." );
        }
    }

    ctx->profundidad_bucle++;
    if (cuerpo) analizar_sentencia(ctx, cuerpo);
    ctx->profundidad_bucle--;
}

static void analizar_sentencia_for(ContextoSemantico* ctx, const NodoAST* s)
{
    /* Idealmente: hijos = [init, cond, post, cuerpo] (el parser fue ajustado para esto)
       Igual dejamos fallback por si el AST viene de una versión vieja.
    */
    const NodoAST* init = NULL;
    const NodoAST* cond = NULL;
    const NodoAST* post = NULL;
    const NodoAST* cuerpo = NULL;

    if (s->cantidad_hijos == 4) {
        init = s->hijos[0];
        cond = s->hijos[1];
        post = s->hijos[2];
        cuerpo = s->hijos[3];
    } else {
        /* Fallback: último hijo sentencia = cuerpo, anteriores expresiones */
        if (s->cantidad_hijos >= 1) {
            /* busca el último que sea sentencia */
            for (size_t i = s->cantidad_hijos; i > 0; i--) {
                const NodoAST* h = s->hijos[i - 1];
                if (nodo_es_sentencia(h)) {
                    cuerpo = h;
                    break;
                }
            }
            /* asigna en orden los demás */
            size_t idx_expr = 0;
            for (size_t i = 0; i < s->cantidad_hijos; i++) {
                const NodoAST* h = s->hijos[i];
                if (h == cuerpo) continue;
                if (idx_expr == 0) init = h;
                else if (idx_expr == 1) cond = h;
                else if (idx_expr == 2) post = h;
                idx_expr++;
            }
        }
    }

    if (init && init->tipo != AST_VACIO) {
        (void)inferir_expresion(ctx, init);
    }

    if (cond && cond->tipo != AST_VACIO) {
        TipoExpr t = inferir_expresion(ctx, cond);
        if (t.categoria != CAT_ESCALAR || t.escalar == TIPO_VOID) {
            agregar_error(ctx, cond->ubicacion, "La condición del for debe ser una expresión escalar no-void." );
        }
    }

    if (post && post->tipo != AST_VACIO) {
        (void)inferir_expresion(ctx, post);
    }

    ctx->profundidad_bucle++;
    if (cuerpo) analizar_sentencia(ctx, cuerpo);
    ctx->profundidad_bucle--;
}

static void analizar_sentencia_return(ContextoSemantico* ctx, const NodoAST* s)
{
    const NodoAST* expr = (s->cantidad_hijos >= 1) ? s->hijos[0] : NULL;

    if (!ctx->en_funcion) {
        agregar_error(ctx, s->ubicacion, "'return' fuera de una función." );
        return;
    }

    if (ctx->tipo_retorno_funcion == TIPO_VOID) {
        if (expr) {
            agregar_error(ctx, expr->ubicacion, "Una función void no puede retornar una expresión." );
        }
        return;
    }

    /* no-void */
    if (!expr) {
        agregar_error(ctx, s->ubicacion, "Una función %s debe retornar una expresión.", tipo_dato_a_cadena(ctx->tipo_retorno_funcion));
        return;
    }

    TipoExpr t = inferir_expresion(ctx, expr);
    if (t.categoria != CAT_ESCALAR) {
        agregar_error(ctx, expr->ubicacion, "Expresión de retorno inválida." );
        return;
    }

    if (!tipo_asignable(ctx->tipo_retorno_funcion, t.escalar)) {
        agregar_error(ctx, expr->ubicacion,
                     "Tipo de retorno incompatible: se esperaba %s y se recibió %s.",
                     tipo_dato_a_cadena(ctx->tipo_retorno_funcion),
                     tipo_dato_a_cadena(t.escalar));
    }
}

static void analizar_sentencia(ContextoSemantico* ctx, const NodoAST* s)
{
    if (!ctx || !s) return;

    switch (s->tipo) {
        case AST_BLOQUE:
            analizar_bloque(ctx, s);
            break;

        case AST_SENTENCIA_IF:
            analizar_sentencia_if(ctx, s);
            break;

        case AST_SENTENCIA_WHILE:
            analizar_sentencia_while(ctx, s);
            break;

        case AST_SENTENCIA_FOR:
            analizar_sentencia_for(ctx, s);
            break;

        case AST_SENTENCIA_RETURN:
            analizar_sentencia_return(ctx, s);
            break;

        case AST_SENTENCIA_BREAK:
            if (ctx->profundidad_bucle <= 0) {
                agregar_error(ctx, s->ubicacion, "'break' solo se permite dentro de un bucle." );
            }
            break;

        case AST_SENTENCIA_CONTINUE:
            if (ctx->profundidad_bucle <= 0) {
                agregar_error(ctx, s->ubicacion, "'continue' solo se permite dentro de un bucle." );
            }
            break;

        case AST_SENTENCIA_EXPR:
            if (s->cantidad_hijos >= 1) {
                (void)inferir_expresion(ctx, s->hijos[0]);
            }
            break;

        default:
            /* En lista_items, puede colarse algo si el AST está dañado */
            agregar_error(ctx, s->ubicacion, "Nodo no válido como sentencia (tipo AST=%d).", (int)s->tipo);
            break;
    }
}

/* =========================
   Registro de globales
   ========================= */

static void registrar_funcion_global(ContextoSemantico* ctx, const NodoAST* fn)
{
    if (!ctx || !fn || fn->tipo != AST_FUNCION) return;

    const NodoAST* nodo_tipo = (fn->cantidad_hijos >= 1) ? fn->hijos[0] : NULL;
    const NodoAST* nodo_id   = (fn->cantidad_hijos >= 2) ? fn->hijos[1] : NULL;
    const NodoAST* params    = (fn->cantidad_hijos >= 3) ? fn->hijos[2] : NULL;

    if (!nodo_tipo || !nodo_id || nodo_id->tipo != AST_IDENT) {
        agregar_error(ctx, fn->ubicacion, "Definición de función inválida." );
        return;
    }

    TipoDato retorno = tipo_de_nodo_tipo(nodo_tipo);
    const char* nombre = nodo_id->texto;

    /* Extraer tipos de parámetros */
    TipoDato tipos_params[64];
    size_t n_params = 0;

    if (params && params->tipo == AST_LISTA_PARAMETROS) {
        for (size_t i = 0; i < params->cantidad_hijos && n_params < 64; i++) {
            const NodoAST* p = params->hijos[i];
            if (!p || p->tipo != AST_PARAMETRO) continue;

            const NodoAST* t = (p->cantidad_hijos >= 1) ? p->hijos[0] : NULL;
            TipoDato tp = tipo_de_nodo_tipo(t);
            tipos_params[n_params++] = tp;
        }
    }

    if (!tabla_agregar_funcion(&ctx->tabla, nombre, retorno, tipos_params, n_params)) {
        agregar_error(ctx, nodo_id->ubicacion, "Identificador ya declarado en ámbito global: '%s'.", nombre ? nombre : "(null)");
    }
}

static void registrar_declaracion_global(ContextoSemantico* ctx, const NodoAST* decl)
{
    if (!ctx || !decl || decl->tipo != AST_DECLARACION) return;

    const NodoAST* nodo_tipo = (decl->cantidad_hijos >= 1) ? decl->hijos[0] : NULL;
    const NodoAST* lista_decl = (decl->cantidad_hijos >= 2) ? decl->hijos[1] : NULL;

    TipoDato tipo = tipo_de_nodo_tipo(nodo_tipo);
    if (tipo == TIPO_ERROR) {
        agregar_error(ctx, decl->ubicacion, "Tipo de declaración inválido." );
        return;
    }

    if (!lista_decl || lista_decl->tipo != AST_LISTA_ELEMENTOS) {
        agregar_error(ctx, decl->ubicacion, "Declaración inválida: falta lista de declaradores." );
        return;
    }

    for (size_t i = 0; i < lista_decl->cantidad_hijos; i++) {
        const NodoAST* d = lista_decl->hijos[i];
        if (!d) continue;

        const NodoAST* id = NULL;
        int es_arreglo_char = 0;

        if (d->tipo == AST_IDENT) {
            id = d;
        } else if (d->tipo == AST_ASIGNACION) {
            id = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
        } else if (d->tipo == AST_DECLARADOR_ARREGLO) {
            id = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
            es_arreglo_char = 1;
        }

        if (!id || id->tipo != AST_IDENT) {
            agregar_error(ctx, d->ubicacion, "Declaración inválida: falta identificador." );
            continue;
        }

        const char* nombre = id->texto;
        int agregado = es_arreglo_char
            ? tabla_agregar_variable_arreglo_char(&ctx->tabla, nombre)
            : tabla_agregar_variable(&ctx->tabla, nombre, tipo);
        if (!agregado) {
            agregar_error(ctx, id->ubicacion, "Identificador ya declarado en ámbito global: '%s'.", nombre ? nombre : "(null)");
        }

        if (es_arreglo_char && tipo != TIPO_CHAR) {
            agregar_error(ctx, d->ubicacion,
                         "En este subset solo se permiten arreglos de char; '%s' no puede declararse como arreglo de %s.",
                         nombre ? nombre : "(null)",
                         tipo_dato_a_cadena(tipo));
        }

        if (!es_arreglo_char && tipo == TIPO_VOID) {
            agregar_error(ctx, id->ubicacion, "No se puede declarar la variable '%s' como void.", nombre ? nombre : "(null)");
        }
    }
}

/* =========================
   Análisis de funciones
   ========================= */

static void analizar_funcion(ContextoSemantico* ctx, const NodoAST* fn)
{
    if (!ctx || !fn || fn->tipo != AST_FUNCION) return;

    const NodoAST* nodo_tipo = (fn->cantidad_hijos >= 1) ? fn->hijos[0] : NULL;
    const NodoAST* nodo_id   = (fn->cantidad_hijos >= 2) ? fn->hijos[1] : NULL;
    const NodoAST* params    = (fn->cantidad_hijos >= 3) ? fn->hijos[2] : NULL;
    const NodoAST* cuerpo    = (fn->cantidad_hijos >= 4) ? fn->hijos[3] : NULL;

    if (!nodo_tipo || !nodo_id || nodo_id->tipo != AST_IDENT) return;

    TipoDato retorno = tipo_de_nodo_tipo(nodo_tipo);

    /* Entrar ámbito de función (params) */
    tabla_entrar_ambito(&ctx->tabla);

    int guardado_en_funcion = ctx->en_funcion;
    TipoDato guardado_retorno = ctx->tipo_retorno_funcion;

    ctx->en_funcion = 1;
    ctx->tipo_retorno_funcion = retorno;

    /* Registrar parámetros como variables en el ámbito de la función */
    if (params && params->tipo == AST_LISTA_PARAMETROS) {
        for (size_t i = 0; i < params->cantidad_hijos; i++) {
            const NodoAST* p = params->hijos[i];
            if (!p || p->tipo != AST_PARAMETRO) continue;

            const NodoAST* t = (p->cantidad_hijos >= 1) ? p->hijos[0] : NULL;
            const NodoAST* id = (p->cantidad_hijos >= 2) ? p->hijos[1] : NULL;

            TipoDato tp = tipo_de_nodo_tipo(t);
            if (!id || id->tipo != AST_IDENT) {
                agregar_error(ctx, p->ubicacion, "Parámetro inválido." );
                continue;
            }

            if (tp == TIPO_VOID) {
                agregar_error(ctx, id->ubicacion, "El parámetro '%s' no puede ser void.", id->texto ? id->texto : "(null)");
            }

            if (!tabla_agregar_variable(&ctx->tabla, id->texto, tp)) {
                agregar_error(ctx, id->ubicacion, "Parámetro duplicado en la función: '%s'.", id->texto ? id->texto : "(null)");
            }
        }
    }

    /* Analizar cuerpo (bloque compuesto) */
    if (cuerpo && cuerpo->tipo == AST_BLOQUE) {
        analizar_bloque(ctx, cuerpo);
    } else if (cuerpo) {
        agregar_error(ctx, cuerpo->ubicacion, "El cuerpo de la función debe ser un bloque." );
    }

    /* salir ámbito función */
    ctx->en_funcion = guardado_en_funcion;
    ctx->tipo_retorno_funcion = guardado_retorno;

    tabla_salir_ambito(&ctx->tabla);
}

/* =========================
   Punto de entrada
   ========================= */

int analizar_semantica(const NodoAST* raiz, ContextoSemantico* ctx)
{
    if (!raiz || !ctx) return 2;

    if (raiz->tipo != AST_UNIDAD_TRADUCCION) {
        agregar_error(ctx, raiz->ubicacion, "Raíz AST inválida: se esperaba unidad de traducción." );
        return 2;
    }

    const NodoAST* lista = (raiz->cantidad_hijos >= 1) ? raiz->hijos[0] : NULL;
    if (!lista || lista->tipo != AST_LISTA_ELEMENTOS) {
        agregar_error(ctx, raiz->ubicacion, "Unidad de traducción inválida: falta lista de elementos." );
        return 2;
    }

    /* Builtins mínimos para no ensuciar la salida con libc omitida */
    {
        TipoDato params_printf[1] = { TIPO_CHAR };
        (void)tabla_agregar_funcion_varargs(&ctx->tabla, "printf", TIPO_INT, params_printf, 1);
    }

    /* 1) Registrar globales (variables + firmas de funciones) */
    for (size_t i = 0; i < lista->cantidad_hijos; i++) {
        const NodoAST* e = lista->hijos[i];
        if (!e) continue;

        if (e->tipo == AST_DECLARACION) {
            registrar_declaracion_global(ctx, e);
        } else if (e->tipo == AST_FUNCION) {
            registrar_funcion_global(ctx, e);
        }
    }

    /* 2) Analizar detalles (inicializadores, cuerpos de funciones, etc.) */
    for (size_t i = 0; i < lista->cantidad_hijos; i++) {
        const NodoAST* e = lista->hijos[i];
        if (!e) continue;

        if (e->tipo == AST_DECLARACION) {
            analizar_declaracion(ctx, e, 0); /* ya están registradas */
        } else if (e->tipo == AST_FUNCION) {
            analizar_funcion(ctx, e);
        }
    }

    return (ctx->errores.cantidad > 0) ? 1 : 0;
}
