#pragma once
#include <gtk/gtk.h>
#include <math.h>

// Un menú de GTK tiene su propia ventana. Sin canal alfa, las esquinas
// redondeadas dejan cuatro manchas negras sobre el escritorio.
static void menu_composition(GtkWidget *menu) {
    GtkStyleContext *style = gtk_widget_get_style_context(menu);
    GdkScreen *screen = gtk_widget_get_screen(menu);
    if (gdk_screen_is_composited(screen) && gdk_screen_get_rgba_visual(screen))
        gtk_style_context_remove_class(style,"panel-solid");
    else
        gtk_style_context_add_class(style,"panel-solid");
}

static GtkWidget *panel_menu(void) {
    GtkWidget *menu = gtk_menu_new();
    GtkWidget *window = gtk_widget_get_toplevel(menu);
    GdkVisual *visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(menu));
    if (visual && !gtk_widget_get_realized(window)) gtk_widget_set_visual(window,visual);
    gtk_menu_set_reserve_toggle_size(GTK_MENU(menu),FALSE);
    g_signal_connect(menu,"composited-changed",G_CALLBACK(menu_composition),NULL);
    menu_composition(menu);
    return menu;
}

typedef enum { DOCK_BOTTOM, DOCK_LEFT, DOCK_RIGHT, TASKBAR } DockLayout;
static DockLayout dock_layout;
static gboolean dock_vertical(void) {
    return dock_layout==DOCK_LEFT || dock_layout==DOCK_RIGHT;
}

// Cada botón representa un grupo de ventanas y, si existe, su lanzador.
typedef struct {
    GdkPixbuf *icon, *original;
    double level, speed, target, press, pressure;
    gint64 start, launch;
    guint tick;
    GtkWidget *button;
    GdkWindow *overlay;
    double offset, lateral, shift;
    int side;
    PangoLayout *label;
    char *key;
    GAppInfo *app;
    gboolean open, fixed, focused;
    int label_shift;
} Harbour;

static double harbour_ease(double t) {
    t = 1 - CLAMP(t, 0., 1.);
    return 1 - t*t*t;
}

static double harbour_hop(double t) {
    return t <= 0 || t >= 1 ? 0 : 4*t*(1-t);
}

static void harbour_paint(cairo_t *cr, Harbour *h, double x, double y, double size) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, size/gdk_pixbuf_get_width(h->icon), size/gdk_pixbuf_get_height(h->icon));
    gdk_cairo_set_source_pixbuf(cr, h->icon, 0, 0);
    // Al reducir a tamaño de reposo, promediar los detalles finos de metal y papel.
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
    cairo_paint(cr);
    cairo_restore(cr);
}

// Una capa sin entrada permite dibujar por encima del borde sin mover los botones.
static void harbour_overlay(GdkWindow *layer, Harbour *h) {
    // Centrar y limpiar el fotograma completo, incluso al ensanchar la capa para el rótulo.
    cairo_rectangle_int_t bounds = {0,0,gdk_window_get_width(layer),gdk_window_get_height(layer)};
    cairo_region_t *region = cairo_region_create_rectangle(&bounds);
    GdkDrawingContext *context = gdk_window_begin_draw_frame(layer,region);
    cairo_t *cr = gdk_drawing_context_get_cairo_context(context);
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, 0, 0, 0, 0);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    double jump = h->launch ? harbour_hop((g_get_monotonic_time()-h->launch)/360000.) : 0;
    double size = h->side * (.77 + .50*h->level);
    double lift = h->side * (.11*MAX(0,h->level) + .30*jump);
    double shape = 1 + .075*jump - .085*h->press;
    cairo_save(cr);
    cairo_translate(cr,bounds.width/2. + h->side*h->offset,bounds.height-.115*h->side-lift-2);
    cairo_scale(cr,1/shape,shape);
    harbour_paint(cr,h,-size/2,-size,size);
    cairo_restore(cr);
    // El nombre acompaña al ícono elevado, sin repetir la miniatura de XFCE.
    if (h->label && h->target == 1 && h->level > .9 && !h->launch) {
        int width,height;
        pango_layout_get_pixel_size(h->label,&width,&height);
        double x = (bounds.width-width)/2. + h->label_shift, y = .35*h->side;
        double alpha = harbour_ease((h->level-.9)*10);
        cairo_set_source_rgba(cr,.045,.065,.10,.88*alpha);
        cairo_set_line_width(cr,height+10);
        cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
        cairo_move_to(cr,x,y+height/2.);
        cairo_line_to(cr,x+width,y+height/2.);
        cairo_stroke(cr);
        cairo_set_source_rgba(cr,1,1,1,alpha);
        cairo_move_to(cr,x,y);
        pango_cairo_show_layout(cr,h->label);
    }
    gdk_window_end_draw_frame(layer,context);
    cairo_region_destroy(region);
}

static void harbour_hide(GtkWidget *button, Harbour *h) {
    if (h->overlay) gdk_window_hide(h->overlay);
    if (h->tick) gtk_widget_remove_tick_callback(button,h->tick);
    h->tick = h->launch = 0;
    h->target = h->level = h->shift = h->offset = 0;
    h->speed = h->lateral = h->press = h->pressure = 0;
    gtk_widget_queue_draw(button);
}

static void harbour_position(GtkWidget *button, Harbour *h) {
    GtkWidget *panel = gtk_widget_get_toplevel(button);
    int x,y,ox,oy;
    if (!gtk_widget_translate_coordinates(button,panel,0,0,&x,&y)) return;
    gdk_window_get_origin(gtk_widget_get_window(panel),&ox,&oy);
    int w = gtk_widget_get_allocated_width(button), height = gtk_widget_get_allocated_height(button);
    h->side = MIN(w,height);
    int width = MAX(392,2*h->side), extent = 2*h->side+36;
    int center = ox+x+w/2;
    int left = center-width/2, top = oy+y+(height+h->side)/2-extent;
    // Desplazar sólo el rótulo cuando el ícono está junto al borde del monitor.
    h->label_shift = 0;
    if (h->label && h->target == 1) {
        GdkRectangle rect;
        GdkMonitor *monitor = gdk_display_get_monitor_at_point(gtk_widget_get_display(button),center,oy+y);
        if (monitor) {
            gdk_monitor_get_geometry(monitor,&rect);
            int label_width;
            pango_layout_get_pixel_size(h->label,&label_width,NULL);
            int margin = label_width/2+19;
            h->label_shift = CLAMP(center,rect.x+margin,rect.x+rect.width-margin)-center;
        }
    }
    if (!h->overlay) {
        GdkScreen *screen = gtk_widget_get_screen(button);
        GdkWindowAttr attr = {0};
        attr.visual = gdk_screen_get_rgba_visual(screen);
        if (!attr.visual) return;
        attr.window_type = GDK_WINDOW_TEMP;
        attr.wclass = GDK_INPUT_OUTPUT;
        attr.override_redirect = TRUE;
        attr.type_hint = GDK_WINDOW_TYPE_HINT_DND;
        attr.x = left;
        attr.y = top;
        attr.width = width;
        attr.height = extent;
        h->overlay = gdk_window_new(gdk_screen_get_root_window(screen), &attr,
            GDK_WA_X | GDK_WA_Y | GDK_WA_VISUAL | GDK_WA_NOREDIR | GDK_WA_TYPE_HINT);
        cairo_region_t *empty = cairo_region_create();
        gdk_window_input_shape_combine_region(h->overlay,empty,0,0);
        cairo_region_destroy(empty);
    }
    gdk_window_move_resize(h->overlay,left,top,width,extent);
    if (!gdk_window_is_visible(h->overlay)) gdk_window_show(h->overlay);
    if (h->target > .5) gdk_window_raise(h->overlay);
    harbour_overlay(h->overlay,h);
}

// Solución de un resorte con amortiguamiento crítico. Mantener la velocidad
// al invertir el movimiento evita saltos cuando el puntero cruza varios íconos.
static gboolean harbour_step(double *value,double *speed,double target,double dt,double omega) {
    double delta = *value-target;
    double tangent = *speed+omega*delta;
    double attenuation = exp(-omega*dt);
    *value = target+(delta+tangent*dt)*attenuation;
    *speed = (*speed-omega*tangent*dt)*attenuation;
    if (fabs(*value-target)>.001 || fabs(*speed)>.04) return TRUE;
    *value=target;
    *speed=0;
    return FALSE;
}

static gboolean harbour_frame(GtkWidget *button, GdkFrameClock *clock, gpointer data) {
    Harbour *h = data;
    gint64 now = gdk_frame_clock_get_frame_time(clock);
    double dt = MAX(0.,(now-h->start)/1000000.);
    h->start = now;
    gboolean moving = harbour_step(&h->level,&h->speed,h->target,dt,42.);
    moving |= harbour_step(&h->offset,&h->lateral,h->shift,dt,42.);
    moving |= harbour_step(&h->press,&h->pressure,h->target==.68,dt,65.);
    if (now - h->launch >= 360000) h->launch = 0;
    if (!gdk_screen_is_composited(gtk_widget_get_screen(button)) || (!moving && !h->launch && !h->target)) {
        if (h->overlay) gdk_window_hide(h->overlay);
    } else {
        harbour_position(button,h);
    }
    gtk_widget_queue_draw(button);
    if (moving || h->launch) return G_SOURCE_CONTINUE;
    h->tick = 0;
    return G_SOURCE_REMOVE;
}

static void harbour_animate(GtkWidget *button, Harbour *h, double target, double shift, gboolean launch) {
    gboolean motion = FALSE;
    g_object_get(gtk_widget_get_settings(button), "gtk-enable-animations", &motion, NULL);
    if (h->label)
        gtk_widget_set_has_tooltip(button,dock_layout != DOCK_BOTTOM || !motion || !gdk_screen_is_composited(gtk_widget_get_screen(button)));
    if (!motion || dock_layout != DOCK_BOTTOM) {
        harbour_hide(button,h);
        return;
    }
    if (target == h->target && shift == h->shift && !launch) return;
    h->shift = shift;
    h->target = target;
    if (!h->tick) h->start = g_get_monotonic_time();
    if (launch) h->launch = g_get_monotonic_time();
    if (!h->tick) h->tick = gtk_widget_add_tick_callback(button, harbour_frame, h, NULL);
}

static GList *harbour_icons;
static Harbour *dragged;

static void harbour_state(GtkWidget *button, GtkStateFlags previous, Harbour *h) {
    if (dragged) return;
    GtkStateFlags state = gtk_widget_get_state_flags(button);
    gboolean hot = (state & GTK_STATE_FLAG_PRELIGHT) || gtk_widget_has_visible_focus(button);
    gboolean active = (state & GTK_STATE_FLAG_ACTIVE) != 0;
    harbour_animate(button,h,hot ? (active ? .68 : 1) : 0,0,
                    hot && !active && (previous & GTK_STATE_FLAG_ACTIVE));
    GList *node = g_list_find(harbour_icons,h);
    if (!node) return;
    for (int dir=-1;dir<=1;dir+=2) {
        GList *near = dir < 0 ? node->prev : node->next;
        if (!near) continue;
        Harbour *other = near->data;
        if (gtk_widget_get_state_flags(other->button) & GTK_STATE_FLAG_PRELIGHT) continue;
        if (!hot && other->shift != dir*.13) continue;
        harbour_animate(other->button,other,hot ? .29 : 0,hot ? dir*.13 : 0,FALSE);
    }
}

static gboolean harbour_draw(GtkWidget *button, cairo_t *cr, Harbour *h) {
    int w = gtk_widget_get_allocated_width(button), height = gtk_widget_get_allocated_height(button);
    double side = MIN(w, height);
    double size = dock_layout==TASKBAR ? MIN(26, floor(side*.65)) : side*.77;
    GtkStyleContext *ctx = gtk_widget_get_style_context(button);
    gtk_render_background(ctx, cr, 0, 0, w, height);
    if (gtk_widget_has_visible_focus(button))
        gtk_render_focus(ctx, cr, 2, 2, w-4, height-4);
    double left = (w-size)/2, top = (height-size)/2;
    if (dock_layout == TASKBAR) {
        if (h->focused) {
            cairo_set_source_rgba(cr,1,1,1,.14);
            cairo_rectangle(cr,0,0,w,height);
            cairo_fill(cr);
        }
        harbour_paint(cr,h,floor(left),floor(top),size);
        if (h->open) {
            int inset = h->focused ? 0 : MIN(5,w/4);
            GdkRGBA accent;
            gtk_style_context_get_color(ctx,GTK_STATE_FLAG_NORMAL,&accent);
            gdk_cairo_set_source_rgba(cr,&accent);
            cairo_rectangle(cr,inset,height-3,w-2*inset,3);
            cairo_fill(cr);
        }
        return TRUE;
    }
    if (!h->overlay || !gdk_window_is_visible(h->overlay))
        harbour_paint(cr,h,left+(dock_layout==DOCK_LEFT?2:dock_layout==DOCK_RIGHT?-2:0),
                      top-(dock_vertical()?0:2),size);
    if (h->open) {
        double radius = CLAMP(side*.038,1.65,2.35);
        double x = dock_layout==DOCK_LEFT ? radius+2 : dock_layout==DOCK_RIGHT ? w-radius-2 : left+size/2;
        double y = dock_vertical() ? height/2. : height-radius-2;
        cairo_arc(cr,x,y,radius,0,2*G_PI);
        cairo_set_source_rgb(cr,1,1,1);
        cairo_fill(cr);
    }
    return TRUE;
}

static void harbour_free(gpointer data) {
    Harbour *h = data;
    harbour_icons = g_list_remove(harbour_icons,h);
    if (h->overlay) gdk_window_destroy(h->overlay);
    g_clear_object(&h->label);
    g_clear_object(&h->app);
    g_free(h->key);
    g_clear_object(&h->original);
    g_object_unref(h->icon);
    g_free(h);
}

static void harbour_motion_changed(GtkSettings *settings,GParamSpec *spec,GtkWidget *button) {
    (void)spec;
    gboolean motion = FALSE;
    g_object_get(settings,"gtk-enable-animations",&motion,NULL);
    Harbour *h=g_object_get_data(G_OBJECT(button),"harbour");
    if (!motion && h) {
        harbour_hide(button,h);
        if (h->label) gtk_widget_set_has_tooltip(button,TRUE);
    }
}

static Harbour *attach_icon(GtkWidget *widget,GdkPixbuf *icon,const char *name,const char *key,gboolean open) {
    Harbour *h = g_new0(Harbour, 1);
    h->icon = icon;
    h->button = widget;
    if (name) {
        h->label = gtk_widget_create_pango_layout(widget,name);
        pango_layout_set_ellipsize(h->label,PANGO_ELLIPSIZE_END);
        int natural = 0;
        pango_layout_get_pixel_size(h->label,&natural,NULL);
        if (natural > 172) pango_layout_set_width(h->label,172*PANGO_SCALE);
        pango_layout_set_alignment(h->label,PANGO_ALIGN_CENTER);
        atk_object_set_name(gtk_widget_get_accessible(widget),name);
        gtk_widget_set_has_tooltip(widget,FALSE);
    }
    h->key = g_strdup(key);
    h->open = open;
    harbour_icons = g_list_append(harbour_icons,h);
    g_signal_connect(widget,"unmap",G_CALLBACK(harbour_hide),h);
    g_object_set_data_full(G_OBJECT(widget), "harbour", h, harbour_free);
    g_signal_connect_object(gtk_widget_get_settings(widget),"notify::gtk-enable-animations",
                            G_CALLBACK(harbour_motion_changed),widget,0);
    g_signal_connect(widget, "draw", G_CALLBACK(harbour_draw), h);
    g_signal_connect(widget, "state-flags-changed", G_CALLBACK(harbour_state), h);
    return h;
}

#include "ventanas.h"
