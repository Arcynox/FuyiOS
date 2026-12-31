#pragma once
#include <gtk/gtk.h>

// Una copia efímera se reduce hacia el botón de la ventana. La ventana
// original ya está minimizada y la copia no toma el foco ni recibe clics.
typedef struct {
    cairo_surface_t *image;
    GdkRectangle source, target;
    guint expiry;
    gint64 start;
    double progress;
    GdkRectangle last;
} FuyiFold;

static double fuyi_fold_amount(double t) {
    double u = CLAMP(t,0.,1.);
    return u*u*(3-2*u);
}

// Una sola transformación por cuadro conserva la proporción de la ventana
// y permite minimizar hacia cualquiera de los tres bordes.
static gboolean fuyi_fold_draw(GtkWidget *w, cairo_t *cr, gpointer data) {
    (void)w;
    FuyiFold *f = (FuyiFold *)data;
    GdkRectangle a = f->source, b = f->target;
    double t = fuyi_fold_amount(f->progress);
    double scale = 1-t+t*MIN(1.,MIN((double)b.width/a.width,(double)b.height/a.height));
    double x = (a.x+a.width*.5)*(1-t)+(b.x+b.width*.5)*t;
    double y = (a.y+a.height*.5)*(1-t)+(b.y+b.height*.5)*t;
    cairo_set_operator(cr,CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_OVER);
    cairo_translate(cr,x-a.width*scale*.5,y-a.height*scale*.5);
    cairo_scale(cr,scale,scale);
    cairo_set_source_surface(cr,f->image,0,0);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BILINEAR);
    cairo_paint_with_alpha(cr,1-t*t);
    return TRUE;
}

static gboolean fuyi_fold_frame(GtkWidget *popup, GdkFrameClock *clock, gpointer data) {
    FuyiFold *f = (FuyiFold *)data;
    f->progress = MAX(0.,(gdk_frame_clock_get_frame_time(clock)-f->start)/175000.);
    if (f->progress >= 1 || !fuyi_animate(popup)) {
        gtk_widget_destroy(popup);
        return G_SOURCE_REMOVE;
    }
    // Limitar el repintado a las huellas anterior y actual de la copia.
    double t = fuyi_fold_amount(f->progress);
    GdkRectangle a = f->source, b = f->target;
    GdkRectangle next = {
        (int)(a.x*(1-t)+b.x*t)-2, (int)(a.y*(1-t)+b.y*t)-2,
        (int)(a.width*(1-t)+b.width*t)+5, (int)(a.height*(1-t)+b.height*t)+5
    };
    GdkRectangle dirty;
    gdk_rectangle_union(&f->last,&next,&dirty);
    gtk_widget_queue_draw_area(popup,dirty.x,dirty.y,dirty.width,dirty.height);
    f->last = next;
    return G_SOURCE_CONTINUE;
}

// El compositor puede dejar de entregar cuadros al ocultar una ventana.
// El límite también libera la captura si se interrumpe el reloj de GTK.
static gboolean fuyi_fold_expire(gpointer data) {
    GtkWidget *popup = GTK_WIDGET(data);
    FuyiFold *f = (FuyiFold *)g_object_get_data(G_OBJECT(popup),"fuyi-fold");
    f->expiry = 0;
    gtk_widget_destroy(popup);
    return G_SOURCE_REMOVE;
}

static void fuyi_fold_free(gpointer data) {
    FuyiFold *f = (FuyiFold *)data;
    if (f->expiry) g_source_remove(f->expiry);
    cairo_surface_destroy(f->image);
    g_free(f);
}

// En X11, restaurar una ventana iconificada no siempre vuelve a emitir map.
static gboolean fuyi_fold_state(GtkWidget *w, GdkEventWindowState *event, GtkWidget *popup) {
    (void)w;
    if ((event->changed_mask & GDK_WINDOW_STATE_ICONIFIED) &&
        !(event->new_window_state & GDK_WINDOW_STATE_ICONIFIED))
        gtk_widget_destroy(popup);
    return FALSE;
}

static void fuyi_fold(GtkWidget *w) {
    if (!fuyi_animate(w) || gtk_widget_get_scale_factor(w) != 1) return;
    GdkWindow *native = gtk_widget_get_window(w);
    GdkVisual *visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(w));
    GdkRectangle a, b, bounds;
    int length, format;
    g_autofree guchar *values = NULL;
    if (!visual || !gdk_property_get(native,gdk_atom_intern_static_string("_NET_WM_ICON_GEOMETRY"),
            gdk_atom_intern_static_string("CARDINAL"),0,16,FALSE,NULL,&format,&length,&values) ||
        format != 32 || length != 4*(int)sizeof(gulong)) return;
    gulong *rect = (gulong *)values;
    b.x = (int)rect[0]; b.y = (int)rect[1]; b.width = (int)rect[2]; b.height = (int)rect[3];
    gdk_window_get_origin(native,&a.x,&a.y);
    a.width = gdk_window_get_width(native); a.height = gdk_window_get_height(native);
    if (b.width < 1 || b.width > 256 || b.height < 1 || b.height > 256 ||
        b.y < -32000 || b.y > 32000 || b.x < -32000 || b.x > 32000) return;
    gdk_rectangle_union(&a,&b,&bounds);
    if ((gint64)bounds.width*bounds.height > 3000000) return;
    FuyiFold *f = g_new0(FuyiFold,1);
    f->image = gdk_window_create_similar_surface(native,CAIRO_CONTENT_COLOR_ALPHA,a.width,a.height);
    cairo_t *cr = cairo_create(f->image);
    gdk_cairo_set_source_window(cr,native,0,0);
    cairo_set_operator(cr,CAIRO_OPERATOR_SOURCE);
    cairo_paint(cr);
    cairo_destroy(cr);
    a.x -= bounds.x; a.y -= bounds.y; b.x -= bounds.x; b.y -= bounds.y;
    f->source = a; f->target = b; f->last = a;
    GtkWidget *popup = gtk_window_new(GTK_WINDOW_POPUP);
    g_object_set_data_full(G_OBJECT(popup),"fuyi-fold",f,fuyi_fold_free);
    gtk_window_set_accept_focus(GTK_WINDOW(popup),FALSE);
    gtk_window_set_type_hint(GTK_WINDOW(popup),GDK_WINDOW_TYPE_HINT_DND);
    gtk_widget_set_visual(popup,visual);
    gtk_widget_set_app_paintable(popup,TRUE);
    gtk_window_move(GTK_WINDOW(popup),bounds.x,bounds.y);
    gtk_window_set_default_size(GTK_WINDOW(popup),bounds.width,bounds.height);
    gtk_widget_realize(popup);
    gdk_window_set_pass_through(gtk_widget_get_window(popup),TRUE);
    g_signal_connect(popup,"draw",G_CALLBACK(fuyi_fold_draw),f);
    g_signal_connect_object(w,"destroy",G_CALLBACK(gtk_widget_destroy),popup,G_CONNECT_SWAPPED);
    g_signal_connect_object(w,"window-state-event",G_CALLBACK(fuyi_fold_state),popup,(GConnectFlags)0);
    g_signal_connect_object(w,"map",G_CALLBACK(gtk_widget_destroy),popup,G_CONNECT_SWAPPED);
    f->start = g_get_monotonic_time();
    f->expiry = g_timeout_add(300,fuyi_fold_expire,popup);
    gtk_widget_add_tick_callback(popup,fuyi_fold_frame,f,NULL);
    gtk_widget_show(popup);
}
