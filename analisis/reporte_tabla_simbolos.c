#include "reporte_tabla_simbolos.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sintactico/ast.h"

#define ANCHO_NOMBRE 20
#define ANCHO_CLASE 14
#define ANCHO_TIPO 14
#define ANCHO_INFO 34
#define ANCHO_LINEA 8

#define STR_VACIO_SAFE(s) ((s) ? (s) : "")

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
    size_t n = texto ? strlen(texto) : 0;
    if (!sb_reservar(sb, n)) return 0;

    if (n > 0) {
        memcpy(sb->datos + sb->longitud, texto, n);
        sb->longitud += n;
    }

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

static const char* tipo_texto_desde_nodo(const NodoAST* nodo_tipo)
{
    if (!nodo_tipo || nodo_tipo->tipo != AST_TIPO || !nodo_tipo->texto || nodo_tipo->texto[0] == '\0') {
        return "(desconocido)";
    }
    return nodo_tipo->texto;
}

static char* truncar_columna(const char* texto, size_t ancho)
{
    size_t max_visible = (ancho > 1) ? ancho - 1 : ancho;
    const char* base = texto ? texto : "";
    size_t n = strlen(base);

    char* out = (char*)calloc(ancho + 1, sizeof(char));
    if (!out) return NULL;

    if (ancho == 0) return out;

    if (n <= max_visible) {
        memcpy(out, base, n);
        return out;
    }

    if (ancho <= 4) {
        memcpy(out, base, max_visible);
        return out;
    }

    memcpy(out, base, ancho - 4);
    memcpy(out + (ancho - 4), "...", 3);
    return out;
}

static void reporte_append_linea_tabla(StrBuilder* sb,
                                       const char* nombre,
                                       const char* clase,
                                       const char* tipo,
                                       const char* info,
                                       const char* linea,
                                       const char* estado)
{
    char* n1 = truncar_columna(nombre, ANCHO_NOMBRE);
    char* n2 = truncar_columna(clase, ANCHO_CLASE);
    char* n3 = truncar_columna(tipo, ANCHO_TIPO);
    char* n4 = truncar_columna(info, ANCHO_INFO);
    char* n5 = truncar_columna(linea, ANCHO_LINEA);

    sb_appendf(sb,
               "%-20s %-14s %-14s %-34s %-8s %s\n",
               STR_VACIO_SAFE(n1),
               STR_VACIO_SAFE(n2),
               STR_VACIO_SAFE(n3),
               STR_VACIO_SAFE(n4),
               STR_VACIO_SAFE(n5),
               estado ? estado : "—");

    free(n1);
    free(n2);
    free(n3);
    free(n4);
    free(n5);
}

static void reporte_append_encabezado_ambito(StrBuilder* sb, const char* ambito)
{
    sb_appendf(sb, "Ámbito: %s\n", ambito ? ambito : "(sin nombre)");
    sb_append(sb, "--------------------------------------------------------------------------------------------------------------\n");
    sb_append(sb, "Nombre               Clase          Tipo           Información                        Línea    Estado\n");
    sb_append(sb, "--------------------------------------------------------------------------------------------------------------\n");
}

static int lista_tiene_elementos(const NodoAST* lista)
{
    return lista && lista->tipo == AST_LISTA_ELEMENTOS && lista->cantidad_hijos > 0;
}

static char* expresion_a_resumen(const NodoAST* expr)
{
    if (!expr) {
        char* vacio = (char*)calloc(1, 1);
        return vacio;
    }

    switch (expr->tipo) {
        case AST_LITERAL_INT:
        case AST_LITERAL_FLOAT:
        case AST_LITERAL_CHAR:
        case AST_IDENT:
            return cadena_dup(expr->texto ? expr->texto : "");

        case AST_LITERAL_STRING: {
            const char* txt = expr->texto ? expr->texto : "";
            size_t n = strlen(txt);
            char* out = (char*)calloc(n + 3, sizeof(char));
            if (!out) return NULL;
            out[0] = '"';
            memcpy(out + 1, txt, n);
            out[n + 1] = '"';
            return out;
        }

        case AST_UNARIO:
        case AST_BINARIO:
        case AST_ASIGNACION:
        case AST_LLamada:
        case AST_SUBINDICE:
            return cadena_dup("(expresión)");

        case AST_VACIO:
            return cadena_dup("");

        default:
            return cadena_dup(expr->texto && expr->texto[0] ? expr->texto : "(expresión)");
    }
}

static char* parametros_funcion_a_texto(const NodoAST* params)
{
    if (!params || params->tipo != AST_LISTA_PARAMETROS || params->cantidad_hijos == 0) {
        return cadena_dup("(sin parámetros)");
    }

    StrBuilder sb = {0};
    for (size_t i = 0; i < params->cantidad_hijos; ++i) {
        const NodoAST* p = params->hijos[i];
        if (!p || p->tipo != AST_PARAMETRO) continue;

        const NodoAST* t = (p->cantidad_hijos >= 1) ? p->hijos[0] : NULL;
        const NodoAST* id = (p->cantidad_hijos >= 2) ? p->hijos[1] : NULL;
        if (sb.longitud > 0) sb_append(&sb, ", ");
        sb_appendf(&sb,
                   "%s %s",
                   tipo_texto_desde_nodo(t),
                   (id && id->tipo == AST_IDENT && id->texto) ? id->texto : "(sin nombre)");
    }

    if (!sb.datos) return cadena_dup("(sin parámetros)");
    return sb.datos;
}

static void agregar_fila_funcion(StrBuilder* sb,
                                 const NodoAST* fn,
                                 const char* nombre_funcion,
                                 const char* tipo_retorno,
                                 const char* info_extra,
                                 const char* estado)
{
    char linea[32];
    if (fn && fn->ubicacion.linea_inicio > 0) {
        snprintf(linea, sizeof(linea), "%d", fn->ubicacion.linea_inicio);
    } else {
        snprintf(linea, sizeof(linea), "—");
    }

    reporte_append_linea_tabla(sb,
                               nombre_funcion,
                               "Función",
                               tipo_retorno,
                               info_extra,
                               linea,
                               estado);
}

static void agregar_declaraciones_de_lista(StrBuilder* sb,
                                           const NodoAST* lista_decl,
                                           const char* tipo_base,
                                           const char* clase_override)
{
    if (!lista_tiene_elementos(lista_decl)) return;

    for (size_t i = 0; i < lista_decl->cantidad_hijos; ++i) {
        const NodoAST* d = lista_decl->hijos[i];
        const NodoAST* id = NULL;
        const NodoAST* init = NULL;
        const char* tipo_final = tipo_base;
        const char* clase = clase_override ? clase_override : "Variable";
        char* info_dinamica = NULL;
        const char* info = "—";
        const char* estado = "declarada";
        char linea[32];

        if (!d) continue;

        if (d->tipo == AST_IDENT) {
            id = d;
        } else if (d->tipo == AST_ASIGNACION) {
            id = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
            init = (d->cantidad_hijos >= 2) ? d->hijos[1] : NULL;
        } else if (d->tipo == AST_DECLARADOR_ARREGLO) {
            id = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
            init = (d->cantidad_hijos >= 3) ? d->hijos[2] : NULL;
            tipo_final = "char[]";
            info = "arreglo de char";
            estado = init ? "inicializada" : "declarada";
        } else if (d->tipo == AST_PARAMETRO) {
            const NodoAST* t = (d->cantidad_hijos >= 1) ? d->hijos[0] : NULL;
            id = (d->cantidad_hijos >= 2) ? d->hijos[1] : NULL;
            tipo_final = tipo_texto_desde_nodo(t);
            clase = "Parámetro";
            info = "parámetro formal";
            estado = "disponible";
        }

        if (!id || id->tipo != AST_IDENT) continue;

        if (id->ubicacion.linea_inicio > 0) {
            snprintf(linea, sizeof(linea), "%d", id->ubicacion.linea_inicio);
        } else {
            snprintf(linea, sizeof(linea), "—");
        }

        if (init && init->tipo != AST_VACIO) {
            char* resumen_init = expresion_a_resumen(init);
            if (resumen_init && resumen_init[0] != '\0') {
                size_t n = strlen(resumen_init) + 16;
                info_dinamica = (char*)calloc(n, sizeof(char));
                if (info_dinamica) {
                    snprintf(info_dinamica, n, "valor inicial: %s", resumen_init);
                    info = info_dinamica;
                }
            }
            free(resumen_init);
            estado = "inicializada";
        }

        reporte_append_linea_tabla(sb,
                                   id->texto ? id->texto : "(sin nombre)",
                                   clase,
                                   tipo_final,
                                   info,
                                   linea,
                                   estado);
        free(info_dinamica);
    }
}

static int bloque_tiene_declaraciones_directas(const NodoAST* bloque)
{
    const NodoAST* lista = NULL;
    if (!bloque || bloque->tipo != AST_BLOQUE) return 0;

    lista = (bloque->cantidad_hijos >= 1) ? bloque->hijos[0] : NULL;
    if (!lista_tiene_elementos(lista)) return 0;

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        const NodoAST* item = lista->hijos[i];
        if (item && item->tipo == AST_DECLARACION) return 1;
    }
    return 0;
}

static void recolectar_bloques_anidados(StrBuilder* sb,
                                        const NodoAST* nodo,
                                        const char* nombre_funcion,
                                        int* contador_bloques);

static void agregar_ambito_bloque(StrBuilder* sb,
                                  const NodoAST* bloque,
                                  const char* nombre_ambito,
                                  int* contador_bloques)
{
    const NodoAST* lista = NULL;
    int se_imprimio_encabezado = 0;

    if (!bloque || bloque->tipo != AST_BLOQUE) return;

    lista = (bloque->cantidad_hijos >= 1) ? bloque->hijos[0] : NULL;
    if (!lista_tiene_elementos(lista)) return;

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        const NodoAST* item = lista->hijos[i];
        if (!item) continue;

        if (item->tipo == AST_DECLARACION) {
            const NodoAST* tipo = (item->cantidad_hijos >= 1) ? item->hijos[0] : NULL;
            const NodoAST* declaradores = (item->cantidad_hijos >= 2) ? item->hijos[1] : NULL;
            if (!se_imprimio_encabezado) {
                reporte_append_encabezado_ambito(sb, nombre_ambito);
                se_imprimio_encabezado = 1;
            }
            agregar_declaraciones_de_lista(sb, declaradores, tipo_texto_desde_nodo(tipo), NULL);
        }
    }

    if (se_imprimio_encabezado) sb_append(sb, "\n");

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        recolectar_bloques_anidados(sb, lista->hijos[i], nombre_ambito, contador_bloques);
    }
}

static void recolectar_bloques_anidados(StrBuilder* sb,
                                        const NodoAST* nodo,
                                        const char* nombre_funcion,
                                        int* contador_bloques)
{
    if (!nodo) return;

    if (nodo->tipo == AST_BLOQUE) {
        char nombre_ambito[256];
        int indice = (*contador_bloques)++;
        snprintf(nombre_ambito, sizeof(nombre_ambito), "%s::bloque_%d", nombre_funcion ? nombre_funcion : "funcion", indice);
        if (bloque_tiene_declaraciones_directas(nodo)) {
            agregar_ambito_bloque(sb, nodo, nombre_ambito, contador_bloques);
        } else {
            const NodoAST* lista = (nodo->cantidad_hijos >= 1) ? nodo->hijos[0] : NULL;
            if (lista_tiene_elementos(lista)) {
                for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
                    recolectar_bloques_anidados(sb, lista->hijos[i], nombre_funcion, contador_bloques);
                }
            }
        }
        return;
    }

    for (size_t i = 0; i < nodo->cantidad_hijos; ++i) {
        recolectar_bloques_anidados(sb, nodo->hijos[i], nombre_funcion, contador_bloques);
    }
}

static void agregar_ambitos_de_funcion(StrBuilder* sb, const NodoAST* fn)
{
    const NodoAST* nodo_id = NULL;
    const NodoAST* params = NULL;
    const NodoAST* cuerpo = NULL;
    const NodoAST* lista_cuerpo = NULL;
    int se_imprimio_encabezado = 0;
    int contador_bloques = 1;
    char* parametros_texto = NULL;

    if (!fn || fn->tipo != AST_FUNCION) return;

    nodo_id = (fn->cantidad_hijos >= 2) ? fn->hijos[1] : NULL;
    params = (fn->cantidad_hijos >= 3) ? fn->hijos[2] : NULL;
    cuerpo = (fn->cantidad_hijos >= 4) ? fn->hijos[3] : NULL;

    if (!nodo_id || nodo_id->tipo != AST_IDENT || !cuerpo || cuerpo->tipo != AST_BLOQUE) return;

    parametros_texto = parametros_funcion_a_texto(params);
    reporte_append_encabezado_ambito(sb, nodo_id->texto);
    se_imprimio_encabezado = 1;

    if (params && params->tipo == AST_LISTA_PARAMETROS) {
        agregar_declaraciones_de_lista(sb, params, NULL, "Parámetro");
    }

    lista_cuerpo = (cuerpo->cantidad_hijos >= 1) ? cuerpo->hijos[0] : NULL;
    if (lista_tiene_elementos(lista_cuerpo)) {
        for (size_t i = 0; i < lista_cuerpo->cantidad_hijos; ++i) {
            const NodoAST* item = lista_cuerpo->hijos[i];
            if (!item) continue;

            if (item->tipo == AST_DECLARACION) {
                const NodoAST* tipo = (item->cantidad_hijos >= 1) ? item->hijos[0] : NULL;
                const NodoAST* declaradores = (item->cantidad_hijos >= 2) ? item->hijos[1] : NULL;
                agregar_declaraciones_de_lista(sb, declaradores, tipo_texto_desde_nodo(tipo), NULL);
            }
        }

        if (se_imprimio_encabezado) sb_append(sb, "\n");

        for (size_t i = 0; i < lista_cuerpo->cantidad_hijos; ++i) {
            const NodoAST* item = lista_cuerpo->hijos[i];
            if (!item || item->tipo == AST_DECLARACION) continue;
            recolectar_bloques_anidados(sb, item, nodo_id->texto, &contador_bloques);
        }
    } else if (parametros_texto) {
        sb_append(sb, "\n");
    }

    free(parametros_texto);
}

char* reporte_tabla_simbolos_generar_desde_ast(const NodoAST* raiz)
{
    StrBuilder sb = {0};
    const NodoAST* lista = NULL;
    int hay_globales = 0;

    sb_append(&sb, "Tabla de símbolos\n");
    sb_append(&sb, "============================================================\n\n");

    if (!raiz || raiz->tipo != AST_UNIDAD_TRADUCCION) {
        sb_append(&sb, "No hay información suficiente para construir la tabla de símbolos.\n");
        return sb.datos;
    }

    lista = (raiz->cantidad_hijos >= 1) ? raiz->hijos[0] : NULL;
    if (!lista_tiene_elementos(lista)) {
        sb_append(&sb, "No hay símbolos disponibles.\n");
        return sb.datos;
    }

    reporte_append_encabezado_ambito(&sb, "Global");
    reporte_append_linea_tabla(&sb,
                               "printf",
                               "Función",
                               "int",
                               "params: char, ...",
                               "nativa",
                               "predefinida");
    hay_globales = 1;

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        const NodoAST* item = lista->hijos[i];
        if (!item) continue;

        if (item->tipo == AST_FUNCION) {
            const NodoAST* tipo = (item->cantidad_hijos >= 1) ? item->hijos[0] : NULL;
            const NodoAST* id = (item->cantidad_hijos >= 2) ? item->hijos[1] : NULL;
            const NodoAST* params = (item->cantidad_hijos >= 3) ? item->hijos[2] : NULL;
            char* params_txt = parametros_funcion_a_texto(params);
            char* info = NULL;
            size_t n = strlen(params_txt ? params_txt : "") + 9;
            info = (char*)calloc(n, sizeof(char));
            if (info) {
                snprintf(info, n, "params: %s", params_txt ? params_txt : "(sin parámetros)");
            }
            agregar_fila_funcion(&sb,
                                 item,
                                 (id && id->tipo == AST_IDENT && id->texto) ? id->texto : "(sin nombre)",
                                 tipo_texto_desde_nodo(tipo),
                                 info ? info : "params: (sin parámetros)",
                                 "definida");
            free(params_txt);
            free(info);
        } else if (item->tipo == AST_DECLARACION) {
            const NodoAST* tipo = (item->cantidad_hijos >= 1) ? item->hijos[0] : NULL;
            const NodoAST* declaradores = (item->cantidad_hijos >= 2) ? item->hijos[1] : NULL;
            agregar_declaraciones_de_lista(&sb, declaradores, tipo_texto_desde_nodo(tipo), NULL);
        }
    }

    if (!hay_globales) {
        sb_append(&sb, "(vacío)\n");
    }
    sb_append(&sb, "\n");

    for (size_t i = 0; i < lista->cantidad_hijos; ++i) {
        const NodoAST* item = lista->hijos[i];
        if (item && item->tipo == AST_FUNCION) {
            agregar_ambitos_de_funcion(&sb, item);
        }
    }

    return sb.datos ? sb.datos : cadena_dup("");
}
