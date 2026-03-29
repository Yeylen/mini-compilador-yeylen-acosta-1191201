#include "generador_codigo_intermedio.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct StrBuilder {
    char* datos;
    size_t longitud;
    size_t capacidad;
} StrBuilder;

typedef struct PilaBucles {
    char** etiquetas_break;
    char** etiquetas_continue;
    size_t cantidad;
    size_t capacidad;
} PilaBucles;

typedef struct ContextoGenerador {
    StrBuilder salida;
    int siguiente_temporal;
    int siguiente_etiqueta;
    int nivel_indentacion;
    PilaBucles pila_bucles;
} ContextoGenerador;

static int sb_reservar(StrBuilder* sb, size_t extra)
{
    size_t requerido = sb->longitud + extra + 1;
    if (requerido <= sb->capacidad) return 1;

    size_t nueva_capacidad = (sb->capacidad == 0) ? 256 : sb->capacidad * 2;
    while (nueva_capacidad < requerido) nueva_capacidad *= 2;

    char* nuevo = (char*)realloc(sb->datos, nueva_capacidad);
    if (!nuevo) return 0;

    sb->datos = nuevo;
    sb->capacidad = nueva_capacidad;
    return 1;
}

static int sb_append(StrBuilder* sb, const char* texto)
{
    if (!texto) texto = "";

    size_t n = strlen(texto);
    if (!sb_reservar(sb, n)) return 0;

    memcpy(sb->datos + sb->longitud, texto, n);
    sb->longitud += n;
    sb->datos[sb->longitud] = '\0';
    return 1;
}

static int sb_appendf(StrBuilder* sb, const char* formato, ...)
{
    va_list args;
    va_start(args, formato);
    va_list copia;
    va_copy(copia, args);

    int n = vsnprintf(NULL, 0, formato, copia);
    va_end(copia);

    if (n < 0) {
        va_end(args);
        return 0;
    }

    if (!sb_reservar(sb, (size_t)n)) {
        va_end(args);
        return 0;
    }

    vsnprintf(sb->datos + sb->longitud, sb->capacidad - sb->longitud, formato, args);
    va_end(args);
    sb->longitud += (size_t)n;
    return 1;
}

static void sb_recortar_saltos_finales(StrBuilder* sb)
{
    if (!sb || !sb->datos) return;

    while (sb->longitud > 0 && (sb->datos[sb->longitud - 1] == '\n' || sb->datos[sb->longitud - 1] == '\r')) {
        sb->longitud--;
    }

    sb->datos[sb->longitud] = '\0';
}

static void emitir_indentacion(ContextoGenerador* ctx)
{
    for (int i = 0; i < ctx->nivel_indentacion; ++i) {
        sb_append(&ctx->salida, "    ");
    }
}

static void emitir_linea(ContextoGenerador* ctx, const char* formato, ...)
{
    va_list args;
    va_start(args, formato);
    emitir_indentacion(ctx);

    va_list copia;
    va_copy(copia, args);
    int n = vsnprintf(NULL, 0, formato, copia);
    va_end(copia);

    if (n >= 0 && sb_reservar(&ctx->salida, (size_t)n + 1)) {
        vsnprintf(ctx->salida.datos + ctx->salida.longitud,
                  ctx->salida.capacidad - ctx->salida.longitud,
                  formato,
                  args);
        ctx->salida.longitud += (size_t)n;
        ctx->salida.datos[ctx->salida.longitud] = '\0';
        sb_append(&ctx->salida, "\n");
    }

    va_end(args);
}

static void emitir_etiqueta(ContextoGenerador* ctx, const char* etiqueta)
{
    sb_appendf(&ctx->salida, "%s:\n", etiqueta ? etiqueta : "L?");
}

static void emitir_linea_en_blanco(ContextoGenerador* ctx)
{
    if (!ctx) return;
    if (ctx->salida.longitud == 0 || ctx->salida.datos[ctx->salida.longitud - 1] != '\n') {
        sb_append(&ctx->salida, "\n");
        return;
    }
    if (ctx->salida.longitud < 2 || ctx->salida.datos[ctx->salida.longitud - 2] != '\n') {
        sb_append(&ctx->salida, "\n");
    }
}

static char* texto_nodo(const NodoAST* nodo, const char* respaldo)
{
    if (!nodo || !nodo->texto || nodo->texto[0] == '\0') return cadena_dup(respaldo ? respaldo : "");
    return cadena_dup(nodo->texto);
}

static const NodoAST* hijo_en(const NodoAST* nodo, size_t indice)
{
    if (!nodo || indice >= nodo->cantidad_hijos) return NULL;
    return nodo->hijos[indice];
}

static int pila_bucles_reservar(PilaBucles* pila, size_t extra)
{
    size_t requerido = pila->cantidad + extra;
    if (requerido <= pila->capacidad) return 1;

    size_t nueva_capacidad = (pila->capacidad == 0) ? 8 : pila->capacidad * 2;
    while (nueva_capacidad < requerido) nueva_capacidad *= 2;

    char** nuevo_break = (char**)realloc(pila->etiquetas_break, nueva_capacidad * sizeof(char*));
    if (!nuevo_break) return 0;

    char** nuevo_continue = (char**)realloc(pila->etiquetas_continue, nueva_capacidad * sizeof(char*));
    if (!nuevo_continue) {
        pila->etiquetas_break = nuevo_break;
        return 0;
    }

    pila->etiquetas_break = nuevo_break;
    pila->etiquetas_continue = nuevo_continue;
    pila->capacidad = nueva_capacidad;
    return 1;
}

static int pila_bucles_push(PilaBucles* pila, const char* etiqueta_break, const char* etiqueta_continue)
{
    if (!pila_bucles_reservar(pila, 1)) return 0;

    pila->etiquetas_break[pila->cantidad] = cadena_dup(etiqueta_break ? etiqueta_break : "");
    pila->etiquetas_continue[pila->cantidad] = cadena_dup(etiqueta_continue ? etiqueta_continue : "");
    if (!pila->etiquetas_break[pila->cantidad] || !pila->etiquetas_continue[pila->cantidad]) {
        free(pila->etiquetas_break[pila->cantidad]);
        free(pila->etiquetas_continue[pila->cantidad]);
        return 0;
    }

    pila->cantidad++;
    return 1;
}

static void pila_bucles_pop(PilaBucles* pila)
{
    if (!pila || pila->cantidad == 0) return;

    size_t i = pila->cantidad - 1;
    free(pila->etiquetas_break[i]);
    free(pila->etiquetas_continue[i]);
    pila->cantidad--;
}

static const char* pila_bucles_break_actual(const PilaBucles* pila)
{
    if (!pila || pila->cantidad == 0) return NULL;
    return pila->etiquetas_break[pila->cantidad - 1];
}

static const char* pila_bucles_continue_actual(const PilaBucles* pila)
{
    if (!pila || pila->cantidad == 0) return NULL;
    return pila->etiquetas_continue[pila->cantidad - 1];
}

static void pila_bucles_liberar(PilaBucles* pila)
{
    if (!pila) return;

    while (pila->cantidad > 0) {
        pila_bucles_pop(pila);
    }

    free(pila->etiquetas_break);
    free(pila->etiquetas_continue);
    memset(pila, 0, sizeof(*pila));
}

static char* nuevo_temporal(ContextoGenerador* ctx)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "t%d", ctx->siguiente_temporal++);
    return cadena_dup(buffer);
}

static char* nueva_etiqueta(ContextoGenerador* ctx)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "L%d", ctx->siguiente_etiqueta++);
    return cadena_dup(buffer);
}

static char* generar_expresion(ContextoGenerador* ctx, const NodoAST* nodo);
static void generar_sentencia(ContextoGenerador* ctx, const NodoAST* nodo);

static char* generar_lvalue(ContextoGenerador* ctx, const NodoAST* nodo)
{
    if (!nodo) return cadena_dup("<destino>");

    switch (nodo->tipo) {
        case AST_IDENT:
            return texto_nodo(nodo, "<identificador>");

        case AST_SUBINDICE: {
            char* base = generar_expresion(ctx, hijo_en(nodo, 0));
            char* indice = generar_expresion(ctx, hijo_en(nodo, 1));
            size_t tam = strlen(base ? base : "") + strlen(indice ? indice : "") + 4;
            char* out = (char*)malloc(tam);
            if (out) {
                snprintf(out, tam, "%s[%s]", base ? base : "?", indice ? indice : "?");
            }
            free(base);
            free(indice);
            return out ? out : cadena_dup("<subindice>");
        }

        default:
            return generar_expresion(ctx, nodo);
    }
}

static void emitir_argumentos(ContextoGenerador* ctx, const NodoAST* lista_argumentos, size_t* out_cantidad)
{
    size_t cantidad = 0;

    if (lista_argumentos && lista_argumentos->tipo == AST_LISTA_ARGUMENTOS) {
        for (size_t i = 0; i < lista_argumentos->cantidad_hijos; ++i) {
            char* valor = generar_expresion(ctx, lista_argumentos->hijos[i]);
            emitir_linea(ctx, "arg %s", valor ? valor : "?");
            free(valor);
            cantidad++;
        }
    }

    if (out_cantidad) *out_cantidad = cantidad;
}

static char* generar_expresion(ContextoGenerador* ctx, const NodoAST* nodo)
{
    if (!nodo) return cadena_dup("");

    switch (nodo->tipo) {
        case AST_IDENT:
        case AST_LITERAL_INT:
        case AST_LITERAL_FLOAT:
        case AST_LITERAL_CHAR:
        case AST_LITERAL_STRING:
            return texto_nodo(nodo, "");

        case AST_VACIO:
            return cadena_dup("");

        case AST_BINARIO: {
            char* izquierdo = generar_expresion(ctx, hijo_en(nodo, 0));
            char* derecho = generar_expresion(ctx, hijo_en(nodo, 1));
            char* temporal = nuevo_temporal(ctx);
            emitir_linea(ctx,
                         "%s = %s %s %s",
                         temporal ? temporal : "t?",
                         izquierdo ? izquierdo : "?",
                         nodo->texto ? nodo->texto : "?",
                         derecho ? derecho : "?");
            free(izquierdo);
            free(derecho);
            return temporal;
        }

        case AST_UNARIO: {
            const char* op = nodo->texto ? nodo->texto : "?";
            const NodoAST* objetivo = hijo_en(nodo, 0);

            if (strcmp(op, "post++") == 0 || strcmp(op, "post--") == 0) {
                char* destino = generar_lvalue(ctx, objetivo);
                char* temporal = nuevo_temporal(ctx);
                const char* operador = (strcmp(op, "post++") == 0) ? "+" : "-";
                emitir_linea(ctx, "%s = %s", temporal ? temporal : "t?", destino ? destino : "?");
                emitir_linea(ctx, "%s = %s %s 1", destino ? destino : "?", destino ? destino : "?", operador);
                free(destino);
                return temporal;
            }

            if (strcmp(op, "++") == 0 || strcmp(op, "--") == 0) {
                char* destino = generar_lvalue(ctx, objetivo);
                char* temporal = nuevo_temporal(ctx);
                const char* operador = (strcmp(op, "++") == 0) ? "+" : "-";
                emitir_linea(ctx, "%s = %s %s 1", destino ? destino : "?", destino ? destino : "?", operador);
                emitir_linea(ctx, "%s = %s", temporal ? temporal : "t?", destino ? destino : "?");
                free(destino);
                return temporal;
            }

            char* valor = generar_expresion(ctx, objetivo);
            char* temporal = nuevo_temporal(ctx);
            emitir_linea(ctx, "%s = %s%s", temporal ? temporal : "t?", op, valor ? valor : "?");
            free(valor);
            return temporal;
        }

        case AST_ASIGNACION: {
            char* destino = generar_lvalue(ctx, hijo_en(nodo, 0));
            char* valor = generar_expresion(ctx, hijo_en(nodo, 1));
            emitir_linea(ctx, "%s = %s", destino ? destino : "?", valor ? valor : "?");
            free(valor);
            return destino;
        }

        case AST_LLamada: {
            char* funcion = generar_expresion(ctx, hijo_en(nodo, 0));
            size_t cantidad_argumentos = 0;
            emitir_argumentos(ctx, hijo_en(nodo, 1), &cantidad_argumentos);
            char* temporal = nuevo_temporal(ctx);
            emitir_linea(ctx,
                         "%s = call %s, %zu",
                         temporal ? temporal : "t?",
                         funcion ? funcion : "<funcion>",
                         cantidad_argumentos);
            free(funcion);
            return temporal;
        }

        case AST_SUBINDICE: {
            char* base = generar_expresion(ctx, hijo_en(nodo, 0));
            char* indice = generar_expresion(ctx, hijo_en(nodo, 1));
            char* temporal = nuevo_temporal(ctx);
            emitir_linea(ctx,
                         "%s = %s[%s]",
                         temporal ? temporal : "t?",
                         base ? base : "?",
                         indice ? indice : "?");
            free(base);
            free(indice);
            return temporal;
        }

        case AST_SENTENCIA_EXPR: {
            const NodoAST* expr = hijo_en(nodo, 0);
            if (!expr) return cadena_dup("");
            return generar_expresion(ctx, expr);
        }

        default: {
            char* temporal = nuevo_temporal(ctx);
            emitir_linea(ctx, "%s = <expr:%d>", temporal ? temporal : "t?", (int)nodo->tipo);
            return temporal;
        }
    }
}

static void generar_lista_elementos(ContextoGenerador* ctx, const NodoAST* lista)
{
    if (!lista) return;

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        generar_sentencia(ctx, lista->hijos[i]);
    }
}

static void generar_declaracion(ContextoGenerador* ctx, const NodoAST* nodo)
{
    const NodoAST* tipo = hijo_en(nodo, 0);
    const NodoAST* lista = hijo_en(nodo, 1);
    const char* nombre_tipo = (tipo && tipo->texto) ? tipo->texto : "auto";

    if (!lista) {
        emitir_linea(ctx, "declare <sin_declaradores> : %s", nombre_tipo);
        return;
    }

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        const NodoAST* declarador = lista->hijos[i];
        if (!declarador) continue;

        if (declarador->tipo == AST_IDENT) {
            emitir_linea(ctx, "declare %s : %s", declarador->texto ? declarador->texto : "<id>", nombre_tipo);
            continue;
        }

        if (declarador->tipo == AST_ASIGNACION) {
            const NodoAST* destino = hijo_en(declarador, 0);
            const NodoAST* valor = hijo_en(declarador, 1);
            char* nombre = generar_lvalue(ctx, destino);
            char* rhs = generar_expresion(ctx, valor);
            emitir_linea(ctx, "declare %s : %s", nombre ? nombre : "<id>", nombre_tipo);
            emitir_linea(ctx, "%s = %s", nombre ? nombre : "<id>", rhs ? rhs : "?");
            free(nombre);
            free(rhs);
            continue;
        }

        if (declarador->tipo == AST_DECLARADOR_ARREGLO) {
            const NodoAST* id = hijo_en(declarador, 0);
            const NodoAST* tam = hijo_en(declarador, 1);
            const NodoAST* init = hijo_en(declarador, 2);
            char* nombre = generar_lvalue(ctx, id);

            if (tam && tam->tipo != AST_VACIO) {
                char* valor_tam = generar_expresion(ctx, tam);
                emitir_linea(ctx,
                             "declare %s : %s[%s]",
                             nombre ? nombre : "<arreglo>",
                             nombre_tipo,
                             valor_tam ? valor_tam : "?");
                free(valor_tam);
            } else {
                emitir_linea(ctx, "declare %s : %s[]", nombre ? nombre : "<arreglo>", nombre_tipo);
            }

            if (init) {
                char* valor_init = generar_expresion(ctx, init);
                emitir_linea(ctx, "%s = %s", nombre ? nombre : "<arreglo>", valor_init ? valor_init : "?");
                free(valor_init);
            }

            free(nombre);
            continue;
        }

        emitir_linea(ctx, "declare <nodo:%d> : %s", (int)declarador->tipo, nombre_tipo);
    }
}

static void generar_funcion(ContextoGenerador* ctx, const NodoAST* nodo)
{
    const NodoAST* tipo = hijo_en(nodo, 0);
    const NodoAST* nombre = hijo_en(nodo, 1);
    const NodoAST* parametros = hijo_en(nodo, 2);
    const NodoAST* bloque = hijo_en(nodo, 3);
    const char* nombre_funcion = (nombre && nombre->texto) ? nombre->texto : "<anonima>";
    const char* tipo_retorno = (tipo && tipo->texto) ? tipo->texto : "void";

    sb_appendf(&ctx->salida, "func_begin %s -> %s\n", nombre_funcion, tipo_retorno);
    ctx->nivel_indentacion++;

    if (parametros && parametros->tipo == AST_LISTA_PARAMETROS) {
        for (size_t i = 0; i < parametros->cantidad_hijos; ++i) {
            const NodoAST* parametro = parametros->hijos[i];
            const NodoAST* tipo_param = hijo_en(parametro, 0);
            const NodoAST* id_param = hijo_en(parametro, 1);
            emitir_linea(ctx,
                         "param %s : %s",
                         (id_param && id_param->texto) ? id_param->texto : "<param>",
                         (tipo_param && tipo_param->texto) ? tipo_param->texto : "auto");
        }
        if (parametros->cantidad_hijos > 0) {
            emitir_linea_en_blanco(ctx);
        }
    }

    generar_sentencia(ctx, bloque);

    ctx->nivel_indentacion--;
    sb_appendf(&ctx->salida, "func_end %s\n\n", nombre_funcion);
}

static void generar_if(ContextoGenerador* ctx, const NodoAST* nodo)
{
    char* etiqueta_else = nueva_etiqueta(ctx);
    char* etiqueta_fin = nueva_etiqueta(ctx);
    char* condicion = generar_expresion(ctx, hijo_en(nodo, 0));
    const NodoAST* cuerpo_then = hijo_en(nodo, 1);
    const NodoAST* cuerpo_else = hijo_en(nodo, 2);

    emitir_linea(ctx, "if_false %s goto %s", condicion ? condicion : "?", cuerpo_else ? etiqueta_else : etiqueta_fin);
    generar_sentencia(ctx, cuerpo_then);

    if (cuerpo_else) {
        emitir_linea(ctx, "goto %s", etiqueta_fin ? etiqueta_fin : "L?");
        emitir_etiqueta(ctx, etiqueta_else);
        generar_sentencia(ctx, cuerpo_else);
    }

    emitir_etiqueta(ctx, etiqueta_fin);

    free(condicion);
    free(etiqueta_else);
    free(etiqueta_fin);
}

static void generar_while(ContextoGenerador* ctx, const NodoAST* nodo)
{
    char* etiqueta_cond = nueva_etiqueta(ctx);
    char* etiqueta_fin = nueva_etiqueta(ctx);

    emitir_etiqueta(ctx, etiqueta_cond);
    char* condicion = generar_expresion(ctx, hijo_en(nodo, 0));
    emitir_linea(ctx, "if_false %s goto %s", condicion ? condicion : "?", etiqueta_fin ? etiqueta_fin : "L?");

    pila_bucles_push(&ctx->pila_bucles, etiqueta_fin, etiqueta_cond);
    generar_sentencia(ctx, hijo_en(nodo, 1));
    pila_bucles_pop(&ctx->pila_bucles);

    emitir_linea(ctx, "goto %s", etiqueta_cond ? etiqueta_cond : "L?");
    emitir_etiqueta(ctx, etiqueta_fin);

    free(condicion);
    free(etiqueta_cond);
    free(etiqueta_fin);
}

static void generar_for(ContextoGenerador* ctx, const NodoAST* nodo)
{
    const NodoAST* init = hijo_en(nodo, 0);
    const NodoAST* cond = hijo_en(nodo, 1);
    const NodoAST* post = hijo_en(nodo, 2);
    const NodoAST* body = hijo_en(nodo, 3);

    char* etiqueta_cond = nueva_etiqueta(ctx);
    char* etiqueta_post = nueva_etiqueta(ctx);
    char* etiqueta_fin = nueva_etiqueta(ctx);

    if (init && init->tipo != AST_VACIO) {
        char* valor_init = generar_expresion(ctx, init);
        free(valor_init);
    }

    emitir_etiqueta(ctx, etiqueta_cond);

    if (cond && cond->tipo != AST_VACIO) {
        char* valor_cond = generar_expresion(ctx, cond);
        emitir_linea(ctx, "if_false %s goto %s", valor_cond ? valor_cond : "?", etiqueta_fin ? etiqueta_fin : "L?");
        free(valor_cond);
    }

    pila_bucles_push(&ctx->pila_bucles, etiqueta_fin, etiqueta_post);
    generar_sentencia(ctx, body);
    pila_bucles_pop(&ctx->pila_bucles);

    emitir_etiqueta(ctx, etiqueta_post);
    if (post && post->tipo != AST_VACIO) {
        char* valor_post = generar_expresion(ctx, post);
        free(valor_post);
    }
    emitir_linea(ctx, "goto %s", etiqueta_cond ? etiqueta_cond : "L?");
    emitir_etiqueta(ctx, etiqueta_fin);

    free(etiqueta_cond);
    free(etiqueta_post);
    free(etiqueta_fin);
}

static void generar_sentencia(ContextoGenerador* ctx, const NodoAST* nodo)
{
    if (!nodo) return;

    switch (nodo->tipo) {
        case AST_UNIDAD_TRADUCCION:
        case AST_LISTA_ELEMENTOS:
            generar_lista_elementos(ctx, nodo);
            break;

        case AST_FUNCION:
            generar_funcion(ctx, nodo);
            break;

        case AST_DECLARACION:
            generar_declaracion(ctx, nodo);
            break;

        case AST_BLOQUE:
            generar_lista_elementos(ctx, hijo_en(nodo, 0));
            break;

        case AST_SENTENCIA_EXPR: {
            char* valor = generar_expresion(ctx, hijo_en(nodo, 0));
            free(valor);
            break;
        }

        case AST_SENTENCIA_RETURN: {
            const NodoAST* expr = hijo_en(nodo, 0);
            if (expr && expr->tipo != AST_VACIO) {
                char* valor = generar_expresion(ctx, expr);
                emitir_linea(ctx, "return %s", valor ? valor : "");
                free(valor);
            } else {
                emitir_linea(ctx, "return");
            }
            break;
        }

        case AST_SENTENCIA_IF:
            generar_if(ctx, nodo);
            break;

        case AST_SENTENCIA_WHILE:
            generar_while(ctx, nodo);
            break;

        case AST_SENTENCIA_FOR:
            generar_for(ctx, nodo);
            break;

        case AST_SENTENCIA_BREAK: {
            const char* etiqueta_break = pila_bucles_break_actual(&ctx->pila_bucles);
            if (etiqueta_break && etiqueta_break[0] != '\0') {
                emitir_linea(ctx, "goto %s", etiqueta_break);
            } else {
                emitir_linea(ctx, "; break sin bucle activo");
            }
            break;
        }

        case AST_SENTENCIA_CONTINUE: {
            const char* etiqueta_continue = pila_bucles_continue_actual(&ctx->pila_bucles);
            if (etiqueta_continue && etiqueta_continue[0] != '\0') {
                emitir_linea(ctx, "goto %s", etiqueta_continue);
            } else {
                emitir_linea(ctx, "; continue sin bucle activo");
            }
            break;
        }

        default: {
            char* valor = generar_expresion(ctx, nodo);
            free(valor);
            break;
        }
    }
}

char* generar_codigo_intermedio(const NodoAST* raiz)
{
    ContextoGenerador ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.siguiente_temporal = 1;
    ctx.siguiente_etiqueta = 1;

    if (!raiz) {
        return cadena_dup("; Sin AST disponible para generar código intermedio\n");
    }

    sb_append(&ctx.salida,
              "; ===============================================\n"
              "; CODIGO INTERMEDIO (TRES DIRECCIONES / TAC)\n"
              "; Temporales: t1, t2, t3, ...\n"
              "; Etiquetas : L1, L2, L3, ...\n"
              "; ===============================================\n\n");

    generar_sentencia(&ctx, raiz);
    sb_recortar_saltos_finales(&ctx.salida);

    if (ctx.salida.longitud == 0) {
        sb_append(&ctx.salida, "; No se genero salida de codigo intermedio\n");
    } else {
        sb_append(&ctx.salida, "\n");
    }

    if (ctx.salida.datos == NULL) {
        ctx.salida.datos = cadena_dup("; No se pudo reservar memoria para el código intermedio\n");
    }

    pila_bucles_liberar(&ctx.pila_bucles);
    return ctx.salida.datos;
}
