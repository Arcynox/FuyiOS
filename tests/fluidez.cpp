// Medir sólo el trabajo síncrono de GTK. No incluye la presentación de cuadros.
#define main fuyi_main
#include "apps.cpp"
#undef main

void widgets(Strings) { abort(); }

template<class Action> void measure(const string &name, Action action) {
    action(0);
    vector<gint64> times;
    times.reserve(100);
    for (int i = 1; i <= 100; ++i) {
        auto start = g_get_monotonic_time();
        action(i);
        times.push_back(g_get_monotonic_time() - start);
    }
    sort(times.begin(), times.end());
    cout << name << " · mediana " << (times[49] + times[50]) / 2.
         << " µs · p95 " << times[94] << " µs\n";
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    base = g_getenv("FUYI_DATA");
    conf = string(g_get_user_config_dir()) + "/fuyi/";
    install_css();
    auto app = gtk_application_new(nullptr, GApplicationFlags(0));
    if (!g_application_register(G_APPLICATION(app), nullptr, nullptr)) return 1;
    g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, nullptr);
    buscar::Search search;
    search.show(app);
    cout << search.catalog.items.size() << " entradas de búsqueda\n";
    measure("Filtro", [&](int i) {
        gtk_entry_set_text(GTK_ENTRY(search.query), i % 2 ? "a" : "aj");
    });
    gtk_widget_destroy(search.root);

    lanzador::Launcher grid;
    grid.show(app);
    grid.resize(850, 540);
    if (int(grid.matches.size()) > grid.columns * grid.rows)
        measure("Página", [&](int i) { grid.render(i % 2); });
    else
        cout << "Página omitida. Se necesitan al menos 11 aplicaciones visibles.\n";
    measure("Borde de la primera página", [&](int) { grid.render(-1); });
    gtk_widget_destroy(grid.root);
    g_object_unref(app);
}
