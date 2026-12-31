// El dibujo se prueba sin red ni pantalla. Con GTK se ejercita también la galería.
#include "../live/native/widgets.cpp"
#include <cassert>

W findButton(W widget, const string &title) {
    if (GTK_IS_BUTTON(widget)) {
        auto label = gtk_button_get_label(GTK_BUTTON(widget));
        if (label && label == title)
            return widget;
    }
    if (!GTK_IS_CONTAINER(widget))
        return nullptr;
    auto list = gtk_container_get_children(GTK_CONTAINER(widget));
    W found = nullptr;
    for (auto i = list; i && !found; i = i->next)
        found = findButton(GTK_WIDGET(i->data), title);
    g_list_free(list);
    return found;
}

void galleryTest() {
    if (!gtk_init_check(nullptr, nullptr)) {
        assert(!getenv("FUYI_REQUIRE_GUI"));
        return;
    }
    conf = take(g_dir_make_tmp("fuyi-galeria-XXXXXX", nullptr)) + "/";
    assert(conf != "/");
    path = conf + "widgets.json";
    load();
    Gallery g;
    g.build("gallery", "");
    while (gtk_events_pending())
        gtk_main_iteration();
    assert(g.items.size() == 25 && !flag("note") && flag("photo"));
    auto &note = *find_if(begin(cards), end(cards), [](auto &c) { return c.key == "note"; });
    gtk_entry_set_text(GTK_ENTRY(g.search), " MUSICA ");
    assert(gtk_widget_get_visible(g.items.at("music").cell));
    assert(!gtk_widget_get_visible(g.items.at("photo").cell));
    gtk_entry_set_text(GTK_ENTRY(g.search), "qwerty");
    assert(gtk_stack_get_visible_child(GTK_STACK(g.stack)) == g.empty);
    g.navigate(1);
    assert(gtk_widget_get_visible(g.items.at("photo").cell));
    assert(!gtk_widget_get_visible(g.items.at("note").cell));
    g.navigate(Gallery::settings);
    gtk_button_clicked(GTK_BUTTON(g.classicBtn));
    assert(classic());
    g.navigate(0);
    auto &item = g.items.at("note");
    GdkEventButton press{};
    press.x_root = 400;
    press.y_root = 300;
    g.begin(note, &press);
    g.move(100, 170);
    assert(g.gesture.ghost);
    g.cancel();
    assert(!flag("note") && !g.gesture.ghost);
    g.begin(note, &press);
    g.move(120, 160);
    auto drop = g.gesture.rect;
    auto monitor = g.gesture.monitor;
    g.release();
    auto r = layout(monitor.width, monitor.height).at("note");
    assert(flag("note") && r.x == drop.x && r.y == drop.y);
    for (string title : {"Grande", "Pequeño"}) {
        gtk_button_clicked(GTK_BUTTON(item.preview));
        W size = findButton(item.popover, title);
        assert(size);
        gtk_button_clicked(GTK_BUTTON(size));
        assert(size_name("note") == (title == "Grande" ? "large" : "small"));
    }
    gtk_button_clicked(GTK_BUTTON(item.action));
    assert(!flag("note"));
    gtk_button_clicked(GTK_BUTTON(g.undo));
    assert(flag("note") && classic() && size_name("note") == "small");
    // Una edición externa se conserva antes de escribir y al intentar deshacer.
    J other = obj(path);
    put(other, "text", json_object_new_string("Contenido local"));
    assert(save(other, path));
    json_object_put(other);
    g.toggle(note);
    assert(!flag("note") && pref("text") == "Contenido local");
    other = obj(path);
    put(other, "text", json_object_new_string("Más reciente"));
    assert(save(other, path));
    json_object_put(other);
    g.revert();
    assert(!flag("note") && pref("text") == "Más reciente");
    auto file = path;
    path = conf; // Forzar error de escritura sin cambiar los permisos del equipo.
    g.toggle(note);
    assert(!flag("note"));
    assert(string(gtk_label_get_text(GTK_LABEL(g.hint))).find("No se pudo guardar") == 0);
    gtk_widget_destroy(win);
    auto geometry = conf + "ventanas/Editar%20widgets.json";
    assert(fs::is_regular_file(geometry));
    fs::remove(geometry);
    fs::remove(conf + "ventanas");
    fs::remove(file);
    fs::remove(conf);
}

int main() {
    prefs = json_object_new_object();
    base = "config/includes.chroot/usr/local/share/fuyi/";
    city = "Buenos Aires";
    meters = {{"Memoria", .24}, {"Espacio", .85}, {"Batería", .15}};
    photo = gdk_pixbuf_new_from_file_at_scale((base + "Bariloche.jpg").c_str(), 480, 480, true, nullptr);
    assert(photo && fs::exists(base + "nogal.jpg"));
    Materiales materiales(base + "materiales.jpg");
    assert(materiales.atlas && cairo_surface_status(materiales.atlas) == CAIRO_STATUS_SUCCESS);
    Materiales ausentes(base + "no-existe.jpg");
    auto muestra = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 64, 64);
    auto pincel = cairo_create(muestra);
    ausentes.pintar(pincel, Material::Lino, 0, 0, 64, 64, 1);
    set<unsigned> colores;
    for (int i = 0; i < 16; ++i) {
        materiales.pintar(pincel, static_cast<Material>(i), 8, 8, 48, 48, 1, 4);
        cairo_surface_flush(muestra);
        auto datos = cairo_image_surface_get_data(muestra);
        auto centro = datos + 32 * cairo_image_surface_get_stride(muestra) + 32 * 4;
        assert(datos[0] == 0);
        colores.insert((centro[0] << 16) | (centro[1] << 8) | centro[2]);
    }
    assert(colores.size() == 16);
    cairo_destroy(pincel);
    cairo_surface_destroy(muestra);
    set<string> claves;
    for (auto &c : cards) {
        assert(claves.insert(c.key).second && !ayuda(c).empty());
        put(prefs, c.key, json_object_new_boolean(true));
    }
    assert(claves.size() == 25);
    set<string> catalog;
    for (auto &category : categories)
        for (auto &key : category.keys)
            assert(catalog.insert(key).second);
    assert(catalog == claves);
    for (auto &c : cards)
        assert(sizesFor(c.key).size() == 3);
    for (auto ancho : {800, 1280, 1920}) {
        int alto = ancho == 800 ? 600 : ancho * 9 / 16;
        auto checkLayout = [&] {
            auto cajas = layout(ancho, alto);
            assert(cajas.size() == claves.size());
            for (auto &[id, r] : cajas) {
                assert(r.x >= 0 && r.y >= 46 && r.x + r.width <= ancho && r.y + r.height <= alto - 88);
                assert(r.width > 0 && r.height > 0);
                for (auto &[otra, s] : cajas)
                    assert(id == otra || !gdk_rectangle_intersect(&r, &s, nullptr));
            }
        };
        put(prefs, "positions", json_object_new_object());
        put(prefs, "sizes", json_object_new_object());
        checkLayout();
        for (auto &c : cards) {
            // Forzar que todas las posiciones guardadas coincidan.
            position(prefs, c.key, {0, 46, c.w, c.h}, {0, 0, ancho, alto});
            option(prefs, "sizes", c.key, json_object_new_string(sizesFor(c.key).back().second.c_str()));
        }
        checkLayout();
    }
    for (auto perfil : {"modern", "classic"}) {
        guardar("profile", perfil);
        for (bool oscuro : {false, true}) {
            dark = oscuro;
            for (auto estado : {"Cargando…", "Sin datos"}) {
                condition = estado;
                for (auto k : {"stock", "translate", "flight"})
                    resultados[k] = {"Consulta", estado, "", {}};
                for (auto &c : cards) {
                    auto s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, c.w, c.h);
                    auto cr = cairo_create(s);
                    paint(cr, c, true);
                    assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
                    cairo_destroy(cr);
                    cairo_surface_destroy(s);
                }
            }
        }
    }
    tablero("calc", 33./216, 95./280);
    assert(cuenta.visor == "7");
    click("timer", .8, .2);
    assert(started);
    click("timer", .8, .2);
    assert(!started);
    click("timer", .8, .8);
    assert(elapsed == 0);
    galleryTest();
    g_clear_object(&photo);
    json_object_put(prefs);
}
