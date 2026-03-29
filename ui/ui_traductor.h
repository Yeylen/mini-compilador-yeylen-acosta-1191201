#ifndef UI_TRADUCTOR_H
#define UI_TRADUCTOR_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UiTraductor UiTraductor;

UiTraductor* ui_traductor_crear(void);
GtkWidget* ui_traductor_widget(UiTraductor* traductor);
GtkWidget* ui_traductor_obtener_textview_c(UiTraductor* traductor);
GtkWidget* ui_traductor_obtener_textview_python(UiTraductor* traductor);
GtkWidget* ui_traductor_obtener_textview_activo(UiTraductor* traductor);
char* ui_traductor_traducir_c_a_python(const char* codigo);
char* ui_traductor_traducir_python_a_c(const char* codigo);
void ui_traductor_limpiar(UiTraductor* traductor);
void ui_traductor_destruir(UiTraductor* traductor);

#ifdef __cplusplus
}
#endif

#endif
