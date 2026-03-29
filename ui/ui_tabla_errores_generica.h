#ifndef UI_TABLA_ERRORES_GENERICA_H
#define UI_TABLA_ERRORES_GENERICA_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

GtkWidget* ui_tabla_errores_generica_crear(void);
void ui_tabla_errores_generica_limpiar(GtkWidget* contenedor);
void ui_tabla_errores_generica_agregar(GtkWidget* contenedor,
                                       int numero,
                                       const char* tipo,
                                       const char* mensaje,
                                       const char* detalle,
                                       int linea,
                                       int columna);
GtkWidget* ui_tabla_errores_generica_obtener_treeview(GtkWidget* contenedor);

#ifdef __cplusplus
}
#endif

#endif
