#include "ui_tabla_tokens.h"
#include "core/tokens.h"
#include <stdlib.h>

typedef enum ColumnasTokens
{
    COL_NUM = 0,
    COL_TIPO,
    COL_LEXEMA,
    COL_LINEA,
    COL_COLUMNA,
    COL_LONGITUD,
    COL_TOTAL
} ColumnasTokens;

static GtkListStore* obtener_store(GtkWidget* tabla_contenedor)
{
    return (GtkListStore*)g_object_get_data(G_OBJECT(tabla_contenedor), "store_tokens");
}

static GtkWidget* obtener_treeview(GtkWidget* tabla_contenedor)
{
    return (GtkWidget*)g_object_get_data(G_OBJECT(tabla_contenedor), "treeview_tokens");
}

static GtkTreeViewColumn* crear_columna_texto(const char* titulo, int col_modelo, int ancho_min)
{
    GtkCellRenderer* renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn* col = gtk_tree_view_column_new_with_attributes(
        titulo, renderer, "text", col_modelo, NULL
    );
    gtk_tree_view_column_set_resizable(col, TRUE);
    gtk_tree_view_column_set_min_width(col, ancho_min);
    return col;
}

GtkWidget* ui_tabla_tokens_crear(void)
{
    // Contenedor (para guardar refs)
    GtkWidget* contenedor = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(contenedor), "panel_tabla");

    // Store
    GtkListStore* store = gtk_list_store_new(
        COL_TOTAL,
        G_TYPE_INT,     // #
        G_TYPE_STRING,  // tipo
        G_TYPE_STRING,  // lexema
        G_TYPE_INT,     // línea
        G_TYPE_INT,     // columna
        G_TYPE_INT      // longitud
    );

    // TreeView
    GtkWidget* tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(tree), TRUE);
    gtk_tree_view_set_enable_search(GTK_TREE_VIEW(tree), TRUE);

    // Columnas
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("#",        COL_NUM,      50));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Token",    COL_TIPO,     160));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Lexema",   COL_LEXEMA,   260));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Línea",    COL_LINEA,    70));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Columna",  COL_COLUMNA,  80));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Long.",    COL_LONGITUD, 70));

    // Scroll
    GtkWidget* scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), tree);

    // Guardar referencias
    g_object_set_data(G_OBJECT(contenedor), "store_tokens", store);
    g_object_set_data(G_OBJECT(contenedor), "treeview_tokens", tree);

    // Empaquetar
    gtk_box_pack_start(GTK_BOX(contenedor), scroll, TRUE, TRUE, 0);

    // El store es ref-counted por el modelo; soltamos ref local
    g_object_unref(store);

    return contenedor;
}

void ui_tabla_tokens_limpiar(GtkWidget* tabla_contenedor)
{
    GtkListStore* store = obtener_store(tabla_contenedor);
    if (!store) return;
    gtk_list_store_clear(store);
}

void ui_tabla_tokens_cargar_resultado(GtkWidget* tabla_contenedor,
                                      const ResultadoLexico* resultado)
{
    GtkListStore* store = obtener_store(tabla_contenedor);
    if (!store || !resultado) return;

    gtk_list_store_clear(store);

    for (size_t i = 0; i < resultado->cantidad_tokens; i++) {
        const Token* t = &resultado->tokens[i];

        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);

        gtk_list_store_set(store, &iter,
            COL_NUM,      (int)(i + 1),
            COL_TIPO,     tipo_token_a_cadena(t->tipo),
            COL_LEXEMA,   (t->lexema ? t->lexema : ""),
            COL_LINEA,    t->linea,
            COL_COLUMNA,  t->columna,
            COL_LONGITUD, t->longitud,
            -1
        );
    }

    // scroll al inicio
    GtkWidget* tree = obtener_treeview(tabla_contenedor);
    if (tree) {
        GtkTreePath* path = gtk_tree_path_new_from_indices(0, -1);
        gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(tree), path, NULL, FALSE, 0.0, 0.0);
        gtk_tree_path_free(path);
    }
}
