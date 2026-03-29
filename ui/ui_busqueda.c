#include "ui_busqueda.h"

#include <string.h>
#include <stdlib.h>

struct UiBusqueda {
    GtkWidget* text_view;
    GtkTextBuffer* buffer;

    GtkWidget* barra;
    GtkWidget* entry;
    GtkWidget* btn_prev;
    GtkWidget* btn_next;
    GtkWidget* btn_close;
    GtkWidget* lbl_info;

    GtkTextTag* tag_match;
    GtkTextTag* tag_current;

    char* query;
    gboolean visible;

    GtkTextIter last_start;
    GtkTextIter last_end;
    gboolean has_last;
};

static void limpiar_tags(UiBusqueda* b)
{
    GtkTextIter start, end;
    gtk_text_buffer_get_start_iter(b->buffer, &start);
    gtk_text_buffer_get_end_iter(b->buffer, &end);
    gtk_text_buffer_remove_tag(b->buffer, b->tag_match, &start, &end);
    gtk_text_buffer_remove_tag(b->buffer, b->tag_current, &start, &end);
}

void ui_busqueda_aplicar_tema(UiBusqueda* b,
                              const char* color_resaltado,
                              const char* color_actual)
{
    if (!b) return;

    g_object_set(b->tag_match,
                 "background", color_resaltado ? color_resaltado : "#FFF3A0",
                 NULL);

    g_object_set(b->tag_current,
                 "background", color_actual ? color_actual : "#FFD34D",
                 "weight", PANGO_WEIGHT_BOLD,
                 NULL);
}

static void aplicar_current(UiBusqueda* b, GtkTextIter* s, GtkTextIter* e)
{
    GtkTextIter start, end;
    gtk_text_buffer_get_start_iter(b->buffer, &start);
    gtk_text_buffer_get_end_iter(b->buffer, &end);
    gtk_text_buffer_remove_tag(b->buffer, b->tag_current, &start, &end);

    gtk_text_buffer_apply_tag(b->buffer, b->tag_current, s, e);

    gtk_text_buffer_select_range(b->buffer, s, e);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(b->text_view), s, 0.15, FALSE, 0, 0);

    b->last_start = *s;
    b->last_end = *e;
    b->has_last = TRUE;
}

static int contar_y_resaltar(UiBusqueda* b)
{
    limpiar_tags(b);

    if (!b->query || b->query[0] == '\0') {
        gtk_label_set_text(GTK_LABEL(b->lbl_info), "");
        b->has_last = FALSE;
        return 0;
    }

    GtkTextIter start, match_start, match_end;
    gtk_text_buffer_get_start_iter(b->buffer, &start);

    int count = 0;
    gboolean found = gtk_text_iter_forward_search(
        &start, b->query, GTK_TEXT_SEARCH_TEXT_ONLY,
        &match_start, &match_end, NULL
    );

    while (found) {
        gtk_text_buffer_apply_tag(b->buffer, b->tag_match, &match_start, &match_end);
        count++;

        start = match_end;
        found = gtk_text_iter_forward_search(
            &start, b->query, GTK_TEXT_SEARCH_TEXT_ONLY,
            &match_start, &match_end, NULL
        );
    }

    char info[64];
    if (count == 0) snprintf(info, sizeof(info), "0 resultados");
    else snprintf(info, sizeof(info), "%d resultados", count);
    gtk_label_set_text(GTK_LABEL(b->lbl_info), info);

    b->has_last = FALSE;
    return count;
}

static gboolean buscar_desde(UiBusqueda* b,
                             GtkTextIter* from,
                             gboolean forward,
                             GtkTextIter* out_s,
                             GtkTextIter* out_e)
{
    if (!b->query || b->query[0] == '\0') return FALSE;

    if (forward) {
        return gtk_text_iter_forward_search(
            from, b->query, GTK_TEXT_SEARCH_TEXT_ONLY,
            out_s, out_e, NULL
        );
    }

    return gtk_text_iter_backward_search(
        from, b->query, GTK_TEXT_SEARCH_TEXT_ONLY,
        out_s, out_e, NULL
    );
}

gboolean ui_busqueda_siguiente(UiBusqueda* b)
{
    if (!b) return FALSE;

    GtkTextIter from;
    if (b->has_last) from = b->last_end;
    else gtk_text_buffer_get_start_iter(b->buffer, &from);

    GtkTextIter s, e;
    if (buscar_desde(b, &from, TRUE, &s, &e)) {
        aplicar_current(b, &s, &e);
        return TRUE;
    }

    gtk_text_buffer_get_start_iter(b->buffer, &from);
    if (buscar_desde(b, &from, TRUE, &s, &e)) {
        aplicar_current(b, &s, &e);
        return TRUE;
    }

    return FALSE;
}

gboolean ui_busqueda_anterior(UiBusqueda* b)
{
    if (!b) return FALSE;

    GtkTextIter from;
    if (b->has_last) from = b->last_start;
    else gtk_text_buffer_get_end_iter(b->buffer, &from);

    GtkTextIter s, e;
    if (buscar_desde(b, &from, FALSE, &s, &e)) {
        aplicar_current(b, &s, &e);
        return TRUE;
    }

    gtk_text_buffer_get_end_iter(b->buffer, &from);
    if (buscar_desde(b, &from, FALSE, &s, &e)) {
        aplicar_current(b, &s, &e);
        return TRUE;
    }

    return FALSE;
}

void ui_busqueda_limpiar(UiBusqueda* b)
{
    if (!b) return;
    limpiar_tags(b);
    gtk_entry_set_text(GTK_ENTRY(b->entry), "");
    gtk_label_set_text(GTK_LABEL(b->lbl_info), "");
    b->has_last = FALSE;
    free(b->query);
    b->query = NULL;
}

void ui_busqueda_set_query(UiBusqueda* b, const char* q)
{
    if (!b) return;

    free(b->query);
    b->query = NULL;

    if (q) {
        size_t n = strlen(q);
        b->query = (char*)malloc(n + 1);
        if (b->query) memcpy(b->query, q, n + 1);
    }

    contar_y_resaltar(b);
}

gboolean ui_busqueda_ir_a_linea(UiBusqueda* b, int linea_1based)
{
    if (!b) return FALSE;
    if (linea_1based <= 0) return FALSE;

    int max_line = gtk_text_buffer_get_line_count(b->buffer);
    if (linea_1based > max_line) return FALSE;

    GtkTextIter it;
    gtk_text_buffer_get_iter_at_line(b->buffer, &it, linea_1based - 1);

    gtk_text_buffer_place_cursor(b->buffer, &it);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(b->text_view), &it, 0.25, FALSE, 0, 0);
    return TRUE;
}

static void on_entry_changed(GtkEditable* ed, gpointer user_data)
{
    (void)ed;
    UiBusqueda* b = (UiBusqueda*)user_data;
    const char* t = gtk_entry_get_text(GTK_ENTRY(b->entry));
    ui_busqueda_set_query(b, t);
}

static gboolean on_entry_key(GtkWidget* w, GdkEventKey* e, gpointer user_data)
{
    (void)w;
    UiBusqueda* b = (UiBusqueda*)user_data;

    if (e->keyval == GDK_KEY_Escape) {
        ui_busqueda_mostrar(b, FALSE);
        return TRUE;
    }

    if (e->keyval == GDK_KEY_Return || e->keyval == GDK_KEY_KP_Enter) {
        if (e->state & GDK_SHIFT_MASK) ui_busqueda_anterior(b);
        else ui_busqueda_siguiente(b);
        return TRUE;
    }

    return FALSE;
}

static void on_prev(GtkButton* btn, gpointer user_data)
{
    (void)btn;
    ui_busqueda_anterior((UiBusqueda*)user_data);
}

static void on_next(GtkButton* btn, gpointer user_data)
{
    (void)btn;
    ui_busqueda_siguiente((UiBusqueda*)user_data);
}

static void on_close(GtkButton* btn, gpointer user_data)
{
    (void)btn;
    ui_busqueda_mostrar((UiBusqueda*)user_data, FALSE);
}

void ui_busqueda_mostrar(UiBusqueda* b, gboolean mostrar)
{
    if (!b) return;
    b->visible = mostrar;

    if (mostrar) {
        gtk_widget_show(b->barra);
        gtk_widget_grab_focus(b->entry);
    } else {
        gtk_widget_hide(b->barra);
        ui_busqueda_limpiar(b);
        gtk_widget_grab_focus(b->text_view);
    }
}

GtkWidget* ui_busqueda_widget(UiBusqueda* b)
{
    return b ? b->barra : NULL;
}

UiBusqueda* ui_busqueda_crear(GtkWidget* text_view)
{
    UiBusqueda* b = (UiBusqueda*)calloc(1, sizeof(UiBusqueda));
    if (!b) return NULL;

    b->text_view = text_view;
    b->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));

    b->tag_match = gtk_text_buffer_create_tag(b->buffer, "suite_match", "background", "#FFF3A0", NULL);
    b->tag_current = gtk_text_buffer_create_tag(b->buffer, "suite_current", "background", "#FFD34D", "weight", PANGO_WEIGHT_BOLD, NULL);

    b->barra = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(b->barra), "panel_selector");

    GtkWidget* lbl = gtk_label_new("Buscar:");
    b->entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(b->entry), "Escribe y navega con Enter / Shift+Enter");
    b->btn_prev = gtk_button_new_with_label("Anterior");
    b->btn_next = gtk_button_new_with_label("Siguiente");
    b->btn_close = gtk_button_new_with_label("X");
    b->lbl_info = gtk_label_new("");

    gtk_box_pack_start(GTK_BOX(b->barra), lbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(b->barra), b->entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(b->barra), b->btn_prev, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(b->barra), b->btn_next, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(b->barra), b->lbl_info, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(b->barra), b->btn_close, FALSE, FALSE, 0);

    g_signal_connect(b->entry, "changed", G_CALLBACK(on_entry_changed), b);
    g_signal_connect(b->entry, "key-press-event", G_CALLBACK(on_entry_key), b);
    g_signal_connect(b->btn_prev, "clicked", G_CALLBACK(on_prev), b);
    g_signal_connect(b->btn_next, "clicked", G_CALLBACK(on_next), b);
    g_signal_connect(b->btn_close, "clicked", G_CALLBACK(on_close), b);

    gtk_widget_set_no_show_all(b->barra, TRUE);
    gtk_widget_hide(b->barra);
    return b;
}

void ui_busqueda_destruir(UiBusqueda* b)
{
    if (!b) return;
    free(b->query);
    free(b);
}
