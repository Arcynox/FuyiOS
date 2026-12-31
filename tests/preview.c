#include <gtk/gtk.h>
static void describe(GtkWidget *b,const char *name) { gtk_widget_set_tooltip_text(b,name); }
GFile *thunarx_file_info_get_location(gpointer file) { return g_object_ref(file); }
#include "../live/native/preview.h"

int main(int argc,char **argv) {
    if (!gtk_init_check(&argc,&argv)) return g_getenv("FUYI_REQUIRE_GUI") ? 1 : 0;
    GtkWidget *root=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWidget *body=gtk_grid_new();
    GtkWidget *split=gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_grid_attach(GTK_GRID(body),split,0,1,1,1);
    GtkWidget *hidden=gtk_label_new("Hidden");
    GtkWidget *bar=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_window_set_titlebar(GTK_WINDOW(root),bar);
    gtk_container_add(GTK_CONTAINER(root),body);
    gtk_grid_attach(GTK_GRID(body),hidden,0,0,1,1);
    gtk_widget_show(body);
    install_preview(root,body,bar);
    g_assert_false(gtk_widget_get_visible(hidden));
    GtkWidget *panel=g_object_get_data(G_OBJECT(root),"files-preview");
    Preview *p=g_object_get_data(G_OBJECT(panel),"preview");
    p->file=g_file_new_for_path("README.md");
    refresh_preview(panel);
    g_clear_object(&p->file);
    p->file=g_file_new_for_path("config/includes.chroot/usr/local/share/fuyi/FitzRoy.jpg");
    refresh_preview(panel);
    while (gtk_image_get_storage_type(GTK_IMAGE(p->image))!=GTK_IMAGE_PIXBUF)
        g_main_context_iteration(NULL,TRUE);
    g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(p->title)),==,"FitzRoy.jpg");
    g_assert_nonnull(strstr(gtk_label_get_text(GTK_LABEL(p->details))," px"));
    g_assert_true(gtk_widget_get_sensitive(p->open));
    gtk_button_clicked(GTK_BUTTON(p->copy));
    g_autofree char *copied=gtk_clipboard_wait_for_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
    g_assert_true(g_str_has_suffix(copied,"/FitzRoy.jpg"));
    g_clear_object(&p->file);
    p->file=g_file_new_for_path("/ruta-inexistente-fuyi80");
    refresh_preview(panel);
    while (p->pending) g_main_context_iteration(NULL,TRUE);
    g_assert_false(gtk_widget_get_sensitive(p->open));
    g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(p->details)),==,"No se pudo leer el archivo.");
    g_clear_object(&p->file);
    p->count=3;
    refresh_preview(panel);
    g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(p->title)),==,"3 elementos");
    GList *children=gtk_container_get_children(GTK_CONTAINER(bar));
    gtk_button_clicked(GTK_BUTTON(children->data));
    g_assert_false(gtk_widget_get_visible(panel));
    g_list_free(children);
    gtk_widget_destroy(root);
}
