#ifndef UI_EXPORTAR_CSV_H
#define UI_EXPORTAR_CSV_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

gboolean ui_exportar_tokens_csv(GtkWindow* parent, GtkWidget* tab_tokens);
gboolean ui_exportar_errores_csv(GtkWindow* parent, GtkWidget* tab_errores);
gboolean ui_exportar_tabla_generica_csv(GtkWindow* parent,
                                        GtkWidget* tabla,
                                        const char* titulo_dialogo,
                                        const char* nombre_sugerido);
gboolean ui_exportar_texto_txt(GtkWindow* parent,
                               GtkWidget* text_view,
                               const char* titulo_dialogo,
                               const char* nombre_sugerido);

#ifdef __cplusplus
}
#endif

#endif
