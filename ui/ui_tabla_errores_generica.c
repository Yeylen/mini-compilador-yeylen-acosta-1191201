#include "ui_tabla_errores_generica.h"

typedef enum ColumnasErroresGenericos
{
    COL_G_NUM = 0,
    COL_G_TIPO,
    COL_G_MENSAJE,
    COL_G_DETALLE,
    COL_G_LINEA,
    COL_G_COLUMNA,
    COL_G_TOTAL
} ColumnasErroresGenericos;

static GtkListStore* obtener_store(GtkWidget* contenedor)
{
    return (GtkListStore*)g_object_get_data(G_OBJECT(contenedor), "store_errores_generica");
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

GtkWidget* ui_tabla_errores_generica_crear(void)
{
    GtkWidget* contenedor = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(contenedor), "panel_tabla");

    GtkListStore* store = gtk_list_store_new(
        COL_G_TOTAL,
        G_TYPE_INT,
        G_TYPE_STRING,
        G_TYPE_STRING,
        G_TYPE_STRING,
        G_TYPE_INT,
        G_TYPE_INT
    );

    GtkWidget* tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(tree), TRUE);
    gtk_tree_view_set_enable_search(GTK_TREE_VIEW(tree), TRUE);

    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("#",       COL_G_NUM,     50));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Tipo",    COL_G_TIPO,    100));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Mensaje", COL_G_MENSAJE, 320));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Detalle", COL_G_DETALLE, 220));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Línea",   COL_G_LINEA,   70));
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), crear_columna_texto("Columna", COL_G_COLUMNA, 80));

    GtkWidget* scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), tree);

    g_object_set_data(G_OBJECT(contenedor), "store_errores_generica", store);
    g_object_set_data(G_OBJECT(contenedor), "treeview_errores_generica", tree);

    gtk_box_pack_start(GTK_BOX(contenedor), scroll, TRUE, TRUE, 0);

    g_object_unref(store);
    return contenedor;
}

void ui_tabla_errores_generica_limpiar(GtkWidget* contenedor)
{
    GtkListStore* store = obtener_store(contenedor);
    if (!store) return;
    gtk_list_store_clear(store);
}

void ui_tabla_errores_generica_agregar(GtkWidget* contenedor,
                                       int numero,
                                       const char* tipo,
                                       const char* mensaje,
                                       const char* detalle,
                                       int linea,
                                       int columna)
{
    GtkListStore* store = obtener_store(contenedor);
    if (!store) return;

    GtkTreeIter iter;
    gtk_list_store_append(store, &iter);

    gtk_list_store_set(store, &iter,
        COL_G_NUM, numero,
        COL_G_TIPO, (tipo ? tipo : ""),
        COL_G_MENSAJE, (mensaje ? mensaje : ""),
        COL_G_DETALLE, (detalle ? detalle : ""),
        COL_G_LINEA, linea,
        COL_G_COLUMNA, columna,
        -1
    );
}

GtkWidget* ui_tabla_errores_generica_obtener_treeview(GtkWidget* contenedor)
{
    return (GtkWidget*)g_object_get_data(G_OBJECT(contenedor), "treeview_errores_generica");
}
