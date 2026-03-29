#include "ui_archivos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* duplicar_cadena(const char* s)
{
    if (!s) return NULL;
    size_t n = strlen(s);
    char* out = (char*)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n + 1);
    return out;
}

static gboolean leer_archivo_a_buffer(const char* ruta, GtkTextBuffer* buffer)
{
    FILE* f = fopen(ruta, "rb");
    if (!f) return FALSE;

    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (tam < 0) {
        fclose(f);
        return FALSE;
    }

    char* data = (char*)malloc((size_t)tam + 1);
    if (!data) {
        fclose(f);
        return FALSE;
    }

    size_t leidos = fread(data, 1, (size_t)tam, f);
    fclose(f);

    data[leidos] = '\0';
    gtk_text_buffer_set_text(buffer, data, -1);

    free(data);
    return TRUE;
}

static gboolean guardar_buffer_a_archivo(const char* ruta, GtkTextBuffer* buffer)
{
    GtkTextIter inicio, fin;
    gtk_text_buffer_get_start_iter(buffer, &inicio);
    gtk_text_buffer_get_end_iter(buffer, &fin);

    char* texto = gtk_text_buffer_get_text(buffer, &inicio, &fin, FALSE);
    if (!texto) return FALSE;

    FILE* f = fopen(ruta, "wb");
    if (!f) {
        g_free(texto);
        return FALSE;
    }

    fwrite(texto, 1, strlen(texto), f);
    fclose(f);
    g_free(texto);

    return TRUE;
}

gboolean ui_archivos_abrir_dialogo(GtkWindow* parent,
                                   GtkTextBuffer* buffer,
                                   char** out_ruta_actual)
{
    GtkWidget* dlg = gtk_file_chooser_dialog_new(
        "Abrir archivo",
        parent,
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancelar", GTK_RESPONSE_CANCEL,
        "_Abrir", GTK_RESPONSE_ACCEPT,
        NULL
    );

    gboolean ok = FALSE;

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char* ruta = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (ruta) {
            if (leer_archivo_a_buffer(ruta, buffer)) {
                if (out_ruta_actual) {
                    free(*out_ruta_actual);
                    *out_ruta_actual = duplicar_cadena(ruta);
                }
                ok = TRUE;
            }
            g_free(ruta);
        }
    }

    gtk_widget_destroy(dlg);
    return ok;
}

gboolean ui_archivos_guardar_dialogo(GtkWindow* parent,
                                     GtkTextBuffer* buffer,
                                     char** inout_ruta_actual,
                                     gboolean forzar_guardar_como)
{
    const gboolean tiene_ruta = (inout_ruta_actual && *inout_ruta_actual);

    if (tiene_ruta && !forzar_guardar_como) {
        return guardar_buffer_a_archivo(*inout_ruta_actual, buffer);
    }

    GtkWidget* dlg = gtk_file_chooser_dialog_new(
        "Guardar archivo",
        parent,
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "_Cancelar", GTK_RESPONSE_CANCEL,
        "_Guardar", GTK_RESPONSE_ACCEPT,
        NULL
    );

    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);

    gboolean ok = FALSE;

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char* ruta = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (ruta) {
            if (guardar_buffer_a_archivo(ruta, buffer)) {
                if (inout_ruta_actual) {
                    free(*inout_ruta_actual);
                    *inout_ruta_actual = duplicar_cadena(ruta);
                }
                ok = TRUE;
            }
            g_free(ruta);
        }
    }

    gtk_widget_destroy(dlg);
    return ok;
}
