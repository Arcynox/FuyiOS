#include <gtk/gtk.h>
typedef GtkWindow TerminalWindow;
typedef GtkWindowClass TerminalWindowClass;
G_DEFINE_TYPE(TerminalWindow, terminal_window, GTK_TYPE_WINDOW)
static void terminal_window_init(TerminalWindow *window) {}
static void terminal_window_class_init(TerminalWindowClass *klass) {}

typedef GtkWindow ThunarWindow;
typedef GtkWindowClass ThunarWindowClass;
G_DEFINE_TYPE(ThunarWindow, thunar_window, GTK_TYPE_WINDOW)
static void thunar_window_init(ThunarWindow *w) {}
static void thunar_window_class_init(ThunarWindowClass *c) {}

// El CSS de la sesión tiene prioridad de usuario. No debe borrar el fondo de Apps Lib.
static void check_store_surface(void) {
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkStyleContext *style = gtk_widget_get_style_context(win);
    gtk_style_context_add_class(style, "fuyi");
    gtk_style_context_add_class(style, "store");
    GtkCssProvider *base = gtk_css_provider_new();
    gtk_css_provider_load_from_data(base, "window.fuyi.store {background: @theme_base_color;}", -1, NULL);
    gtk_style_context_add_provider(style, GTK_STYLE_PROVIDER(base), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(base);
    GtkStateFlags states[] = {GTK_STATE_FLAG_NORMAL, GTK_STATE_FLAG_BACKDROP};
    for (guint i = 0; i < G_N_ELEMENTS(states); i++) {
        gtk_style_context_save(style);
        gtk_style_context_set_state(style, states[i]);
        cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 64, 64);
        cairo_t *cr = cairo_create(surface);
        gtk_render_background(style, cr, 0, 0, 64, 64);
        cairo_destroy(cr);
        cairo_surface_flush(surface);
        guint32 *pixels = (guint32 *)cairo_image_surface_get_data(surface);
        g_assert_cmpuint(pixels[32*64+32] >> 24, ==, 255);
        cairo_surface_destroy(surface);
        gtk_style_context_restore(style);
    }
    gtk_widget_destroy(win);
}

int main(int argc, char **argv) {
    if (!gtk_init_check(&argc,&argv)) return g_getenv("FUYI_REQUIRE_GUI") ? 1 : 0;
    GtkCssProvider *css=gtk_css_provider_new();
    GError *error=NULL;
    gtk_css_provider_load_from_path(css,argc > 1 ? argv[1] : "live/sistema.css",&error);
    g_assert_no_error(error);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),800);
    check_store_surface();
    GtkWindow *term=g_object_new(terminal_window_get_type(),"title","Terminal",NULL);
    gtk_container_add(GTK_CONTAINER(term),gtk_box_new(GTK_ORIENTATION_VERTICAL,0));
    GtkWidget *bar=gtk_window_get_titlebar(term);
    g_assert_true(GTK_IS_BOX(bar));
    GList *children = gtk_container_get_children(GTK_CONTAINER(bar));
    g_assert_cmpuint(g_list_length(children),==,1);
    g_assert_true(gtk_style_context_has_class(gtk_widget_get_style_context(children->data),"term-pill"));
    GList *buttons = gtk_container_get_children(GTK_CONTAINER(children->data));
    g_assert_cmpuint(g_list_length(buttons),==,3);
    g_list_free(buttons);
    g_list_free(children);
    gtk_window_set_default_size(term,640,360);
    gtk_widget_show_all(GTK_WIDGET(term));
    while (gtk_events_pending()) gtk_main_iteration();
    cairo_surface_t *surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,640,360);
    cairo_t *cr=cairo_create(surface);
    gtk_widget_draw(GTK_WIDGET(term),cr);
    g_assert_cmpint(cairo_status(cr),==,CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    g_assert_null(g_getenv("FUYI_PREV_MODULES"));
    GtkWidget *files=g_object_new(thunar_window_get_type(),"title","Archivos",NULL);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    GtkWidget *toolbar=gtk_toolbar_new();
    gtk_container_add(GTK_CONTAINER(files),body);
    gtk_container_add(GTK_CONTAINER(body),toolbar);
    gtk_widget_show_all(files);
    g_assert_true(gtk_widget_get_parent(toolbar)==gtk_window_get_titlebar(GTK_WINDOW(files)));
    GtkStyleContext *style=gtk_widget_get_style_context(files);
    g_assert_true(gtk_style_context_has_class(style,"fuyi-files"));
    g_assert_false(gtk_style_context_has_class(style,"fuyi-terminal"));
    gtk_widget_destroy(files);
    GtkWidget *other=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_container_add(GTK_CONTAINER(other),gtk_label_new("Otra aplicación"));
    g_assert_null(gtk_window_get_titlebar(GTK_WINDOW(other)));
    gtk_widget_destroy(other);
    gtk_widget_destroy(GTK_WIDGET(term));
    g_object_unref(css);
}
