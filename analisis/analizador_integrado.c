#include "analizador_integrado.h"

#include "sintactico/analizador_sintactico.h"
#include "semantico/analizador_semantico.h"
#include "intermedio/generador_codigo_intermedio.h"
#include "analisis/reporte_tabla_simbolos.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

typedef struct StrBuilder {
    char* datos;
    size_t longitud;
    size_t capacidad;
} StrBuilder;

static int sb_reservar(StrBuilder* sb, size_t extra)
{
    size_t requerido = sb->longitud + extra + 1;
    if (requerido <= sb->capacidad) return 1;

    size_t nueva = (sb->capacidad == 0) ? 256 : sb->capacidad * 2;
    while (nueva < requerido) nueva *= 2;

    char* p = (char*)realloc(sb->datos, nueva);
    if (!p) return 0;

    sb->datos = p;
    sb->capacidad = nueva;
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

static int sb_appendf(StrBuilder* sb, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    va_list copia;
    va_copy(copia, args);

    int n = vsnprintf(NULL, 0, fmt, copia);
    va_end(copia);

    if (n < 0) {
        va_end(args);
        return 0;
    }

    if (!sb_reservar(sb, (size_t)n)) {
        va_end(args);
        return 0;
    }

    vsnprintf(sb->datos + sb->longitud, sb->capacidad - sb->longitud, fmt, args);
    va_end(args);

    sb->longitud += (size_t)n;
    return 1;
}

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

static void ast_a_texto_rec(const NodoAST* n, int nivel, StrBuilder* sb)
{
    if (!n || !sb) return;

    for (int i = 0; i < nivel; i++) {
        sb_append(sb, "  ");
    }

    sb_appendf(sb, "- %s", nombre_tipo(n->tipo));
    if (n->texto && n->texto[0] != '\0') {
        sb_appendf(sb, "  [%s]", n->texto);
    }

    sb_appendf(sb, "  (%d:%d-%d:%d)\n",
               n->ubicacion.linea_inicio,
               n->ubicacion.columna_inicio,
               n->ubicacion.linea_fin,
               n->ubicacion.columna_fin);

    for (size_t i = 0; i < n->cantidad_hijos; i++) {
        ast_a_texto_rec(n->hijos[i], nivel + 1, sb);
    }
}

static char* ast_a_texto(const NodoAST* raiz)
{
    StrBuilder sb;
    memset(&sb, 0, sizeof(sb));

    if (!raiz) {
        sb_append(&sb, "(Sin AST disponible)\n");
        return sb.datos;
    }

    ast_a_texto_rec(raiz, 0, &sb);
    return sb.datos;
}

int analizar_texto_semantico_integrado(const char* nombre_fuente,
                                       const char* texto,
                                       ResultadoSemanticoIntegrado* out)
{
    if (!texto || !out) return 2;

    memset(out, 0, sizeof(*out));

    contexto_inicializar(&out->parseo, nombre_fuente ? nombre_fuente : "(memoria)");
    out->sintaxis_ejecutada = 1;
    out->codigo_sintaxis = analizar_texto_c(texto, &out->parseo);

    if (out->parseo.raiz) {
        out->ast_texto = ast_a_texto(out->parseo.raiz);
    } else {
        out->ast_texto = cadena_dup("(Sin AST disponible)\n");
    }

    if (out->codigo_sintaxis != 0 || out->parseo.errores.cantidad > 0) {
        out->tabla_simbolos_texto = cadena_dup(
            "La tabla de símbolos no se generó porque existen errores sintácticos o la fase de parseo no terminó correctamente.\n"
        );
        out->codigo_intermedio_texto = cadena_dup(
            "El código intermedio no se generó porque existen errores sintácticos o la fase de parseo no terminó correctamente.\n"
        );
        return 0;
    }

    out->tabla_simbolos_texto = reporte_tabla_simbolos_generar_desde_ast(out->parseo.raiz);
    out->codigo_intermedio_texto = generar_codigo_intermedio(out->parseo.raiz);

    contexto_sem_inicializar(&out->semantico, nombre_fuente ? nombre_fuente : "(memoria)");
    out->semantica_ejecutada = 1;
    out->codigo_semantica = analizar_semantica(out->parseo.raiz, &out->semantico);

    return 0;
}

void resultado_semantico_integrado_liberar(ResultadoSemanticoIntegrado* r)
{
    if (!r) return;

    free(r->ast_texto);
    r->ast_texto = NULL;

    free(r->tabla_simbolos_texto);
    r->tabla_simbolos_texto = NULL;

    free(r->codigo_intermedio_texto);
    r->codigo_intermedio_texto = NULL;

    if (r->semantica_ejecutada) {
        contexto_sem_liberar(&r->semantico);
        r->semantica_ejecutada = 0;
    }

    if (r->sintaxis_ejecutada) {
        contexto_liberar(&r->parseo);
        r->sintaxis_ejecutada = 0;
    }
}
