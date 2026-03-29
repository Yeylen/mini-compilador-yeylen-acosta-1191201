#include "ui_tema.h"

#include <string.h>

static GtkCssProvider* g_proveedor = NULL;
static UiTemaConfig g_actual;

static const char* ruta_config(void)
{
    return "config/ui_tema.ini";
}

void ui_tema_config_por_defecto(UiTemaConfig* cfg)
{
    if (!cfg) return;

    strcpy(cfg->fondo_ventana, "#1d1d1d");
    strcpy(cfg->fondo_panel, "#1d1d1d");
    strcpy(cfg->fondo_selector, "#1d1d1d");
    strcpy(cfg->fondo_menu_desplegable, "#1d1d1d");
    strcpy(cfg->color_borde, "#252525");

    strcpy(cfg->color_titulo, "#ffffff");
    strcpy(cfg->color_texto_secundario, "#ffffff");
    strcpy(cfg->color_texto_menu, "#ffffff");
    strcpy(cfg->color_texto_selector, "#ffffff");
    strcpy(cfg->color_texto_editor, "#ffffff");
    strcpy(cfg->color_texto_pestanas, "#ffffff");

    strcpy(cfg->color_primario, "#2E6FF2");
    strcpy(cfg->color_resaltado_busqueda, "#FFF3A0");
    strcpy(cfg->color_resaltado_actual, "#FFD34D");
    strcpy(cfg->color_cursor, "#00E5FF");
    g_strlcpy(cfg->fuente_familia, "JetBrains Mono", sizeof(cfg->fuente_familia));
    cfg->fuente_tamano = 12;
    cfg->radio_bordes = 1;
}

static void copiar_cfg(UiTemaConfig* dst, const UiTemaConfig* src)
{
    if (!dst || !src) return;
    memcpy(dst, src, sizeof(*dst));
}

static void cargar_color(GKeyFile* key, const char* nombre, char* destino, size_t tam)
{
    char* s = g_key_file_get_string(key, "tema", nombre, NULL);
    if (s) {
        g_strlcpy(destino, s, tam);
        g_free(s);
    }
}

static void cargar_fuente(GKeyFile* key, const char* nombre, char* destino, size_t tam)
{
    char* s = g_key_file_get_string(key, "fuente", nombre, NULL);
    if (s) {
        g_strlcpy(destino, s, tam);
        g_free(s);
    }
}

void ui_tema_cargar(UiTemaConfig* cfg)
{
    if (!cfg) return;

    ui_tema_config_por_defecto(cfg);

    GKeyFile* key = g_key_file_new();
    GError* error = NULL;

    if (!g_key_file_load_from_file(key, ruta_config(), G_KEY_FILE_NONE, &error)) {
        if (error) g_error_free(error);
        g_key_file_unref(key);
        return;
    }

    cargar_color(key, "fondo_ventana", cfg->fondo_ventana, sizeof(cfg->fondo_ventana));
    cargar_color(key, "fondo_panel", cfg->fondo_panel, sizeof(cfg->fondo_panel));
    cargar_color(key, "fondo_selector", cfg->fondo_selector, sizeof(cfg->fondo_selector));
    cargar_color(key, "fondo_menu_desplegable", cfg->fondo_menu_desplegable, sizeof(cfg->fondo_menu_desplegable));
    cargar_color(key, "color_borde", cfg->color_borde, sizeof(cfg->color_borde));
    cargar_color(key, "color_titulo", cfg->color_titulo, sizeof(cfg->color_titulo));
    cargar_color(key, "color_texto_secundario", cfg->color_texto_secundario, sizeof(cfg->color_texto_secundario));
    cargar_color(key, "color_texto_menu", cfg->color_texto_menu, sizeof(cfg->color_texto_menu));
    cargar_color(key, "color_texto_selector", cfg->color_texto_selector, sizeof(cfg->color_texto_selector));
    cargar_color(key, "color_texto_editor", cfg->color_texto_editor, sizeof(cfg->color_texto_editor));
    cargar_color(key, "color_texto_pestanas", cfg->color_texto_pestanas, sizeof(cfg->color_texto_pestanas));
    cargar_color(key, "color_primario", cfg->color_primario, sizeof(cfg->color_primario));
    cargar_color(key, "color_resaltado_busqueda", cfg->color_resaltado_busqueda, sizeof(cfg->color_resaltado_busqueda));
    cargar_color(key, "color_resaltado_actual", cfg->color_resaltado_actual, sizeof(cfg->color_resaltado_actual));
    cargar_color(key, "color_cursor", cfg->color_cursor, sizeof(cfg->color_cursor));

    cargar_fuente(key, "familia", cfg->fuente_familia, sizeof(cfg->fuente_familia));

    if (g_key_file_has_key(key, "fuente", "tamano", NULL)) {
        cfg->fuente_tamano = g_key_file_get_integer(key, "fuente", "tamano", NULL);
        if (cfg->fuente_tamano < 8) cfg->fuente_tamano = 8;
        if (cfg->fuente_tamano > 48) cfg->fuente_tamano = 48;
    }

    if (g_key_file_has_key(key, "tema", "radio_bordes", NULL)) {
        cfg->radio_bordes = g_key_file_get_integer(key, "tema", "radio_bordes", NULL);
    }

    g_key_file_unref(key);
}

gboolean ui_tema_guardar(const UiTemaConfig* cfg)
{
    if (!cfg) return FALSE;

    g_mkdir_with_parents("config", 0755);

    GKeyFile* key = g_key_file_new();
    g_key_file_set_string(key, "tema", "fondo_ventana", cfg->fondo_ventana);
    g_key_file_set_string(key, "tema", "fondo_panel", cfg->fondo_panel);
    g_key_file_set_string(key, "tema", "fondo_selector", cfg->fondo_selector);
    g_key_file_set_string(key, "tema", "fondo_menu_desplegable", cfg->fondo_menu_desplegable);
    g_key_file_set_string(key, "tema", "color_borde", cfg->color_borde);
    g_key_file_set_string(key, "tema", "color_titulo", cfg->color_titulo);
    g_key_file_set_string(key, "tema", "color_texto_secundario", cfg->color_texto_secundario);
    g_key_file_set_string(key, "tema", "color_texto_menu", cfg->color_texto_menu);
    g_key_file_set_string(key, "tema", "color_texto_selector", cfg->color_texto_selector);
    g_key_file_set_string(key, "tema", "color_texto_editor", cfg->color_texto_editor);
    g_key_file_set_string(key, "tema", "color_texto_pestanas", cfg->color_texto_pestanas);
    g_key_file_set_string(key, "tema", "color_primario", cfg->color_primario);
    g_key_file_set_string(key, "tema", "color_resaltado_busqueda", cfg->color_resaltado_busqueda);
    g_key_file_set_string(key, "tema", "color_resaltado_actual", cfg->color_resaltado_actual);
    g_key_file_set_string(key, "tema", "color_cursor", cfg->color_cursor);
    g_key_file_set_integer(key, "tema", "radio_bordes", cfg->radio_bordes);

    g_key_file_set_string(key, "fuente", "familia", cfg->fuente_familia);
    g_key_file_set_integer(key, "fuente", "tamano", cfg->fuente_tamano);

    gsize len = 0;
    gchar* datos = g_key_file_to_data(key, &len, NULL);
    gboolean ok = g_file_set_contents(ruta_config(), datos, (gssize)len, NULL);

    g_free(datos);
    g_key_file_unref(key);
    return ok;
}

void ui_tema_aplicar(const UiTemaConfig* cfg)
{
    if (!cfg) return;

    copiar_cfg(&g_actual, cfg);

    if (!g_proveedor) {
        g_proveedor = gtk_css_provider_new();
        GdkScreen* pantalla = gdk_screen_get_default();
        if (pantalla) {
            gtk_style_context_add_provider_for_screen(
                pantalla,
                GTK_STYLE_PROVIDER(g_proveedor),
                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
            );
        }
    }

    int radio = (cfg->radio_bordes < 0) ? 0 : cfg->radio_bordes;
    int tamano = cfg->fuente_tamano;
    if (tamano < 8) tamano = 8;
    if (tamano > 48) tamano = 48;

    gchar* fuente_css = g_strescape(cfg->fuente_familia, NULL);
    if (!fuente_css) {
        fuente_css = g_strdup("JetBrains Mono");
    }

    gchar* css = g_strdup_printf(
        ".ventana_raiz { background: %s; }\n"
        ".ventana_raiz, label, button, entry, textview, textview text, treeview, treeview.view, treeview.view *, combobox, combobox *, notebook > header > tabs > tab label, menuitem, menuitem > label, menu, menu > menuitem > label {\n"
        "  font-family: '%s';\n"
        "  font-size: %dpt;\n"
        "}\n"
        ".barra_superior, .panel_botones, .barra_estado, .panel_tabla, .menu_bar, .panel_selector, .panel_ast {\n"
        "  background: %s;\n"
        "  border: 1px solid %s;\n"
        "  border-radius: %dpx;\n"
        "}\n"
        ".titulo { color: %s; font-size: %dpt; font-weight: 700; }\n"
        ".titulo_panel_traductor { color: %s; font-size: %dpt; font-weight: 700; }\n"
        ".subtitulo { color: %s; font-size: %dpt; }\n"
        ".texto_estado { color: %s; }\n"
        ".menu_bar, .menu_bar > menuitem, .menu_bar > menuitem > label { color: %s; }\n"
        "menu { background: %s; border: 1px solid %s; border-radius: %dpx; }\n"
        "menu menuitem, menu menuitem > label, menuitem { background: %s; color: %s; }\n"
        "menu menuitem:hover, menu menuitem:focus { background: %s; color: #FFFFFF; }\n"
        ".selector_modo_label, .selector_modo_combo, .selector_modo_combo box, .selector_modo_combo button, .selector_modo_combo entry, .selector_modo_combo * { color: %s; background: %s; }\n"
        "button.boton_principal { background: %s; color: #FFFFFF; border-radius: %dpx; font-weight: 700; }\n"
        "button.boton_secundario { background: %s; color: %s; border-radius: %dpx; font-weight: 600; }\n"
        "entry, textview, treeview, scrolledwindow, combobox box, notebook > header > tabs > tab { border-radius: %dpx; }\n"
        "notebook > header > tabs > tab { background: %s; border: 1px solid %s; padding: 6px; }\n"
        "notebook > header > tabs > tab label { color: %s; }\n"
        "treeview.view, treeview.view * { background: %s; color: %s; }\n"
        "textview, textview text, entry { background: %s; color: %s; caret-color: %s; -GtkWidget-cursor-color: %s; -gtk-secondary-caret-color: %s; }\n"
        ".editor_lineas, .editor_lineas text { background: %s; color: %s; }\n",
        cfg->fondo_ventana,
        fuente_css,
        tamano,
        cfg->fondo_panel,
        cfg->color_borde,
        radio,
        cfg->color_titulo,
        tamano + 4,
        cfg->color_titulo,
        tamano + 1,
        cfg->color_texto_secundario,
        (tamano > 2) ? tamano - 1 : tamano,
        cfg->color_texto_secundario,
        cfg->color_texto_menu,
        cfg->fondo_menu_desplegable,
        cfg->color_borde,
        radio,
        cfg->fondo_menu_desplegable,
        cfg->color_texto_menu,
        cfg->color_primario,
        cfg->color_texto_selector,
        cfg->fondo_selector,
        cfg->color_primario,
        radio,
        cfg->fondo_panel,
        cfg->color_titulo,
        radio,
        radio,
        cfg->fondo_panel,
        cfg->color_borde,
        cfg->color_texto_pestanas,
        cfg->fondo_panel,
        cfg->color_texto_editor,
        cfg->fondo_panel,
        cfg->color_texto_editor,
        cfg->color_cursor,
        cfg->color_cursor,
        cfg->color_cursor,
        cfg->fondo_ventana,
        cfg->color_texto_secundario
    );

    gtk_css_provider_load_from_data(g_proveedor, css, -1, NULL);
    g_free(css);
    g_free(fuente_css);
}

const UiTemaConfig* ui_tema_actual(void)
{
    return &g_actual;
}
