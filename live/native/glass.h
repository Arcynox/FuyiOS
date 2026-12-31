#pragma once
#include <gtk/gtk.h>

enum { GLASS_WIDTH = 120, GLASS_HEIGHT = 69 };

static void glass_source(GFileMonitor *monitor G_GNUC_UNUSED, GFile *file, GFile *other G_GNUC_UNUSED,
                         GFileMonitorEvent event G_GNUC_UNUSED, GtkWidget *root) {
    char *name = NULL;
    g_file_load_contents(file, NULL, &name, NULL, NULL, NULL);
    if (name) g_strstrip(name);
    char *path = g_strdup_printf("/usr/local/share/fuyi/vistas/%s.jpg",
        name && *name && !strchr(name,'/') ? name : "FitzRoy");
    // Dos pasadas de interpolación suavizan el paisaje sin leer el escritorio.
    GdkPixbuf *small = gdk_pixbuf_new_from_file_at_scale(path, 40, 23, FALSE, NULL);
    GdkPixbuf *blur = small ? gdk_pixbuf_scale_simple(small, GLASS_WIDTH, GLASS_HEIGHT, GDK_INTERP_BILINEAR) : NULL;
    g_clear_object(&small);
    g_free(name);
    g_free(path);
    // Convertir una sola vez al formato de Cairo. El paisaje sigue a la ventana
    // y se renueva solo cuando cambia el fondo de la sesión.
    cairo_surface_t *surface = blur ? gdk_cairo_surface_create_from_pixbuf(blur, 1, NULL) : NULL;
    g_clear_object(&blur);
    g_object_set_data_full(G_OBJECT(root),"glass-source",surface,(GDestroyNotify)cairo_surface_destroy);
    gtk_widget_queue_draw(root);
}

static gboolean glass(GtkWidget *root, cairo_t *cr, gpointer data G_GNUC_UNUSED) {
    GtkWidget *body = gtk_bin_get_child(GTK_BIN(root));
    GtkWidget *bar = gtk_window_get_titlebar(GTK_WINDOW(root));
    if (!body) return FALSE;
    GtkAllocation box, head;
    gtk_widget_get_allocation(body,&box);
    if (bar && gtk_widget_get_mapped(bar)) {
        gtk_widget_get_allocation(bar,&head);
        box.height += box.y - head.y;
        box.y = head.y;
    }
    GdkWindow *win = gtk_widget_get_window(root);
    cairo_surface_t *blur = (cairo_surface_t *)g_object_get_data(G_OBJECT(root),"glass-source");
    gboolean composite = gdk_screen_is_composited(gtk_widget_get_screen(root));
    double x = box.x, y = box.y, right = x+box.width, bottom = y+box.height;
    double r = composite && !(gdk_window_get_state(win) &
        (GDK_WINDOW_STATE_MAXIMIZED|GDK_WINDOW_STATE_FULLSCREEN|GDK_WINDOW_STATE_TILED)) ? 17 : 0;
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_arc(cr,right-r,y+r,r,-G_PI_2,0);
    cairo_arc(cr,right-r,bottom-r,r,0,G_PI_2);
    cairo_arc(cr,x+r,bottom-r,r,G_PI_2,G_PI);
    cairo_arc(cr,x+r,y+r,r,G_PI,3*G_PI_2);
    cairo_close_path(cr);
    cairo_clip_preserve(cr);
    GtkStyleContext *style = gtk_widget_get_style_context(root);
    gboolean terminal = gtk_style_context_has_class(style,"fuyi-terminal");
    GdkRGBA tint = { .09, .125, .16, 1 };
    if (!terminal)
        gtk_style_context_lookup_color(style,"theme_base_color",&tint);
    if (composite && blur) {
        // Coordenadas locales. Desplazar una ventana no requiere consultar
        // su posición en X11 ni volver a pintar los controles y los documentos.
        double scale = MAX((double)box.width/GLASS_WIDTH, (double)box.height/GLASS_HEIGHT);
        cairo_save(cr);
        cairo_translate(cr, x+(box.width-GLASS_WIDTH*scale)/2, y+(box.height-GLASS_HEIGHT*scale)/2);
        cairo_scale(cr,scale,scale);
        cairo_set_source_surface(cr,blur,0,0);
        cairo_pattern_set_extend(cairo_get_source(cr),CAIRO_EXTEND_PAD);
        cairo_paint_with_alpha(cr,.91);
        cairo_restore(cr);
        cairo_set_source_rgba(cr,tint.red,tint.green,tint.blue,terminal ? .69 : .83);
    } else gdk_cairo_set_source_rgba(cr,&tint);
    cairo_paint(cr);
    if (gtk_style_context_has_class(style,"fuyi-files")) {
        int pane = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(root),"places-width"));
        if (pane > 0) {
            // La misma superficie cubre la cabecera y el panel al redimensionarlo.
            cairo_save(cr);
            cairo_path_t *outline = cairo_copy_path(cr);
            cairo_new_path(cr);
            cairo_rectangle(cr,x,y,pane,box.height);
            cairo_clip(cr);
            cairo_set_source_rgba(cr,tint.red,tint.green,tint.blue,.56);
            cairo_paint(cr);
            cairo_set_source_rgba(cr,.38,.42,.56,.11);
            cairo_paint(cr);
            cairo_restore(cr);
            cairo_append_path(cr,outline);
            cairo_path_destroy(outline);
        }
    }
    if (r) {
        cairo_set_line_width(cr,2);
        cairo_set_source_rgba(cr,1,1,1,.15);
        cairo_stroke(cr);
    } else cairo_new_path(cr);
    cairo_restore(cr);
    return FALSE;
}

static inline void setup_glass(GtkWidget *root) {
    GdkVisual *visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(root));
    if (visual) gtk_widget_set_visual(root,visual);
    char *path = g_build_filename(g_get_user_config_dir(),"fuyi","paisaje",NULL);
    GFile *file = g_file_new_for_path(path);
    GFileMonitor *monitor = g_file_monitor_file(file,G_FILE_MONITOR_NONE,NULL,NULL);
    if (monitor) {
        g_signal_connect_object(monitor,"changed",G_CALLBACK(glass_source),root,(GConnectFlags)0);
        g_object_set_data_full(G_OBJECT(root),"glass-monitor",monitor,g_object_unref);
    }
    glass_source(monitor,file,NULL,G_FILE_MONITOR_EVENT_CHANGED,root);
    g_object_unref(file);
    g_free(path);
    g_signal_connect(root,"draw",G_CALLBACK(glass),NULL);
}
