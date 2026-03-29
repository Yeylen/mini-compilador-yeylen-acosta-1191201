#ifndef UI_EDITOR_CODIGO_H
#define UI_EDITOR_CODIGO_H

#include <gtk/gtk.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UiEditorCodigo UiEditorCodigo;

UiEditorCodigo* ui_editor_codigo_crear(gboolean editable);
GtkWidget* ui_editor_codigo_widget(UiEditorCodigo* editor);
GtkWidget* ui_editor_codigo_obtener_textview(UiEditorCodigo* editor);
GtkTextBuffer* ui_editor_codigo_obtener_buffer(UiEditorCodigo* editor);
void ui_editor_codigo_establecer_texto(UiEditorCodigo* editor, const char* texto);
char* ui_editor_codigo_obtener_texto(UiEditorCodigo* editor);
void ui_editor_codigo_actualizar_lineas(UiEditorCodigo* editor);
void ui_editor_codigo_destruir(UiEditorCodigo* editor);

#ifdef __cplusplus
}
#endif

#endif
