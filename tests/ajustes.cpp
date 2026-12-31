#include "../live/native/centro.hpp"
#include <cassert>

int main(int argc, char **argv) {
    if (argc == 2) base = argv[1];
    assert(ajustes::tarea("bajar el volu")=="audio");
    assert(ajustes::tarea("cambiar el fondo de pan")=="fondos");
    assert(ajustes::tarea("cambiar el mo").empty()); // monitor o modo oscuro
    assert(ajustes::tarea("volu").empty());
    for (const auto &p : ajustes::paneles) {
        auto porNombre = ajustes::coincidencias(p.nombre);
        assert(!porNombre.empty() && porNombre.front() == &p);
    }
    auto iconos = ajustes::coincidencias("Ajustes · ICONOS");
    assert(iconos.size() > 1 && iconos.front()->id == "iconos");
    assert(ajustes::coincidencias("tema").at(0)->id == "aspecto");
    assert(ajustes::coincidencias("  cambiar    el  fondo de pan ").at(0)->id == "fondos");
    assert(ajustes::coincidencias("bajar el volu").size() == 1);
    assert(ajustes::coincidencias("no existe este panel").empty());
    set<string> ids, archivos;
    int integrados = 0;
    for (const auto &p : ajustes::paneles) {
        assert(ids.insert(p.id).second);
        if (argc == 2) for (bool compacta : {false,true})
            assert(fs::is_regular_file(ajustes::ilustracion(p,compacta)));
        assert(!p.nombre.empty() && !p.grupo.empty());
        assert(!p.comando.empty() || p.id == "acerca");
        if (!p.desktop.empty()) {
            assert(archivos.insert(p.desktop).second);
            assert(ajustes::agrupado(p.desktop + ".desktop"));
        }
        if (p.integrado) {
            assert(!p.desktop.empty() && p.comando.find(' ') == string::npos);
            ++integrados;
        }
        if (p.id == "pantalla")
            assert(containsTerms(ajustes::terminos(p), searchTerms("resolucion")));
    }
    assert(integrados == 16 && archivos.size() == 24);
    assert(!ajustes::agrupado("thunar.desktop"));
    assert(!ajustes::agrupado("xfce4-terminal.desktop"));
    assert(ajustes::agrupado("xfce4-session-logout.desktop"));
    assert(ajustes::agrupado("thunar-bulk-rename.desktop"));

    if (!gtk_init_check(nullptr, nullptr)) return getenv("FUYI_REQUIRE_GUI") ? 1 : 0;
    g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, nullptr);
    ajustes::Centro centro;
    centro.crear();
    gtk_widget_show_all(win);
    auto buscar = [&](const char *texto) { gtk_entry_set_text(GTK_ENTRY(centro.buscar), texto); };
    auto pagina = [&] { return gtk_stack_get_visible_child(GTK_STACK(centro.vistas)); };
    assert(pagina() == centro.grilla);
    buscar("iconos");
    auto primero = centro.filas.at(iconos.front());
    auto elegido = [](W fila) {
        return gtk_style_context_has_class(gtk_widget_get_style_context(fila), "elegido");
    };
    assert(elegido(primero));
    centro.elegir(1);
    assert(!elegido(primero) && elegido(centro.filas.at(iconos[1])));
    buscar("iconos ");
    assert(centro.filas.at(iconos.front()) == primero && elegido(primero));
    buscar("acerca");
    gtk_widget_show_all(win);
    assert(!gtk_widget_get_visible(primero));
    g_signal_emit_by_name(centro.buscar, "activate");
    assert(gtk_stack_get_visible_child(GTK_STACK(centro.stack)) == centro.detalle);
    gtk_button_clicked(GTK_BUTTON(centro.atras));
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == centro.buscar && value(centro.buscar) == "acerca");
    buscar("color inicio");
    g_signal_emit_by_name(centro.buscar,"activate");
    assert(gtk_stack_get_visible_child(GTK_STACK(centro.stack))==centro.detalle);
    gtk_button_clicked(GTK_BUTTON(centro.atras));
    assert(gtk_window_get_focus(GTK_WINDOW(win))==centro.buscar);
    buscar("sin coincidencias");
    assert(pagina() == centro.vacio && centro.encontrados.empty());
    g_signal_emit_by_name(centro.buscar, "activate");
    assert(pagina() == centro.vacio);
    centro.limpiar();
    assert(pagina() == centro.grilla && value(centro.buscar).empty());
    gtk_widget_destroy(win);
}
