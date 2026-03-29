#ifndef UI_TABLA_TOKENS_H
#define UI_TABLA_TOKENS_H

#include <gtk/gtk.h>
#include "core/resultado_lexico.h"

#ifdef __cplusplus
extern "C" {
#endif

GtkWidget* ui_tabla_tokens_crear(void);

void ui_tabla_tokens_limpiar(GtkWidget* tabla_contenedor);

void ui_tabla_tokens_cargar_resultado(GtkWidget* tabla_contenedor,
                                      const ResultadoLexico* resultado);

#ifdef __cplusplus
}
#endif

#endif
