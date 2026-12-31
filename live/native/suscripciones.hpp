#pragma once
#include "ui.hpp"

namespace cobros {
struct Plan {
    string nombre, moneda;
    int dia = 1;
    long long centavos = 0;
    bool avisar = true;
    string ultimo;

    int vence(int year, int month) const {
        return min(dia, int(g_date_get_days_in_month(GDateMonth(month), year)));
    }
};
inline vector<Plan> planes;
inline bool legible = true;

inline long long importe(string s) {
    replace(s.begin(), s.end(), ',', '.');
    auto pos = s.find('.');
    string entero = s.substr(0, pos), decimal = pos == string::npos ? "" : s.substr(pos + 1);
    if (entero.empty() || entero.size() > 9 || decimal.size() > 2 ||
        (pos != string::npos && decimal.empty()) ||
        (entero + decimal).find_first_not_of("0123456789") != string::npos)
        return 0;
    return stoll(entero + decimal + string(2 - decimal.size(), '0'));
}
inline string monto(long long n) {
    return to_string(n / 100) + (n % 100 < 10 ? ",0" : ",") + to_string(n % 100);
}
inline string precio(const Plan &p) { return p.moneda + " " + monto(p.centavos); }
inline string archivo() { return conf + "suscripciones.json"; }
inline void cargar() {
    planes.clear();
    legible = true;
    if (!g_file_test(archivo().c_str(), G_FILE_TEST_EXISTS))
        return;
    J a = json_object_from_file(archivo().c_str());
    legible = json_object_is_type(a, json_type_array);
    for (size_t i = 0; legible && i < json_object_array_length(a); ++i) {
        J j = json_object_array_get_idx(a, i);
        Plan p{str(get(j,"nombre")), str(get(j,"moneda")), json_object_get_int(get(j,"dia")),
               json_object_get_int64(get(j,"centavos")), bool(json_object_get_boolean(get(j,"avisar"))),
               str(get(j,"ultimo"))};
        legible = !p.nombre.empty() && g_utf8_validate(p.nombre.c_str(), -1, nullptr) &&
                  (p.moneda == "ARS" || p.moneda == "USD") && p.dia >= 1 && p.dia <= 31 &&
                  p.centavos > 0 && p.centavos < 100000000000LL;
        if (legible)
            planes.push_back(p);
    }
    json_object_put(a);
    if (!legible)
        planes.clear();
}
inline bool guardar(const vector<Plan> &lista) {
    J a = json_object_new_array();
    for (auto &p : lista) {
        J j = json_object_new_object();
        put(j,"nombre",json_object_new_string(p.nombre.c_str()));
        put(j,"moneda",json_object_new_string(p.moneda.c_str()));
        put(j,"dia",json_object_new_int(p.dia));
        put(j,"centavos",json_object_new_int64(p.centavos));
        put(j,"avisar",json_object_new_boolean(p.avisar));
        put(j,"ultimo",json_object_new_string(p.ultimo.c_str()));
        json_object_array_add(a,j);
    }
    bool ok = legible && save(a, archivo());
    json_object_put(a);
    if (ok)
        planes = lista;
    return ok;
}
inline vector<size_t> orden(int year, int month, int desde) {
    vector<size_t> ids;
    for (size_t i = 0; i < planes.size(); ++i)
        if (planes[i].vence(year, month) >= desde)
            ids.push_back(i);
    stable_sort(ids.begin(), ids.end(), [=](size_t a, size_t b) {
        return planes[a].vence(year, month) < planes[b].vence(year, month);
    });
    return ids;
}
inline string total(const vector<size_t> &ids) {
    map<string,long long> sumas;
    for (auto i : ids)
        sumas[planes[i].moneda] += planes[i].centavos;
    string s;
    for (auto &[moneda, n] : sumas)
        s += (s.empty() ? "" : "   ·   ") + moneda + " " + monto(n);
    return s;
}

inline void recordar() {
    if (planes.empty())
        return;
    GDate hoy{};
    g_date_set_time_t(&hoy, time(nullptr));
    GDate manana = hoy;
    g_date_add_days(&manana, 1);
    string fecha = to_string(g_date_get_julian(&hoy));
    auto lista = planes;
    bool cambio = false;
    for (auto &p : lista) {
        if (!p.avisar || p.ultimo == fecha)
            continue;
        auto toca = [&](GDate d) {
            return p.vence(g_date_get_year(&d), g_date_get_month(&d)) == g_date_get_day(&d);
        };
        if (!toca(hoy) && !toca(manana))
            continue;
        auto bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
        if (!bus)
            break;
        string titulo = (toca(hoy) ? "Hoy se renueva " : "Mañana se renueva ") + p.nombre;
        auto respuesta = g_dbus_connection_call_sync(bus, "org.freedesktop.Notifications",
            "/org/freedesktop/Notifications", "org.freedesktop.Notifications", "Notify",
            g_variant_new("(susssasa{sv}i)", "FuyiOS", 0u, "x-office-calendar", titulo.c_str(),
                          precio(p).c_str(), nullptr, nullptr, -1),
            G_VARIANT_TYPE("(u)"), G_DBUS_CALL_FLAGS_NONE, 1000, nullptr, nullptr);
        g_object_unref(bus);
        if (!respuesta)
            break;
        g_variant_unref(respuesta);
        p.ultimo = fecha;
        cambio = true;
    }
    if (cambio)
        guardar(lista);
}
}

namespace cobros {
inline void editar(W padre, size_t id, int dia) {
    bool nuevo = id == planes.size();
    Plan p = nuevo ? Plan{"", "ARS", dia, 0, true, ""} : planes[id];
    auto d = dialog(nuevo ? "Nueva suscripción" : "Editar suscripción", "Guardar",
                    "Si el día no existe, se usa el último del mes.");
    gtk_window_set_transient_for(GTK_WINDOW(d), GTK_WINDOW(padre));
    auto b = modal_body(d);
    add(b, label("Servicio"));
    auto nombre = add(b, entry("Nombre del servicio"));
    gtk_entry_set_max_length(GTK_ENTRY(nombre), 48);
    gtk_entry_set_text(GTK_ENTRY(nombre), p.nombre.c_str());
    add(b, label("Importe mensual"));
    auto fila = add(b, box(false));
    auto moneda = add(fila, combo({"ARS","USD"}, p.moneda == "USD"));
    auto costo = add(fila, entry("0,00"), true);
    if (!nuevo)
        gtk_entry_set_text(GTK_ENTRY(costo), monto(p.centavos).c_str());
    fila = add(b, box(false));
    add(fila, label("Día de renovación"), true);
    auto fecha = add(fila, gtk_spin_button_new_with_range(1,31,1));
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(fecha), p.dia);
    auto aviso = add(b, check("Avisarme el día anterior y el mismo día", p.avisar));
    auto error = add(b, label(""));
    if (!nuevo)
        add(b, button("Eliminar suscripción…", [=] {
            if (confirm("¿Querés eliminar esta suscripción y sus avisos?", "Eliminar",true))
                gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_REJECT);
        }));
    gtk_widget_show_all(d);
    for (;;) {
        int r = gtk_dialog_run(GTK_DIALOG(d));
        auto lista = planes;
        if (r == GTK_RESPONSE_REJECT && !nuevo)
            lista.erase(lista.begin() + id);
        else if (r == GTK_RESPONSE_OK) {
            p.nombre = trim(value(nombre));
            p.centavos = importe(trim(value(costo)));
            if (p.nombre.empty() || !p.centavos) {
                text(error, "Ingresá un nombre y un importe positivo, por ejemplo 12,99.");
                continue;
            }
            p.moneda = selected(moneda);
            gtk_spin_button_update(GTK_SPIN_BUTTON(fecha));
            p.dia = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(fecha));
            p.avisar = active(aviso);
            if (nuevo)
                lista.push_back(p);
            else {
                p.ultimo = planes[id].ultimo;
                lista[id] = p;
            }
        } else
            break;
        if (guardar(lista))
            break;
        text(error, "No se pudo guardar. Revisá los permisos de tu carpeta.");
    }
    gtk_widget_destroy(d);
}

inline void calendario(bool suscripciones) {
    auto d = dialog(suscripciones ? "Suscripciones" : "Calendario", "Listo",
                    "Renovaciones mensuales que cargaste en este equipo.", false);
    gtk_window_set_default_size(GTK_WINDOW(d), 456, 570);
    auto b = modal_body(d);
    auto resumen = add(b, label("", true));
    auto cal = GTK_CALENDAR(add(b, gtk_calendar_new()));
    style(GTK_WIDGET(cal), "modal-calendar");
    auto barra = add(b, box(false));
    auto titulo = add(barra, label(""), true);
    auto lista = box(true, 4);
    auto vista = add(b, scroll(lista), true);
    gtk_widget_set_size_request(vista, -1, 88);
    Fn actualizar;
    actualizar = [=, &actualizar] {
        guint y, m, dia;
        gtk_calendar_get_date(cal, &y, &m, &dia);
        ++m;
        gtk_calendar_clear_marks(cal);
        clear(lista);
        time_t t = time(nullptr);
        auto hoy = *localtime(&t);
        bool actual = int(y) == hoy.tm_year + 1900 && int(m) == hoy.tm_mon + 1;
        auto suma = total(orden(y,m,actual ? hoy.tm_mday : 1));
        text(resumen, !legible ? "No se pudo leer suscripciones.json" :
             (actual ? "Resta este mes   " : "Total del mes   ") + (suma.empty() ? "—" : suma));
        auto ids = orden(y,m,1);
        text(titulo, "Cobros del mes");
        if (ids.empty() && legible)
            add(lista, label("Elegí un día y agregá tu primera suscripción."));
        for (auto i : ids) {
            auto &p = planes[i];
            int vence = p.vence(y,m);
            gtk_calendar_mark_day(cal, vence);
            auto fila = gtk_button_new();
            auto interior = box(false, 10);
            gtk_container_add(GTK_CONTAINER(fila), interior);
            add(interior, label(to_string(vence), vence == int(dia)));
            auto nombre = add(interior, label(p.nombre), true);
            gtk_label_set_line_wrap(GTK_LABEL(nombre), false);
            gtk_label_set_ellipsize(GTK_LABEL(nombre), PANGO_ELLIPSIZE_END);
            add(interior, label(precio(p)));
            gtk_widget_set_tooltip_text(fila, p.avisar ? "Editar · Avisos activos" : "Editar · Sin avisos");
            on(fila, "clicked", [=, &actualizar] {
                editar(d,i,vence);
                actualizar();
            });
            add(lista, fila);
        }
        gtk_widget_show_all(lista);
    };
    auto agregar = add(barra, button("+ Agregar", [=] {
        guint dia;
        gtk_calendar_get_date(cal, nullptr, nullptr, &dia);
        editar(d, planes.size(), max(1u,dia));
        actualizar();
    }));
    gtk_widget_set_sensitive(agregar, legible);
    on(GTK_WIDGET(cal), "month-changed", actualizar);
    on(GTK_WIDGET(cal), "day-selected", actualizar);
    actualizar();
    accept(d);
    gtk_widget_destroy(d);
}
}
