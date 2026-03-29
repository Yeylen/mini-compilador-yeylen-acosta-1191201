#include "ui_ventana_principal.h"

#include "ui_archivos.h"
#include "ui_busqueda.h"
#include "ui_exportar_csv.h"
#include "ui_editor_codigo.h"
#include "ui_tabla_tokens.h"
#include "ui_tabla_errores.h"
#include "ui_tabla_errores_generica.h"
#include "ui_tema.h"
#include "ui_traductor.h"

#include "core/lexer_adapter.h"
#include "core/resultado_lexico.h"
#include "analisis/analizador_integrado.h"

#include <gdk/gdkkeysyms.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct RutaActualHolder {
    char* ruta;
} RutaActualHolder;

static GtkTextBuffer* obtener_buffer_editor(GtkWidget* editor_text_view)
{
    return gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor_text_view));
}

static char* obtener_texto_editor(GtkWidget* editor_text_view)
{
    GtkTextBuffer* buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor_text_view));
    GtkTextIter inicio, fin;
    gtk_text_buffer_get_start_iter(buffer, &inicio);
    gtk_text_buffer_get_end_iter(buffer, &fin);
    return gtk_text_buffer_get_text(buffer, &inicio, &fin, FALSE);
}

static void ruta_actual_holder_destruir(gpointer data)
{
    RutaActualHolder* h = (RutaActualHolder*)data;
    if (!h) return;
    free(h->ruta);
    free(h);
}

static void actualizar_titulo(GtkWindow* win, const char* ruta)
{
    char titulo[768];
    if (ruta && ruta[0]) {
        snprintf(titulo, sizeof(titulo), "Yeylen Acosta — %s", ruta);
    } else {
        snprintf(titulo, sizeof(titulo), "Yeylen Acosta");
    }
    gtk_window_set_title(win, titulo);
}

static GtkWidget* obtener_editor_principal(GtkWidget* ventana)
{
    GtkWidget* editor_cont = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "editor_contenedor");
    return editor_cont ? (GtkWidget*)g_object_get_data(G_OBJECT(editor_cont), "editor_texto") : NULL;
}

static GtkWidget* obtener_editor_para_archivos(GtkWidget* ventana)
{
    return obtener_editor_principal(ventana);
}



static void ir_a_y_resaltar(GtkWidget* editor_textview, int linea1, int col1, int longitud)
{
    if (!editor_textview) return;

    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor_textview));

    int line_count = gtk_text_buffer_get_line_count(buf);
    int li = linea1 - 1;
    int co = col1 - 1;

    if (li < 0) li = 0;
    if (co < 0) co = 0;
    if (line_count <= 0) return;
    if (li >= line_count) li = line_count - 1;

    GtkTextIter inicio;
    gtk_text_buffer_get_iter_at_line_offset(buf, &inicio, li, co);

    GtkTextIter fin = inicio;
    int len = (longitud > 0) ? longitud : 1;

    if (!gtk_text_iter_forward_chars(&fin, len)) {
        gtk_text_buffer_get_end_iter(buf, &fin);
    }

    gtk_text_buffer_select_range(buf, &inicio, &fin);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(editor_textview), &inicio, 0.25, TRUE, 0.10, 0.10);
    gtk_widget_grab_focus(editor_textview);
}

static GtkWidget* crear_editor_texto(GtkWidget* ventana)
{
    UiEditorCodigo* editor_codigo = ui_editor_codigo_crear(TRUE);
    GtkWidget* cont = ui_editor_codigo_widget(editor_codigo);
    GtkWidget* editor = ui_editor_codigo_obtener_textview(editor_codigo);

    UiBusqueda* buscador = ui_busqueda_crear(editor);
    if (buscador) {
        const UiTemaConfig* tema = ui_tema_actual();
        ui_busqueda_aplicar_tema(buscador,
                                 tema->color_resaltado_busqueda,
                                 tema->color_resaltado_actual);
    }

    g_object_set_data_full(G_OBJECT(ventana), "buscador", buscador, (GDestroyNotify)ui_busqueda_destruir);
    g_object_set_data(G_OBJECT(cont), "editor_codigo", editor_codigo);

    GtkWidget* contenedor = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget* w_busq = ui_busqueda_widget(buscador);
    ui_busqueda_mostrar(buscador, FALSE);

    gtk_box_pack_start(GTK_BOX(contenedor), w_busq, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(contenedor), cont, TRUE, TRUE, 0);

    g_object_set_data(G_OBJECT(contenedor), "editor_texto", editor);
    g_object_set_data(G_OBJECT(contenedor), "editor_codigo", editor_codigo);
    return contenedor;
}

static GtkWidget* crear_barra_superior(GtkWidget* ventana)
{
    (void)ventana;

    GtkWidget* caja = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_style_context_add_class(gtk_widget_get_style_context(caja), "barra_superior");

    GtkWidget* bloque_titulo = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);

    GtkWidget* titulo = gtk_label_new("Yeylen Acosta");
    gtk_style_context_add_class(gtk_widget_get_style_context(titulo), "titulo");
    gtk_widget_set_halign(titulo, GTK_ALIGN_START);

    GtkWidget* subtitulo = gtk_label_new("1-19-1201");
    gtk_style_context_add_class(gtk_widget_get_style_context(subtitulo), "subtitulo");
    gtk_widget_set_halign(subtitulo, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(subtitulo), TRUE);

    GtkWidget* ayuda = gtk_label_new("Entrega 28/03/2026");
    gtk_style_context_add_class(gtk_widget_get_style_context(ayuda), "subtitulo");
    gtk_widget_set_halign(ayuda, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(ayuda), TRUE);

    gtk_box_pack_start(GTK_BOX(bloque_titulo), titulo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bloque_titulo), subtitulo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bloque_titulo), ayuda, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(caja), bloque_titulo, TRUE, TRUE, 0);
    return caja;
}


static GtkWidget* crear_barra_estado(GtkWidget** out_lbl_estado)
{
    GtkWidget* caja = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(caja), "barra_estado");

    GtkWidget* lbl = gtk_label_new("Listo.");
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "texto_estado");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);

    gtk_box_pack_start(GTK_BOX(caja), lbl, FALSE, FALSE, 0);

    if (out_lbl_estado) *out_lbl_estado = lbl;
    return caja;
}

static GtkWidget* crear_panel_texto_solo_lectura(void)
{
    GtkWidget* cont = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget* scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);

    GtkWidget* text = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text), GTK_WRAP_NONE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text), TRUE);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text), FALSE);
    gtk_container_add(GTK_CONTAINER(scroll), text);
    gtk_box_pack_start(GTK_BOX(cont), scroll, TRUE, TRUE, 0);
    g_object_set_data(G_OBJECT(cont), "text_view", text);
    return cont;
}

static GtkWidget* crear_panel_editor_codigo(gboolean editable)
{
    UiEditorCodigo* editor_codigo = ui_editor_codigo_crear(editable);
    GtkWidget* cont = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget* editor_widget = ui_editor_codigo_widget(editor_codigo);
    gtk_box_pack_start(GTK_BOX(cont), editor_widget, TRUE, TRUE, 0);
    g_object_set_data(G_OBJECT(cont), "text_view", ui_editor_codigo_obtener_textview(editor_codigo));
    g_object_set_data(G_OBJECT(cont), "editor_codigo", editor_codigo);
    return cont;
}

static GtkWidget* obtener_textview_desde_panel(GtkWidget* panel)
{
    return panel ? (GtkWidget*)g_object_get_data(G_OBJECT(panel), "text_view") : NULL;
}

static char* obtener_texto_buffer(GtkTextBuffer* buffer)
{
    if (!buffer) return g_strdup("");
    GtkTextIter inicio, fin;
    gtk_text_buffer_get_bounds(buffer, &inicio, &fin);
    return gtk_text_buffer_get_text(buffer, &inicio, &fin, FALSE);
}

static void establecer_texto_en_textview(GtkWidget* text_view, const char* texto)
{
    if (!text_view) return;

    GtkTextBuffer* b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    char* actual = obtener_texto_buffer(b);
    const char* nuevo = texto ? texto : "";

    if (g_strcmp0(actual, nuevo) != 0) {
        gtk_text_buffer_set_text(b, nuevo, -1);
    }

    g_free(actual);
}

static const char* clase_simbolo_a_cadena(ClaseSimbolo clase)
{
    switch (clase) {
        case SIMBOLO_VARIABLE: return "Variable";
        case SIMBOLO_FUNCION:  return "Función";
        default:               return "Desconocida";
    }
}

static void agregar_parametros_a_cadena(GString* out, const Simbolo* s)
{
    if (!out || !s) return;

    if (s->clase != SIMBOLO_FUNCION) {
        g_string_append(out, "—");
        return;
    }

    if (s->cantidad_parametros == 0 && !s->acepta_argumentos_variables) {
        g_string_append(out, "(sin parámetros)");
        return;
    }

    for (size_t i = 0; i < s->cantidad_parametros; ++i) {
        if (i > 0) g_string_append(out, ", ");
        g_string_append(out, tipo_dato_a_cadena(s->tipos_parametros[i]));
    }

    if (s->acepta_argumentos_variables) {
        if (s->cantidad_parametros > 0) g_string_append(out, ", ");
        g_string_append(out, "...");
    }
}

static char* tabla_simbolos_a_texto(const TablaSimbolos* tabla)
{
    GString* out = g_string_new("");

    if (!tabla || tabla->profundidad == 0) {
        g_string_append(out, "No hay símbolos disponibles.\n");
        return g_string_free(out, FALSE);
    }

    for (size_t a = 0; a < tabla->profundidad; ++a) {
        const AmbitoSimbolos* amb = &tabla->ambitos[a];
        g_string_append_printf(out, "Ámbito %zu\n", a);
        g_string_append(out, "------------------------------------------------------------\n");

        if (amb->cantidad == 0) {
            g_string_append(out, "  (vacío)\n\n");
            continue;
        }

        for (size_t i = 0; i < amb->cantidad; ++i) {
            const Simbolo* s = &amb->simbolos[i];
            GString* params = g_string_new("");
            agregar_parametros_a_cadena(params, s);

            g_string_append_printf(out,
                                   "  • Nombre: %s\n"
                                   "    Clase: %s\n"
                                   "    Tipo: %s\n"
                                   "    Parámetros: %s\n"
                                   "    Arreglo de char: %s\n\n",
                                   s->nombre ? s->nombre : "(sin nombre)",
                                   clase_simbolo_a_cadena(s->clase),
                                   tipo_dato_a_cadena(s->tipo),
                                   params->str,
                                   s->es_arreglo_char ? "Sí" : "No");

            g_string_free(params, TRUE);
        }
    }

    return g_string_free(out, FALSE);
}


static size_t contar_ambitos_en_reporte(const char* texto)
{
    size_t cantidad = 0;
    const char* p = texto;
    const char* marca = "Ámbito:";
    size_t n = strlen(marca);

    if (!texto) return 0;

    while ((p = strstr(p, marca)) != NULL) {
        cantidad++;
        p += n;
    }

    return cantidad;
}

static char* crear_resumen_lexico(const ResultadoLexico* r)
{
    GString* out = g_string_new("");
    g_string_append(out, "Resumen del análisis léxico\n");
    g_string_append(out, "========================================\n");
    g_string_append_printf(out, "Tokens detectados: %zu\n", r ? r->cantidad_tokens : 0);
    g_string_append_printf(out, "Errores léxicos: %zu\n", r ? r->cantidad_errores : 0);
    g_string_append(out, "AST: no aplica en este modo.\n");
    g_string_append(out, "Tabla de símbolos: no aplica en este modo.\n");
    return g_string_free(out, FALSE);
}

static char* crear_resumen_semantico(const ResultadoSemanticoIntegrado* r)
{
    GString* out = g_string_new("");
    g_string_append(out, "Resumen del análisis sintáctico + semántico\n");
    g_string_append(out, "========================================\n");

    if (!r) {
        g_string_append(out, "Sin información disponible.\n");
        return g_string_free(out, FALSE);
    }

    g_string_append_printf(out, "Código de sintaxis: %d\n", r->codigo_sintaxis);
    g_string_append_printf(out, "Errores sintácticos: %zu\n", r->parseo.errores.cantidad);

    if (r->codigo_sintaxis != 0 || r->parseo.errores.cantidad > 0) {
        g_string_append(out, "Semántica: no ejecutada porque la sintaxis no fue válida.\n");
    } else {
        g_string_append_printf(out, "Código de semántica: %d\n", r->codigo_semantica);
        g_string_append_printf(out, "Errores semánticos: %zu\n", r->semantico.errores.cantidad);
        size_t cantidad_ambitos_sem = contar_ambitos_en_reporte(r->tabla_simbolos_texto);
        if (cantidad_ambitos_sem == 0) cantidad_ambitos_sem = r->semantico.tabla.profundidad;
        g_string_append_printf(out, "Ámbitos en tabla de símbolos: %zu\n", cantidad_ambitos_sem);
    }

    g_string_append(out, "Código intermedio: visible en el panel derecho cuando la sintaxis es válida.\n");
    g_string_append(out, "Traductor: permanece activo en el panel derecho.\n");
    return g_string_free(out, FALSE);
}

static GtkWidget* crear_panel_redimensionable(GtkOrientation orientacion,
                                            GtkWidget* primero,
                                            GtkWidget* segundo,
                                            int posicion_inicial)
{
    GtkWidget* divisor = gtk_paned_new(orientacion);
    gtk_widget_set_hexpand(divisor, TRUE);
    gtk_widget_set_vexpand(divisor, TRUE);
    g_object_set(G_OBJECT(divisor), "wide-handle", TRUE, NULL);

    gtk_paned_pack1(GTK_PANED(divisor), primero, TRUE, TRUE);
    gtk_paned_pack2(GTK_PANED(divisor), segundo, TRUE, TRUE);

    if (posicion_inicial > 0) {
        gtk_paned_set_position(GTK_PANED(divisor), posicion_inicial);
    }

    return divisor;
}

static GtkWidget* crear_panel_con_titulo(const char* titulo,
                                         const char* subtitulo,
                                         GtkWidget* contenido,
                                         int alto_minimo)
{
    (void)subtitulo;

    GtkWidget* panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel), "panel_ast");
    gtk_widget_set_hexpand(panel, TRUE);
    gtk_widget_set_vexpand(panel, TRUE);
    gtk_widget_set_margin_top(panel, 4);
    gtk_widget_set_margin_bottom(panel, 4);
    gtk_widget_set_margin_start(panel, 4);
    gtk_widget_set_margin_end(panel, 4);

    GtkWidget* encabezado = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_margin_top(encabezado, 8);
    gtk_widget_set_margin_start(encabezado, 8);
    gtk_widget_set_margin_end(encabezado, 8);

    GtkWidget* lbl_titulo = gtk_label_new(titulo ? titulo : "Panel");
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_titulo), "titulo_panel_traductor");
    gtk_widget_set_halign(lbl_titulo, GTK_ALIGN_START);

    gtk_box_pack_start(GTK_BOX(encabezado), lbl_titulo, FALSE, FALSE, 0);

    if (contenido) {
        gtk_widget_set_hexpand(contenido, TRUE);
        gtk_widget_set_vexpand(contenido, TRUE);
        if (alto_minimo > 0) {
            gtk_widget_set_size_request(contenido, -1, alto_minimo);
        }
    }

    gtk_box_pack_start(GTK_BOX(panel), encabezado, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(panel), contenido, TRUE, TRUE, 8);

    return panel;
}

static GtkWidget* crear_panel_resultados(GtkWidget** out_tokens,
                                         GtkWidget** out_err_lex,
                                         GtkWidget** out_err_sin,
                                         GtkWidget** out_err_sem,
                                         GtkWidget** out_ast_text,
                                         GtkWidget** out_tabla_sim_text,
                                         GtkWidget** out_codigo_intermedio_text,
                                         GtkWidget** out_resumen_text,
                                         GtkWidget** out_python_text)
{
    GtkWidget* tokens = ui_tabla_tokens_crear();
    GtkWidget* err_lex = ui_tabla_errores_crear();
    GtkWidget* err_sin = ui_tabla_errores_generica_crear();
    GtkWidget* err_sem = ui_tabla_errores_generica_crear();
    GtkWidget* panel_ast = crear_panel_texto_solo_lectura();
    GtkWidget* panel_tabla = crear_panel_texto_solo_lectura();
    GtkWidget* panel_codigo_intermedio = crear_panel_texto_solo_lectura();
    GtkWidget* panel_resumen = crear_panel_texto_solo_lectura();
    GtkWidget* panel_python = crear_panel_editor_codigo(TRUE);

    GtkWidget* ast_text = obtener_textview_desde_panel(panel_ast);
    GtkWidget* tabla_sim_text = obtener_textview_desde_panel(panel_tabla);
    GtkWidget* codigo_intermedio_text = obtener_textview_desde_panel(panel_codigo_intermedio);
    GtkWidget* resumen_text = obtener_textview_desde_panel(panel_resumen);
    GtkWidget* python_text = obtener_textview_desde_panel(panel_python);

    GtkWidget* panel_tokens = crear_panel_con_titulo(
        "Tokens",
        "Salida del analizador léxico en tiempo real.",
        tokens,
        180
    );

    GtkWidget* panel_err_lex = crear_panel_con_titulo(
        "Errores léxicos",
        "Caracteres o secuencias que el lexer no reconoce.",
        err_lex,
        180
    );

    GtkWidget* panel_err_sin = crear_panel_con_titulo(
        "Errores sintácticos",
        "Producciones o estructuras que no cumplen la gramática.",
        err_sin,
        180
    );

    GtkWidget* panel_err_sem = crear_panel_con_titulo(
        "Errores semánticos",
        "Validaciones de tipos, declaraciones y uso correcto de símbolos.",
        err_sem,
        180
    );

    GtkWidget* panel_ast_env = crear_panel_con_titulo(
        "AST",
        "Árbol sintáctico abstracto siempre visible y redimensionable.",
        panel_ast,
        220
    );

    GtkWidget* panel_tabla_env = crear_panel_con_titulo(
        "Tabla de símbolos",
        "Símbolos detectados y su información semántica.",
        panel_tabla,
        220
    );

    GtkWidget* panel_python_env = crear_panel_con_titulo(
        "Python traducido",
        "Puedes escribir aquí también. El contenido se sincroniza de vuelta a C y ambos paneles se sobreescriben entre sí.",
        panel_python,
        180
    );

    GtkWidget* panel_codigo_intermedio_env = crear_panel_con_titulo(
        "Código intermedio",
        "Representación en tres direcciones generada a partir del AST cuando la sintaxis es válida.",
        panel_codigo_intermedio,
        200
    );

    GtkWidget* panel_resumen_env = crear_panel_con_titulo(
        "Resumen general",
        "Estado global del análisis actual.",
        panel_resumen,
        180
    );

    gtk_widget_set_size_request(panel_tokens, 220, 160);
    gtk_widget_set_size_request(panel_err_lex, 220, 160);
    gtk_widget_set_size_request(panel_err_sin, 220, 160);
    gtk_widget_set_size_request(panel_err_sem, 220, 160);
    gtk_widget_set_size_request(panel_ast_env, 280, 220);
    gtk_widget_set_size_request(panel_tabla_env, 280, 220);
    gtk_widget_set_size_request(panel_python_env, 280, 170);
    gtk_widget_set_size_request(panel_codigo_intermedio_env, 280, 190);
    gtk_widget_set_size_request(panel_resumen_env, 280, 170);

    GtkWidget* fila_superior = crear_panel_redimensionable(GTK_ORIENTATION_HORIZONTAL,
                                                           panel_tokens,
                                                           panel_err_lex,
                                                           420);
    GtkWidget* fila_media = crear_panel_redimensionable(GTK_ORIENTATION_HORIZONTAL,
                                                        panel_err_sin,
                                                        panel_err_sem,
                                                        420);

    GtkWidget* columna_izquierda_superior = crear_panel_redimensionable(GTK_ORIENTATION_VERTICAL,
                                                                        fila_superior,
                                                                        fila_media,
                                                                        230);
    GtkWidget* columna_izquierda = crear_panel_redimensionable(GTK_ORIENTATION_VERTICAL,
                                                               columna_izquierda_superior,
                                                               panel_tabla_env,
                                                               430);

    GtkWidget* columna_derecha_superior = crear_panel_redimensionable(GTK_ORIENTATION_VERTICAL,
                                                                      panel_python_env,
                                                                      panel_ast_env,
                                                                      200);
    GtkWidget* columna_derecha_media = crear_panel_redimensionable(GTK_ORIENTATION_VERTICAL,
                                                                   columna_derecha_superior,
                                                                   panel_codigo_intermedio_env,
                                                                   470);
    GtkWidget* columna_derecha = crear_panel_redimensionable(GTK_ORIENTATION_VERTICAL,
                                                             columna_derecha_media,
                                                             panel_resumen_env,
                                                             650);

    GtkWidget* raiz = crear_panel_redimensionable(GTK_ORIENTATION_HORIZONTAL,
                                                  columna_izquierda,
                                                  columna_derecha,
                                                  930);

    if (out_tokens) *out_tokens = tokens;
    if (out_err_lex) *out_err_lex = err_lex;
    if (out_err_sin) *out_err_sin = err_sin;
    if (out_err_sem) *out_err_sem = err_sem;
    if (out_ast_text) *out_ast_text = ast_text;
    if (out_tabla_sim_text) *out_tabla_sim_text = tabla_sim_text;
    if (out_codigo_intermedio_text) *out_codigo_intermedio_text = codigo_intermedio_text;
    if (out_resumen_text) *out_resumen_text = resumen_text;
    if (out_python_text) *out_python_text = python_text;

    return raiz;
}


static void limpiar_paneles(GtkWidget* ventana)
{
    GtkWidget* tab_tokens = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_tokens");
    GtkWidget* tab_err_lex = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_lexicos");
    GtkWidget* tab_err_sin = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_sintacticos");
    GtkWidget* tab_err_sem = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_semanticos");
    GtkWidget* ast_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "ast_text_view");
    GtkWidget* tabla_sim_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tabla_simbolos_text_view");
    GtkWidget* codigo_intermedio_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "codigo_intermedio_text_view");
    GtkWidget* resumen_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "resumen_text_view");
    if (tab_tokens) ui_tabla_tokens_limpiar(tab_tokens);
    if (tab_err_lex) ui_tabla_errores_limpiar(tab_err_lex);
    if (tab_err_sin) ui_tabla_errores_generica_limpiar(tab_err_sin);
    if (tab_err_sem) ui_tabla_errores_generica_limpiar(tab_err_sem);

    establecer_texto_en_textview(ast_text, "");
    establecer_texto_en_textview(tabla_sim_text, "");
    establecer_texto_en_textview(codigo_intermedio_text, "");
    establecer_texto_en_textview(resumen_text, "");
}


static void cargar_errores_sintacticos(GtkWidget* tabla, const ListaErrores* lista)
{
    if (!tabla || !lista) return;

    ui_tabla_errores_generica_limpiar(tabla);

    for (size_t i = 0; i < lista->cantidad; i++) {
        const ErrorSintactico* e = &lista->datos[i];
        char detalle[64];
        snprintf(detalle, sizeof(detalle), "%d:%d",
                 e->ubicacion.linea_inicio,
                 e->ubicacion.columna_inicio);

        ui_tabla_errores_generica_agregar(
            tabla,
            (int)(i + 1),
            "Sintáctico",
            e->mensaje ? e->mensaje : "",
            detalle,
            e->ubicacion.linea_inicio,
            e->ubicacion.columna_inicio
        );
    }
}

static void cargar_errores_semanticos(GtkWidget* tabla, const ListaErroresSemanticos* lista)
{
    if (!tabla || !lista) return;

    ui_tabla_errores_generica_limpiar(tabla);

    for (size_t i = 0; i < lista->cantidad; i++) {
        const ErrorSemantico* e = &lista->datos[i];
        char detalle[64];
        snprintf(detalle, sizeof(detalle), "%d:%d",
                 e->ubicacion.linea_inicio,
                 e->ubicacion.columna_inicio);

        ui_tabla_errores_generica_agregar(
            tabla,
            (int)(i + 1),
            "Semántico",
            e->mensaje ? e->mensaje : "",
            detalle,
            e->ubicacion.linea_inicio,
            e->ubicacion.columna_inicio
        );
    }
}

static gboolean on_key_press(GtkWidget* w, GdkEventKey* e, gpointer user_data)
{
    (void)w;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    UiBusqueda* b = (UiBusqueda*)g_object_get_data(G_OBJECT(ventana), "buscador");
    if (!b) return FALSE;

    if ((e->state & GDK_CONTROL_MASK) && (e->keyval == GDK_KEY_f || e->keyval == GDK_KEY_F)) {
        ui_busqueda_mostrar(b, TRUE);
        return TRUE;
    }

    if ((e->state & GDK_CONTROL_MASK) && (e->keyval == GDK_KEY_l || e->keyval == GDK_KEY_L)) {
        GtkWidget* dialog = gtk_dialog_new_with_buttons(
            "Ir a línea", GTK_WINDOW(ventana),
            GTK_DIALOG_MODAL,
            "_Cancelar", GTK_RESPONSE_CANCEL,
            "_Ir", GTK_RESPONSE_ACCEPT,
            NULL
        );

        GtkWidget* box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
        GtkWidget* entry = gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Número de línea (ej: 15)");
        gtk_box_pack_start(GTK_BOX(box), entry, FALSE, FALSE, 8);
        gtk_widget_show_all(dialog);

        if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
            const char* t = gtk_entry_get_text(GTK_ENTRY(entry));
            int n = atoi(t);
            if (!ui_busqueda_ir_a_linea(b, n)) {
                GtkWidget* md = gtk_message_dialog_new(GTK_WINDOW(ventana),
                    GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
                    "Línea inválida. Verifica el número.");
                gtk_dialog_run(GTK_DIALOG(md));
                gtk_widget_destroy(md);
            }
        }

        gtk_widget_destroy(dialog);
        return TRUE;
    }

    if (e->keyval == GDK_KEY_Escape) {
        ui_busqueda_mostrar(b, FALSE);
        return TRUE;
    }

    return FALSE;
}

static void on_tokens_cursor_changed(GtkTreeView* tv, gpointer user_data)
{
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* editor = obtener_editor_para_archivos(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    GtkTreeSelection* sel = gtk_tree_view_get_selection(tv);
    GtkTreeModel* model = NULL;
    GtkTreeIter iter;

    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;

    int linea = 1, columna = 1, longitud = 1;
    gtk_tree_model_get(model, &iter,
        3, &linea,
        4, &columna,
        5, &longitud,
        -1
    );

    ir_a_y_resaltar(editor, linea, columna, longitud);

    if (lbl_estado) {
        char msg[200];
        snprintf(msg, sizeof(msg), "Token seleccionado → Línea %d, Columna %d", linea, columna);
        gtk_label_set_text(GTK_LABEL(lbl_estado), msg);
    }
}

static void on_tokens_row_activated(GtkTreeView* tv, GtkTreePath* path, GtkTreeViewColumn* col, gpointer user_data)
{
    (void)path;
    (void)col;
    on_tokens_cursor_changed(tv, user_data);
}

static void on_error_lexico_activated(GtkTreeView* tv, GtkTreePath* path, GtkTreeViewColumn* col, gpointer user_data)
{
    (void)path;
    (void)col;

    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* editor = obtener_editor_para_archivos(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    GtkTreeSelection* sel = gtk_tree_view_get_selection(tv);
    GtkTreeModel* model = NULL;
    GtkTreeIter iter;

    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;

    int linea = 1, columna = 1;
    char* lexema = NULL;
    gtk_tree_model_get(model, &iter,
        2, &lexema,
        3, &linea,
        4, &columna,
        -1
    );

    int len = (lexema && lexema[0]) ? (int)strlen(lexema) : 1;
    ir_a_y_resaltar(editor, linea, columna, len);

    if (lbl_estado) {
        char msg[220];
        snprintf(msg, sizeof(msg), "Error léxico → Línea %d, Columna %d", linea, columna);
        gtk_label_set_text(GTK_LABEL(lbl_estado), msg);
    }

    g_free(lexema);
}

static void on_error_generico_activated(GtkTreeView* tv, GtkTreePath* path, GtkTreeViewColumn* col, gpointer user_data)
{
    (void)path;
    (void)col;

    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* editor = obtener_editor_para_archivos(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    GtkTreeSelection* sel = gtk_tree_view_get_selection(tv);
    GtkTreeModel* model = NULL;
    GtkTreeIter iter;

    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;

    int linea = 1, columna = 1;
    char* tipo = NULL;
    gtk_tree_model_get(model, &iter,
        1, &tipo,
        4, &linea,
        5, &columna,
        -1
    );

    ir_a_y_resaltar(editor, linea, columna, 1);

    if (lbl_estado) {
        char msg[220];
        snprintf(msg, sizeof(msg), "Error %s → Línea %d, Columna %d",
                 (tipo ? tipo : ""), linea, columna);
        gtk_label_set_text(GTK_LABEL(lbl_estado), msg);
    }

    g_free(tipo);
}

static void conectar_interacciones(GtkWidget* ventana)
{
    GtkWidget* tab_tokens = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_tokens");
    GtkWidget* tab_err_lex = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_lexicos");
    GtkWidget* tab_err_sin = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_sintacticos");
    GtkWidget* tab_err_sem = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_semanticos");

    GtkWidget* tree_tokens = (GtkWidget*)g_object_get_data(G_OBJECT(tab_tokens), "treeview_tokens");
    GtkWidget* tree_err_lex = (GtkWidget*)g_object_get_data(G_OBJECT(tab_err_lex), "treeview_errores");
    GtkWidget* tree_err_sin = ui_tabla_errores_generica_obtener_treeview(tab_err_sin);
    GtkWidget* tree_err_sem = ui_tabla_errores_generica_obtener_treeview(tab_err_sem);

    if (tree_tokens) {
        g_signal_connect(tree_tokens, "cursor-changed", G_CALLBACK(on_tokens_cursor_changed), ventana);
        g_signal_connect(tree_tokens, "row-activated", G_CALLBACK(on_tokens_row_activated), ventana);
    }

    if (tree_err_lex) {
        g_signal_connect(tree_err_lex, "row-activated", G_CALLBACK(on_error_lexico_activated), ventana);
    }

    if (tree_err_sin) {
        g_signal_connect(tree_err_sin, "row-activated", G_CALLBACK(on_error_generico_activated), ventana);
    }

    if (tree_err_sem) {
        g_signal_connect(tree_err_sem, "row-activated", G_CALLBACK(on_error_generico_activated), ventana);
    }
}

static void abrir_configuracion_tema(GtkWidget* ventana)
{
    UiTemaConfig actual = *ui_tema_actual();

    GtkWidget* dlg = gtk_dialog_new_with_buttons(
        "Configuración del tema",
        GTK_WINDOW(ventana),
        GTK_DIALOG_MODAL,
        "Restablecer", 1001,
        "_Cancelar", GTK_RESPONSE_CANCEL,
        "_Aplicar y guardar", GTK_RESPONSE_ACCEPT,
        NULL
    );

    GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 10);
    gtk_box_pack_start(GTK_BOX(area), grid, TRUE, TRUE, 0);

    const char* etiquetas[] = {
        "Fondo ventana",
        "Fondo paneles",
        "Fondo selector / modo",
        "Fondo menú desplegable",
        "Borde",
        "Título",
        "Texto secundario",
        "Texto del menú",
        "Texto del selector",
        "Texto del editor",
        "Texto de pestañas",
        "Color primario",
        "Resaltado búsqueda",
        "Resaltado actual",
        "Color del cursor"
    };

    const char* valores[] = {
        actual.fondo_ventana,
        actual.fondo_panel,
        actual.fondo_selector,
        actual.fondo_menu_desplegable,
        actual.color_borde,
        actual.color_titulo,
        actual.color_texto_secundario,
        actual.color_texto_menu,
        actual.color_texto_selector,
        actual.color_texto_editor,
        actual.color_texto_pestanas,
        actual.color_primario,
        actual.color_resaltado_busqueda,
        actual.color_resaltado_actual,
        actual.color_cursor
    };

    const int total_colores = (int)(sizeof(etiquetas) / sizeof(etiquetas[0]));
    GtkWidget* botones[15];
    for (int i = 0; i < total_colores; i++) {
        GtkWidget* lbl = gtk_label_new(etiquetas[i]);
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);

        GdkRGBA color;
        gdk_rgba_parse(&color, valores[i]);

        botones[i] = gtk_color_button_new_with_rgba(&color);

        gtk_grid_attach(GTK_GRID(grid), lbl, 0, i, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), botones[i], 1, i, 1, 1);
    }

    GtkWidget* lbl_radio = gtk_label_new("Radio de bordes (0 = cuadrados)");
    gtk_widget_set_halign(lbl_radio, GTK_ALIGN_START);

    GtkWidget* spin_radio = gtk_spin_button_new_with_range(0, 30, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_radio), actual.radio_bordes);

    gtk_grid_attach(GTK_GRID(grid), lbl_radio, 0, total_colores, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_radio, 1, total_colores, 1, 1);

    gtk_widget_show_all(dlg);

    for (;;) {
        int resp = gtk_dialog_run(GTK_DIALOG(dlg));

        if (resp == 1001) {
            UiTemaConfig def;
            ui_tema_config_por_defecto(&def);

            const char* defs[] = {
                def.fondo_ventana,
                def.fondo_panel,
                def.fondo_selector,
                def.fondo_menu_desplegable,
                def.color_borde,
                def.color_titulo,
                def.color_texto_secundario,
                def.color_texto_menu,
                def.color_texto_selector,
                def.color_texto_editor,
                def.color_texto_pestanas,
                def.color_primario,
                def.color_resaltado_busqueda,
                def.color_resaltado_actual,
                def.color_cursor
            };

            for (int i = 0; i < total_colores; i++) {
                GdkRGBA color;
                gdk_rgba_parse(&color, defs[i]);
                gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(botones[i]), &color);
            }
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_radio), def.radio_bordes);
            continue;
        }

        if (resp == GTK_RESPONSE_ACCEPT) {
            UiTemaConfig nuevo = actual;

            char* destinos[] = {
                nuevo.fondo_ventana,
                nuevo.fondo_panel,
                nuevo.fondo_selector,
                nuevo.fondo_menu_desplegable,
                nuevo.color_borde,
                nuevo.color_titulo,
                nuevo.color_texto_secundario,
                nuevo.color_texto_menu,
                nuevo.color_texto_selector,
                nuevo.color_texto_editor,
                nuevo.color_texto_pestanas,
                nuevo.color_primario,
                nuevo.color_resaltado_busqueda,
                nuevo.color_resaltado_actual,
                nuevo.color_cursor
            };

            for (int i = 0; i < total_colores; i++) {
                GdkRGBA color;
                gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(botones[i]), &color);

                int r = (int)(color.red * 255.0 + 0.5);
                int g = (int)(color.green * 255.0 + 0.5);
                int b = (int)(color.blue * 255.0 + 0.5);

                snprintf(destinos[i], 16, "#%02X%02X%02X", r, g, b);
            }

            nuevo.radio_bordes = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_radio));

            ui_tema_guardar(&nuevo);
            ui_tema_aplicar(&nuevo);

            UiBusqueda* buscador = (UiBusqueda*)g_object_get_data(G_OBJECT(ventana), "buscador");
            if (buscador) {
                ui_busqueda_aplicar_tema(buscador,
                                         nuevo.color_resaltado_busqueda,
                                         nuevo.color_resaltado_actual);
            }

            GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
            if (lbl_estado) {
                gtk_label_set_text(GTK_LABEL(lbl_estado), "Tema actualizado.");
            }
        }

        break;
    }

    gtk_widget_destroy(dlg);
}

static void abrir_configuracion_fuente(GtkWidget* ventana)
{
    UiTemaConfig actual = *ui_tema_actual();

    GtkWidget* dlg = gtk_dialog_new_with_buttons(
        "Configuración de la fuente",
        GTK_WINDOW(ventana),
        GTK_DIALOG_MODAL,
        "Restablecer", 1001,
        "_Cancelar", GTK_RESPONSE_CANCEL,
        "_Aplicar y guardar", GTK_RESPONSE_ACCEPT,
        NULL
    );

    GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 10);
    gtk_box_pack_start(GTK_BOX(area), grid, TRUE, TRUE, 0);

    GtkWidget* lbl_fuente = gtk_label_new("Fuente de la interfaz");
    gtk_widget_set_halign(lbl_fuente, GTK_ALIGN_START);

    GtkWidget* btn_fuente = gtk_font_button_new_with_font(actual.fuente_familia);
    gtk_font_button_set_use_size(GTK_FONT_BUTTON(btn_fuente), FALSE);
    gtk_font_button_set_show_size(GTK_FONT_BUTTON(btn_fuente), FALSE);
    gtk_font_button_set_show_style(GTK_FONT_BUTTON(btn_fuente), TRUE);

    GtkWidget* lbl_tamano = gtk_label_new("Tamaño de fuente");
    gtk_widget_set_halign(lbl_tamano, GTK_ALIGN_START);

    GtkWidget* spin_tamano = gtk_spin_button_new_with_range(8, 48, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_tamano), actual.fuente_tamano);

    GtkWidget* ayuda = gtk_label_new("Sugerencia: para el código se ve muy bien una fuente monoespaciada como JetBrains Mono, Consolas o Cascadia Code.");
    gtk_widget_set_halign(ayuda, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(ayuda), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(ayuda), "subtitulo");

    gtk_grid_attach(GTK_GRID(grid), lbl_fuente, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), btn_fuente, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), lbl_tamano, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_tamano, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ayuda, 0, 2, 2, 1);

    gtk_widget_show_all(dlg);

    for (;;) {
        int resp = gtk_dialog_run(GTK_DIALOG(dlg));

        if (resp == 1001) {
            UiTemaConfig def;
            ui_tema_config_por_defecto(&def);
            gtk_font_button_set_font_name(GTK_FONT_BUTTON(btn_fuente), def.fuente_familia);
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_tamano), def.fuente_tamano);
            continue;
        }

        if (resp == GTK_RESPONSE_ACCEPT) {
            UiTemaConfig nuevo = actual;
            const char* fuente = gtk_font_button_get_font_name(GTK_FONT_BUTTON(btn_fuente));

            if (fuente && fuente[0]) {
                g_strlcpy(nuevo.fuente_familia, fuente, sizeof(nuevo.fuente_familia));
            }

            nuevo.fuente_tamano = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_tamano));

            ui_tema_guardar(&nuevo);
            ui_tema_aplicar(&nuevo);

            UiBusqueda* buscador = (UiBusqueda*)g_object_get_data(G_OBJECT(ventana), "buscador");
            if (buscador) {
                ui_busqueda_aplicar_tema(buscador,
                                         nuevo.color_resaltado_busqueda,
                                         nuevo.color_resaltado_actual);
            }

            GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
            if (lbl_estado) {
                gtk_label_set_text(GTK_LABEL(lbl_estado), "Fuente actualizada.");
            }
        }

        break;
    }

    gtk_widget_destroy(dlg);
}

static void accion_abrir(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);

    GtkWidget* editor = obtener_editor_para_archivos(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
    RutaActualHolder* holder = (RutaActualHolder*)g_object_get_data(G_OBJECT(ventana), "ruta_actual_holder");

    if (ui_archivos_abrir_dialogo(GTK_WINDOW(ventana), obtener_buffer_editor(editor), &holder->ruta)) {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Archivo abierto.");
        actualizar_titulo(GTK_WINDOW(ventana), holder->ruta);
    } else {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Abrir cancelado.");
    }
}

static void accion_guardar(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);

    GtkWidget* editor = obtener_editor_para_archivos(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
    RutaActualHolder* holder = (RutaActualHolder*)g_object_get_data(G_OBJECT(ventana), "ruta_actual_holder");

    if (ui_archivos_guardar_dialogo(GTK_WINDOW(ventana), obtener_buffer_editor(editor), &holder->ruta, FALSE)) {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Archivo guardado.");
        actualizar_titulo(GTK_WINDOW(ventana), holder->ruta);
    } else {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Guardar cancelado.");
    }
}

static void accion_guardar_como(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);

    GtkWidget* editor = obtener_editor_para_archivos(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
    RutaActualHolder* holder = (RutaActualHolder*)g_object_get_data(G_OBJECT(ventana), "ruta_actual_holder");

    if (ui_archivos_guardar_dialogo(GTK_WINDOW(ventana), obtener_buffer_editor(editor), &holder->ruta, TRUE)) {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Archivo guardado como.");
        actualizar_titulo(GTK_WINDOW(ventana), holder->ruta);
    } else {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Guardar como cancelado.");
    }
}

static void accion_exportar_tokens(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* tab = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_tokens");
    GtkWidget* lbl = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    if (ui_exportar_tokens_csv(GTK_WINDOW(ventana), tab))
        gtk_label_set_text(GTK_LABEL(lbl), "Tokens exportados a CSV.");
    else
        gtk_label_set_text(GTK_LABEL(lbl), "Exportación de tokens cancelada o fallida.");
}

static void accion_exportar_err_lex(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* tab = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_lexicos");
    GtkWidget* lbl = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    if (ui_exportar_errores_csv(GTK_WINDOW(ventana), tab))
        gtk_label_set_text(GTK_LABEL(lbl), "Errores léxicos exportados a CSV.");
    else
        gtk_label_set_text(GTK_LABEL(lbl), "Exportación de errores léxicos cancelada o fallida.");
}

static void accion_exportar_err_sin(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* tab = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_sintacticos");
    GtkWidget* lbl = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    if (ui_exportar_tabla_generica_csv(GTK_WINDOW(ventana), tab,
                                       "Exportar Errores Sintácticos a CSV",
                                       "errores_sintacticos.csv")) {
        gtk_label_set_text(GTK_LABEL(lbl), "Errores sintácticos exportados a CSV.");
    } else {
        gtk_label_set_text(GTK_LABEL(lbl), "Exportación de errores sintácticos cancelada o fallida.");
    }
}

static void accion_exportar_err_sem(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* tab = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_semanticos");
    GtkWidget* lbl = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    if (ui_exportar_tabla_generica_csv(GTK_WINDOW(ventana), tab,
                                       "Exportar Errores Semánticos a CSV",
                                       "errores_semanticos.csv")) {
        gtk_label_set_text(GTK_LABEL(lbl), "Errores semánticos exportados a CSV.");
    } else {
        gtk_label_set_text(GTK_LABEL(lbl), "Exportación de errores semánticos cancelada o fallida.");
    }
}

static void accion_exportar_ast(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "ast_text_view");
    GtkWidget* lbl = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    if (ui_exportar_texto_txt(GTK_WINDOW(ventana), text,
                              "Exportar AST a TXT", "ast.txt")) {
        gtk_label_set_text(GTK_LABEL(lbl), "AST exportado a TXT.");
    } else {
        gtk_label_set_text(GTK_LABEL(lbl), "Exportación del AST cancelada o fallida.");
    }
}

static void accion_configuracion(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    abrir_configuracion_tema(GTK_WIDGET(user_data));
}

static void accion_configuracion_fuente(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    abrir_configuracion_fuente(GTK_WIDGET(user_data));
}

static void accion_salir(GtkMenuItem* mi, gpointer user_data)
{
    (void)mi;
    gtk_window_close(GTK_WINDOW(user_data));
}

static GtkWidget* crear_menu(GtkWidget* ventana)
{
    GtkWidget* menu_bar = gtk_menu_bar_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(menu_bar), "menu_bar");

    GtkWidget* menu_archivo = gtk_menu_new();
    GtkWidget* item_archivo = gtk_menu_item_new_with_label("Archivo");

    GtkWidget* menu_exportar = gtk_menu_new();
    GtkWidget* item_exportar = gtk_menu_item_new_with_label("Exportar");

    GtkWidget* menu_config = gtk_menu_new();
    GtkWidget* item_config = gtk_menu_item_new_with_label("Configuración");

    GtkWidget* item_abrir = gtk_menu_item_new_with_label("Abrir...");
    GtkWidget* item_guardar = gtk_menu_item_new_with_label("Guardar");
    GtkWidget* item_guardar_como = gtk_menu_item_new_with_label("Guardar como...");
    GtkWidget* item_salir = gtk_menu_item_new_with_label("Salir");

    GtkWidget* item_exp_tokens = gtk_menu_item_new_with_label("Tokens a CSV...");
    GtkWidget* item_exp_err_lex = gtk_menu_item_new_with_label("Errores léxicos a CSV...");
    GtkWidget* item_exp_err_sin = gtk_menu_item_new_with_label("Errores sintácticos a CSV...");
    GtkWidget* item_exp_err_sem = gtk_menu_item_new_with_label("Errores semánticos a CSV...");
    GtkWidget* item_exp_ast = gtk_menu_item_new_with_label("AST a TXT...");

    GtkWidget* item_tema = gtk_menu_item_new_with_label("Tema...");
    GtkWidget* item_fuente = gtk_menu_item_new_with_label("Fuente...");

    gtk_menu_shell_append(GTK_MENU_SHELL(menu_archivo), item_abrir);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_archivo), item_guardar);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_archivo), item_guardar_como);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_archivo), gtk_separator_menu_item_new());
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_archivo), item_salir);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu_exportar), item_exp_tokens);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_exportar), item_exp_err_lex);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_exportar), item_exp_err_sin);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_exportar), item_exp_err_sem);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_exportar), item_exp_ast);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu_config), item_tema);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_config), item_fuente);

    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_archivo), menu_archivo);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_exportar), menu_exportar);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_config), menu_config);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu_bar), item_archivo);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_bar), item_exportar);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_bar), item_config);

    g_signal_connect(item_abrir, "activate", G_CALLBACK(accion_abrir), ventana);
    g_signal_connect(item_guardar, "activate", G_CALLBACK(accion_guardar), ventana);
    g_signal_connect(item_guardar_como, "activate", G_CALLBACK(accion_guardar_como), ventana);
    g_signal_connect(item_salir, "activate", G_CALLBACK(accion_salir), ventana);

    g_signal_connect(item_exp_tokens, "activate", G_CALLBACK(accion_exportar_tokens), ventana);
    g_signal_connect(item_exp_err_lex, "activate", G_CALLBACK(accion_exportar_err_lex), ventana);
    g_signal_connect(item_exp_err_sin, "activate", G_CALLBACK(accion_exportar_err_sin), ventana);
    g_signal_connect(item_exp_err_sem, "activate", G_CALLBACK(accion_exportar_err_sem), ventana);
    g_signal_connect(item_exp_ast, "activate", G_CALLBACK(accion_exportar_ast), ventana);

    g_signal_connect(item_tema, "activate", G_CALLBACK(accion_configuracion), ventana);
    g_signal_connect(item_fuente, "activate", G_CALLBACK(accion_configuracion_fuente), ventana);

    return menu_bar;
}

static char* crear_resumen_integral(const ResultadoLexico* lexico,
                                    const ResultadoSemanticoIntegrado* semantico)
{
    GString* out = g_string_new("");

    g_string_append(out, "Resumen integral del compilador\n");
    g_string_append(out, "============================================================\n");

    if (lexico) {
        g_string_append_printf(out, "Tokens detectados: %zu\n", lexico->cantidad_tokens);
        g_string_append_printf(out, "Errores léxicos: %zu\n", lexico->cantidad_errores);
    }

    if (!semantico) {
        g_string_append(out, "No hay resultado sintáctico ni semántico disponible.\n");
        return g_string_free(out, FALSE);
    }

    g_string_append_printf(out, "Código de sintaxis: %d\n", semantico->codigo_sintaxis);
    g_string_append_printf(out, "Errores sintácticos: %zu\n", semantico->parseo.errores.cantidad);

    if (semantico->parseo.errores.cantidad > 0 || semantico->codigo_sintaxis != 0) {
        g_string_append(out, "Semántica: no ejecutada completamente porque la sintaxis no fue válida.\n");
    } else {
        g_string_append_printf(out, "Código de semántica: %d\n", semantico->codigo_semantica);
        g_string_append_printf(out, "Errores semánticos: %zu\n", semantico->semantico.errores.cantidad);
        size_t cantidad_ambitos_integral = contar_ambitos_en_reporte(semantico->tabla_simbolos_texto);
        if (cantidad_ambitos_integral == 0) cantidad_ambitos_integral = semantico->semantico.tabla.profundidad;
        g_string_append_printf(out, "Ámbitos detectados: %zu\n", cantidad_ambitos_integral);
    }

    g_string_append(out, "\nModo de trabajo actual\n");
    g_string_append(out, "------------------------------------------------------------\n");
    g_string_append(out, "• Editor C principal grande.\n");
    g_string_append(out, "• Traducción bidireccional C ↔ Python.\n");
    g_string_append(out, "• AST visible en su propio panel.\n");
    g_string_append(out, "• Código intermedio visible en su propio panel.\n");
    g_string_append(out, "• Todos los paneles visibles al mismo tiempo.\n");
    g_string_append(out, "• Actualización automática al escribir.\n");

    return g_string_free(out, FALSE);
}

static gboolean obtener_bandera(GtkWidget* ventana, const char* clave)
{
    return GPOINTER_TO_INT(g_object_get_data(G_OBJECT(ventana), clave)) != 0;
}

static void establecer_bandera(GtkWidget* ventana, const char* clave, gboolean valor)
{
    g_object_set_data(G_OBJECT(ventana), clave, GINT_TO_POINTER(valor ? 1 : 0));
}

static void actualizar_panel_c_desde_python(GtkWidget* ventana, const char* texto_python)
{
    GtkWidget* editor_c = obtener_editor_principal(ventana);
    if (!editor_c) return;

    char* codigo_c = ui_traductor_traducir_python_a_c(texto_python ? texto_python : "");
    establecer_bandera(ventana, "sincronizando_hacia_c", TRUE);
    establecer_texto_en_textview(editor_c, codigo_c ? codigo_c : "");
    establecer_bandera(ventana, "sincronizando_hacia_c", FALSE);
    g_free(codigo_c);
}

static void on_python_buffer_changed(GtkTextBuffer* buffer, gpointer user_data)
{
    GtkWidget* ventana = GTK_WIDGET(user_data);
    if (obtener_bandera(ventana, "sincronizando_hacia_python")) {
        return;
    }

    char* texto_python = obtener_texto_buffer(buffer);
    actualizar_panel_c_desde_python(ventana, texto_python);

    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
    if (lbl_estado) {
        gtk_label_set_text(
            GTK_LABEL(lbl_estado),
            "Sincronizando Python → C automáticamente y relanzando el análisis completo."
        );
    }

    g_free(texto_python);
}

static void actualizar_panel_python(GtkWidget* ventana, const char* texto_c)
{
    GtkWidget* python_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "python_text_view");
    if (!python_text) return;

    char* codigo_python = ui_traductor_traducir_c_a_python(texto_c ? texto_c : "");
    establecer_bandera(ventana, "sincronizando_hacia_python", TRUE);
    establecer_texto_en_textview(python_text, codigo_python ? codigo_python : "");
    establecer_bandera(ventana, "sincronizando_hacia_python", FALSE);
    g_free(codigo_python);
}

static void ejecutar_analisis_completo(GtkWidget* ventana)
{
    GtkWidget* editor = obtener_editor_principal(ventana);
    GtkWidget* tab_tokens = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_tokens");
    GtkWidget* tab_err_lex = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_lexicos");
    GtkWidget* tab_err_sin = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_sintacticos");
    GtkWidget* tab_err_sem = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tab_errores_semanticos");
    GtkWidget* ast_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "ast_text_view");
    GtkWidget* tabla_sim_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "tabla_simbolos_text_view");
    GtkWidget* codigo_intermedio_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "codigo_intermedio_text_view");
    GtkWidget* resumen_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "resumen_text_view");
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");
    RutaActualHolder* holder = (RutaActualHolder*)g_object_get_data(G_OBJECT(ventana), "ruta_actual_holder");

    char* texto = obtener_texto_editor(editor);
    if (!texto) {
        if (lbl_estado) {
            gtk_label_set_text(GTK_LABEL(lbl_estado), "No pude leer el texto del editor principal.");
        }
        return;
    }

    gboolean vacio = TRUE;
    for (const char* p = texto; *p; ++p) {
        if (!g_ascii_isspace(*p)) {
            vacio = FALSE;
            break;
        }
    }

    limpiar_paneles(ventana);

    if (vacio) {
        actualizar_panel_python(ventana, "");
        establecer_texto_en_textview(ast_text, "Escribe código en C o Python para ver el AST aquí.");
        establecer_texto_en_textview(tabla_sim_text, "La tabla de símbolos aparecerá cuando exista una entrada válida para el análisis.");
        establecer_texto_en_textview(codigo_intermedio_text, "El código intermedio aparecerá aquí cuando el AST sea válido y la sintaxis no tenga errores.");
        establecer_texto_en_textview(resumen_text, "Panel listo. En cuanto escribas código, todos los resultados se actualizarán automáticamente.");
        if (lbl_estado) {
            gtk_label_set_text(GTK_LABEL(lbl_estado), "Actualización automática activa. Esperando código en el editor principal.");
        }
        g_free(texto);
        return;
    }

    actualizar_panel_python(ventana, texto);

    ResultadoLexico resultado_lexico;
    int rc_lexico = analizar_texto(texto, &resultado_lexico);
    if (rc_lexico != 0) {
        actualizar_panel_python(ventana, texto);
        establecer_texto_en_textview(ast_text, "No se pudo ejecutar el análisis léxico.");
        establecer_texto_en_textview(tabla_sim_text, "Sin datos disponibles.");
        establecer_texto_en_textview(codigo_intermedio_text, "Sin datos disponibles.");
        establecer_texto_en_textview(resumen_text, "Error interno durante la fase léxica.");
        if (lbl_estado) {
            gtk_label_set_text(GTK_LABEL(lbl_estado), "Error interno al ejecutar el análisis léxico.");
        }
        g_free(texto);
        return;
    }

    ui_tabla_tokens_cargar_resultado(tab_tokens, &resultado_lexico);
    ui_tabla_errores_cargar_resultado(tab_err_lex, &resultado_lexico);

    ResultadoSemanticoIntegrado resultado_semantico;
    analizar_texto_semantico_integrado(holder && holder->ruta ? holder->ruta : "(editor)", texto, &resultado_semantico);

    cargar_errores_sintacticos(tab_err_sin, &resultado_semantico.parseo.errores);
    establecer_texto_en_textview(ast_text,
                                 resultado_semantico.ast_texto ? resultado_semantico.ast_texto : "(Sin AST disponible)");
    establecer_texto_en_textview(codigo_intermedio_text,
                                 resultado_semantico.codigo_intermedio_texto
                                     ? resultado_semantico.codigo_intermedio_texto
                                     : "(Sin código intermedio disponible)");

    if (resultado_semantico.parseo.errores.cantidad > 0 || resultado_semantico.codigo_sintaxis != 0) {
        establecer_texto_en_textview(
            tabla_sim_text,
            "La tabla de símbolos no se generó porque existen errores sintácticos o la fase de sintaxis no terminó correctamente."
        );
    } else {
        cargar_errores_semanticos(tab_err_sem, &resultado_semantico.semantico.errores);
        if (resultado_semantico.tabla_simbolos_texto && resultado_semantico.tabla_simbolos_texto[0] != '\0') {
            establecer_texto_en_textview(tabla_sim_text, resultado_semantico.tabla_simbolos_texto);
        } else {
            char* tabla_texto = tabla_simbolos_a_texto(&resultado_semantico.semantico.tabla);
            establecer_texto_en_textview(tabla_sim_text, tabla_texto);
            g_free(tabla_texto);
        }
    }

    char* resumen = crear_resumen_integral(&resultado_lexico, &resultado_semantico);
    establecer_texto_en_textview(resumen_text, resumen);
    g_free(resumen);

    if (lbl_estado) {
        char estado[512];
        snprintf(
            estado,
            sizeof(estado),
            "Autoanálisis activo → Tokens: %zu | Err. léxicos: %zu | Err. sintácticos: %zu | Err. semánticos: %zu",
            resultado_lexico.cantidad_tokens,
            resultado_lexico.cantidad_errores,
            resultado_semantico.parseo.errores.cantidad,
            (resultado_semantico.parseo.errores.cantidad > 0 || resultado_semantico.codigo_sintaxis != 0)
                ? 0u
                : resultado_semantico.semantico.errores.cantidad
        );
        gtk_label_set_text(GTK_LABEL(lbl_estado), estado);
    }

    resultado_semantico_integrado_liberar(&resultado_semantico);
    liberar_resultado(&resultado_lexico);
    g_free(texto);
}

static gboolean ejecutar_reanalisis_diferida(gpointer user_data)
{
    GtkWidget* ventana = GTK_WIDGET(user_data);
    g_object_set_data(G_OBJECT(ventana), "timer_reanalisis", NULL);
    ejecutar_analisis_completo(ventana);
    return G_SOURCE_REMOVE;
}

static void programar_reanalisis(GtkWidget* ventana)
{
    guint timer_id = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(ventana), "timer_reanalisis"));
    if (timer_id != 0) {
        g_source_remove(timer_id);
    }

    timer_id = g_timeout_add(300, ejecutar_reanalisis_diferida, ventana);
    g_object_set_data(G_OBJECT(ventana), "timer_reanalisis", GUINT_TO_POINTER(timer_id));
}

static void on_editor_buffer_changed(GtkTextBuffer* buffer, gpointer user_data)
{
    (void)buffer;
    programar_reanalisis(GTK_WIDGET(user_data));
}

static void al_click_analizar(GtkButton* btn, gpointer user_data)
{
    (void)btn;
    ejecutar_analisis_completo(GTK_WIDGET(user_data));
}

static void al_click_limpiar(GtkButton* btn, gpointer user_data)
{
    (void)btn;
    GtkWidget* ventana = GTK_WIDGET(user_data);
    GtkWidget* editor = obtener_editor_principal(ventana);
    GtkWidget* lbl_estado = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "lbl_estado");

    if (editor) {
        GtkTextBuffer* buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor));
        gtk_text_buffer_set_text(buffer, "", -1);
    }

    GtkWidget* python_text = (GtkWidget*)g_object_get_data(G_OBJECT(ventana), "python_text_view");
    establecer_texto_en_textview(python_text, "");

    limpiar_paneles(ventana);
    if (lbl_estado) {
        gtk_label_set_text(GTK_LABEL(lbl_estado), "Editor principal y paneles limpiados.");
    }
}

GtkWidget* ui_ventana_principal_crear(GtkApplication* app)
{
    GtkWidget* ventana = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(ventana), "Yeylen Acosta 1-19-1201");
    gtk_window_set_default_size(GTK_WINDOW(ventana), 1540, 920);
    gtk_window_set_position(GTK_WINDOW(ventana), GTK_WIN_POS_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(ventana), "ventana_raiz");

    RutaActualHolder* holder = (RutaActualHolder*)calloc(1, sizeof(RutaActualHolder));
    g_object_set_data_full(G_OBJECT(ventana), "ruta_actual_holder", holder, ruta_actual_holder_destruir);

    GtkWidget* contenedor = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(contenedor), 12);

    GtkWidget* menu = crear_menu(ventana);
    GtkWidget* barra = crear_barra_superior(ventana);
    GtkWidget* editor = crear_editor_texto(ventana);
    GtkWidget* panel_editor = crear_panel_con_titulo(
        "Código fuente en C",
        "Panel principal del compilador. Si escribes aquí se actualiza Python; si escribes en Python, este panel también se reconstruye automáticamente.",
        editor,
        320
    );

    GtkWidget* tab_tokens = NULL;
    GtkWidget* tab_err_lex = NULL;
    GtkWidget* tab_err_sin = NULL;
    GtkWidget* tab_err_sem = NULL;
    GtkWidget* ast_text = NULL;
    GtkWidget* tabla_sim_text = NULL;
    GtkWidget* codigo_intermedio_text = NULL;
    GtkWidget* resumen_text = NULL;
    GtkWidget* python_text = NULL;

    GtkWidget* paneles_resultado = crear_panel_resultados(&tab_tokens,
                                                          &tab_err_lex,
                                                          &tab_err_sin,
                                                          &tab_err_sem,
                                                          &ast_text,
                                                          &tabla_sim_text,
                                                          &codigo_intermedio_text,
                                                          &resumen_text,
                                                          &python_text);

    GtkWidget* espacio_trabajo = crear_panel_redimensionable(GTK_ORIENTATION_VERTICAL,
                                                             panel_editor,
                                                             paneles_resultado,
                                                             310);

    GtkWidget* caja_botones = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(caja_botones), "panel_botones");

    GtkWidget* btn_analizar = gtk_button_new_with_label("Actualizar ahora");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_analizar), "boton_principal");

    GtkWidget* btn_limpiar = gtk_button_new_with_label("Limpiar editor y paneles");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_limpiar), "boton_secundario");

    GtkWidget* lbl_auto = gtk_label_new("Actualización automática bidireccional activada.");
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_auto), "subtitulo");
    gtk_widget_set_halign(lbl_auto, GTK_ALIGN_START);

    gtk_box_pack_start(GTK_BOX(caja_botones), btn_analizar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(caja_botones), btn_limpiar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(caja_botones), lbl_auto, FALSE, FALSE, 8);

    GtkWidget* lbl_estado = NULL;
    GtkWidget* barra_estado = crear_barra_estado(&lbl_estado);

    gtk_box_pack_start(GTK_BOX(contenedor), menu, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(contenedor), barra, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(contenedor), espacio_trabajo, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(contenedor), caja_botones, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(contenedor), barra_estado, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(ventana), contenedor);

    g_object_set_data(G_OBJECT(ventana), "editor_contenedor", editor);
    g_object_set_data(G_OBJECT(ventana), "tab_tokens", tab_tokens);
    g_object_set_data(G_OBJECT(ventana), "tab_errores_lexicos", tab_err_lex);
    g_object_set_data(G_OBJECT(ventana), "tab_errores_sintacticos", tab_err_sin);
    g_object_set_data(G_OBJECT(ventana), "tab_errores_semanticos", tab_err_sem);
    g_object_set_data(G_OBJECT(ventana), "ast_text_view", ast_text);
    g_object_set_data(G_OBJECT(ventana), "tabla_simbolos_text_view", tabla_sim_text);
    g_object_set_data(G_OBJECT(ventana), "codigo_intermedio_text_view", codigo_intermedio_text);
    g_object_set_data(G_OBJECT(ventana), "resumen_text_view", resumen_text);
    g_object_set_data(G_OBJECT(ventana), "python_text_view", python_text);
    g_object_set_data(G_OBJECT(ventana), "lbl_estado", lbl_estado);
    g_object_set_data(G_OBJECT(ventana), "btn_analizar", btn_analizar);
    g_object_set_data(G_OBJECT(ventana), "btn_limpiar", btn_limpiar);

    g_signal_connect(btn_analizar, "clicked", G_CALLBACK(al_click_analizar), ventana);
    g_signal_connect(btn_limpiar, "clicked", G_CALLBACK(al_click_limpiar), ventana);
    g_signal_connect(ventana, "key-press-event", G_CALLBACK(on_key_press), ventana);

    GtkWidget* editor_principal = obtener_editor_principal(ventana);
    if (editor_principal) {
        GtkTextBuffer* buffer_editor = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor_principal));
        g_signal_connect(buffer_editor, "changed", G_CALLBACK(on_editor_buffer_changed), ventana);
    }

    if (python_text) {
        GtkTextBuffer* buffer_python = gtk_text_view_get_buffer(GTK_TEXT_VIEW(python_text));
        g_signal_connect(buffer_python, "changed", G_CALLBACK(on_python_buffer_changed), ventana);
    }

    conectar_interacciones(ventana);
    actualizar_titulo(GTK_WINDOW(ventana), NULL);
    ejecutar_analisis_completo(ventana);

    return ventana;
}
