// Decoración de las ventanas GTK 3 de la sesión de FuyiOS.
#include <gtk/gtk.h>
#include <gmodule.h>

#include "marco.h"

// VTE ya está enlazado por XFCE Terminal. Sin esta API conservamos el fondo sólido.
extern void vte_terminal_set_clear_background(gpointer, gboolean) __attribute__((weak));

#include "glass.h"

// TerminalScreen puede pintar un fondo propio según el tema. Reconstruimos
// la zona de VTE en coordenadas de la ventana antes de dibujar los glifos.
static gboolean glass_console(GtkWidget *child, cairo_t *cr, gpointer data) {
    GtkWidget *root = gtk_widget_get_toplevel(child);
    int x,y;
    if (!g_object_get_data(G_OBJECT(root),"fuyi-header") ||
        !gtk_widget_translate_coordinates(child,root,0,0,&x,&y)) return FALSE;
    cairo_save(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_OVER);
    cairo_translate(cr,-x,-y);
    glass(root,cr,NULL);
    cairo_restore(cr);
    return FALSE;
}

// Pintar solo las filas visibles. La selección y el foco quedan a cargo de GTK.
static gboolean stripes(GtkWidget *widget, cairo_t *cr, gpointer unused) {
    GtkTreeView *view = GTK_TREE_VIEW(widget);
    GtkTreePath *path = NULL;
    if (!gtk_tree_view_get_visible_range(view,&path,NULL)) return FALSE;
    GdkRectangle row;
    gtk_tree_view_get_background_area(view,path,NULL,&row);
    int index = gtk_tree_path_get_indices(path)[0];
    gtk_tree_path_free(path);
    if (row.height <= 0) return FALSE;
    int top,first;
    gtk_tree_view_convert_bin_window_to_widget_coords(view,0,0,NULL,&top);
    gtk_tree_view_convert_bin_window_to_widget_coords(view,0,row.y,NULL,&first);
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    cairo_save(cr);
    cairo_rectangle(cr,0,top,width,height-top);
    cairo_clip(cr);
    GdkRGBA ink;
    gtk_style_context_get_color(gtk_widget_get_style_context(widget),GTK_STATE_FLAG_NORMAL,&ink);
    ink.alpha = .052;
    gdk_cairo_set_source_rgba(cr,&ink);
    for (int y=first+(index%2)*row.height; y<height; y+=2*row.height)
        cairo_rectangle(cr,0,y,width,row.height);
    cairo_fill(cr);
    cairo_restore(cr);
    return FALSE;
}

static void style_list(GtkWidget *widget, gpointer unused) {
    GType details = g_type_from_name("ThunarDetailsView");
    if (!details || !gtk_widget_get_ancestor(widget,details)) return;
    if (g_object_get_data(G_OBJECT(widget),"fuyi-rows")) return;
    g_object_set_data(G_OBJECT(widget),"fuyi-rows",GINT_TO_POINTER(1));
    gtk_style_context_add_class(gtk_widget_get_style_context(widget),"files-list");
    g_signal_connect(widget,"draw",G_CALLBACK(stripes),NULL);
}

static void pane_size(GtkWidget *pane, GtkAllocation *allocation, gpointer unused) {
    GtkWidget *root = gtk_widget_get_toplevel(pane);
    if (!GTK_IS_WINDOW(root)) return;
    int width = allocation->width;
    if (GPOINTER_TO_INT(g_object_get_data(G_OBJECT(root),"places-width")) != width) {
        g_object_set_data(G_OBJECT(root),"places-width",GINT_TO_POINTER(width));
        gtk_widget_queue_draw(root);
    }
}

static void pane_hidden(GtkWidget *pane, gpointer unused) {
    GtkWidget *root = gtk_widget_get_toplevel(pane);
    if (GTK_IS_WINDOW(root)) {
        g_object_set_data(G_OBJECT(root),"places-width",NULL);
        gtk_widget_queue_draw(root);
    }
}

// Mantener las acciones, el historial y la entrada de rutas propios de Thunar.
static GtkWidget *find_toolbar(GtkWidget *node) {
    if (GTK_IS_TOOLBAR(node)) return node;
    if (!GTK_IS_CONTAINER(node) || GTK_IS_NOTEBOOK(node)) return NULL;
    GList *children = gtk_container_get_children(GTK_CONTAINER(node));
    GtkWidget *result = NULL;
    for (GList *it = children; it && !result; it = it->next)
        result = find_toolbar(it->data);
    g_list_free(children);
    return result;
}

#include "preview.h"

static void files_ready(GtkWidget *root, GtkWidget *bar) {
    GtkWidget *body = gtk_bin_get_child(GTK_BIN(root));
    GtkWidget *toolbar = body ? find_toolbar(body) : NULL;
    if (!toolbar) return;
    g_object_ref(toolbar);
    gtk_container_remove(GTK_CONTAINER(gtk_widget_get_parent(toolbar)),toolbar);
    gtk_box_pack_start(GTK_BOX(bar),toolbar,TRUE,TRUE,0);
    g_object_unref(toolbar);
    install_preview(root,body,bar);
}

// Thunar recuerda tamaños de otras resoluciones y agrega la barra al mapearse.
// Respetar su posición siempre que el marco entre en el área de trabajo.
static gboolean fit_system_window(gpointer data) {
    GtkWidget *root = GTK_WIDGET(data);
    GtkWindow *w = GTK_WINDOW(root);
    if (!gtk_widget_get_mapped(root) || !gtk_window_get_resizable(w)) return G_SOURCE_REMOVE;
    GdkWindow *native = gtk_widget_get_window(root);
    if (gdk_window_get_state(native) & (GDK_WINDOW_STATE_ICONIFIED | GDK_WINDOW_STATE_MAXIMIZED |
                                      GDK_WINDOW_STATE_FULLSCREEN | GDK_WINDOW_STATE_TILED))
        return G_SOURCE_REMOVE;
    GdkMonitor *monitor = gdk_display_get_monitor_at_window(gtk_widget_get_display(root),native);
    if (!monitor) return G_SOURCE_REMOVE;
    GdkRectangle area;
    gdk_monitor_get_workarea(monitor,&area);
    int x,y,width,height;
    gtk_window_get_position(w,&x,&y);
    gtk_window_get_size(w,&width,&height);
    GtkWidget *bar = gtk_window_get_titlebar(w);
    int header = bar ? gtk_widget_get_allocated_height(bar) : 0;
    int nw = MIN(width,MAX(1,area.width-24));
    int nh = MIN(height,MAX(1,area.height-header-24));
    int nx = CLAMP(x,area.x,area.x+area.width-nw);
    int ny = CLAMP(y,area.y,area.y+area.height-nh-header);
    if (nw != width || nh != height) gtk_window_resize(w,nw,nh);
    if (nx != x || ny != y) gtk_window_move(w,nx,ny);
    return G_SOURCE_REMOVE;
}

static void fit_on_map(GtkWidget *w, gpointer unused) {
    g_idle_add_full(G_PRIORITY_DEFAULT_IDLE,fit_system_window,g_object_ref(w),g_object_unref);
}

// La primera caja de contenido se incorpora antes de que GTK cree la ventana X11.
static gboolean attach(GSignalInvocationHint *hint, guint n, const GValue *args, gpointer unused) {
    GtkWidget *child = g_value_get_object(args);
    GtkWidget *root = gtk_widget_get_parent(child);
    GType vte = g_type_from_name("VteTerminal");
    if (root && vte_terminal_set_clear_background && vte && G_TYPE_CHECK_INSTANCE_TYPE(child,vte))
        if (!g_object_get_data(G_OBJECT(child),"glass-console")) {
            vte_terminal_set_clear_background(child,FALSE);
            g_signal_connect(child,"draw",G_CALLBACK(glass_console),NULL);
            g_object_set_data(G_OBJECT(child),"glass-console",GINT_TO_POINTER(1));
        }
    const char *type = G_OBJECT_TYPE_NAME(child);
    if (root && (!strcmp(type,"ThunarDetailsView") || !strcmp(type,"ThunarIconView") ||
                 !strcmp(type,"ThunarCompactView")) && !g_object_get_data(G_OBJECT(child),"preview-watch")) {
        g_object_set_data(G_OBJECT(child),"preview-watch",GINT_TO_POINTER(1));
        g_signal_connect(child,"notify::selected-files",G_CALLBACK(selection_changed),NULL);
        g_signal_connect(child,"map",G_CALLBACK(preview_map),NULL);
    }
    if (root && GTK_IS_TREE_VIEW(child) && !g_object_get_data(G_OBJECT(child),"files-watch")) {
        g_object_set_data(G_OBJECT(child),"files-watch",GINT_TO_POINTER(1));
        g_signal_connect(child,"map",G_CALLBACK(style_list),NULL);
    }
    if (root && (!strcmp(type,"ThunarShortcutsPane") || !strcmp(type,"ThunarTreePane"))) {
        gtk_style_context_add_class(gtk_widget_get_style_context(child),"fuyi-places");
        g_signal_connect(child,"size-allocate",G_CALLBACK(pane_size),NULL);
        g_signal_connect(child,"unmap",G_CALLBACK(pane_hidden),NULL);
    }
    if (!root || !GTK_IS_WINDOW(root) ||
        gtk_widget_get_realized(root) || gtk_window_get_titlebar(GTK_WINDOW(root)) ||
        g_object_get_data(G_OBJECT(root),"fuyi-header")) return TRUE;

    const char *name = G_OBJECT_TYPE_NAME(root);
    gboolean terminal = !strcmp(name,"TerminalWindow");
    gboolean files = !strcmp(name,"ThunarWindow");
    const char *const supported[] = {"MousepadWindow","RsttoMainWindow","EvWindow",
                                     "XfceAppfinderWindow","XtmProcessWindow",NULL};
    if (!terminal && !files && !g_strv_contains(supported,name)) return TRUE;
    GtkWindow *window = GTK_WINDOW(root);
    setup_glass(root);
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,6);
    g_object_set_data(G_OBJECT(root),"fuyi-header",bar);
    GtkStyleContext *style = gtk_widget_get_style_context(root);
    gtk_style_context_add_class(style,terminal ? "fuyi-terminal" : "fuyi-system");
    if (files) gtk_style_context_add_class(style,"fuyi-files");
    gtk_style_context_add_class(gtk_widget_get_style_context(bar),"fuyi-controls");
    if (files) {
        gtk_style_context_add_class(gtk_widget_get_style_context(bar),"files-header");
        g_signal_connect_object(root,"map",G_CALLBACK(files_ready),bar,0);
    }
    GtkWidget *pill = fuyi_controls(root);
    gtk_widget_set_valign(pill,GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(pill),"term-pill");
    gtk_box_pack_end(GTK_BOX(bar),pill,FALSE,FALSE,0);
    gtk_window_set_titlebar(window,bar);
    g_signal_connect_after(root,"map",G_CALLBACK(fit_on_map),NULL);
    g_signal_connect_object(gtk_widget_get_screen(root),"monitors-changed",
                            G_CALLBACK(fit_on_map),root,G_CONNECT_SWAPPED);
    gtk_widget_show_all(bar);
    return TRUE;
}

G_MODULE_EXPORT void gtk_module_init(gint *argc, gchar ***argv) {
    // Las aplicaciones iniciadas desde la consola conservan el entorno original.
    const char *previous = g_getenv("FUYI_PREV_MODULES");
    if (previous) {
        if (*previous) g_setenv("GTK_MODULES",previous,TRUE);
        else g_unsetenv("GTK_MODULES");
        g_unsetenv("FUYI_PREV_MODULES");
    } else {
        const char *const apps[] = {"thunar","Thunar","mousepad","ristretto","atril",
            "xfce4-appfinder","xfce4-taskmanager","xfce4-terminal",NULL};
        if (!g_get_prgname() || !g_strv_contains(apps,g_get_prgname())) return;
    }
    g_type_class_ref(GTK_TYPE_WIDGET);
    g_signal_add_emission_hook(g_signal_lookup("parent-set",GTK_TYPE_WIDGET),0,attach,NULL,NULL);
}
