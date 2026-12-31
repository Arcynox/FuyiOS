// Verifica la geometría sin monitor y los controles reales cuando GTK está disponible.
#include "../live/native/ui.hpp"
#include <cassert>

static void drain() {
    while (g_main_context_iteration(nullptr, false)) {}
}

int main() {
    using namespace ventanas;
    GdkRectangle compact{0,30,800,528}, left{-1920,30,1920,980};
    assert(visibleArea(left,{100,30,200,100})==0);
    assert(visibleArea(left,{-90,30,200,100})==9000);
    auto r = fit(compact, {1220,-70,1400,950}, false);
    assert(r.x >= 0 && r.y >= 30 && r.x+r.width <= 800 && r.y+r.height <= 558);
    r = fit(left, {-1600,140,890,530}, false);
    assert(r.x == -1600 && r.y == 140 && r.width == 890 && r.height == 530);
    r = fit(left, {20,20,760,610}, true);
    assert(r.x == -1340 && r.y > left.y && r.y+r.height < left.y+left.height);
    r = restore(compact, {796,380,450,280});
    assert(r.x==175 && r.y>compact.y);
    r = restore(compact, {10,42,700,410});
    assert(r.x==10 && r.y==42);
    assert(fuyi_fold_amount(0) == 0);
    assert(fuyi_fold_amount(.7) > fuyi_fold_amount(.4));
    assert(fuyi_fold_amount(1) > .999);
    if (!gtk_init_check(nullptr, nullptr)) return getenv("FUYI_REQUIRE_GUI") ? 1 : 0;
    conf = take(g_dir_make_tmp("fuyi-ventanas-XXXXXX", nullptr)) + "/";
    assert(conf != "/");
    g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, nullptr);
    window("Ventana de prueba", 480, 320);
    gtk_widget_show_all(win);
    drain();
    auto grip = static_cast<Drag *>(g_object_get_data(G_OBJECT(win),"fuyi-drag"));
    auto fade = static_cast<FuyiFade *>(g_object_get_data(G_OBJECT(win),"fuyi-fade"));
    assert(grip && fade && fade->tick == 0 && gtk_widget_get_opacity(win) == 1);
    if (gdk_screen_is_composited(gtk_widget_get_screen(win))) {
        gulong target[] = {540, 720, 48, 48};
        gdk_property_change(gtk_widget_get_window(win), gdk_atom_intern_static_string("_NET_WM_ICON_GEOMETRY"),
            gdk_atom_intern_static_string("CARDINAL"), 32, GDK_PROP_MODE_REPLACE, (guchar *)target, 4);
        auto folding = [] {
            GList *tops = gtk_window_list_toplevels();
            bool found = false;
            for (auto it = tops; it; it = it->next) {
                if (!g_object_get_data(G_OBJECT(it->data),"fuyi-fold")) continue;
                assert(!gtk_window_get_accept_focus(GTK_WINDOW(it->data)));
                assert(gdk_window_get_pass_through(gtk_widget_get_window(GTK_WIDGET(it->data))));
                found = true;
            }
            g_list_free(tops);
            return found;
        };
        fuyi_fold(win);
        assert(!folding());
        g_object_set(gtk_settings_get_default(),"gtk-enable-animations",TRUE,nullptr);
        fuyi_fold(win);
        assert(folding());
        GdkEventWindowState restored{};
        restored.changed_mask = GDK_WINDOW_STATE_ICONIFIED;
        gboolean handled = FALSE;
        g_signal_emit_by_name(win,"window-state-event",&restored,&handled);
        assert(!folding());
        fuyi_fold(win);
        auto limit = g_get_monotonic_time() + G_TIME_SPAN_SECOND;
        while (folding() && g_get_monotonic_time() < limit) {
            drain();
            g_usleep(2000);
        }
        assert(!folding());
        g_object_set(gtk_settings_get_default(),"gtk-enable-animations",FALSE,nullptr);
    }
    auto buttons = gtk_container_get_children(GTK_CONTAINER(grip->region));
    assert(g_list_length(buttons) == 3);
    auto zoom = GTK_WIDGET(buttons->next->data), close = GTK_WIDGET(buttons->next->next->data);
    assert(string(atk_object_get_name(gtk_widget_get_accessible(zoom))) == "Maximizar");
    assert(gtk_widget_get_allocated_width(close) >= 36 && gtk_widget_get_allocated_height(close) >= 30);
    gtk_window_set_resizable(GTK_WINDOW(win), false);
    assert(!gtk_widget_get_sensitive(zoom));
    gtk_window_set_resizable(GTK_WINDOW(win), true);
    gtk_window_set_deletable(GTK_WINDOW(win), false);
    assert(!gtk_widget_get_sensitive(close));
    gtk_window_set_deletable(GTK_WINDOW(win), true);
    int x, y, dx, dy;
    gdk_window_get_origin(gtk_widget_get_window(win), &x, &y);
    gtk_widget_translate_coordinates(grip->region, win, 0, 0, &dx, &dy);
    GdkEventButton press{};
    press.type = GDK_BUTTON_PRESS;
    press.window = gtk_widget_get_window(win);
    press.x_root = x+dx-25;
    press.y_root = y+dy+4;
    press.button = 1;
    assert(Drag::press(win,&press,grip) && grip->armed);
    GdkEventMotion motion{};
    motion.state = GDK_BUTTON1_MASK;
    motion.x_root = press.x_root+1;
    motion.y_root = press.y_root;
    assert(!Drag::move(win,&motion,grip));
    GdkEventGrabBroken interrupted{};
    gboolean handled = FALSE;
    g_signal_emit_by_name(win,"grab-broken-event",&interrupted,&handled);
    assert(!grip->armed);
    // Un borde de la cápsula sin glifo también pertenece a los controles.
    press.x_root = x+dx+1;
    assert(!Drag::press(win,&press,grip) && !grip->armed);
    press.x_root = x+dx-25;
    press.y_root += 135;
    assert(!Drag::press(win,&press,grip) && !grip->armed);

    auto d = dialog("Guardar", "Aceptar");
    assert(gtk_window_get_transient_for(GTK_WINDOW(d)) == GTK_WINDOW(win));
    assert(gtk_window_get_modal(GTK_WINDOW(d)));
    auto head = static_cast<Drag *>(g_object_get_data(G_OBJECT(d),"fuyi-drag"));
    assert(head && head->region != grip->region);
    gtk_widget_destroy(d);
    busy = true;
    gtk_button_clicked(GTK_BUTTON(close));
    drain();
    assert(gtk_widget_get_visible(win));
    assert(string(gtk_label_get_text(GTK_LABEL(status))) == "Esperá a que termine la operación.");
    // Dar tiempo al ciclo de GTK para aplicar el aviso y las dimensiones
    // mínimas. Sin esto la prueba podía cerrar antes de recibir configure.
    GtkRequisition minimum;
    gtk_widget_get_preferred_size(status,&minimum,nullptr);
    assert(minimum.height < 120);
    auto settled = g_get_monotonic_time() + 120 * G_TIME_SPAN_MILLISECOND;
    while (g_get_monotonic_time()<settled) {
        drain();
        g_usleep(2000);
    }
    assert(!fade->tick && gtk_widget_get_opacity(win) == 1);
    busy = false;
    auto dimensions = static_cast<Geometry *>(g_object_get_data(G_OBJECT(win), "fuyi-geometry"));
    auto file = dimensions->file;
    gtk_widget_destroy(win);
    g_list_free(buttons);
    auto saved = obj(file);
    assert(json_object_get_int(get(saved, "width")) == 480);
    assert(json_object_get_int(get(saved, "height")) == 320);
    assert(!json_object_get_boolean(get(saved, "maximized")));
    json_object_put(saved);
    // Una ventana maximizada conserva, por separado, el rectángulo para restaurar.
    Geometry{file, {55, 40, 410, 280}}.remember(true);
    window("Ventana de prueba", 760, 600);
    int width, height;
    gtk_window_get_default_size(GTK_WINDOW(win), &width, &height);
    assert(width == 410 && height == 280);
    saved = obj(file);
    assert(json_object_get_boolean(get(saved, "maximized")));
    json_object_put(saved);
    gtk_widget_destroy(win);
    fs::remove(file);
    fs::remove(conf+"ventanas");
    fs::remove(conf);
    cout << "Ventanas, monitores, arrastre, diálogos y efectos reducidos OK\n";
}
