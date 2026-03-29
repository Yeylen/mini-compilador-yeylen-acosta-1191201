#include "ui_traductor.h"
#include "ui_editor_codigo.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum DireccionTraduccion {
    DIRECCION_C_A_PYTHON = 0,
    DIRECCION_PYTHON_A_C = 1
} DireccionTraduccion;

struct UiTraductor {
    GtkWidget* raiz;
    GtkWidget* textview_c;
    GtkWidget* textview_python;
    UiEditorCodigo* editor_c;
    UiEditorCodigo* editor_python;
    gboolean sincronizando;
};

static char* trim_dup(const char* s)
{
    char* copia = g_strdup(s ? s : "");
    g_strstrip(copia);
    return copia;
}

static void append_indent(GString* out, int indent)
{
    for (int i = 0; i < indent; ++i) {
        g_string_append(out, "    ");
    }
}

static gboolean es_cadena_literal(const char* s)
{
    if (!s) return FALSE;
    char* t = trim_dup(s);
    size_t n = strlen(t);
    gboolean ok = (n >= 2) && ((t[0] == '"' && t[n - 1] == '"') || (t[0] == '\'' && t[n - 1] == '\''));
    g_free(t);
    return ok;
}


static char* quitar_saltos_finales(const char* texto)
{
    GString* limpio = g_string_new(texto ? texto : "");
    while (limpio->len > 0 && limpio->str[limpio->len - 1] == '\n') {
        g_string_truncate(limpio, limpio->len - 1);
    }
    return g_string_free(limpio, FALSE);
}

static gboolean solo_digitos_o_simbolos_numericos(const char* s)
{
    if (!s || !*s) return FALSE;
    for (const char* p = s; *p; ++p) {
        if (isspace((unsigned char)*p)) continue;
        if (isdigit((unsigned char)*p)) continue;
        if (strchr("+-*/%().", *p)) continue;
        return FALSE;
    }
    return TRUE;
}

static char* replace_all(const char* src, const char* from, const char* to)
{
    if (!src || !from || !*from) return g_strdup(src ? src : "");

    size_t from_len = strlen(from);
    GString* out = g_string_new("");
    const char* p = src;

    while (*p) {
        const char* pos = strstr(p, from);
        if (!pos) {
            g_string_append(out, p);
            break;
        }
        g_string_append_len(out, p, (gssize)(pos - p));
        g_string_append(out, to ? to : "");
        p = pos + from_len;
    }

    return g_string_free(out, FALSE);
}

static GPtrArray* split_top_level(const char* s, char delimiter)
{
    GPtrArray* partes = g_ptr_array_new_with_free_func(g_free);
    GString* actual = g_string_new("");
    int prof_par = 0, prof_cor = 0, prof_llave = 0;
    char quote = '\0';
    gboolean escape = FALSE;

    for (const char* p = s ? s : ""; *p; ++p) {
        char c = *p;

        if (quote) {
            g_string_append_c(actual, c);
            if (escape) {
                escape = FALSE;
            } else if (c == '\\') {
                escape = TRUE;
            } else if (c == quote) {
                quote = '\0';
            }
            continue;
        }

        if (c == '"' || c == '\'') {
            quote = c;
            g_string_append_c(actual, c);
            continue;
        }

        if (c == '(') prof_par++;
        else if (c == ')') prof_par--;
        else if (c == '[') prof_cor++;
        else if (c == ']') prof_cor--;
        else if (c == '{') prof_llave++;
        else if (c == '}') prof_llave--;

        if (c == delimiter && prof_par == 0 && prof_cor == 0 && prof_llave == 0) {
            char* t = trim_dup(actual->str);
            g_ptr_array_add(partes, t);
            g_string_truncate(actual, 0);
            continue;
        }

        g_string_append_c(actual, c);
    }

    char* ultimo = trim_dup(actual->str);
    g_ptr_array_add(partes, ultimo);
    g_string_free(actual, TRUE);
    return partes;
}

static char* normalizar_condicion_c_a_python(const char* cond)
{
    GString* out = g_string_new("");
    const char* s = cond ? cond : "";

    for (size_t i = 0; s[i]; ++i) {
        if (s[i] == '&' && s[i + 1] == '&') {
            g_string_append(out, " and ");
            ++i;
            continue;
        }
        if (s[i] == '|' && s[i + 1] == '|') {
            g_string_append(out, " or ");
            ++i;
            continue;
        }
        if (s[i] == '!' && s[i + 1] != '=') {
            g_string_append(out, "not ");
            continue;
        }
        g_string_append_c(out, s[i]);
    }

    char* a = replace_all(out->str, "true", "True");
    char* b = replace_all(a, "false", "False");
    g_free(a);
    g_string_free(out, TRUE);
    return b;
}

static char* normalizar_condicion_python_a_c(const char* cond)
{
    char* a = replace_all(cond ? cond : "", " and ", " && ");
    char* b = replace_all(a, " or ", " || ");
    char* c = replace_all(b, "True", "1");
    char* d = replace_all(c, "False", "0");
    g_free(a);
    g_free(b);
    g_free(c);

    GString* out = g_string_new("");
    const char* s = d;
    for (size_t i = 0; s[i]; ++i) {
        if (g_str_has_prefix(&s[i], "not ")) {
            g_string_append_c(out, '!');
            i += 3;
            continue;
        }
        g_string_append_c(out, s[i]);
    }
    g_free(d);
    return g_string_free(out, FALSE);
}

static char* nombre_variable_desde_argumento_c(const char* arg)
{
    char* t = trim_dup(arg);
    while (*t == '&' || *t == '*') memmove(t, t + 1, strlen(t));

    char* cor = strchr(t, '[');
    if (cor) *cor = '\0';

    char* ultimo_espacio = strrchr(t, ' ');
    char* base = ultimo_espacio ? ultimo_espacio + 1 : t;
    while (*base == '*') ++base;

    char* res = g_strdup(base);
    g_free(t);
    return res;
}

static char* traducir_printf_c_a_python(const char* linea)
{
    const char* ini = strchr(linea, '(');
    const char* fin = strrchr(linea, ')');
    if (!ini || !fin || fin <= ini) return g_strdup("# printf no reconocido");

    char* dentro = g_strndup(ini + 1, (gsize)(fin - ini - 1));
    GPtrArray* args = split_top_level(dentro, ',');
    g_free(dentro);

    if (args->len == 0) {
        g_ptr_array_free(args, TRUE);
        return g_strdup("print()");
    }

    char* formato = (char*)g_ptr_array_index(args, 0);
    if (!es_cadena_literal(formato)) {
        char* expr = trim_dup(formato);
        char* res = g_strdup_printf("print(%s)", expr);
        g_free(expr);
        g_ptr_array_free(args, TRUE);
        return res;
    }

    char* fmt = g_strdup(formato);
    size_t len = strlen(fmt);
    if (len >= 2) {
        memmove(fmt, fmt + 1, len - 2);
        fmt[len - 2] = '\0';
    }

    gboolean tiene_nl = FALSE;
    size_t fmt_len = strlen(fmt);
    if (fmt_len >= 2 && strcmp(fmt + fmt_len - 2, "\\n") == 0) {
        tiene_nl = TRUE;
        fmt[fmt_len - 2] = '\0';
    }

    GString* plantilla = g_string_new("");
    guint idx_arg = 1;
    for (size_t i = 0; fmt[i]; ++i) {
        if (fmt[i] == '%' && fmt[i + 1]) {
            char spec = fmt[i + 1];
            if (strchr("dfiscg", spec) && idx_arg < args->len) {
                char* expr = (char*)g_ptr_array_index(args, idx_arg++);
                g_string_append_printf(plantilla, "{%s}", expr);
                ++i;
                continue;
            }
        }
        g_string_append_c(plantilla, fmt[i]);
    }

    char* res = NULL;
    if (idx_arg > 1) {
        if (tiene_nl) {
            res = g_strdup_printf("print(f\"%s\")", plantilla->str);
        } else {
            res = g_strdup_printf("print(f\"%s\", end=\"\")", plantilla->str);
        }
    } else {
        if (tiene_nl) {
            res = g_strdup_printf("print(\"%s\")", plantilla->str);
        } else {
            res = g_strdup_printf("print(\"%s\", end=\"\")", plantilla->str);
        }
    }

    g_free(fmt);
    g_string_free(plantilla, TRUE);
    g_ptr_array_free(args, TRUE);
    return res;
}

static char* traducir_scanf_c_a_python(const char* linea)
{
    const char* ini = strchr(linea, '(');
    const char* fin = strrchr(linea, ')');
    if (!ini || !fin || fin <= ini) return g_strdup("# scanf no reconocido");

    char* dentro = g_strndup(ini + 1, (gsize)(fin - ini - 1));
    GPtrArray* args = split_top_level(dentro, ',');
    g_free(dentro);

    if (args->len < 2) {
        g_ptr_array_free(args, TRUE);
        return g_strdup("# scanf incompleto");
    }

    char* formato = (char*)g_ptr_array_index(args, 0);
    if (!es_cadena_literal(formato)) {
        g_ptr_array_free(args, TRUE);
        return g_strdup("# scanf con formato no soportado");
    }

    char* fmt = g_strdup(formato);
    size_t len = strlen(fmt);
    if (len >= 2) {
        memmove(fmt, fmt + 1, len - 2);
        fmt[len - 2] = '\0';
    }

    GPtrArray* specs = g_ptr_array_new_with_free_func(g_free);
    for (size_t i = 0; fmt[i]; ++i) {
        if (fmt[i] == '%' && fmt[i + 1]) {
            char spec[2] = { fmt[i + 1], '\0' };
            g_ptr_array_add(specs, g_strdup(spec));
            ++i;
        }
    }

    GString* out = g_string_new("");
    if (specs->len == 1 && args->len >= 2) {
        char* spec = (char*)g_ptr_array_index(specs, 0);
        char* var = nombre_variable_desde_argumento_c((char*)g_ptr_array_index(args, 1));
        if (spec[0] == 'd' || spec[0] == 'i') {
            g_string_append_printf(out, "%s = int(input())", var);
        } else if (spec[0] == 'f' || spec[0] == 'g') {
            g_string_append_printf(out, "%s = float(input())", var);
        } else if (spec[0] == 's' || spec[0] == 'c') {
            g_string_append_printf(out, "%s = input()", var);
        } else {
            g_string_append_printf(out, "# Revisar scanf de %s", var);
        }
        g_free(var);
    } else {
        gboolean todos_int = TRUE;
        gboolean todos_float = TRUE;
        GString* vars = g_string_new("");
        for (guint i = 0; i < specs->len && i + 1 < args->len; ++i) {
            char* spec = (char*)g_ptr_array_index(specs, i);
            char* var = nombre_variable_desde_argumento_c((char*)g_ptr_array_index(args, i + 1));
            if (i > 0) g_string_append(vars, ", ");
            g_string_append(vars, var);
            if (!(spec[0] == 'd' || spec[0] == 'i')) todos_int = FALSE;
            if (!(spec[0] == 'f' || spec[0] == 'g')) todos_float = FALSE;
            g_free(var);
        }

        if (todos_int) {
            g_string_append_printf(out, "%s = map(int, input().split())", vars->str);
        } else if (todos_float) {
            g_string_append_printf(out, "%s = map(float, input().split())", vars->str);
        } else {
            g_string_append(out, "# Revisar scanf múltiple");
        }
        g_string_free(vars, TRUE);
    }

    g_free(fmt);
    g_ptr_array_free(specs, TRUE);
    g_ptr_array_free(args, TRUE);
    return g_string_free(out, FALSE);
}

static char* traducir_for_c_a_python(const char* linea)
{
    const char* ini = strchr(linea, '(');
    const char* fin = strrchr(linea, ')');
    if (!ini || !fin || fin <= ini) return g_strdup("# Revisar for de C");

    char* dentro = g_strndup(ini + 1, (gsize)(fin - ini - 1));
    GPtrArray* partes = split_top_level(dentro, ';');
    g_free(dentro);

    if (partes->len != 3) {
        g_ptr_array_free(partes, TRUE);
        return g_strdup("# Revisar for de C");
    }

    char* init = trim_dup((char*)g_ptr_array_index(partes, 0));
    char* cond = trim_dup((char*)g_ptr_array_index(partes, 1));
    char* step = trim_dup((char*)g_ptr_array_index(partes, 2));

    char* eq = strchr(init, '=');
    if (!eq) {
        g_free(init); g_free(cond); g_free(step); g_ptr_array_free(partes, TRUE);
        return g_strdup("# Revisar for de C");
    }

    *eq = '\0';
    char* izquierda = trim_dup(init);
    char* inicio = trim_dup(eq + 1);
    char* espacio = strrchr(izquierda, ' ');
    char* var = g_strdup(espacio ? espacio + 1 : izquierda);

    const char* op = NULL;
    if (strstr(cond, "<=")) op = "<=";
    else if (strstr(cond, ">=")) op = ">=";
    else if (strstr(cond, "<")) op = "<";
    else if (strstr(cond, ">")) op = ">";

    if (!op) {
        g_free(init); g_free(cond); g_free(step); g_free(izquierda); g_free(inicio); g_free(var); g_ptr_array_free(partes, TRUE);
        return g_strdup("# Revisar for de C");
    }

    char* posop = strstr(cond, op);
    *posop = '\0';
    char* derecha = trim_dup(posop + strlen(op));
    char* stop = NULL;
    int paso = 1;

    if (strstr(step, "--") || strstr(step, "-=")) paso = -1;
    if (strstr(step, "+=")) {
        char* pp = strstr(step, "+=");
        paso = atoi(pp + 2);
        if (paso == 0) paso = 1;
    }
    if (strstr(step, "-=")) {
        char* pp = strstr(step, "-=");
        paso = -atoi(pp + 2);
        if (paso == 0) paso = -1;
    }

    if (strcmp(op, "<=") == 0) stop = g_strdup_printf("(%s) + 1", derecha);
    else if (strcmp(op, ">=") == 0) stop = g_strdup_printf("(%s) - 1", derecha);
    else stop = g_strdup(derecha);

    char* res = NULL;
    if (paso == 1) {
        res = g_strdup_printf("for %s in range(%s, %s):", var, inicio, stop);
    } else {
        res = g_strdup_printf("for %s in range(%s, %s, %d):", var, inicio, stop, paso);
    }

    g_free(stop);
    g_free(init); g_free(cond); g_free(step); g_free(izquierda); g_free(inicio); g_free(var); g_free(derecha);
    g_ptr_array_free(partes, TRUE);
    return res;
}

static char* traducir_declaracion_c_a_python(const char* linea)
{
    char* t = trim_dup(linea);
    const char* tipos[] = { "int ", "float ", "double ", "char ", "long ", "short ", "bool ", NULL };
    gboolean coincide = FALSE;
    for (int i = 0; tipos[i]; ++i) {
        if (g_str_has_prefix(t, tipos[i])) { coincide = TRUE; break; }
    }
    if (!coincide) return t;

    char* contenido = strchr(t, ' ');
    if (!contenido) return t;
    ++contenido;

    char* arr = strchr(contenido, '[');
    char* eq = strchr(contenido, '=');
    char* res = NULL;

    if (arr) {
        *arr = '\0';
        char* nombre = trim_dup(contenido);
        char* cierre = strchr(arr + 1, ']');
        char* tam = cierre ? g_strndup(arr + 1, (gsize)(cierre - arr - 1)) : g_strdup("0");
        if (g_str_has_prefix(t, "char ")) {
            res = g_strdup_printf("%s = \"\"", nombre);
        } else {
            res = g_strdup_printf("%s = [0] * (%s)", nombre, tam);
        }
        g_free(nombre);
        g_free(tam);
    } else if (eq) {
        *eq = '\0';
        char* nombre = trim_dup(contenido);
        char* valor = trim_dup(eq + 1);
        res = g_strdup_printf("%s = %s", nombre, valor);
        g_free(nombre);
        g_free(valor);
    } else {
        char* nombre = trim_dup(contenido);
        res = g_strdup_printf("%s = None", nombre);
        g_free(nombre);
    }

    g_free(t);
    return res;
}

static char* traducir_funcion_c_a_python(const char* linea)
{
    char* t = trim_dup(linea);
    char* pa = strchr(t, '(');
    char* pc = strrchr(t, ')');
    if (!pa || !pc || pc <= pa) return t;

    *pa = '\0';
    char* cabecera = trim_dup(t);
    char* nombre = strrchr(cabecera, ' ');
    nombre = nombre ? nombre + 1 : cabecera;

    char* args = g_strndup(pa + 1, (gsize)(pc - pa - 1));
    GPtrArray* partes = split_top_level(args, ',');
    GString* out_args = g_string_new("");

    for (guint i = 0; i < partes->len; ++i) {
        char* a = (char*)g_ptr_array_index(partes, i);
        if (!a || !*a || strcmp(a, "void") == 0) continue;
        char* nom = nombre_variable_desde_argumento_c(a);
        if (out_args->len > 0) g_string_append(out_args, ", ");
        g_string_append(out_args, nom);
        g_free(nom);
    }

    char* res = g_strdup_printf("def %s(%s):", nombre, out_args->str);

    g_string_free(out_args, TRUE);
    g_ptr_array_free(partes, TRUE);
    g_free(args);
    g_free(cabecera);
    g_free(t);
    return res;
}

static char* traducir_c_a_python_interno(const char* codigo)
{
    GString* out = g_string_new("");
    gchar** lineas = g_strsplit(codigo ? codigo : "", "\n", -1);
    int indent = 0;
    gboolean tiene_main = FALSE;

    for (guint i = 0; lineas[i] != NULL; ++i) {
        char* original = trim_dup(lineas[i]);
        gboolean tenia_apertura = strchr(original, '{') != NULL;

        while (original[0] == '}') {
            if (indent > 0) indent--;
            memmove(original, original + 1, strlen(original));
            g_strstrip(original);
        }

        for (char* p = original; *p; ++p) {
            if (*p == '{' || *p == '}') *p = ' ';
        }
        g_strstrip(original);

        size_t n = strlen(original);
        while (n > 0 && original[n - 1] == ';') {
            original[n - 1] = '\0';
            n--;
        }
        g_strstrip(original);

        if (!*original) {
            g_string_append_c(out, '\n');
            g_free(original);
            continue;
        }

        char* traducida = NULL;
        if (g_str_has_prefix(original, "#include")) {
            traducida = g_strdup_printf("# %s", original);
        } else if (g_str_has_prefix(original, "//")) {
            traducida = g_strdup_printf("# %s", original + 2);
        } else if (g_str_has_prefix(original, "/*") && strstr(original, "*/")) {
            char* tmp = replace_all(original, "/*", "# ");
            traducida = replace_all(tmp, "*/", "");
            g_free(tmp);
        } else if (strstr(original, "printf(")) {
            traducida = traducir_printf_c_a_python(original);
        } else if (strstr(original, "scanf(")) {
            traducida = traducir_scanf_c_a_python(original);
        } else if (g_str_has_prefix(original, "for ") || g_str_has_prefix(original, "for(")) {
            traducida = traducir_for_c_a_python(original);
        } else if (g_str_has_prefix(original, "else if")) {
            char* ini = strchr(original, '(');
            char* fin = strrchr(original, ')');
            if (ini && fin && fin > ini) {
                char* cond = g_strndup(ini + 1, (gsize)(fin - ini - 1));
                char* norm = normalizar_condicion_c_a_python(cond);
                traducida = g_strdup_printf("elif %s:", norm);
                g_free(cond);
                g_free(norm);
            }
        } else if (g_str_has_prefix(original, "if ") || g_str_has_prefix(original, "if(")) {
            char* ini = strchr(original, '(');
            char* fin = strrchr(original, ')');
            if (ini && fin && fin > ini) {
                char* cond = g_strndup(ini + 1, (gsize)(fin - ini - 1));
                char* norm = normalizar_condicion_c_a_python(cond);
                traducida = g_strdup_printf("if %s:", norm);
                g_free(cond);
                g_free(norm);
            }
        } else if (g_str_has_prefix(original, "while ") || g_str_has_prefix(original, "while(")) {
            char* ini = strchr(original, '(');
            char* fin = strrchr(original, ')');
            if (ini && fin && fin > ini) {
                char* cond = g_strndup(ini + 1, (gsize)(fin - ini - 1));
                char* norm = normalizar_condicion_c_a_python(cond);
                traducida = g_strdup_printf("while %s:", norm);
                g_free(cond);
                g_free(norm);
            }
        } else if (strcmp(original, "else") == 0) {
            traducida = g_strdup("else:");
        } else if (g_str_has_prefix(original, "return ")) {
            traducida = g_strdup_printf("return %s", original + 7);
        } else if (strcmp(original, "return") == 0) {
            traducida = g_strdup("return");
        } else if (strcmp(original, "break") == 0 || strcmp(original, "continue") == 0) {
            traducida = g_strdup(original);
        } else if (strchr(original, '(') && strrchr(original, ')') &&
                   !g_str_has_prefix(original, "switch") &&
                   !g_str_has_prefix(original, "case") &&
                   !g_str_has_prefix(original, "printf") &&
                   !g_str_has_prefix(original, "scanf")) {
            traducida = traducir_funcion_c_a_python(original);
            if (strstr(original, " main(")) tiene_main = TRUE;
        } else {
            traducida = traducir_declaracion_c_a_python(original);
        }

        append_indent(out, indent);
        g_string_append(out, traducida ? traducida : original);
        g_string_append_c(out, '\n');

        if (tenia_apertura && traducida && traducida[strlen(traducida) - 1] == ':') {
            indent++;
        }

        g_free(traducida);
        g_free(original);
    }

    if (tiene_main) {
        if (out->len > 0 && out->str[out->len - 1] != '\n') g_string_append_c(out, '\n');
        g_string_append(out, "\nif __name__ == \"__main__\":\n    main()\n");
    }

    char* resultado = quitar_saltos_finales(out->str);
    g_string_free(out, TRUE);
    g_strfreev(lineas);
    return resultado;
}

static int contar_indentacion_python(const char* linea)
{
    int espacios = 0;
    for (const char* p = linea; *p; ++p) {
        if (*p == ' ') espacios++;
        else if (*p == '\t') espacios += 4;
        else break;
    }
    return espacios / 4;
}

static gboolean contiene_variable(const char* expr)
{
    if (!expr) return FALSE;
    for (const char* p = expr; *p; ++p) {
        if (isalpha((unsigned char)*p) || *p == '_') return TRUE;
    }
    return FALSE;
}

static char* inferir_tipo_c(const char* expr, GHashTable* tipos)
{
    char* t = trim_dup(expr);
    char* res = NULL;

    if (g_str_has_prefix(t, "int(input())")) {
        res = g_strdup("int");
    } else if (g_str_has_prefix(t, "float(input())")) {
        res = g_strdup("double");
    } else if (g_str_has_prefix(t, "input()")) {
        res = g_strdup("char[256]");
    } else if (es_cadena_literal(t)) {
        res = g_strdup("char*");
    } else if (strchr(t, '.')) {
        res = g_strdup("double");
    } else if (strcmp(t, "True") == 0 || strcmp(t, "False") == 0) {
        res = g_strdup("int");
    } else if (solo_digitos_o_simbolos_numericos(t)) {
        res = g_strdup("int");
    } else if (contiene_variable(t) && tipos) {
        GHashTableIter iter;
        gpointer key = NULL;
        gpointer value = NULL;
        g_hash_table_iter_init(&iter, tipos);
        while (g_hash_table_iter_next(&iter, &key, &value)) {
            const char* nombre = (const char*)key;
            if (strstr(t, nombre)) {
                res = g_strdup((const char*)value);
                break;
            }
        }
    }

    if (!res) res = g_strdup("int");
    g_free(t);
    return res;
}

static char* expr_python_a_c(const char* expr)
{
    char* a = normalizar_condicion_python_a_c(expr ? expr : "");
    char* b = replace_all(a, "None", "0");
    g_free(a);
    return b;
}

static char* traducir_input_python_a_c(const char* nombre, const char* expr, const char* tipo)
{
    if (g_str_has_prefix(expr, "int(input())")) {
        return g_strdup_printf("%s %s;\nscanf(\"%%d\", &%s);", tipo ? tipo : "int", nombre, nombre);
    }
    if (g_str_has_prefix(expr, "float(input())")) {
        return g_strdup_printf("%s %s;\nscanf(\"%%lf\", &%s);", tipo ? tipo : "double", nombre, nombre);
    }
    return g_strdup_printf("char %s[256];\nscanf(\"%%255s\", %s);", nombre, nombre);
}

static const char* spec_desde_tipo(const char* tipo)
{
    if (!tipo) return "%d";
    if (strcmp(tipo, "double") == 0) return "%g";
    if (strcmp(tipo, "char*") == 0 || strcmp(tipo, "char[256]") == 0) return "%s";
    return "%d";
}

static char* traducir_print_python_a_c(const char* linea, GHashTable* tipos)
{
    const char* ini = strchr(linea, '(');
    const char* fin = strrchr(linea, ')');
    if (!ini || !fin || fin <= ini) return g_strdup("printf(\"\\n\");");

    char* dentro = g_strndup(ini + 1, (gsize)(fin - ini - 1));
    char* t = trim_dup(dentro);
    g_free(dentro);

    if (g_str_has_prefix(t, "f\"") || g_str_has_prefix(t, "f'")) {
        char quote = t[1];
        size_t n = strlen(t);
        if (n >= 3 && t[n - 1] == quote) {
            GString* fmt = g_string_new("");
            GString* args = g_string_new("");
            for (size_t i = 2; i < n - 1; ++i) {
                if (t[i] == '{') {
                    size_t j = i + 1;
                    while (j < n - 1 && t[j] != '}') ++j;
                    char* expr = g_strndup(t + i + 1, (gsize)(j - i - 1));
                    char* tipo = inferir_tipo_c(expr, tipos);
                    g_string_append(fmt, spec_desde_tipo(tipo));
                    if (args->len == 0) g_string_append_printf(args, ", %s", expr);
                    else g_string_append_printf(args, ", %s", expr);
                    g_free(expr);
                    g_free(tipo);
                    i = j;
                    continue;
                }
                if (t[i] == '"') g_string_append(fmt, "\\\"");
                else if (t[i] == '\\') g_string_append(fmt, "\\\\");
                else g_string_append_c(fmt, t[i]);
            }
            g_string_append(fmt, "\\n");
            char* res = g_strdup_printf("printf(\"%s\"%s);", fmt->str, args->str);
            g_string_free(fmt, TRUE);
            g_string_free(args, TRUE);
            g_free(t);
            return res;
        }
    }

    if (es_cadena_literal(t)) {
        size_t n = strlen(t);
        char* contenido = g_strndup(t + 1, (gsize)(n - 2));
        char* res = g_strdup_printf("printf(\"%s\\n\");", contenido);
        g_free(contenido);
        g_free(t);
        return res;
    }

    GPtrArray* args = split_top_level(t, ',');
    GString* fmt = g_string_new("");
    GString* vals = g_string_new("");
    for (guint i = 0; i < args->len; ++i) {
        char* expr = (char*)g_ptr_array_index(args, i);
        if (!expr || !*expr) continue;
        if (i > 0) g_string_append(fmt, " ");
        char* tipo = inferir_tipo_c(expr, tipos);
        g_string_append(fmt, spec_desde_tipo(tipo));
        g_string_append_printf(vals, ", %s", expr);
        g_free(tipo);
    }
    g_string_append(fmt, "\\n");
    char* res = g_strdup_printf("printf(\"%s\"%s);", fmt->str, vals->str);
    g_string_free(fmt, TRUE);
    g_string_free(vals, TRUE);
    g_ptr_array_free(args, TRUE);
    g_free(t);
    return res;
}

static char* traducir_for_python_a_c(const char* linea)
{
    const char* en = strstr(linea, " in range(");
    if (!en) return g_strdup("/* Revisar for de Python */");

    char* nombre = g_strndup(linea + 4, (gsize)(en - (linea + 4)));
    g_strstrip(nombre);

    const char* ini = strchr(en, '(');
    const char* fin = strrchr(en, ')');
    if (!ini || !fin || fin <= ini) {
        g_free(nombre);
        return g_strdup("/* Revisar for de Python */");
    }

    char* dentro = g_strndup(ini + 1, (gsize)(fin - ini - 1));
    GPtrArray* args = split_top_level(dentro, ',');
    g_free(dentro);

    const char* start = "0";
    const char* stop = "0";
    const char* step = "1";

    if (args->len == 1) {
        stop = (const char*)g_ptr_array_index(args, 0);
    } else if (args->len == 2) {
        start = (const char*)g_ptr_array_index(args, 0);
        stop = (const char*)g_ptr_array_index(args, 1);
    } else if (args->len >= 3) {
        start = (const char*)g_ptr_array_index(args, 0);
        stop = (const char*)g_ptr_array_index(args, 1);
        step = (const char*)g_ptr_array_index(args, 2);
    }

    int paso_num = atoi(step);
    gboolean descendente = (paso_num < 0);
    char* cond = descendente
        ? g_strdup_printf("%s > %s", nombre, stop)
        : g_strdup_printf("%s < %s", nombre, stop);

    char* res = NULL;
    if (strcmp(step, "1") == 0) {
        res = g_strdup_printf("for (int %s = %s; %s; %s++) {", nombre, start, cond, nombre);
    } else if (strcmp(step, "-1") == 0) {
        res = g_strdup_printf("for (int %s = %s; %s; %s--) {", nombre, start, cond, nombre);
    } else {
        res = g_strdup_printf("for (int %s = %s; %s; %s += %s) {", nombre, start, cond, nombre, step);
    }

    g_free(cond);
    g_free(nombre);
    g_ptr_array_free(args, TRUE);
    return res;
}

static char* traducir_python_a_c(const char* codigo)
{
    GString* out = g_string_new("");
    gchar** lineas = g_strsplit(codigo ? codigo : "", "\n", -1);
    GHashTable* tipos = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    int bloques_abiertos = 0;

    for (guint i = 0; lineas[i] != NULL; ++i) {
        const char* raw = lineas[i];
        int indent = contar_indentacion_python(raw);
        char* linea = trim_dup(raw);

        if (!*linea) {
            g_string_append_c(out, '\n');
            g_free(linea);
            continue;
        }

        while (bloques_abiertos > indent) {
            append_indent(out, bloques_abiertos - 1);
            g_string_append(out, "}\n");
            bloques_abiertos--;
        }

        if (strcmp(linea, "if __name__ == \"__main__\":") == 0 || strcmp(linea, "if __name__ == '__main__':") == 0 || strcmp(linea, "main()") == 0) {
            g_free(linea);
            continue;
        }

        append_indent(out, indent);

        if (g_str_has_prefix(linea, "#")) {
            g_string_append_printf(out, "// %s\n", linea + 1);
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "def ")) {
            char* pa = strchr(linea, '(');
            char* pc = strrchr(linea, ')');
            if (pa && pc && pc > pa) {
                *pa = '\0';
                char* nombre = trim_dup(linea + 4);
                char* args = g_strndup(pa + 1, (gsize)(pc - pa - 1));
                GPtrArray* partes = split_top_level(args, ',');
                GString* lista = g_string_new("");
                for (guint k = 0; k < partes->len; ++k) {
                    char* a = (char*)g_ptr_array_index(partes, k);
                    if (!a || !*a) continue;
                    if (lista->len > 0) g_string_append(lista, ", ");
                    g_string_append_printf(lista, "int %s", a);
                    g_hash_table_replace(tipos, g_strdup(a), g_strdup("int"));
                }
                if (strcmp(nombre, "main") == 0) {
                    g_string_append(out, "int main(void) {\n");
                } else {
                    g_string_append_printf(out, "int %s(%s) {\n", nombre, lista->str);
                }
                bloques_abiertos++;
                g_string_free(lista, TRUE);
                g_ptr_array_free(partes, TRUE);
                g_free(args);
                g_free(nombre);
            }
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "if ") && linea[strlen(linea) - 1] == ':') {
            linea[strlen(linea) - 1] = '\0';
            char* cond = normalizar_condicion_python_a_c(linea + 3);
            g_string_append_printf(out, "if (%s) {\n", cond);
            g_free(cond);
            bloques_abiertos++;
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "elif ") && linea[strlen(linea) - 1] == ':') {
            linea[strlen(linea) - 1] = '\0';
            char* cond = normalizar_condicion_python_a_c(linea + 5);
            g_string_append_printf(out, "else if (%s) {\n", cond);
            g_free(cond);
            bloques_abiertos++;
            g_free(linea);
            continue;
        }

        if (strcmp(linea, "else:") == 0) {
            g_string_append(out, "else {\n");
            bloques_abiertos++;
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "while ") && linea[strlen(linea) - 1] == ':') {
            linea[strlen(linea) - 1] = '\0';
            char* cond = normalizar_condicion_python_a_c(linea + 6);
            g_string_append_printf(out, "while (%s) {\n", cond);
            g_free(cond);
            bloques_abiertos++;
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "for ") && strstr(linea, " in range(") && linea[strlen(linea) - 1] == ':') {
            char* for_c = traducir_for_python_a_c(linea);
            g_string_append_printf(out, "%s\n", for_c);
            g_free(for_c);
            bloques_abiertos++;
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "print(")) {
            char* imp = traducir_print_python_a_c(linea, tipos);
            g_string_append_printf(out, "%s\n", imp);
            g_free(imp);
            g_free(linea);
            continue;
        }

        if (g_str_has_prefix(linea, "return ")) {
            char* expr = expr_python_a_c(linea + 7);
            g_string_append_printf(out, "return %s;\n", expr);
            g_free(expr);
            g_free(linea);
            continue;
        }

        if (strcmp(linea, "break") == 0 || strcmp(linea, "continue") == 0) {
            g_string_append_printf(out, "%s;\n", linea);
            g_free(linea);
            continue;
        }

        char* eq = strchr(linea, '=');
        if (eq && !(eq > linea && eq[-1] == '=') && !(eq[1] == '=')) {
            *eq = '\0';
            char* nombre = trim_dup(linea);
            char* expr = trim_dup(eq + 1);
            char* tipo_guardado = (char*)g_hash_table_lookup(tipos, nombre);
            char* expr_c = expr_python_a_c(expr);
            char* tipo = tipo_guardado ? g_strdup(tipo_guardado) : inferir_tipo_c(expr, tipos);

            if (strstr(expr, "input()")) {
                char* bloque = traducir_input_python_a_c(nombre, expr, tipo);
                g_string_append_printf(out, "%s\n", bloque);
                g_free(bloque);
            } else if (!tipo_guardado) {
                if (strcmp(tipo, "char[256]") == 0) {
                    g_string_append_printf(out, "char %s[256];\n", nombre);
                } else {
                    g_string_append_printf(out, "%s %s = %s;\n", tipo, nombre, expr_c);
                }
                g_hash_table_replace(tipos, g_strdup(nombre), g_strdup(tipo));
            } else {
                if (strcmp(tipo, "char[256]") == 0 && es_cadena_literal(expr)) {
                    g_string_append_printf(out, "/* Revisar asignación de cadena a %s */\n", nombre);
                } else {
                    g_string_append_printf(out, "%s = %s;\n", nombre, expr_c);
                }
            }

            g_free(tipo);
            g_free(expr_c);
            g_free(nombre);
            g_free(expr);
            g_free(linea);
            continue;
        }

        g_string_append_printf(out, "%s;\n", linea);
        g_free(linea);
    }

    while (bloques_abiertos > 0) {
        append_indent(out, bloques_abiertos - 1);
        g_string_append(out, "}\n");
        bloques_abiertos--;
    }

    char* resultado = quitar_saltos_finales(out->str);
    g_string_free(out, TRUE);
    g_hash_table_destroy(tipos);
    g_strfreev(lineas);
    return resultado;
}

static void sincronizar_traduccion(UiTraductor* traductor, DireccionTraduccion direccion)
{
    if (!traductor || traductor->sincronizando) return;

    GtkTextBuffer* origen = gtk_text_view_get_buffer(GTK_TEXT_VIEW(
        direccion == DIRECCION_C_A_PYTHON ? traductor->textview_c : traductor->textview_python
    ));
    GtkTextBuffer* destino = gtk_text_view_get_buffer(GTK_TEXT_VIEW(
        direccion == DIRECCION_C_A_PYTHON ? traductor->textview_python : traductor->textview_c
    ));

    GtkTextIter ini, fin;
    gtk_text_buffer_get_bounds(origen, &ini, &fin);
    char* texto = gtk_text_buffer_get_text(origen, &ini, &fin, FALSE);
    char* traducido = (direccion == DIRECCION_C_A_PYTHON)
        ? traducir_c_a_python_interno(texto)
        : traducir_python_a_c(texto);

    GtkTextIter dest_ini, dest_fin;
    gtk_text_buffer_get_bounds(destino, &dest_ini, &dest_fin);
    char* actual_destino = gtk_text_buffer_get_text(destino, &dest_ini, &dest_fin, FALSE);

    traductor->sincronizando = TRUE;
    if (g_strcmp0(actual_destino, traducido ? traducido : "") != 0) {
        gtk_text_buffer_set_text(destino, traducido ? traducido : "", -1);
    }
    traductor->sincronizando = FALSE;

    g_free(actual_destino);
    g_free(texto);
    g_free(traducido);
}

static void al_cambiar_buffer_c(GtkTextBuffer* buffer, gpointer user_data)
{
    (void)buffer;
    sincronizar_traduccion((UiTraductor*)user_data, DIRECCION_C_A_PYTHON);
}

static void al_cambiar_buffer_python(GtkTextBuffer* buffer, gpointer user_data)
{
    (void)buffer;
    sincronizar_traduccion((UiTraductor*)user_data, DIRECCION_PYTHON_A_C);
}

static GtkWidget* crear_panel_editor(const char* titulo, UiEditorCodigo** out_editor, GtkWidget** out_textview)
{
    GtkWidget* panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel), "panel_tabla");

    GtkWidget* lbl = gtk_label_new(titulo);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "titulo_panel_traductor");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);

    UiEditorCodigo* editor_codigo = ui_editor_codigo_crear(TRUE);
    GtkWidget* editor_widget = ui_editor_codigo_widget(editor_codigo);
    gtk_widget_set_hexpand(editor_widget, TRUE);
    gtk_widget_set_vexpand(editor_widget, TRUE);

    gtk_box_pack_start(GTK_BOX(panel), lbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(panel), editor_widget, TRUE, TRUE, 0);

    if (out_editor) *out_editor = editor_codigo;
    if (out_textview) *out_textview = ui_editor_codigo_obtener_textview(editor_codigo);
    return panel;
}

UiTraductor* ui_traductor_crear(void)
{
    UiTraductor* t = g_new0(UiTraductor, 1);

    t->raiz = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);

    GtkWidget* ayuda = gtk_label_new("Modo traductor bidireccional en tiempo real: escribe en C o en Python y el otro panel se actualiza automáticamente.");
    gtk_style_context_add_class(gtk_widget_get_style_context(ayuda), "subtitulo");
    gtk_widget_set_halign(ayuda, GTK_ALIGN_START);

    GtkWidget* panel_c = NULL;
    GtkWidget* panel_py = NULL;
    GtkWidget* split = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    panel_c = crear_panel_editor("C", &t->editor_c, &t->textview_c);
    panel_py = crear_panel_editor("Python", &t->editor_python, &t->textview_python);

    gtk_paned_pack1(GTK_PANED(split), panel_c, TRUE, FALSE);
    gtk_paned_pack2(GTK_PANED(split), panel_py, TRUE, FALSE);
    gtk_paned_set_position(GTK_PANED(split), 620);

    gtk_box_pack_start(GTK_BOX(t->raiz), ayuda, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(t->raiz), split, TRUE, TRUE, 0);

    GtkTextBuffer* buf_c = gtk_text_view_get_buffer(GTK_TEXT_VIEW(t->textview_c));
    GtkTextBuffer* buf_py = gtk_text_view_get_buffer(GTK_TEXT_VIEW(t->textview_python));
    g_signal_connect(buf_c, "changed", G_CALLBACK(al_cambiar_buffer_c), t);
    g_signal_connect(buf_py, "changed", G_CALLBACK(al_cambiar_buffer_python), t);

    return t;
}

GtkWidget* ui_traductor_widget(UiTraductor* traductor)
{
    return traductor ? traductor->raiz : NULL;
}

GtkWidget* ui_traductor_obtener_textview_c(UiTraductor* traductor)
{
    return traductor ? traductor->textview_c : NULL;
}

GtkWidget* ui_traductor_obtener_textview_python(UiTraductor* traductor)
{
    return traductor ? traductor->textview_python : NULL;
}

GtkWidget* ui_traductor_obtener_textview_activo(UiTraductor* traductor)
{
    if (!traductor) return NULL;
    if (gtk_widget_has_focus(traductor->textview_python)) return traductor->textview_python;
    return traductor->textview_c;
}

char* ui_traductor_traducir_c_a_python(const char* codigo)
{
    return traducir_c_a_python_interno(codigo);
}

char* ui_traductor_traducir_python_a_c(const char* codigo)
{
    return traducir_python_a_c(codigo);
}

void ui_traductor_limpiar(UiTraductor* traductor)
{
    if (!traductor) return;
    traductor->sincronizando = TRUE;
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(traductor->textview_c)), "", -1);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(traductor->textview_python)), "", -1);
    traductor->sincronizando = FALSE;
}

void ui_traductor_destruir(UiTraductor* traductor)
{
    if (!traductor) return;
    g_free(traductor);
}
