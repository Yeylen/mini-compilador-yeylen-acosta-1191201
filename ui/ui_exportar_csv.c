#include "ui_exportar_csv.h"

#include <stdio.h>
#include <string.h>

static void csv_write_cell(FILE* f, const char* s)
{
    if (!s) s = "";
    fputc('"', f);
    for (const char* p = s; *p; ++p) {
        if (*p == '"') fputc('"', f);
        fputc(*p, f);
    }
    fputc('"', f);
}

static gboolean guardar_dialogo(GtkWindow* parent,
                                const char* titulo,
                                const char* sugerido,
                                char** out_ruta)
{
    GtkWidget* dlg = gtk_file_chooser_dialog_new(
        titulo, parent, GTK_FILE_CHOOSER_ACTION_SAVE,
        "_Cancelar", GTK_RESPONSE_CANCEL,
        "_Guardar", GTK_RESPONSE_ACCEPT,
        NULL
    );

    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    if (sugerido) gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), sugerido);

    gboolean ok = FALSE;

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char* ruta = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (ruta) {
            *out_ruta = ruta;
            ok = TRUE;
        }
    }

    gtk_widget_destroy(dlg);
    return ok;
}

gboolean ui_exportar_tokens_csv(GtkWindow* parent, GtkWidget* tab_tokens)
{
    GtkListStore* store = (GtkListStore*)g_object_get_data(G_OBJECT(tab_tokens), "store_tokens");
    if (!store) return FALSE;

    char* ruta = NULL;
    if (!guardar_dialogo(parent, "Exportar Tokens a CSV", "tokens.csv", &ruta)) return FALSE;

    FILE* f = fopen(ruta, "wb");
    if (!f) {
        g_free(ruta);
        return FALSE;
    }

    fprintf(f, "\"#\",\"Token\",\"Lexema\",\"Línea\",\"Columna\",\"Longitud\"\n");

    GtkTreeModel* model = GTK_TREE_MODEL(store);
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(model, &iter);

    while (valid) {
        int num = 0, li = 0, co = 0, lo = 0;
        char* tipo = NULL;
        char* lex = NULL;

        gtk_tree_model_get(model, &iter,
            0, &num,
            1, &tipo,
            2, &lex,
            3, &li,
            4, &co,
            5, &lo,
            -1
        );

        char bnum[32], bli[32], bco[32], blo[32];
        snprintf(bnum, sizeof(bnum), "%d", num);
        snprintf(bli, sizeof(bli), "%d", li);
        snprintf(bco, sizeof(bco), "%d", co);
        snprintf(blo, sizeof(blo), "%d", lo);

        csv_write_cell(f, bnum); fputc(',', f);
        csv_write_cell(f, tipo); fputc(',', f);
        csv_write_cell(f, lex);  fputc(',', f);
        csv_write_cell(f, bli);  fputc(',', f);
        csv_write_cell(f, bco);  fputc(',', f);
        csv_write_cell(f, blo);  fputc('\n', f);

        g_free(tipo);
        g_free(lex);
        valid = gtk_tree_model_iter_next(model, &iter);
    }

    fclose(f);
    g_free(ruta);
    return TRUE;
}

gboolean ui_exportar_errores_csv(GtkWindow* parent, GtkWidget* tab_errores)
{
    GtkListStore* store = (GtkListStore*)g_object_get_data(G_OBJECT(tab_errores), "store_errores");
    if (!store) return FALSE;

    char* ruta = NULL;
    if (!guardar_dialogo(parent, "Exportar Errores Léxicos a CSV", "errores_lexicos.csv", &ruta)) return FALSE;

    FILE* f = fopen(ruta, "wb");
    if (!f) {
        g_free(ruta);
        return FALSE;
    }

    fprintf(f, "\"#\",\"Mensaje\",\"Lexema\",\"Línea\",\"Columna\"\n");

    GtkTreeModel* model = GTK_TREE_MODEL(store);
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(model, &iter);

    while (valid) {
        int num = 0, li = 0, co = 0;
        char* msg = NULL;
        char* lex = NULL;

        gtk_tree_model_get(model, &iter,
            0, &num,
            1, &msg,
            2, &lex,
            3, &li,
            4, &co,
            -1
        );

        char bnum[32], bli[32], bco[32];
        snprintf(bnum, sizeof(bnum), "%d", num);
        snprintf(bli, sizeof(bli), "%d", li);
        snprintf(bco, sizeof(bco), "%d", co);

        csv_write_cell(f, bnum); fputc(',', f);
        csv_write_cell(f, msg);  fputc(',', f);
        csv_write_cell(f, lex);  fputc(',', f);
        csv_write_cell(f, bli);  fputc(',', f);
        csv_write_cell(f, bco);  fputc('\n', f);

        g_free(msg);
        g_free(lex);
        valid = gtk_tree_model_iter_next(model, &iter);
    }

    fclose(f);
    g_free(ruta);
    return TRUE;
}

gboolean ui_exportar_tabla_generica_csv(GtkWindow* parent,
                                        GtkWidget* tabla,
                                        const char* titulo_dialogo,
                                        const char* nombre_sugerido)
{
    GtkListStore* store = (GtkListStore*)g_object_get_data(G_OBJECT(tabla), "store_errores_generica");
    if (!store) return FALSE;

    char* ruta = NULL;
    if (!guardar_dialogo(parent,
                         (titulo_dialogo ? titulo_dialogo : "Exportar CSV"),
                         (nombre_sugerido ? nombre_sugerido : "errores.csv"),
                         &ruta)) {
        return FALSE;
    }

    FILE* f = fopen(ruta, "wb");
    if (!f) {
        g_free(ruta);
        return FALSE;
    }

    fprintf(f, "\"#\",\"Tipo\",\"Mensaje\",\"Detalle\",\"Línea\",\"Columna\"\n");

    GtkTreeModel* model = GTK_TREE_MODEL(store);
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(model, &iter);

    while (valid) {
        int num = 0, li = 0, co = 0;
        char* tipo = NULL;
        char* mensaje = NULL;
        char* detalle = NULL;

        gtk_tree_model_get(model, &iter,
            0, &num,
            1, &tipo,
            2, &mensaje,
            3, &detalle,
            4, &li,
            5, &co,
            -1
        );

        char bnum[32], bli[32], bco[32];
        snprintf(bnum, sizeof(bnum), "%d", num);
        snprintf(bli, sizeof(bli), "%d", li);
        snprintf(bco, sizeof(bco), "%d", co);

        csv_write_cell(f, bnum);    fputc(',', f);
        csv_write_cell(f, tipo);    fputc(',', f);
        csv_write_cell(f, mensaje); fputc(',', f);
        csv_write_cell(f, detalle); fputc(',', f);
        csv_write_cell(f, bli);     fputc(',', f);
        csv_write_cell(f, bco);     fputc('\n', f);

        g_free(tipo);
        g_free(mensaje);
        g_free(detalle);
        valid = gtk_tree_model_iter_next(model, &iter);
    }

    fclose(f);
    g_free(ruta);
    return TRUE;
}

gboolean ui_exportar_texto_txt(GtkWindow* parent,
                               GtkWidget* text_view,
                               const char* titulo_dialogo,
                               const char* nombre_sugerido)
{
    if (!text_view) return FALSE;

    char* ruta = NULL;
    if (!guardar_dialogo(parent,
                         (titulo_dialogo ? titulo_dialogo : "Exportar TXT"),
                         (nombre_sugerido ? nombre_sugerido : "salida.txt"),
                         &ruta)) {
        return FALSE;
    }

    GtkTextBuffer* buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    GtkTextIter ini, fin;
    gtk_text_buffer_get_start_iter(buffer, &ini);
    gtk_text_buffer_get_end_iter(buffer, &fin);

    char* texto = gtk_text_buffer_get_text(buffer, &ini, &fin, FALSE);
    if (!texto) {
        g_free(ruta);
        return FALSE;
    }

    gboolean ok = g_file_set_contents(ruta, texto, -1, NULL);

    g_free(texto);
    g_free(ruta);
    return ok;
}
