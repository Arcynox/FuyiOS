#pragma once
#include "marco.h"

// La geometría guardada corresponde al contenido de GTK, sin la sombra exterior.
namespace ventanas {
inline GdkRectangle fit(GdkRectangle area, GdkRectangle r, bool center) {
    int pad = center ? min(16, max(0, min(area.width, area.height) / 40)) : 0;
    r.width = clamp(r.width, 1, max(1, area.width - 2 * pad));
    r.height = clamp(r.height, 1, max(1, area.height - 2 * pad));
    if (center) {
        r.x = area.x + (area.width - r.width) / 2;
        r.y = area.y + (area.height - r.height) * 2 / 5;
    }
    r.x = clamp(r.x, area.x, area.x + area.width - r.width);
    r.y = clamp(r.y, area.y, area.y + area.height - r.height);
    return r;
}

// Recuperar una ventana que quedó casi fuera de pantalla al desconectar un
// monitor. Mantener accesible la cabecera incluso si el mínimo supera el área.
inline GdkRectangle restore(GdkRectangle area, GdkRectangle saved) {
    GdkRectangle overlap;
    bool usable = gdk_rectangle_intersect(&area,&saved,&overlap) &&
                  overlap.width >= min(120,saved.width) && overlap.height >= min(48,saved.height);
    return fit(area, saved, !usable);
}

inline gint64 visibleArea(GdkRectangle bounds, GdkRectangle saved) {
    GdkRectangle overlap;
    if (!gdk_rectangle_intersect(&bounds,&saved,&overlap)) return 0;
    return gint64(overlap.width)*overlap.height;
}

inline GdkMonitor *target(GdkDisplay *display, const GdkRectangle *saved) {
    if (saved) {
        GdkMonitor *best=nullptr;
        gint64 largest=0;
        for (int i=0; i<gdk_display_get_n_monitors(display); ++i) {
            auto monitor = gdk_display_get_monitor(display, i);
            GdkRectangle bounds;
            gdk_monitor_get_geometry(monitor, &bounds);
            int cx = saved->x + saved->width / 2, cy = saved->y + saved->height / 2;
            if (cx >= bounds.x && cx < bounds.x + bounds.width &&
                cy >= bounds.y && cy < bounds.y + bounds.height)
                return monitor;
            // Tras desconectar una pantalla el centro puede quedar fuera de
            // todas. Preferir la parte visible antes que el puntero.
            auto visible=visibleArea(bounds,*saved);
            if (visible>largest) { largest=visible; best=monitor; }
        }
        if (best) return best;
    }
    auto seat = gdk_display_get_default_seat(display);
    if (auto pointer = seat ? gdk_seat_get_pointer(seat) : nullptr) {
        int x, y;
        gdk_device_get_position(pointer, nullptr, &x, &y);
        if (auto monitor = gdk_display_get_monitor_at_point(display, x, y))
            return monitor;
    }
    auto primary = gdk_display_get_primary_monitor(display);
    return primary || !gdk_display_get_n_monitors(display) ? primary : gdk_display_get_monitor(display, 0);
}

struct Geometry {
    string file;
    GdkRectangle last{};
    guint pending = 0;
    GdkRectangle written{};
    bool wasMaximized = false;
    ~Geometry() { if (pending) g_source_remove(pending); }
    static void settle(W w, Geometry *g) {
        // configure-event llega antes de que GTK aplique el tamaño y el estado.
        if (g->pending) return;
        // Agrupar los configure de un arrastre sin leer la geometría en cada evento.
        g->pending = g_timeout_add(40,[](gpointer p) -> gboolean {
            W w = GTK_WIDGET(p);
            auto g = static_cast<Geometry *>(g_object_get_data(G_OBJECT(w), "fuyi-geometry"));
            g->pending = 0;
            if (normal(w)) g->last = read(w);
            return G_SOURCE_REMOVE;
        }, w);
    }

    static bool normal(W w) {
        auto native = gtk_widget_get_window(w);
        return native && gtk_widget_get_mapped(w) && !(gdk_window_get_state(native) &
               (GDK_WINDOW_STATE_MAXIMIZED | GDK_WINDOW_STATE_FULLSCREEN |
                GDK_WINDOW_STATE_ICONIFIED | GDK_WINDOW_STATE_TILED));
    }
    static GdkRectangle read(W w) {
        GdkRectangle r;
        gtk_window_get_position(GTK_WINDOW(w), &r.x, &r.y);
        gtk_window_get_size(GTK_WINDOW(w), &r.width, &r.height);
        return r;
    }
    static void contain(GdkScreen *, W w) {
        if (!normal(w)) return;
        auto r = read(w);
        auto mon = target(gtk_widget_get_display(w), &r);
        if (!mon) return;
        GdkRectangle area;
        gdk_monitor_get_workarea(mon, &area);
        auto visible = restore(area, r);
        if (visible.width != r.width || visible.height != r.height)
            gtk_window_resize(GTK_WINDOW(w), visible.width, visible.height);
        if (visible.x != r.x || visible.y != r.y)
            gtk_window_move(GTK_WINDOW(w), visible.x, visible.y);
    }
    void remember(bool maximized) {
        if (gdk_rectangle_equal(&last,&written) && maximized==wasMaximized) return;
        if (file.empty() || last.width <= 0 || last.height <= 0) return;
        auto data = json_object_new_object();
        put(data, "x", json_object_new_int(last.x));
        put(data, "y", json_object_new_int(last.y));
        put(data, "width", json_object_new_int(last.width));
        put(data, "height", json_object_new_int(last.height));
        put(data, "maximized", json_object_new_boolean(maximized));
        if (save(data, file)) {
            written = last;
            wasMaximized = maximized;
        }
        json_object_put(data);
    }
};

inline void place(W w, const string &title, int width, int height) {
    string file;
    GdkRectangle r{0, 0, width, height};
    bool saved = false, maximized = false;
    if (!smoke && !conf.empty() && !g_mkdir_with_parents((conf + "ventanas").c_str(), 0700)) {
        file = conf + "ventanas/" + take(g_uri_escape_string(title.c_str(), nullptr, false)) + ".json";
        auto j = obj(file);
        GdkRectangle old{json_object_get_int(get(j,"x")), json_object_get_int(get(j,"y")),
                         json_object_get_int(get(j,"width")), json_object_get_int(get(j,"height"))};
        if (old.width >= 200 && old.width <= 32768 && old.height >= 100 && old.height <= 32768 &&
            abs(long(old.x)) <= 65536 && abs(long(old.y)) <= 65536) {
            r = old;
            saved = true;
            maximized = json_object_get_boolean(get(j, "maximized"));
        }
        json_object_put(j);
    }
    auto mon = target(gtk_widget_get_display(w), saved ? &r : nullptr);
    if (!mon) return;
    GdkRectangle area;
    gdk_monitor_get_workarea(mon, &area);
    auto previous = r;
    r = saved ? restore(area, r) : fit(area, r, true);
    gtk_window_set_default_size(GTK_WINDOW(w), r.width, r.height);
    gtk_window_move(GTK_WINDOW(w), r.x, r.y);
    if (maximized) gtk_window_maximize(GTK_WINDOW(w));
    auto data = new Geometry{file, r};
    if (saved) {
        data->written = previous;
        data->wasMaximized = maximized;
    }
    g_object_set_data_full(G_OBJECT(w), "fuyi-geometry", data,
                           [](gpointer p) { delete static_cast<Geometry *>(p); });
    g_signal_connect(w, "configure-event", G_CALLBACK(+[](W w, GdkEventConfigure *, Geometry *g) -> gboolean {
        Geometry::settle(w, g);
        return FALSE;
    }), data);
    g_signal_connect(w, "map", G_CALLBACK(Geometry::settle), data);
    g_signal_connect(w, "unmap", G_CALLBACK(+[](W w, Geometry *g) {
        if (g->pending) {
            g_source_remove(g->pending);
            g->pending = 0;
            auto native = gtk_widget_get_window(w);
            if (native && !(gdk_window_get_state(native) & (GDK_WINDOW_STATE_MAXIMIZED |
                 GDK_WINDOW_STATE_FULLSCREEN | GDK_WINDOW_STATE_ICONIFIED | GDK_WINDOW_STATE_TILED)))
                g->last = Geometry::read(w);
        }
        g->remember(gtk_window_is_maximized(GTK_WINDOW(w)));
    }), data);
    // El panel puede cambiar de borde sin que cambie la resolución.
    auto display = gtk_widget_get_display(w);
    for (int i = 0; i < gdk_display_get_n_monitors(display); ++i)
        g_signal_connect_object(gdk_display_get_monitor(display, i), "notify::workarea",
            G_CALLBACK(+[](GObject *, GParamSpec *, W window) {
                Geometry::contain(nullptr, window);
            }), w, GConnectFlags(0));
    for (auto signal : {"monitors-changed", "size-changed"})
        g_signal_connect_object(gtk_widget_get_screen(w), signal, G_CALLBACK(Geometry::contain), w, GConnectFlags(0));
}

// Usar la altura asignada por GTK. Un clic suelto nunca inicia un arrastre.
struct Drag {
    W region;
    bool armed = false;
    int x = 0, y = 0;

    bool freeArea(W w, GdkEventButton *e) {
        int left, top, x0, y0;
        if (!gtk_widget_translate_coordinates(region, w, 0, 0, &left, &top)) return false;
        gdk_window_get_origin(gtk_widget_get_window(w), &x0, &y0);
        auto content = gtk_bin_get_child(GTK_BIN(w));
        GtkAllocation a;
        gtk_widget_get_allocation(content, &a);
        double x = e->x_root - x0, y = e->y_root - y0;
        if (x < a.x || x >= a.x+a.width || y < a.y || y >= top + gtk_widget_get_allocated_height(region) + 6)
            return false;
        // Los huecos de la cápsula y los botones deshabilitados tampoco son asas.
        if (!GTK_IS_DIALOG(w) && x >= left && x < left + gtk_widget_get_allocated_width(region) &&
            y >= top && y < top + gtk_widget_get_allocated_height(region)) return false;
        for (auto child = gtk_get_event_widget((GdkEvent *)e); child && child != w;
             child = gtk_widget_get_parent(child))
            if (GTK_IS_BUTTON(child) || GTK_IS_EDITABLE(child) || GTK_IS_RANGE(child) ||
                GTK_IS_TEXT_VIEW(child) || GTK_IS_COMBO_BOX(child) || GTK_IS_TREE_VIEW(child) ||
                GTK_IS_MENU_SHELL(child) || GTK_IS_NOTEBOOK(child) || gtk_widget_get_can_focus(child))
                return false;
        return true;
    }
    static gboolean press(W w, GdkEventButton *e, Drag *g) {
        g->armed = false;
        if (!g->freeArea(w,e)) return FALSE;
        if (gdk_event_triggers_context_menu((GdkEvent *)e))
            return gdk_window_show_window_menu(gtk_widget_get_window(w), (GdkEvent *)e);
        if (e->button != 1) return FALSE;
        fuyi_stop_fade(w);
        if (e->type == GDK_2BUTTON_PRESS && !GTK_IS_DIALOG(w))
            fuyi_zoom(GTK_WINDOW(w));
        else if (e->type == GDK_BUTTON_PRESS) {
            g->armed = true;
            g->x = e->x_root;
            g->y = e->y_root;
        }
        return TRUE;
    }
    static gboolean move(W w, GdkEventMotion *e, Drag *g) {
        if (!(e->state & GDK_BUTTON1_MASK)) g->armed = false;
        if (!g->armed || !gtk_drag_check_threshold(w,g->x,g->y,e->x_root,e->y_root)) return FALSE;
        g->armed = false;
        gtk_window_begin_move_drag(GTK_WINDOW(w), 1, g->x, g->y, e->time);
        return TRUE;
    }
};

inline void header(W w, W region) {
    auto g = new Drag{region};
    g_object_set_data_full(G_OBJECT(w), "fuyi-drag", g, [](gpointer p) { delete static_cast<Drag *>(p); });
    gtk_widget_add_events(w, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON1_MOTION_MASK);
    g_signal_connect(w, "button-press-event", G_CALLBACK(Drag::press), g);
    g_signal_connect(w, "motion-notify-event", G_CALLBACK(Drag::move), g);
    g_signal_connect(w,"unmap",G_CALLBACK(+[](W,Drag *g) { g->armed=false; }),g);
    g_signal_connect(w,"grab-broken-event",G_CALLBACK(+[](W,GdkEventGrabBroken *,Drag *g) -> gboolean {
        g->armed=false;
        return FALSE;
    }),g);
    g_signal_connect(w, "button-release-event", G_CALLBACK(+[](W, GdkEventButton *, Drag *g) -> gboolean {
        g->armed = false;
        return FALSE;
    }), g);
}
}
