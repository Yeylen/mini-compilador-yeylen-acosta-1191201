#ifndef UI_ARCHIVOS_H
#define UI_ARCHIVOS_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

gboolean ui_archivos_abrir_dialogo(GtkWindow* parent,
                                   GtkTextBuffer* buffer,
                                   char** out_ruta_actual);

gboolean ui_archivos_guardar_dialogo(GtkWindow* parent,
                                     GtkTextBuffer* buffer,
                                     char** inout_ruta_actual,
                                     gboolean forzar_guardar_como);

#ifdef __cplusplus
}
#endif

#endif
