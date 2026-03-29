#include "ui_app.h"
#include "ui_ventana_principal.h"
#include "ui_tema.h"

#include <gtk/gtk.h>

static void al_activar_app(GtkApplication* app, gpointer user_data)
{
    (void)user_data;

    UiTemaConfig tema;
    ui_tema_cargar(&tema);
    ui_tema_aplicar(&tema);

    GtkWidget* ventana = ui_ventana_principal_crear(app);
    gtk_widget_show_all(ventana);
}

int ui_app_ejecutar(int argc, char** argv)
{
    GtkApplication* app = gtk_application_new(
        "com.yeylen.Aplicacion",
        G_APPLICATION_FLAGS_NONE
    );

    g_signal_connect(app, "activate", G_CALLBACK(al_activar_app), NULL);

    int estado = g_application_run(G_APPLICATION(app), argc, argv);

    g_object_unref(app);
    return estado;
}
