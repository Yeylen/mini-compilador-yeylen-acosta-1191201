#include "ui_editor_codigo.h"

#include <stdio.h>
#include <string.h>

typedef struct UiEditorCodigo {
    GtkWidget* raiz;
    GtkWidget* scroller_lineas;
    GtkWidget* scroller_editor;
    GtkWidget* vista_lineas;
    GtkWidget* vista_texto;
} UiEditorCodigo;

static void ajustar_ancho_lineas(UiEditorCodigo* editor, int cantidad_lineas)
{
    if (!editor || !editor->vista_lineas) return;

    int digitos = 1;
    int valor = cantidad_lineas;
    while (valor >= 10) {
        valor /= 10;
        digitos++;
    }

    int ancho = 24 + (digitos * 10);
    gtk_widget_set_size_request(editor->vista_lineas, ancho, -1);
}

void ui_editor_codigo_actualizar_lineas(UiEditorCodigo* editor)
{
    if (!editor || !editor->vista_texto || !editor->vista_lineas) return;

    GtkTextBuffer* buffer_texto = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor->vista_texto));
    GtkTextBuffer* buffer_lineas = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor->vista_lineas));

    int cantidad_lineas = gtk_text_buffer_get_line_count(buffer_texto);
    if (cantidad_lineas < 1) cantidad_lineas = 1;

    GString* lineas = g_string_new("");
    for (int i = 1; i <= cantidad_lineas; ++i) {
        g_string_append_printf(lineas, "%d", i);
        if (i < cantidad_lineas) {
            g_string_append_c(lineas, '\n');
        }
    }

    gtk_text_buffer_set_text(buffer_lineas, lineas->str, -1);
    ajustar_ancho_lineas(editor, cantidad_lineas);
    g_string_free(lineas, TRUE);
}

static void al_cambiar_buffer(GtkTextBuffer* buffer, gpointer user_data)
{
    (void)buffer;
    ui_editor_codigo_actualizar_lineas((UiEditorCodigo*)user_data);
}

static GtkWidget* crear_vista_texto_base(gboolean editable)
{
    GtkWidget* vista = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(vista), GTK_WRAP_NONE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(vista), TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(vista), 8);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(vista), 8);
    gtk_text_view_set_pixels_above_lines(GTK_TEXT_VIEW(vista), 1);
    gtk_text_view_set_pixels_below_lines(GTK_TEXT_VIEW(vista), 1);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(vista), editable);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(vista), editable);
    gtk_style_context_add_class(gtk_widget_get_style_context(vista), editable ? "editor" : "editor_lineas");
    return vista;
}

UiEditorCodigo* ui_editor_codigo_crear(gboolean editable)
{
    UiEditorCodigo* editor = g_new0(UiEditorCodigo, 1);

    editor->raiz = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_hexpand(editor->raiz, TRUE);
    gtk_widget_set_vexpand(editor->raiz, TRUE);

    editor->scroller_lineas = gtk_scrolled_window_new(NULL, NULL);
    editor->scroller_editor = gtk_scrolled_window_new(NULL, NULL);

    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(editor->scroller_lineas),
                                   GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(editor->scroller_editor),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);

    editor->vista_lineas = crear_vista_texto_base(FALSE);
    gtk_text_view_set_justification(GTK_TEXT_VIEW(editor->vista_lineas), GTK_JUSTIFY_RIGHT);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(editor->vista_lineas), 4);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(editor->vista_lineas), 6);
    gtk_widget_set_can_focus(editor->vista_lineas, FALSE);

    editor->vista_texto = crear_vista_texto_base(editable);

    gtk_container_add(GTK_CONTAINER(editor->scroller_lineas), editor->vista_lineas);
    gtk_container_add(GTK_CONTAINER(editor->scroller_editor), editor->vista_texto);

    GtkAdjustment* ajuste_vertical = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(editor->scroller_editor));
    gtk_scrolled_window_set_vadjustment(GTK_SCROLLED_WINDOW(editor->scroller_lineas), ajuste_vertical);

    gtk_box_pack_start(GTK_BOX(editor->raiz), editor->scroller_lineas, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(editor->raiz), editor->scroller_editor, TRUE, TRUE, 0);

    g_object_set_data(G_OBJECT(editor->raiz), "editor_texto", editor->vista_texto);
    g_object_set_data(G_OBJECT(editor->raiz), "editor_lineas", editor->vista_lineas);
    g_object_set_data_full(G_OBJECT(editor->raiz), "ui_editor_codigo", editor, (GDestroyNotify)ui_editor_codigo_destruir);

    GtkTextBuffer* buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor->vista_texto));
    g_signal_connect(buffer, "changed", G_CALLBACK(al_cambiar_buffer), editor);

    ui_editor_codigo_actualizar_lineas(editor);
    return editor;
}

GtkWidget* ui_editor_codigo_widget(UiEditorCodigo* editor)
{
    return editor ? editor->raiz : NULL;
}

GtkWidget* ui_editor_codigo_obtener_textview(UiEditorCodigo* editor)
{
    return editor ? editor->vista_texto : NULL;
}

GtkTextBuffer* ui_editor_codigo_obtener_buffer(UiEditorCodigo* editor)
{
    return editor ? gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor->vista_texto)) : NULL;
}

void ui_editor_codigo_establecer_texto(UiEditorCodigo* editor, const char* texto)
{
    if (!editor || !editor->vista_texto) return;
    GtkTextBuffer* buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor->vista_texto));
    gtk_text_buffer_set_text(buffer, texto ? texto : "", -1);
    ui_editor_codigo_actualizar_lineas(editor);
}

char* ui_editor_codigo_obtener_texto(UiEditorCodigo* editor)
{
    if (!editor || !editor->vista_texto) return g_strdup("");

    GtkTextBuffer* buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor->vista_texto));
    GtkTextIter inicio, fin;
    gtk_text_buffer_get_bounds(buffer, &inicio, &fin);
    return gtk_text_buffer_get_text(buffer, &inicio, &fin, FALSE);
}

void ui_editor_codigo_destruir(UiEditorCodigo* editor)
{
    if (!editor) return;
    g_free(editor);
}
