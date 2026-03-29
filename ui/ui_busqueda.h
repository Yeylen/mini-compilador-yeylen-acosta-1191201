#ifndef UI_BUSQUEDA_H
#define UI_BUSQUEDA_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UiBusqueda UiBusqueda;

UiBusqueda* ui_busqueda_crear(GtkWidget* text_view);
void ui_busqueda_destruir(UiBusqueda* b);
GtkWidget* ui_busqueda_widget(UiBusqueda* b);
void ui_busqueda_mostrar(UiBusqueda* b, gboolean mostrar);
void ui_busqueda_set_query(UiBusqueda* b, const char* q);
gboolean ui_busqueda_siguiente(UiBusqueda* b);
gboolean ui_busqueda_anterior(UiBusqueda* b);
void ui_busqueda_limpiar(UiBusqueda* b);
gboolean ui_busqueda_ir_a_linea(UiBusqueda* b, int linea_1based);
void ui_busqueda_aplicar_tema(UiBusqueda* b,
                              const char* color_resaltado,
                              const char* color_actual);

#ifdef __cplusplus
}
#endif

#endif
