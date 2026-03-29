#ifndef UI_TEMA_H
#define UI_TEMA_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UiTemaConfig {
    char fondo_ventana[16];
    char fondo_panel[16];
    char fondo_selector[16];
    char fondo_menu_desplegable[16];
    char color_borde[16];
    char color_titulo[16];
    char color_texto_secundario[16];
    char color_texto_menu[16];
    char color_texto_selector[16];
    char color_texto_editor[16];
    char color_texto_pestanas[16];
    char color_primario[16];
    char color_resaltado_busqueda[16];
    char color_resaltado_actual[16];
    char color_cursor[16];
    char fuente_familia[96];
    int fuente_tamano;
    int radio_bordes;
} UiTemaConfig;

void ui_tema_config_por_defecto(UiTemaConfig* cfg);
void ui_tema_cargar(UiTemaConfig* cfg);
gboolean ui_tema_guardar(const UiTemaConfig* cfg);
void ui_tema_aplicar(const UiTemaConfig* cfg);
const UiTemaConfig* ui_tema_actual(void);

#ifdef __cplusplus
}
#endif

#endif
