#pragma once
#include "hardware.hpp"
#include "ui.hpp"

namespace drivers {
inline bool persistent() { return g_file_test("/etc/fuyios/instalado",G_FILE_TEST_IS_REGULAR); }
enum class State { ready, checking, available, installing, current, done, error, partial };
struct Center {
    W emblem, title, detail, action, section, toggle, retry, list, viewport, automatic;
    State state = State::ready;
    hardware::Devices devices;
    vector<Strings> changes, current;
    Strings missing, kernel;
    bool installed = false;
    string token;
    bool showPackages = false;
    guint tick = 0;

    bool working() const { return state == State::checking || state == State::installing; }

    void draw(cairo_t *cr) const {
        // El arco indica actividad, sin simular un porcentaje ni un tiempo de espera.
        const double tau = 2 * G_PI;
        double phase = tick ? fmod(g_get_monotonic_time() / 1600000., 1.) : .32;
        double angle = (phase - .25) * tau;
        bool ok = state == State::current || state == State::done;
        bool warn = state == State::error || state == State::partial;
        auto color = [=](double alpha) {
            if (ok) cairo_set_source_rgba(cr, .02, .60, .42, alpha);
            else if (warn) cairo_set_source_rgba(cr, .87, .44, .06, alpha);
            else cairo_set_source_rgba(cr, .08, .48, .99, alpha);
        };
        cairo_translate(cr, gtk_widget_get_allocated_width(emblem) / 2.,
                        gtk_widget_get_allocated_height(emblem) / 2.);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_width(cr, 2.5);
        color(.17);
        cairo_arc(cr, 0, 0, 32, 0, tau);
        cairo_stroke(cr);
        if (tick) {
            color(.28 * (1 - phase));
            cairo_arc(cr, 0, 0, 33 + 9 * phase, 0, tau);
            cairo_stroke(cr);
        }
        color(.94);
        cairo_arc(cr, 0, 0, 32, angle - (working() ? 2.3 : 1.65), angle);
        cairo_stroke(cr);
        cairo_arc(cr, 32 * cos(angle), 32 * sin(angle), 3, 0, tau);
        cairo_fill(cr);
        cairo_arc(cr, 0, 0, 26, 0, tau);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_set_line_width(cr, 3.3);
        if (ok) {
            cairo_move_to(cr, -11, 0); cairo_line_to(cr, -3, 8); cairo_line_to(cr, 12, -8);
        } else if (warn) {
            cairo_move_to(cr, 0, -11); cairo_line_to(cr, 0, 3);
            cairo_move_to(cr, 0, 10); cairo_line_to(cr, 0, 10);
        } else if (state == State::installing || state == State::available) {
            cairo_move_to(cr, 0, -12); cairo_line_to(cr, 0, 6);
            cairo_move_to(cr, -8, -2); cairo_line_to(cr, 0, 6); cairo_line_to(cr, 8, -2);
            cairo_move_to(cr, -10, 12); cairo_line_to(cr, 10, 12);
        } else {
            cairo_set_line_width(cr, 2.6);
            cairo_rectangle(cr, -10, -10, 20, 20);
            for (int i = 0; i < 4; ++i) {
                for (int x : {-5, 5}) {
                    cairo_move_to(cr, x, -10); cairo_line_to(cr, x, -15);
                }
                cairo_rotate(cr, G_PI_2);
            }
            cairo_stroke(cr);
            cairo_rectangle(cr, -4, -4, 8, 8);
            cairo_fill(cr);
        }
        cairo_stroke(cr);
    }
    void banner(State next, string heading, string message, string buttonText) {
        state = next;
        busy = working();
        gboolean animations = true;
        g_object_get(gtk_widget_get_settings(win), "gtk-enable-animations", &animations, nullptr);
        if (tick && !busy) {
            gtk_widget_remove_tick_callback(emblem, tick);
            tick = 0;
        } else if (!tick && busy && animations) {
            tick = gtk_widget_add_tick_callback(emblem, [](W w, GdkFrameClock *, gpointer) -> gboolean {
                gtk_widget_queue_draw(w);
                return G_SOURCE_CONTINUE;
            }, nullptr, nullptr);
        }
        gtk_widget_queue_draw(emblem);
        text(title, heading);
        text(detail, message);
        text(status, persistent() ? "Los cambios se conservan al reiniciar." : "Sesión Live · Los cambios se pierden al reiniciar o apagar el equipo.");
        gtk_button_set_label(GTK_BUTTON(action), buttonText.c_str());
        gtk_widget_set_sensitive(action, !busy);
        gtk_widget_set_sensitive(automatic, !busy);
        if (!busy)
            gtk_widget_grab_focus(action);
    }

    void row(const char *icon, string name, string info, string note) {
        auto line = add(list, box(false, 14));
        style(line, "device");
        auto image = add(line, gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_LARGE_TOOLBAR));
        gtk_image_set_pixel_size(GTK_IMAGE(image), 22);
        style(image, "device-icon");
        auto names = add(line, box(true, 2), true);
        for (auto s : {name, info}) {
            auto l = add(names, label(s));
            style(l, s == name ? "device-title" : "muted");
            gtk_label_set_line_wrap(GTK_LABEL(l), false);
            gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_END);
            gtk_widget_set_tooltip_text(l, s.c_str());
        }
        auto right = add(line, label(note));
        style(right, "right-note");
        gtk_label_set_max_width_chars(GTK_LABEL(right), 22);
    }
    string deviceStatus(const hardware::Device &d) const {
        if (d.driver.empty())
            return "Sin controlador";
        if (d.packages.empty())
            return "Activo en Linux";
        if (working())
            return "En revisión";
        if (state == State::error)
            return "Sin verificar";
        for (const auto &name : missing)
            if (d.packages.count(name))
                return "Sin verificar";
        if (!installed)
            for (const auto &item : changes)
                if (d.packages.count(item[0].substr(0, item[0].find(':'))))
                    return item[1] == "-" ? "Falta instalar" : "Actualización";
        if (state == State::ready)
            return d.packages.size() == 1 ? "1 paquete" : to_string(d.packages.size()) + " paquetes";
        return "Paquetes al día";
    }
    void render(bool packages) {
        showPackages = packages;
        clear(list);
        gtk_widget_set_visible(toggle, !changes.empty() || !missing.empty() || !current.empty() || !kernel.empty());
        gtk_widget_set_visible(retry, state == State::available);
        gtk_button_set_label(GTK_BUTTON(toggle), packages ? "Ver equipo" : "Ver paquetes");
        if (packages) {
            text(section, "Paquetes del sistema");
            for (const auto &item : changes) {
                bool fresh = item[1] == "-";
                row("system-software-update-symbolic", item[0], fresh ? item[2] : item[1] + "  →  " + item[2],
                    installed ? "Instalado" : state == State::installing ? "Instalando…" : fresh ? "Instalar" : "Actualizar");
            }
            if (!kernel.empty())
                row("dialog-information-symbolic", "Kernel de Linux", "En uso · " + kernel[1] +
                    "    Disponible · " + kernel[2], persistent() ? "Ver Actualizaciones" : "Requiere otra ISO");
            for (const auto &item : missing)
                row("dialog-warning-symbolic", item, "No se pudo confirmar la versión en APT.", "Sin verificar");
            for (const auto &item : current)
                row("object-select-symbolic", item[1] == "linux-image-amd64" ? "Kernel de Linux" : item[1],
                    item[2], "Al día");
        } else {
            text(section, "Dispositivos del equipo · " + to_string(devices.size()));
            static const map<string, const char *> icons = {
                {"Gráficos", "video-display-symbolic"}, {"Wi-Fi", "network-wireless-symbolic"},
                {"Red", "network-wired-symbolic"}, {"Audio", "audio-volume-high-symbolic"},
                {"Bluetooth", "bluetooth-active-symbolic"}, {"USB", "drive-removable-media-symbolic"},
                {"Cámara", "camera-web-symbolic"}, {"Almacenamiento", "drive-harddisk-symbolic"},
                {"Teclado", "input-keyboard-symbolic"}, {"Mouse", "input-mouse-symbolic"},
                {"Control de juegos", "input-gaming-symbolic"}, {"Impresora", "printer-symbolic"}};
            for (const auto &d : devices) {
                row(icons.at(d.kind), d.kind + (d.driver.empty() ? "" : "  ·  " + d.driver),
                    take(g_utf8_make_valid(d.name.c_str(), -1)), deviceStatus(d));
            }
            if (devices.empty())
                add(list, label("No se detectaron dispositivos PCI, USB o SDIO compatibles."));
        }
        gtk_widget_show_all(list);
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(viewport)), 0);
    }
    void resetReport() {
        token.clear();
        changes.clear();
        current.clear();
        missing.clear();
        kernel.clear();
        installed = false;
    }
    void finish(bool install, int code, string out, bool applied = false) {
        auto expected = token;
        resetReport();
        if (code) {
            string reason;
            switch (code) {
            case 65: reason = "Cambió el equipo o la lista de paquetes. Volvé a chequear."; break;
            case 66: reason = "Falta espacio temporal. Liberá espacio y volvé a intentar."; break;
            case 67: reason = "Otra aplicación está instalando paquetes. Esperá a que termine."; break;
            case 70: reason = "No se pudieron verificar las versiones instaladas. Volvé a chequear."; break;
            case 126: reason = "Cancelaste la autorización. Podés volver a intentarlo."; break;
            case 127: reason = "No se autorizó la operación. Revisá los permisos de la sesión."; break;
            default: reason = install ? "Revisá la conexión y volvé a chequear qué falta instalar."
                                      : "No se pudieron consultar los repositorios. Revisá tu conexión a Internet.";
            }
            banner(State::error, install ? "Instalación sin confirmar" : "Chequeo pendiente", reason, "Reintentar");
            render(false);
            return;
        }
        auto lines = split(out);
        if (lines.empty() || lines[0].size() != 72 || lines[0].rfind("drivers-", 0) != 0 ||
            lines[0].find_first_not_of("0123456789abcdef", 8) != string::npos ||
            (install && lines[0] != expected))
            return finish(install, 70, "");
        set<string> reported;
        for (size_t i = 1; i < lines.size(); ++i) {
            auto item = split(lines[i], '\t');
            if (item.size() < 2 || any_of(item.begin(), item.end(), [](const auto &s) { return s.empty(); }))
                return finish(install, 70, "");
            string name;
            if (item.size() == 2 && item[0] == "?") {
                name = item[1];
                missing.push_back(name);
            } else if (item.size() == 3 && item[0] == "=") {
                name = item[1];
                current.push_back(item);
            } else if (item.size() == 3 && item[0] == "~") {
                name = "linux-image-amd64";
                kernel = item;
            } else if (item.size() == 3 && g_ascii_isalnum(item[0][0])) {
                name = item[0];
                changes.push_back(item);
            } else
                return finish(install, 70, "");
            if (!reported.insert(name).second)
                return finish(install, 70, "");
        }
        if (!reported.count("linux-image-amd64") || (install && changes.empty()))
            return finish(install, 70, "");
        for (const auto &name : hardware::targets(devices))
            if (!reported.count(name) && !reported.count(name + ":amd64"))
                return finish(install, 65, "");
        installed = install || (applied && !changes.empty());
        bool unbound = any_of(devices.begin(), devices.end(), [](const auto &d) { return d.driver.empty(); });
        if (!installed && !changes.empty()) {
            token = lines.front();
            banner(State::available, changes.size() == 1 ? "1 paquete disponible" :
                   to_string(changes.size()) + " paquetes disponibles",
                   !kernel.empty() && persistent() ? "Abrí Actualizaciones para actualizar el kernel." :
                   !kernel.empty() ? "El kernel se actualiza por separado con una nueva ISO." :
                   missing.empty() ? "Revisá las versiones y sus dependencias antes de instalar."
                                   : "Se instalarán solo los paquetes disponibles.", "Instalar todo");
        } else if (devices.empty() || unbound || !missing.empty() || !kernel.empty()) {
            banner(State::partial, installed ? "Instalación verificada con avisos" : "Chequeo parcial",
                   devices.empty() ? "No encontramos dispositivos compatibles para revisar." :
                   unbound ? "Hay dispositivos sin controlador activo. Si son USB, volvé a conectarlos." :
                   !missing.empty() ? "No pudimos confirmar todas las versiones. Revisá los paquetes." :
                   persistent() ? "Abrí Actualizaciones para actualizar el kernel y reiniciá el equipo." :
                   "Hay otro kernel disponible. Para cambiarlo, iniciá una ISO de FuyiOS que lo incluya.", "Chequear");
        } else if (installed)
            banner(State::done, "Instalación verificada",
                   "Confirmamos las versiones instaladas. Algunos dispositivos necesitan volver a conectarse.",
                   "Chequear");
        else
            banner(State::current, "Paquetes al día",
                   "Las versiones instaladas coinciden con las disponibles para este equipo.", "Chequear");
        render(!changes.empty() || !missing.empty() || !kernel.empty());
    }
    void request(bool configure = false) {
        if (busy)
            return;
        if (configure) {
            if (!confirm(string("Se van a buscar e instalar los controladores y el firmware disponibles en Debian para este equipo. El kernel se actualiza por separado.") +
                         (persistent() ? "" : " En Live se pierden al apagar."), "Configurar")) return;
            token.clear();
        }
        bool install = !token.empty();
        if (install) {
            banner(State::installing, "Instalando y verificando…", "Mantené el equipo encendido y conectado.",
                   "Instalando…");
        } else {
            resetReport();
            devices = hardware::scan();
            if (configure)
                banner(State::installing, "Configurando el equipo…", "Buscando, instalando y verificando los paquetes de Debian.", "Configurando…");
            else banner(State::checking, "Chequeando controladores…",
                   "Buscando nuevas versiones del kernel, los controladores y el firmware.", "Chequeando…");
        }
        render(install);
        run({"pkexec", "/usr/local/libexec/fuyi-actualizar", configure ? "drivers-auto" : install ? token : "drivers"},
            [this, install, configure](int code, string out) {
                auto fresh = hardware::scan();
                if (!code && hardware::targets(devices) != hardware::targets(fresh))
                    code = 65;
                devices = move(fresh);
                finish(install || (configure && code), code, out, configure);
            });
    }
    void open(bool usable) {
        window("Centro de controladores", 820, 600, true);
        style(win, "drivers");
        gtk_box_set_spacing(GTK_BOX(body), 12);
        gtk_container_set_border_width(GTK_CONTAINER(body), 22);
        auto modes = add(body, box(false, 10));
        reserve_controls(modes);
        auto heading = add(modes, label("Controladores"), true);
        automatic = add(modes, button("Configurar automáticamente", [this] { request(true); }));
        style(automatic, "check-drivers");
        style(heading, "section");
        style(heading, "pagetitle");
        gtk_label_set_line_wrap(GTK_LABEL(heading), false);
        auto panel = add(body, box());
        style(panel, "driver-hero");
        auto hero = add(panel, box(false, 16, 14));
        emblem = add(hero, gtk_drawing_area_new());
        gtk_widget_set_size_request(emblem, 86, 86);
        g_signal_connect(emblem, "draw", G_CALLBACK(+[](W, cairo_t *cr, gpointer p) -> gboolean {
            static_cast<Center *>(p)->draw(cr);
            return true;
        }), this);
        auto summary = add(hero, box(true, 5), true);
        gtk_widget_set_size_request(summary, 260, -1);
        gtk_widget_set_valign(summary, GTK_ALIGN_CENTER);
        title = add(summary, label("", true));
        detail = add(summary, label(""));
        style(detail, "muted");
        action = add(hero, button("Chequear", [this] { request(); }));
        gtk_widget_set_valign(action, GTK_ALIGN_CENTER);
        style(action, "check-drivers");
        auto header = add(body, box(false, 10));
        section = add(header, label(""), true);
        style(section, "device-title");
        retry = add(header, button("Chequear", [this] { token.clear(); request(); }));
        gtk_widget_set_no_show_all(retry, true);
        style(retry, "switch-drivers");
        toggle = add(header, button("Ver paquetes", [this] { render(!showPackages); }));
        gtk_widget_set_no_show_all(toggle, true);
        style(toggle, "switch-drivers");
        auto source = add(header, label("Linux · APT"));
        style(source, "muted");
        for (W w : {section, source, status})
            gtk_label_set_line_wrap(GTK_LABEL(w), false);
        list = box(true, 0);
        viewport = add(body, scroll(list), true);
        style(viewport, "device-list");
        style(status, "driver-status");
        devices = hardware::scan();
        render(false);
        banner(State::ready, "Revisión manual",
               "Consultá las versiones de Debian y decidí si querés instalarlas.", "Revisar");
        if (usable) return;
        gtk_widget_set_sensitive(automatic, false);
        gtk_widget_set_sensitive(action, false);
        text(status, "Vista de solo lectura · Iniciá FuyiOS Live para chequear e instalar.");
    }
};
}
