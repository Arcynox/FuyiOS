#pragma once
#include <gtk/gtk.h>

// Los controles comparten métricas y trazos en las apps de FuyiOS y el módulo GTK.
typedef struct {
    guint tick;
    gint64 start;
} FuyiFade;

static gboolean fuyi_animate(GtkWidget *w) {
    gboolean animate = FALSE;
    g_object_get(gtk_widget_get_settings(w), "gtk-enable-animations", &animate, NULL);
    return animate && gtk_widget_get_mapped(w) && gdk_screen_is_composited(gtk_widget_get_screen(w));
}

#include "minimizar.h"

// Cerrar y minimizar se despachan
// al soltar el botón, incluso si no llega otro fotograma.
static gboolean fuyi_tick(GtkWidget *w, GdkFrameClock *clock, gpointer data) {
    FuyiFade *fade = (FuyiFade *)data;
    double t = (gdk_frame_clock_get_frame_time(clock) - fade->start) / 120000.;
    if (t >= 1 || !fuyi_animate(w)) {
        fade->tick = 0;
        gtk_widget_set_opacity(w, 1);
        return G_SOURCE_REMOVE;
    }
    t = MAX(0., t);
    gtk_widget_set_opacity(w, 1 - .14*(1-t)*(1-t));
    return G_SOURCE_CONTINUE;
}

static void fuyi_stop_fade(GtkWidget *w) {
    FuyiFade *fade = (FuyiFade *)g_object_get_data(G_OBJECT(w), "fuyi-fade");
    if (fade && fade->tick) {
        gtk_widget_remove_tick_callback(w, fade->tick);
        fade->tick = 0;
        gtk_widget_set_opacity(w, 1);
    }
}

static void fuyi_appear(GtkWidget *w, gpointer unused G_GNUC_UNUSED) {
    FuyiFade *fade = (FuyiFade *)g_object_get_data(G_OBJECT(w), "fuyi-fade");
    if (fade->tick || !fuyi_animate(w)) return;
    fade->start = gdk_frame_clock_get_frame_time(gtk_widget_get_frame_clock(w));
    gtk_widget_set_opacity(w, .86);
    fade->tick = gtk_widget_add_tick_callback(w, fuyi_tick, fade, NULL);
}

static void describe(GtkWidget *button, const char *name) {
    gtk_widget_set_tooltip_text(GTK_WIDGET(button), name);
    atk_object_set_name(gtk_widget_get_accessible(GTK_WIDGET(button)), name);
}

static void fuyi_zoom(GtkWindow *w) {
    if (!gtk_window_get_resizable(w)) return;
    if (gtk_window_is_maximized(w)) gtk_window_unmaximize(w);
    else gtk_window_maximize(w);
}

static gboolean fuyi_state(GtkWidget *w, GdkEventWindowState *e, GtkWidget *button) {
    if (e->changed_mask & GDK_WINDOW_STATE_MAXIMIZED) {
        describe(button, e->new_window_state & GDK_WINDOW_STATE_MAXIMIZED
                                         ? "Restaurar" : "Maximizar");
        gtk_widget_queue_draw(button);
    }
    if (e->changed_mask & GDK_WINDOW_STATE_ICONIFIED) {
        if (e->new_window_state & GDK_WINDOW_STATE_ICONIFIED)
            fuyi_stop_fade(w);
        else
            fuyi_appear(w, NULL);
    }
    return FALSE;
}

static gboolean fuyi_glyph(GtkWidget *area, cairo_t *cr, gpointer data) {
    int role = GPOINTER_TO_INT(data);
    GtkWidget *b = gtk_widget_get_parent(area);
    GdkRGBA fg;
    gtk_style_context_get_color(gtk_widget_get_style_context(b), gtk_widget_get_state_flags(b), &fg);
    gdk_cairo_set_source_rgba(cr, &fg);
    cairo_translate(cr, gtk_widget_get_allocated_width(area)/2., gtk_widget_get_allocated_height(area)/2.);
    cairo_set_line_width(cr, 1.6);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    if (role == 0) {
        cairo_move_to(cr,-5,2); cairo_line_to(cr,5,2);
    } else if (role == 2) {
        cairo_move_to(cr,-4,-4); cairo_line_to(cr,4,4);
        cairo_move_to(cr,-4,4); cairo_line_to(cr,4,-4);
    } else if (gtk_window_is_maximized(GTK_WINDOW(gtk_widget_get_toplevel(area)))) {
        cairo_rectangle(cr,-5,-2,7,7);
        cairo_move_to(cr,-2,-5); cairo_line_to(cr,5,-5); cairo_line_to(cr,5,2);
    } else {
        for (int i=0; i<4; ++i)
            cairo_arc(cr, i==0 || i==3 ? 3 : -3, i<2 ? 3 : -3, 1.5, i*G_PI_2, (i+1)*G_PI_2);
        cairo_close_path(cr);
    }
    cairo_stroke(cr);
    return TRUE;
}

static void fuyi_action(GtkButton *button, GtkWindow *window) {
    int role = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "role"));
    fuyi_stop_fade(GTK_WIDGET(window));
    if (role == 0) {
        fuyi_fold(GTK_WIDGET(window));
        gtk_window_iconify(window);
    }
    else if (role == 1)
        fuyi_zoom(window);
    else if (GTK_IS_DIALOG(window))
        gtk_dialog_response(GTK_DIALOG(window), GTK_RESPONSE_CANCEL);
    else
        gtk_window_close(window); // Respetar delete-event y los documentos sin guardar.
}

static GtkWidget *fuyi_controls(GtkWidget *w) {
    GtkWidget *pill = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(pill), "fuyi-pill");
    const char *names[] = {"Minimizar", "Maximizar", "Cerrar"};
    for (int i = GTK_IS_DIALOG(w) ? 2 : 0; i < 3; i++) {
        GtkWidget *b = gtk_button_new();
        GtkWidget *area = gtk_drawing_area_new();
        gtk_widget_set_size_request(area, 36, 30);
        gtk_widget_set_focus_on_click(b, FALSE);
        describe(b, names[i]);
        gtk_container_add(GTK_CONTAINER(b), area);
        gtk_container_add(GTK_CONTAINER(pill), b);
        g_object_set_data(G_OBJECT(b), "role", GINT_TO_POINTER(i));
        g_signal_connect(area, "draw", G_CALLBACK(fuyi_glyph), GINT_TO_POINTER(i));
        g_signal_connect_object(b, "clicked", G_CALLBACK(fuyi_action), w, (GConnectFlags)0);
        if (i == 1) {
            g_object_bind_property(w, "resizable", b, "sensitive", G_BINDING_SYNC_CREATE);
            g_signal_connect_object(w, "window-state-event", G_CALLBACK(fuyi_state), b, (GConnectFlags)0);
        }
        if (i == 2)
            g_object_bind_property(w, "deletable", b, "sensitive", G_BINDING_SYNC_CREATE);
    }
    g_object_set_data_full(G_OBJECT(w), "fuyi-fade", g_new0(FuyiFade, 1), g_free);
    g_signal_connect_after(w, "map", G_CALLBACK(fuyi_appear), NULL);
    g_signal_connect_swapped(w, "unmap", G_CALLBACK(fuyi_stop_fade), w);
    return pill;
}
