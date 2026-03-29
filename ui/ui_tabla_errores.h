#ifndef UI_TABLA_ERRORES_H
#define UI_TABLA_ERRORES_H

#include <gtk/gtk.h>
#include "core/resultado_lexico.h"

#ifdef __cplusplus
extern "C" {
#endif

GtkWidget* ui_tabla_errores_crear(void);

void ui_tabla_errores_limpiar(GtkWidget* contenedor);

void ui_tabla_errores_cargar_resultado(GtkWidget* contenedor,
                                       const ResultadoLexico* resultado);

#ifdef __cplusplus
}
#endif

#endif
