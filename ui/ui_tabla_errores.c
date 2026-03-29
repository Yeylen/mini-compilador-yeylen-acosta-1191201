#include "ui_tabla_errores.h"
#include <stdlib.h>

typedef enum ColumnasErrores
{
    COL_E_NUM = 0,
    COL_E_MENSAJE,
    COL_E_LEXEMA,
    COL_E_LINEA,
    COL_E_COLUMNA,
    COL_E_TOTAL
} ColumnasErrores;

static GtkListStore* obtener_store(GtkWidget* contenedor)
{
    return (GtkListStore*)g_object_get_data(G_OBJECT(contenedor), "store_errores");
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

GtkWidget* ui_tabla_errores_crear(void)
{
    GtkWidget* contenedor = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(contenedor), "panel_tabla");

    GtkListStore* store = gtk_list_store_new(
        COL_E_TOTAL,
        G_TYPE_INT,     // #
        G_TYPE_STRING,  // mensaje
        G_TYPE_STRING,  // lexema
        G_TYPE_INT,     // línea
        G_TYPE_INT      // columna
    );

    GtkWidget* tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(tree), TRUE);
    gtk_tree_view_set_enable_search(GTK_TREE_VIEW(tree), TRUE);

    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("#",       COL_E_NUM,     50));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Mensaje", COL_E_MENSAJE, 260));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Lexema",  COL_E_LEXEMA,  220));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Línea",   COL_E_LINEA,   70));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Columna", COL_E_COLUMNA, 80));

    GtkWidget* scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), tree);

    g_object_set_data(G_OBJECT(contenedor), "store_errores", store);
    g_object_set_data(G_OBJECT(contenedor), "treeview_errores", tree);


    gtk_box_pack_start(GTK_BOX(contenedor), scroll, TRUE, TRUE, 0);

    g_object_unref(store);
    return contenedor;
}

void ui_tabla_errores_limpiar(GtkWidget* contenedor)
{
    GtkListStore* store = obtener_store(contenedor);
    if (!store) return;
    gtk_list_store_clear(store);
}

void ui_tabla_errores_cargar_resultado(GtkWidget* contenedor,
                                       const ResultadoLexico* resultado)
{
    GtkListStore* store = obtener_store(contenedor);
    if (!store || !resultado) return;

    gtk_list_store_clear(store);

    for (size_t i = 0; i < resultado->cantidad_errores; i++) {
        const ErrorLexico* e = &resultado->errores[i];

        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);

        gtk_list_store_set(store, &iter,
            COL_E_NUM,     (int)(i + 1),
            COL_E_MENSAJE, (e->mensaje ? e->mensaje : ""),
            COL_E_LEXEMA,  (e->lexema ? e->lexema : ""),
            COL_E_LINEA,   e->linea,
            COL_E_COLUMNA, e->columna,
            -1
        );
    }
}
