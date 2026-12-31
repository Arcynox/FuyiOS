#include "buscar.hpp"
#include "inicio.hpp"
#include "ui.hpp"
#include "store_detail.hpp"
#include "acciones.hpp"
#include "creator.hpp"
#include "vista.hpp"
#include "lanzador.hpp"
#include "centro.hpp"
#include "drivers.hpp"
#include "iconos.hpp"
#include <unistd.h>

static void news() {
    window("Novedades", 780, 520);
    auto search = add(page_header(body, "Novedades"), entry("Buscar versión o función…", true));
    gtk_entry_set_width_chars(GTK_ENTRY(search), 26);
    findkey(search);
    auto row = add(body, box(false, 18), true);
    auto list = navigation(row, 168), detail = box(true, 12, 8);
    add(row, scroll(detail), true);
    vector<pair<string, string>> releases;
    for (auto line : split(readfile(base + "CHANGELOG.md"))) {
        if (line.rfind("## ", 0) == 0)
            releases.emplace_back(split(line, ' ')[1], "");
        if (!releases.empty())
            releases.back().second += line + "\n";
    }
    auto show = [=](string content) {
        clear(detail);
        for (auto line : split(content)) {
            if (line.empty())
                continue;
            bool heading = line[0] == '#';
            if (heading)
                line = line.substr(line.find(' ') + 1);
            for (auto pos = line.find("**"); pos != string::npos; pos = line.find("**"))
                line.erase(pos, 2);
            auto l = add(detail, label(line, heading));
            gtk_label_set_selectable(GTK_LABEL(l), true);
        }
        gtk_widget_show_all(detail);
    };
    auto current = trim(readfile(base + "VERSION"));
    Strings index;
    for (auto &[v, content] : releases) index.push_back(norm(content));
    auto filter = [=] {
        clear(list);
        W group = nullptr;
        auto query = norm(value(search));
        size_t i = 0;
        for (auto &[v, content] : releases) {
            if (index[i++].find(query) == string::npos)
                continue;
            auto item = choice(list, group, v + (v == current ? " · Actual" : ""),
                               [show, content] { show(content); });
            if (!group) {
                group = item;
                show(content);
            }
        }
        if (!group)
            show("No hay versiones que coincidan.");
        gtk_widget_show_all(list);
    };
    on(search, "changed", filter);
    filter();
}
static void gallery() {
    window("Fondos", 800, 580);
    page_header(body, "Fondos");
    auto flow = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE);
    gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(flow), 1);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), 4);
    add(body, scroll(flow), true);
    auto footer = add(body, box(false));
    auto source = add(footer, gtk_link_button_new_with_label("", "Fuente"));
    auto key = make_shared<string>();
    auto apply = add(footer, button("Usar fondo", [=] {
                         if (busy || key->empty())
                             return;
                         busy = true;
                         gtk_widget_set_sensitive(body, false);
                         run({"fuyi-fondo", "--aplicar", *key}, [](int code, string) {
                             busy = false;
                             gtk_widget_set_sensitive(body, true);
                             text(status, code ? "No se pudo cambiar el fondo" : "Fondo aplicado");
                         });
                     }));
    style(apply, "suggested-action");
    string current = trim(readfile(conf + "paisaje"));
    if (current.empty())
        current = "FitzRoy";
    for (auto row : split(readfile(base + "fondos.tsv"))) {
        auto a = split(row, '\t');
        if (a.size() != 6)
            continue;
        string stem = fs::path(a[0]).stem();
        auto select = [=] {
            *key = stem;
            text(status, a[1] + " · " + a[3] + " · " + a[4]);
            gtk_link_button_set_uri(GTK_LINK_BUTTON(source), a[5].c_str());
            gtk_widget_set_sensitive(source, a[5] != "-");
        };
        auto b = button("", select);
        gtk_button_set_label(GTK_BUTTON(b), a[1].c_str());
        gtk_button_set_image(GTK_BUTTON(b),
                             gtk_image_new_from_file((base + "vistas/" + stem + ".jpg").c_str()));
        gtk_button_set_always_show_image(GTK_BUTTON(b), true);
        gtk_button_set_image_position(GTK_BUTTON(b), GTK_POS_TOP);
        gtk_container_add(GTK_CONTAINER(flow), b);
        if (stem == current)
            select();
    }
}
static void control(const Strings &args) {
    static ajustes::Centro centro;
    auto pane = centro.crear();
    auto tools = add(pane, box(false, 10));
    gtk_box_set_homogeneous(GTK_BOX(tools), true);
    auto mute = add(tools, gtk_button_new_with_label("Sonido"), true),
         quiet = add(tools, gtk_button_new_with_label("Avisos"), true);
    auto ilustrar = [](W boton, const char *nombre) {
        style(boton, "quick");
        gtk_widget_set_sensitive(boton, false);
        auto ruta = base + "compactos/" + nombre + ".svg";
        if (auto image = ajustes::dibujo(ruta, 28)) {
            gtk_button_set_image(GTK_BUTTON(boton), image);
            gtk_button_set_always_show_image(GTK_BUTTON(boton), true);
        }
    };
    ilustrar(mute, "audio-volume-high");
    ilustrar(quiet, "preferences-system-notifications");
    auto silent = make_shared<bool>(false);
    Strings notify = {"xfconf-query", "-c", "xfce4-notifyd", "-p", "/do-not-disturb"};
    auto state = [](W button, bool enabled, const char *action, const char *description) {
        auto ctx = gtk_widget_get_style_context(button);
        if (enabled) gtk_style_context_add_class(ctx, "on");
        else gtk_style_context_remove_class(ctx, "on");
        gtk_button_set_label(GTK_BUTTON(button), action);
        gtk_widget_set_tooltip_text(button, description);
        atk_object_set_description(gtk_widget_get_accessible(button), description);
    };
    auto syncAudio = [=] {
        run({"env", "LC_ALL=C", "pactl", "get-sink-mute", "@DEFAULT_SINK@"}, [=](int code, string out) {
            bool muted = !code && out.find("yes") != string::npos;
            state(mute, muted, code ? "Sin audio" : muted ? "Activar sonido" : "Silenciar",
                  code ? "No hay una salida de audio disponible" : muted ? "Sonido silenciado" : "Sonido activo");
            gtk_widget_set_sensitive(mute, !code);
        });
    };
    auto syncQuiet = [=] {
        run(notify, [=](int, string out) {
            *silent = trim(out) == "true";
            state(quiet, *silent, *silent ? "Reanudar avisos" : "No molestar",
                  *silent ? "Avisos en pausa" : "Avisos activos");
            gtk_widget_set_sensitive(quiet, true);
        });
    };
    auto apply = [](W button, Strings args, Fn sync) {
        gtk_widget_set_sensitive(button, false);
        text(status, "");
        run(args, [sync](int code, string) {
            if (code) text(status, "No se pudo aplicar el ajuste. Volvé a intentarlo.");
            sync();
        });
    };
    on(mute, "clicked", [=] {
        apply(mute, {"pactl", "set-sink-mute", "@DEFAULT_SINK@", "toggle"}, syncAudio);
    });
    on(quiet, "clicked", [=] {
        auto args = notify;
        args.insert(args.end(), {"-n", "-t", "bool", "-s", *silent ? "false" : "true"});
        apply(quiet, args, syncQuiet);
    });
    syncAudio();
    syncQuiet();
    auto bars = add(pane, box(false, 16));
    gtk_box_set_homogeneous(GTK_BOX(bars), true);
    auto refresh = [=] {
        clear(bars);
        for (auto [name, v] : resources()) {
            auto bar = add(bars, gtk_progress_bar_new(), true);
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), v);
            gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(bar), true);
            gtk_progress_bar_set_text(GTK_PROGRESS_BAR(bar),
                                      (name + " · " + to_string(int(round(v * 100))) + " %").c_str());
        }
        gtk_widget_show_all(bars);
        return true;
    };
    refresh();
    every(5, refresh);
    if (args.size() == 1) {
        gtk_widget_show_all(win);
        for (const auto &p : ajustes::paneles)
            if (args.front() == p.id) {
                centro.abrir(p);
                return;
            }
        text(status, "No encontramos ese ajuste.");
    }
}

static string error_text(int code) {
    switch (code) {
    case 65:
        return "El plan cambió. Volvé a buscar.";
    case 66:
        return "Falta espacio temporal.";
    case 64:
        return "La aplicación no tiene una receta válida.";
    case 67:
        return "Hay otra operación en curso.";
    case 126:
        return "Operación cancelada.";
    default:
        return "No se pudo completar la operación. Revisá la conexión y los permisos.";
    }
}
static string output_error(int code, string out) {
    if (code == 67 || code == 126)
        return error_text(code);
    auto lines = split(trim(out));
    for (auto it = lines.rbegin(); it != lines.rend(); ++it)
        if (!trim(*it).empty())
            return trim(*it);
    return error_text(code);
}
static string recipe_program() {
    auto found = take(g_find_program_in_path("fuyi-receta"));
    return found.empty() ? "/usr/local/bin/fuyi-receta" : found;
}
static bool live() { return fs::is_directory("/run/live/medium") && !getenv("FUYI_DEMO") && !smoke; }
static bool installedSystem() { return !smoke && !getenv("FUYI_DEMO") && fs::is_regular_file("/etc/fuyios/instalado"); }
static bool usable() { return live() || installedSystem(); }
#include "bienvenida.hpp"
#include "ayuda.hpp"
static void update_panel(W body, W status) {
    bool preview = !usable() && getenv("FUYI_DEMO");
    add(body, label(preview ? "Vista previa · Consultá las versiones disponibles en la caché local de APT sin modificar el equipo."
                            : installedSystem() ? "Buscá actualizaciones de los paquetes de Debian instalados en tu equipo."
                            : "Los cambios de esta sesión Live se pierden al apagar. Para actualizar FuyiOS usá una ISO nueva."));
    auto rows = box();
    add(rows, label(usable() || preview ? "Buscá actualizaciones para ver los cambios disponibles."
                           : "Iniciá la ISO de FuyiOS para consultar y aplicar actualizaciones."));
    add(body, scroll(rows), true);
    auto actions = add(body, gtk_flow_box_new());
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(actions), GTK_SELECTION_NONE);
    gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(actions), 1);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(actions), 3);
    auto find = gtk_button_new_with_label("Buscar actualizaciones");
    auto apply = gtk_button_new_with_label("Actualizar todo");
    for (auto action : {button("Controladores", [] { start("fuyi-drivers"); }), find, apply}) {
        gtk_container_add(GTK_CONTAINER(actions), action);
        gtk_widget_set_can_focus(gtk_widget_get_parent(action), false);
    }
    gtk_widget_set_sensitive(find, usable() || preview);
    gtk_widget_set_sensitive(apply, false);
    if (preview)
        text(status, "Para instalar actualizaciones iniciá la ISO.");
    auto token = make_shared<string>();
    auto request = [=](string action) {
        if (!usable() || busy)
            return;
        busy = true;
        token->clear();
        gtk_widget_set_sensitive(actions, false);
        text(status, action == "buscar" ? "Buscando…" : "Actualizando…");
        run({"pkexec", "/usr/local/libexec/fuyi-actualizar", action}, [=](int code, string out) {
            busy = false;
            clear(rows);
            gtk_widget_set_sensitive(actions, true);
            gtk_widget_set_sensitive(apply, false);
            if (code) {
                text(status, error_text(code));
                return;
            }
            if (action != "buscar") {
                text(status, "Actualización completada.");
                gtk_widget_show(add(rows, label("Se aplicaron las actualizaciones.")));
                return;
            }
            auto lines = split(out);
            if (lines.empty()) {
                text(status, "Respuesta inválida");
                return;
            }
            *token = lines.front();
            for (size_t i = 1; i < lines.size(); i++) {
                auto a = split(lines[i], '\t');
                if (a.size() != 3)
                    continue;
                auto line = add(rows, box(false, 14, 8));
                style(line, "product");
                add(line, label(a[0], true), true);
                add(line, label(a[1] + " → " + a[2]));
            }
            gtk_widget_show_all(rows);
            gtk_widget_set_sensitive(apply, lines.size() > 1);
            text(status, to_string(lines.size() - 1) + " actualizaciones disponibles.");
        });
    };
    on(find, "clicked", [=] {
        if (!preview) {
            request("buscar");
            return;
        }
        if (busy)
            return;
        busy = true;
        gtk_widget_set_sensitive(find, false);
        text(status, "Consultando la caché local…");
        run({"env", "LC_ALL=C", "apt", "list", "--upgradable"}, [=](int code, string out) {
            busy = false;
            gtk_widget_set_sensitive(find, true);
            clear(rows);
            int count = 0;
            for (auto &entry : split(out)) {
                auto slash = entry.find('/');
                auto fields = split(entry, ' ');
                if (slash == string::npos || fields.size() < 2)
                    continue;
                auto line = add(rows, box(false, 14, 8));
                style(line, "product");
                add(line, label(entry.substr(0, slash), true), true);
                add(line, label(fields[1]));
                count++;
            }
            gtk_widget_show_all(rows);
            text(status, code ? "No se pudo consultar APT." :
                         to_string(count) + " actualizaciones en la caché local · Solo lectura");
        });
    });
    on(apply, "clicked", [=] {
        if (!token->empty() && confirm("¿Aplicar las actualizaciones de esta sesión? Guardá tu trabajo "
                                       "y mantené el equipo encendido.",
                                       "Actualizar"))
            request(*token);
    });
}
void updates() {
    window("Actualizaciones del sistema", 670, 460);
    page_header(body, "Actualizaciones del sistema");
    update_panel(body, status);
}
struct Product {
    Strings fields;
    W row, link, action;
    string keywords, titleKey;
    W logoSlot = nullptr;
};
struct Store {
    vector<Product> products;
    set<string> installed;
    W search, directory, categoryBack;
    map<string, size_t> totals;
    map<string, string> categoryIcons;
    vector<pair<string, Strings>> sections;
    struct Visit {
        string section;
        W source;
        double offset;
        int preference;
    };
    vector<Visit> history;
    string category = "Descubrir";
    W title, showcase, cards, pages, results, empty, emptyMessage, clearSearch;
    W searchAll, emptyIcon, preferencesScroll, refresh;
    vector<W> preferenceLinks, matches, dots;
    set<string> unavailable;
    vector<size_t> featured;
    size_t page = 0, perPage = 1;

    W backButton, detail, detailScroll, detailAction = nullptr, detailSource = nullptr;
    W detailOrigin = nullptr, firstResult = nullptr;
    W spinner = nullptr;
    bool browsingDetail = false, checking = true;
    guint progressTimer = 0;
    string progressPath;

    bool followingLink = false;
    void navigate(const string &target) {
        followingLink = true;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(nav.at(target)), true);
        followingLink = false;
    }

    void browse(const string &target, W source, int preference = -1) {
        auto view = preference >= 0 ? preferencesScroll : results;
        auto pos = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(view));
        history.push_back({category, source, gtk_adjustment_get_value(pos), preference});
        navigate(target);
        gtk_widget_grab_focus(categoryBack);
    }

    void back() {
        if (browsingDetail) {
            browsingDetail = false;
            gtk_stack_set_visible_child_full(GTK_STACK(stack), "catalog", GTK_STACK_TRANSITION_TYPE_SLIDE_RIGHT);
            filter(false);
            gtk_widget_grab_focus(detailOrigin);
        } else if (!history.empty()) {
            auto last = history.back();
            history.pop_back();
            navigate(last.section);
            // La lista de aplicaciones predeterminadas se reconstruye después de instalar.
            W source = last.preference >= 0 ? preferenceLinks.at(last.preference) : last.source;
            W view = last.preference >= 0 ? preferencesScroll : results;
            gtk_widget_grab_focus(source);
            gtk_widget_add_tick_callback(view, [](W view, GdkFrameClock *, gpointer data) -> gboolean {
                auto scroll = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(view));
                gtk_adjustment_set_value(scroll, *static_cast<double *>(data));
                return G_SOURCE_REMOVE;
            }, new double(last.offset), [](gpointer p) { delete static_cast<double *>(p); });
        }
    }
    bool productPage(const string &id) {
        for (size_t i=0; i<products.size(); ++i) {
            auto &product=products[i];
            if (product.fields[0]!=id) continue;
            // Al llegar desde Buscar, GtkStack aún no tiene páginas visibles.
            gtk_widget_show_all(gtk_stack_get_child_by_name(GTK_STACK(stack),"detail"));
            navigate("Todas");
            gtk_entry_set_text(GTK_ENTRY(search),product.fields[1].c_str());
            openDetail(i,product.link);
            return true;
        }
        text(status,"La aplicación ya no está en el catálogo de Apps Lib.");
        return false;
    }

    void openDetail(size_t index, W origin) {
        auto &product = products.at(index);
        auto &a = product.fields;
        browsingDetail = true;
        detailOrigin = origin;
        clear(detail);
        auto destination = !searchTerms(value(search)).empty() ? "Resultados" : category;
        gtk_button_set_label(GTK_BUTTON(backButton), ("‹   " + destination).c_str());
        detailSource = product.action;
        detailAction = button(checking ? "Consultando…" : gtk_button_get_label(GTK_BUTTON(detailSource)),
                              [this] { gtk_button_clicked(GTK_BUTTON(detailSource)); });
        gtk_widget_set_sensitive(detailAction, gtk_widget_is_sensitive(detailSource));
        store_detail::page(detail, a, logo(a, 100), detailAction);
        if (a[0] == "steam" || a[0] == "lutris" || a[0] == "heroic") {
            auto row = add(detail, box(false,12));
            style(row,"settings-card");
            add(row,label("¿Vas a jugar? Revisá los controladores gráficos antes de empezar."),true);
            add(row,button("Controladores",[]{start("fuyi-drivers");}));
            gtk_box_reorder_child(GTK_BOX(detail),row,1);
        }
        gtk_widget_show_all(detail);
        gtk_stack_set_visible_child_full(GTK_STACK(stack), "detail", GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT);
        gtk_widget_grab_focus(backButton);
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(detailScroll)), 0);
        text(status, unavailable.count(a[10]) ? "No pudimos comprobar la instalación. Actualizá la lista en Instaladas." : "");
    }
    W link(W parent, size_t index, const Strings &a, int size, string subtitle, W *slot = nullptr) {
        auto hit = add(parent, gtk_button_new(), true);
        style(hit, "applink");
        atk_object_set_name(gtk_widget_get_accessible(hit), ("Ver ficha de " + a[1]).c_str());
        auto inner = box(false, 12);
        gtk_container_add(GTK_CONTAINER(hit), inner);
        if (slot) {
            *slot = add(inner, box());
            gtk_widget_set_size_request(*slot, size, size);
        } else
            add(inner, logo(a, size));
        auto info = add(inner, box(true, 4), true);
        gtk_widget_set_valign(info, GTK_ALIGN_CENTER);
        style(add(info, label(a[1], true)), "appname");
        style(add(info, label(subtitle)), "caption");
        on(hit, "clicked", [this, index, hit] { openDetail(index, hit); });
        return hit;
    }

    bool recipeInstalled(const Strings &a) const {
        if (a[10] != "receta")
            return false;
        auto recipe = obj(base + "recetas/" + a[0] + ".json");
        auto commit = str(get(recipe, "commit"));
        auto executable = str(get(recipe, "ejecutable"));
        json_object_put(recipe);
        if (commit.empty() || executable.empty())
            return false;
        string state = string(g_get_user_data_dir()) + "/fuyi/recetas/" + a[0];
        if (trim(readfile(state + "/estado")) != commit)
            return false;
        string target = state + "/prefijo/" + executable;
        return g_file_test(target.c_str(), G_FILE_TEST_IS_REGULAR) && access(target.c_str(), X_OK) == 0;
    }
    void stopProgress() {
        if (progressTimer) {
            g_source_remove(progressTimer);
            progressTimer = 0;
        }
    }
    void watchProgress(const string &key) {
        stopProgress();
        progressPath = string(g_get_user_data_dir()) + "/fuyi/recetas/" + key + "/progreso";
        progressTimer = g_timeout_add(250, [](gpointer data) -> gboolean {
            auto shop = static_cast<Store *>(data);
            if (!busy) {
                shop->progressTimer = 0;
                return G_SOURCE_REMOVE;
            }
            auto message = trim(readfile(shop->progressPath));
            if (!message.empty())
                text(status, message);
            return G_SOURCE_CONTINUE;
        }, this);
    }

    void act(const Strings &a) {
        if (busy)
            return;
        if (a[10] == "web") {
            GError *error = nullptr;
            if (!gtk_show_uri_on_window(GTK_WINDOW(win), a[4].c_str(), GDK_CURRENT_TIME, &error)) {
                text(status, error->message);
                g_error_free(error);
            }
            return;
        }
        bool hub = a[10] == "flatpak", recipe = a[10] == "receta";
        if (installed.count(a[0])) {
            if (recipe) {
                text(status, "Abriendo " + a[1] + "…");
                run({recipe_program(), "abrir", a[0]}, [a](int code, string out) {
                    if (code)
                        text(status, output_error(code, out));
                    else
                        text(status, "");
                });
            } else
                start(hub ? "flatpak run " + a[11] : a[4]);
            return;
        }
        if (!usable()) {
            text(status, recipe ? "Iniciá la ISO para compilar aplicaciones." :
                         "Iniciá la ISO para instalar aplicaciones.");
            return;
        }
        string origin = hub ? store_detail::flatpakSource(a) : store_detail::aptSource(a[0]);
        bool custom = hub && a[12] != "-";
        bool bootstrap = hub && !g_file_test("/usr/bin/flatpak", G_FILE_TEST_IS_EXECUTABLE);
        string question = recipe
            ? "¿Compilar e instalar " + a[1] + " desde " + store_detail::recipeHost(a[0]) +
                  "? Se descargarán las herramientas necesarias y la app quedará disponible para tu usuario."
            : "¿Instalar " + a[1] + " desde " + origin + " y sus dependencias?" +
                  (bootstrap ? " También se instalará Flatpak desde los repositorios APT." : "");
        if (live()) question += " Los cambios se pierden al apagar.";
        if (!confirm(question, "Instalar"))
            return;
        busy = true;
        gtk_widget_set_sensitive(body, false);
        if (spinner) {
            gtk_widget_show(spinner);
            gtk_spinner_start(GTK_SPINNER(spinner));
        }
        text(status, recipe ? "Preparando la compilación de " + a[1] + "…" : "Instalando " + a[1] + "…");
        auto complete = [this, a, recipe](int code, string out) {
            stopProgress();
            if (spinner) {
                gtk_spinner_stop(GTK_SPINNER(spinner));
                gtk_widget_hide(spinner);
            }
            busy = false;
            gtk_widget_set_sensitive(body, true);
            if (code) {
                text(status, output_error(code, out));
                return;
            }
            installed.insert(a[0]);
            syncActions();
            filter(false);
            text(status, a[1] + (recipe ? " quedó lista para usar." : " se instaló correctamente."));
        };
        if (recipe) {
            auto compile = [this, a, complete](int code, string out) {
                if (code)
                    return complete(code, out);
                text(status, "Preparando la compilación de " + a[1] + "…");
                watchProgress(a[0]);
                run({recipe_program(), "instalar", a[0]}, complete);
            };
            run({"pkexec", "/usr/local/libexec/fuyi-instalar", "receta:" + a[0]}, compile);
            return;
        }
        if (!hub) {
            run({"pkexec", "/usr/local/libexec/fuyi-instalar", a[0]}, complete);
            return;
        }
        // Solo el motor de Debian necesita privilegios. El repositorio y la app quedan en el usuario.
        auto install = [a, complete, custom](int code, string) {
            if (code)
                return complete(code, "");
            if (custom) {
                text(status, "Descargando " + a[1] + " desde " + store_detail::flatpakSource(a) + "…");
                run({"/usr/bin/flatpak", "install", "--user", "--noninteractive", "-y", a[12]}, complete);
                return;
            }
            text(status, "Preparando Flathub…");
            run({"/usr/bin/flatpak", "remote-add", "--user", "--if-not-exists", "flathub",
                 "https://dl.flathub.org/repo/flathub.flatpakrepo"}, [a, complete](int result, string) {
                if (result)
                    return complete(result, "");
                text(status, "Descargando " + a[1] + " y sus dependencias…");
                run({"/usr/bin/flatpak", "install", "--user", "--noninteractive", "-y",
                     "flathub", "app/" + a[11] + "/x86_64/stable"}, complete);
            });
        };
        if (bootstrap)
            run({"pkexec", "/usr/local/libexec/fuyi-instalar", "flatpak"}, install);
        else
            install(0, "");
    }

    W logo(const Strings &a, int size) {
        if (a[8] == "1") {
            auto path = base + (size <= 48 ? "compactos/" : "originales/") + a[0] + ".svg";
            if (auto image = ajustes::dibujo(path, size)) return image;
        }
        for (const auto &key : {a[11], a[0]}) {
            if (key == "-") continue;
            auto pix = gtk_icon_theme_load_icon(gtk_icon_theme_get_default(), key.c_str(), size,
                                                GTK_ICON_LOOKUP_FORCE_SIZE, nullptr);
            if (!pix) continue;
            auto image = gtk_image_new_from_pixbuf(pix);
            g_object_unref(pix);
            return image;
        }
        auto tile = label(a[1].substr(0, g_utf8_next_char(a[1].c_str()) - a[1].c_str()));
        gtk_widget_set_size_request(tile, size, size);
        gtk_widget_set_valign(tile, GTK_ALIGN_CENTER);
        gtk_label_set_xalign(GTK_LABEL(tile), .5);
        auto provider = gtk_css_provider_new();
        string css = "label {background:#" + a[5] + ";color:white;border-radius:" +
                     to_string(size/4) + "px;font-weight:700;font-size:" + to_string(size/2) + "px;}";
        gtk_css_provider_load_from_data(provider, css.c_str(), -1, nullptr);
        gtk_style_context_add_provider(gtk_widget_get_style_context(tile), GTK_STYLE_PROVIDER(provider), 700);
        g_object_unref(provider);
        return tile;
    }

    size_t pageCount() const { return (featured.size() + perPage - 1) / perPage; }
    void slide(size_t next) {
        page = next;
        size_t i = 0;
        GList *children = gtk_container_get_children(GTK_CONTAINER(cards));
        for (auto item = children; item; item = item->next, ++i)
            gtk_widget_set_visible(GTK_WIDGET(item->data), i / perPage == page);
        g_list_free(children);
        for (size_t n = 0; n < dots.size(); ++n) {
            auto dot = dots[n];
            gtk_widget_set_visible(dot, n < pageCount());
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(dot), n == page);
            if (n < pageCount()) {
                auto name = "Destacadas · Página " + to_string(n + 1) + " de " + to_string(pageCount());
                describe(dot, name.c_str());
            }
        }
        gtk_widget_set_visible(pages, pageCount() > 1);
    }

    W catalogList;
    vector<pair<W, W>> shortcuts;

    // Una lectura por ícono, al acercarse al área visible. Reservar su lugar
    // desde el comienzo mantiene estable el desplazamiento al buscar y volver.
    guint logoTick = 0;
    void loadLogos() {
        if (logoTick || !gtk_widget_get_visible(catalogList)) return;
        logoTick = gtk_widget_add_tick_callback(catalogList, [](W, GdkFrameClock *, gpointer data) -> gboolean {
            auto &shop = *static_cast<Store *>(data);
            shop.logoTick = 0;
            int bottom = gtk_widget_get_allocated_height(shop.results);
            for (auto &p : shop.products) {
                if (!p.logoSlot || !gtk_widget_get_mapped(p.row)) continue;
                int y;
                if (!gtk_widget_translate_coordinates(p.row, shop.results, 0, 0, nullptr, &y)) continue;
                int height = gtk_widget_get_allocated_height(p.row);
                if (y < -2 * height || y > bottom + height) continue;
                gtk_widget_show(add(p.logoSlot, shop.logo(p.fields, 56), true));
                p.logoSlot = nullptr;
            }
            return G_SOURCE_REMOVE;
        }, this, nullptr);
    }

    void collection(string heading, string target, function<bool(const Strings &)> include) {
        W grid = nullptr;
        int count = 0;
        for (auto &product : products) {
            auto &a = product.fields;
            if (!include(a))
                continue;
            if (!grid) {
                auto header = add(showcase, box(false));
                gtk_widget_set_margin_top(header, 14);
                style(add(header, label(heading, true), true), "section");
                if (!target.empty()) {
                    auto more = add(header, gtk_button_new_with_label("Ver todo   ›"));
                    on(more, "clicked", [this, target, more] { browse(target, more); });
                    style(more, "browse");
                }
                grid = add(showcase, gtk_flow_box_new());
                auto flow = GTK_FLOW_BOX(grid);
                gtk_flow_box_set_selection_mode(flow, GTK_SELECTION_NONE);
                gtk_flow_box_set_homogeneous(flow, true);
                gtk_flow_box_set_min_children_per_line(flow, 1);
                gtk_flow_box_set_max_children_per_line(flow, 2);
                gtk_flow_box_set_column_spacing(flow, 24);
            }
            auto row = box(false, 12);
            gtk_widget_set_size_request(row, 304, -1);
            gtk_container_add(GTK_CONTAINER(grid), row);
            style(row, "product");
            link(row, &product - products.data(), a, 58, a[2]);
            auto get = add(row, button("…", [action = product.action] {
                gtk_button_clicked(GTK_BUTTON(action));
            }));
            style(get, "getapp");
            gtk_widget_set_valign(get, GTK_ALIGN_CENTER);
            shortcuts.emplace_back(get, product.action);
            if (++count == 4)
                break;
        }
    }

    void categoryGrid(W parent, const Strings &names) {
        auto grid = add(parent, gtk_flow_box_new());
        auto flow = GTK_FLOW_BOX(grid);
        gtk_flow_box_set_selection_mode(flow, GTK_SELECTION_NONE);
        gtk_flow_box_set_homogeneous(flow, true);
        gtk_flow_box_set_min_children_per_line(flow, 1);
        gtk_flow_box_set_max_children_per_line(flow, 3);
        gtk_flow_box_set_column_spacing(flow, 12);
        gtk_flow_box_set_row_spacing(flow, 12);
        style(grid, "categorygrid");
        static const map<string, string> colors = {
            {"Producción musical", "#ad2653"}, {"Música", "#1a7441"}, {"Juegos", "#6840b5"},
            {"Visual Studio Code", "#1375ae"}, {"JetBrains", "#384aa2"}, {"Diseño 3D", "#b14f1e"},
            {"Mensajería", "#2364b5"}, {"Navegadores", "#1260cf"}, {"Correo", "#007e88"}, {"Editores de fotos", "#b32d73"},
            {"Edición de video", "#6942c2"}, {"Editores de texto", "#b84b20"}, {"Desarrollo", "#3959a9"},
            {"Fotos", "#9c3c8b"}, {"Documentos", "#3164b8"}, {"Dibujo vectorial", "#b83e47"},
            {"Edición de audio", "#ba305b"}, {"Reproductores", "#226e93"}, {"Apps web", "#6144ba"},
            {"Web alternativa", "#25775d"}, {"Web en terminal", "#47546f"}, {"ArtCraft", "#3b62c4"},
            {"Terminal", "#38405d"}, {"Utilidades", "#436580"}};
        for (const auto &name : names) {
            auto card = gtk_button_new();
            gtk_container_add(GTK_CONTAINER(flow), card);
            gtk_widget_set_can_focus(gtk_widget_get_parent(card), false);
            gtk_widget_set_size_request(card, 216, 86);
            style(card, "categorycard");
            auto line = box(false, 8);
            gtk_container_add(GTK_CONTAINER(card), line);
            auto info = add(line, box(true, 4), true);
            gtk_widget_set_valign(info, GTK_ALIGN_CENTER);
            auto count = totals.at(name);
            string caption = to_string(count) + (count == 1 ? " app" : " apps");
            style(add(info, label(name)), "categoryname");
            style(add(info, label(caption)), "categorycount");
            auto icon = add(line, gtk_image_new_from_icon_name(categoryIcons.at(name).c_str(), GTK_ICON_SIZE_DIALOG));
            gtk_image_set_pixel_size(GTK_IMAGE(icon), 42);
            atk_object_set_name(gtk_widget_get_accessible(card), (name + ", " + caption).c_str());
            string color = colors.count(name) ? colors.at(name) : "#3262a8";
            auto provider = gtk_css_provider_new();
            string css = "@define-color tile " + color + ";"
                         "button {background:linear-gradient(115deg, @tile, shade(@tile,1.22));}"
                         "button:hover {background:linear-gradient(115deg, shade(@tile,1.09),shade(@tile,1.32));}"
                         "button:active {background:shade(@tile,0.88);}";
            gtk_css_provider_load_from_data(provider, css.c_str(), -1, nullptr);
            gtk_style_context_add_provider(gtk_widget_get_style_context(card), GTK_STYLE_PROVIDER(provider), 700);
            g_object_unref(provider);
            on(card, "clicked", [this, card, name] { browse(name, card); });
        }
    }

    void categories(W pane) {
        directory = add(pane, box(true, 12));
        Strings picks;
        for (string name : {"Navegadores", "Correo", "Editores de fotos", "Producción musical",
                            "Juegos", "JetBrains"})
            if (totals.count(name))
                picks.push_back(name);
        for (const auto &[group, names] : sections) {
            auto header = add(directory, label(group, true));
            style(header, "section");
            gtk_widget_set_margin_top(header, 8);
            categoryGrid(directory, names);
            for (const auto &name : names)
                if (picks.size() < 6 && find(picks.begin(), picks.end(), name) == picks.end())
                    picks.push_back(name);
        }
        if (sections.empty())
            add(directory, label("No hay categorías disponibles."));
        gtk_widget_show_all(directory);
        gtk_widget_set_no_show_all(directory, true);
        if (picks.empty()) {
            add(showcase, label("No hay categorías disponibles."));
            return;
        }
        auto header = add(showcase, box(false));
        gtk_widget_set_margin_top(header, 10);
        style(add(header, label("Categorías", true), true), "section");
        auto all = add(header, gtk_button_new_with_label("Ver todas   ›"));
        style(all, "browse");
        on(all, "clicked", [this, all] { browse("Categorías", all); });
        categoryGrid(showcase, picks);
    }

    void recommendations() {
        collection("Selección de FuyiOS", "Todas", [](const Strings &a) { return a[9] == "1"; });
        collection("Navegadores", "Navegadores", [](const Strings &a) { return a[2] == "Navegadores"; });
        collection("Correo y calendarios", "Correo", [](const Strings &a) { return a[2] == "Correo"; });
        collection("Juegos", "Juegos", [](const Strings &a) { return a[2] == "Juegos"; });
        collection("Producción musical", "Producción musical", [](const Strings &a) { return a[2] == "Producción musical"; });
        collection("ArtCraft", "ArtCraft", [](const Strings &a) { return a[2] == "ArtCraft"; });
        collection("Para crear", "", [](const Strings &a) {
            return a[2] == "Editores de fotos" || a[2] == "Dibujo vectorial" || a[2] == "Edición de video" ||
                   a[2] == "ArtCraft";
        });
    }

    void discover(W pane) {
        showcase = add(pane, box(true, 8));
        cards = add(showcase, box(false, 16));
        gtk_box_set_homogeneous(GTK_BOX(cards), true);
        auto rank = [this](size_t i) { return stoll(products[i].fields[6]); };
        sort(featured.begin(), featured.end(), [rank](size_t a, size_t b) { return rank(a) < rank(b); });
        for (auto index : featured) {
            auto &a = products[index].fields;
            auto card = add(cards, gtk_button_new(), true);
            style(card, "cover");
            gtk_widget_set_size_request(card, 220, 260);
            auto content = box(true, 10, 12);
            gtk_container_add(GTK_CONTAINER(card), content);
            gtk_widget_set_valign(content, GTK_ALIGN_CENTER);
            gtk_widget_set_halign(content, GTK_ALIGN_START);
            gtk_widget_set_halign(add(content, logo(a, 64)), GTK_ALIGN_START);
            style(add(content, label(a[1], true)), "covername");
            auto copy = add(content, label(a[3]));
            gtk_label_set_max_width_chars(GTK_LABEL(copy), 25);
            style(copy, "tagline");
            string background = "#" + a[5];
            string css = "button.cover {background:linear-gradient(to right,rgba(5,15,38,.86),"
                         "rgba(5,15,38,.58) 60%,rgba(5,15,38,.12)), " + background +
                         ";border:none;box-shadow:none;border-radius:16px;}";
            auto provider = gtk_css_provider_new();
            gtk_css_provider_load_from_data(provider, css.c_str(), -1, nullptr);
            gtk_style_context_add_provider(gtk_widget_get_style_context(card),
                                           GTK_STYLE_PROVIDER(provider), 700);
            g_object_unref(provider);
            atk_object_set_name(gtk_widget_get_accessible(card), ("Ver ficha de " + a[1]).c_str());
            on(card, "clicked", [this, index, card] { openDetail(index, card); });
            gtk_widget_show_all(card);
            gtk_widget_set_no_show_all(card, true);
        }
        pages = add(showcase, box(false, 2));
        style(pages, "pages");
        gtk_widget_set_halign(pages, GTK_ALIGN_CENTER);
        auto prev = add(pages, button("‹", [this] { slide(page ? page - 1 : pageCount() - 1); }));
        for (size_t n = 0; n < featured.size(); ++n) {
            auto dot = add(pages, gtk_toggle_button_new());
            style(dot, "featured-dot");
            // GtkToggleButton también emite clicked al marcarse desde el código.
            on(dot, "clicked", [this, n, dot] {
                if (n == page && !active(dot)) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(dot), true);
                else if (n != page && active(dot)) slide(n);
            });
            dots.push_back(dot);
        }
        auto next = add(pages, button("›", [this] { slide(page + 1 < pageCount() ? page + 1 : 0); }));
        atk_object_set_name(gtk_widget_get_accessible(prev), "Destacadas anteriores");
        atk_object_set_name(gtk_widget_get_accessible(next), "Destacadas siguientes");
        gtk_widget_show_all(pages);
        gtk_widget_set_no_show_all(pages, true);
        g_signal_connect(cards, "size-allocate", G_CALLBACK(+[](W cards, GtkAllocation *area, gpointer data) {
            auto shop = static_cast<Store *>(data);
            if ((area->width < 560) == (shop->perPage == 1)) return;
            // Cambiar las portadas en plena asignación deja ambas en el rectángulo anterior.
            gtk_widget_add_tick_callback(cards, [](W cards, GdkFrameClock *, gpointer data) -> gboolean {
                auto shop = static_cast<Store *>(data);
                size_t first = shop->page * shop->perPage;
                auto focus = gtk_window_get_focus(GTK_WINDOW(win));
                if (focus && gtk_widget_get_parent(focus) == cards) {
                    int position;
                    gtk_container_child_get(GTK_CONTAINER(cards), focus, "position", &position, nullptr);
                    first = position;
                }
                shop->perPage = gtk_widget_get_allocated_width(cards) < 560 ? 1 : 2;
                shop->slide(first / shop->perPage);
                return G_SOURCE_REMOVE;
            }, data, nullptr);
        }), this);
        slide(0);
        categories(pane);
        recommendations();

        gtk_widget_show_all(showcase);
        gtk_widget_set_no_show_all(showcase, true);
    }

    W stack, setup, updatePage, updateMessage;
    map<string, W> nav;
    map<string, string> previewDefaults;

    void defaults() {
        clear(setup);
        preferenceLinks.clear();
        add(setup, label(installedSystem() ? "Elegí qué aplicaciones abren los archivos y enlaces de tu cuenta." : usable() ? "Elegí con qué aplicación abrir cada tipo de archivo durante esta sesión."
                                : "Modo de prueba · Tus elecciones duran hasta cerrar Apps Lib. El sistema conserva sus preferencias."));
        struct Role {
            string name, section;
            Strings types;
        };
        for (auto role : vector<Role>{
                 {"Navegador principal", "Navegadores", {"x-scheme-handler/https", "x-scheme-handler/http", "text/html"}},
                 {"Editor de texto", "Editores de texto", {"text/plain"}},
                 {"Fotos e imágenes", "Editores de fotos", {"image/jpeg", "image/png", "image/webp"}},
                 {"Correo", "Correo", {"x-scheme-handler/mailto"}},
                 {"Documentos", "Documentos", {"application/vnd.oasis.opendocument.text", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"}},
                 {"Música", "Reproductores", {"audio/mpeg", "audio/flac", "audio/ogg", "audio/mp4", "audio/x-wav", "audio/x-opus+ogg"}},
                 {"Videos", "Reproductores", {"video/mp4", "video/webm", "video/x-matroska", "video/x-msvideo", "video/mpeg"}},
                 {"PDF", "Documentos", {"application/pdf"}}}) {
            auto type = role.types.front();
            auto line = add(setup, box(true, 6, 5));
            style(line, "product");
            auto detail = add(line, box(false, 8));
            add(detail, label(role.name, true), true);
            auto more = add(detail, button("Ver opciones", [this, role, index = int(preferenceLinks.size())] {
                browse(nav.count(role.section) ? role.section : "Todas", nullptr, index);
            }));
            preferenceLinks.push_back(more);
            atk_object_set_name(gtk_widget_get_accessible(more), ("Ver opciones de " + role.name).c_str());
            gtk_widget_set_halign(more, GTK_ALIGN_START);
            style(more, "browse");
            auto controls = add(line, box(false, 10));
            auto picker = add(controls, gtk_combo_box_text_new(), true);
            gtk_widget_set_valign(picker, GTK_ALIGN_CENTER);
            atk_object_set_name(gtk_widget_get_accessible(picker), role.name.c_str());
            auto cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(picker));
            for (auto cell = cells; cell; cell = cell->next)
                if (GTK_IS_CELL_RENDERER_TEXT(cell->data))
                    g_object_set(cell->data, "ellipsize", PANGO_ELLIPSIZE_END, nullptr);
            g_list_free(cells);
            auto current = g_app_info_get_default_for_type(type.c_str(), false);
            auto apps = g_app_info_get_all_for_type(type.c_str());
            using App = shared_ptr<GAppInfo>;
            vector<App> choices;
            int selectedIndex = -1;
            for (auto node = apps; node; node = node->next) {
                App app(G_APP_INFO(node->data), g_object_unref);
                auto id = g_app_info_get_id(app.get());
                if (!id || !g_app_info_should_show(app.get()))
                    continue;
                if (previewDefaults.count(type) ? previewDefaults[type] == id
                                                : current && g_app_info_equal(current, app.get()))
                    selectedIndex = int(choices.size());
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(picker), ajustes::nombreApp(app.get()).c_str());
                choices.push_back(app);
            }
            g_list_free(apps);
            g_clear_object(&current);
            if (choices.empty()) {
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(picker), "Sin apps disponibles");
                gtk_widget_set_sensitive(picker, false);
                selectedIndex = 0;
            }
            if (selectedIndex < 0) {
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(picker), "Elegí una aplicación");
                selectedIndex = choices.size();
            }
            gtk_combo_box_set_active(GTK_COMBO_BOX(picker), selectedIndex);
            auto save = add(controls, button("Elegir", [this, picker, choices, role, type] {
                int index = gtk_combo_box_get_active(GTK_COMBO_BOX(picker));
                if (index < 0 || size_t(index) >= choices.size()) {
                    text(status, "Seleccioná una aplicación.");
                    return;
                }
                auto app = choices.at(index).get();
                if (usable()) {
                    for (auto &mime : role.types) {
                        GError *error = nullptr;
                        if (!g_app_info_set_as_default_for_type(app, mime.c_str(), &error)) {
                            text(status, error->message);
                            g_error_free(error);
                            return;
                        }
                    }
                } else {
                    previewDefaults[type] = g_app_info_get_id(app);
                }
                text(status, role.name + " · " + ajustes::nombreApp(app) +
                             (usable() ? " · Guardado" : " · Prueba"));
            }));
            gtk_widget_set_valign(save, GTK_ALIGN_CENTER);
            gtk_widget_set_sensitive(save, !choices.empty());
        }
        gtk_widget_show_all(setup);
    }

    // Consultar la base completa evita confundir paquetes ausentes con un fallo
    // de dpkg-query. Solo se cruzan los identificadores del catálogo local.
    void inventory() {
        checking = true;
        unavailable.clear();
        gtk_widget_set_sensitive(refresh, false);
        syncActions();
        filter(false);
        run({"dpkg-query", "-W", "-f=${Package} ${db:Status-Status}\\n"}, [this](int code, string out) {
            set<string> apt;
            if (code) unavailable.insert("apt");
            for (auto &line : split(out)) {
                auto a = split(line, ' ');
                if (a.size() == 2 && a[1] == "installed") apt.insert(a[0]);
            }
            auto finish = [this, apt = std::move(apt)](int code, string ids) {
                if (code) unavailable.insert("flatpak");
                auto hub = split(ids);
                installed.clear();
                for (const auto &p : products) {
                    const auto &a = p.fields;
                    if ((a[10] == "apt" && apt.count(a[0])) ||
                        (a[10] == "flatpak" && find(hub.begin(), hub.end(), a[11]) != hub.end()) ||
                        recipeInstalled(a))
                        installed.insert(a[0]);
                }
                checking = false;
                gtk_widget_set_sensitive(refresh, true);
                syncActions();
                filter(false);
            };
            if (g_file_test("/usr/bin/flatpak", G_FILE_TEST_IS_EXECUTABLE))
                run({"/usr/bin/flatpak", "list", "--app", "--columns=application"}, finish);
            else
                finish(0, "");
        });
    }

    void syncActions() {
        for (auto &p : products) {
            auto &a = p.fields;
            bool failed = unavailable.count(a[10]);
            const char *action = a[10] == "web" ? "Ver proyecto ↗" : checking ? "…" :
                                 failed ? "Sin datos" : installed.count(a[0]) ? "Abrir" : "Instalar";
            gtk_button_set_label(GTK_BUTTON(p.action), action);
            gtk_widget_set_sensitive(p.action, a[10] == "web" || (!checking && !failed));
        }
        for (auto &[shortcut, source] : shortcuts) {
            gtk_button_set_label(GTK_BUTTON(shortcut), gtk_button_get_label(GTK_BUTTON(source)));
            gtk_widget_set_sensitive(shortcut, gtk_widget_is_sensitive(source));
        }
        if (browsingDetail) {
            gtk_button_set_label(GTK_BUTTON(detailAction), gtk_button_get_label(GTK_BUTTON(detailSource)));
            gtk_widget_set_sensitive(detailAction, gtk_widget_is_sensitive(detailSource));
            if (!unavailable.empty() && !gtk_widget_get_sensitive(detailSource))
                text(status, "No pudimos comprobar la instalación. Volvé a Instaladas para reintentar.");
        }
    }

    void filter(bool resetScroll = true) {
        if (browsingDetail) return;
        const auto &cat = category;
        auto q = searchTerms(value(search));
        bool configuring = cat == "Predeterminadas", updating = cat == "Actualizaciones";
        if ((configuring || updating) && !q.empty()) {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(nav.at("Todas")), true);
            return;
        }
        gtk_widget_set_visible(categoryBack, !history.empty());
        gtk_stack_set_visible_child_name(GTK_STACK(stack), configuring ? "setup" : updating ? "updates" : "catalog");
        firstResult = nullptr;
        matches.clear();
        if (configuring || updating) {
            text(status, "");
            return;
        }
        bool home = cat == "Descubrir" && q.empty() && !products.empty();
        bool index = cat == "Categorías" && q.empty() && !products.empty();
        bool global = cat == "Descubrir" || cat == "Categorías" || cat == "Todas";
        bool mine = cat == "Instaladas";
        bool loading = mine && checking && !products.empty();
        gtk_widget_set_visible(showcase, home);
        gtk_widget_set_visible(directory, index);
        gtk_widget_set_visible(catalogList, !home && !index && !loading);
        gtk_widget_set_visible(refresh, mine || !unavailable.empty());
        text(title, !q.empty() && global ? "Resultados" : cat == "Todas" ? "Todas las apps" : cat);
        if (resetScroll)
            gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(results)), 0);
        if (home || index) {
            gtk_widget_hide(empty);
            if (!busy) text(status, "");
            return;
        }
        int ready = 0, external = 0;
        auto phrase = appPhrase(q);
        vector<Product *> ranked[5];
        bool elsewhere = false;
        for (auto &p : products) {
            auto &a = p.fields;
            bool has = installed.count(a[0]);
            bool found = containsTerms(p.keywords, q);
            bool match = (global || (mine ? has : cat == a[2])) && found && !loading;
            gtk_widget_set_visible(p.row, match);
            if (match) {
                ranked[q.empty() ? 0 : appRank(p.titleKey, phrase, q)].push_back(&p);
                ready += has;
                external += a[10] == "web";
            } else if (found) elsewhere = true;
        }
        // Mantener estables las filas GTK y el orden editorial dentro de cada grupo.
        vector<W> order;
        for (const auto &bucket : ranked)
            for (auto p : bucket) {
                matches.push_back(p->link);
                order.push_back(p->row);
            }
        if (!matches.empty()) firstResult = matches.front();
        vector<W> visible;
        auto children = gtk_container_get_children(GTK_CONTAINER(catalogList));
        for (auto item = children; item; item = item->next)
            if (gtk_widget_get_visible(GTK_WIDGET(item->data))) visible.push_back(GTK_WIDGET(item->data));
        g_list_free(children);
        if (order != visible) {
            for (size_t i = 0; i < order.size(); ++i)
                gtk_box_reorder_child(GTK_BOX(catalogList), order[i], i);
        }
        int count = matches.size();
        bool expand = !global && elsewhere && !loading;
        gtk_widget_set_visible(empty, !count);
        gtk_widget_set_visible(clearSearch, !q.empty() && !products.empty() && !loading);
        gtk_widget_set_visible(searchAll, expand);
        gtk_button_set_label(GTK_BUTTON(searchAll), q.empty() ? "Explorar todas las apps" : "Buscar en todas las apps");
        gtk_image_set_from_icon_name(GTK_IMAGE(emptyIcon), loading ? "content-loading-symbolic" :
            products.empty() ? "dialog-warning-symbolic" : mine && q.empty() ? "view-app-grid-symbolic" :
            "edit-find-symbolic", GTK_ICON_SIZE_DIALOG);
        text(emptyMessage, products.empty() ? "El catálogo no está disponible." :
            loading ? "Consultando las apps instaladas…" :
            mine && !unavailable.empty() ? "No pudimos comprobar todas las instalaciones." :
            mine && q.empty() ? "Todavía no tenés apps de este catálogo." :
            expand ? "No hay coincidencias en esta sección." :
            "No encontramos apps para esa búsqueda.");
        if (busy) return;
        if (!unavailable.empty())
            text(status, "No se pudo consultar " + string(unavailable.size() > 1 ? "APT ni Flatpak" :
                unavailable.count("apt") ? "APT" : "Flatpak") + ". Actualizá la lista para reintentar.");
        else if (!count) text(status, "");
        else if (checking) text(status, "Consultando las apps instaladas…");
        else if (mine) text(status, to_string(count) + (count == 1 ? " app del catálogo instalada" : " apps del catálogo instaladas"));
        else text(status, to_string(ready) + " de " + to_string(count - external) + " instaladas" +
                (external ? " · " + to_string(external) + (external == 1 ? " enlace externo" : " enlaces externos") : ""));
    }
    void show() {
        window("Apps Lib", 1190, 774, true);
        auto row = add(body, box(false, 0), true);
        auto menu = add(row, box(true, 4, 0));
        gtk_widget_set_size_request(menu, 254, -1);
        style(menu, "shopmenu");
        style(add(menu, label("Apps Lib", true)), "section");
        search = add(menu, entry("Buscar", true));
        lanzador::mostrarPista(search);
        gtk_entry_set_width_chars(GTK_ENTRY(search), 12);
        gtk_widget_set_margin_top(search, 14);
        gtk_widget_set_margin_bottom(search, 12);
        auto pane = box(true, 20, 0);
        auto mainColumn = add(row, box(true, 0), true);
        stack = add(mainColumn, gtk_stack_new(), true);
        auto footer = box(false, 8);
        g_object_ref(status);
        gtk_container_remove(GTK_CONTAINER(gtk_widget_get_parent(status)), status);
        spinner = gtk_spinner_new();
        gtk_widget_set_no_show_all(spinner, true);
        gtk_widget_set_visible(spinner, false);
        gtk_widget_set_valign(spinner, GTK_ALIGN_CENTER);
        gtk_widget_set_tooltip_text(spinner, "Operación en curso");
        atk_object_set_name(gtk_widget_get_accessible(spinner), "Operación en curso");
        add(footer, spinner);
        add(footer, status, true);
        add(mainColumn, footer);
        g_object_unref(status);
        gtk_widget_set_margin_start(footer, 28);
        gtk_widget_set_margin_end(footer, 28);
        gtk_widget_set_margin_bottom(footer, 10);
        style(status, "caption");
        gtk_stack_set_homogeneous(GTK_STACK(stack), false);
        gtk_stack_set_transition_duration(GTK_STACK(stack), 150);
        gtk_widget_set_size_request(stack, 300, -1);
        g_signal_connect(stack, "size-allocate", G_CALLBACK(+[](W stack, GtkAllocation *area, gpointer) {
            auto ctx = gtk_widget_get_style_context(stack);
            if (area->width < 480) gtk_style_context_add_class(ctx, "compact");
            else gtk_style_context_remove_class(ctx, "compact");
        }), nullptr);
        gtk_widget_set_margin_start(stack, 28);
        gtk_widget_set_margin_end(stack, 28);
        gtk_widget_set_margin_top(stack, 18);
        gtk_widget_set_margin_bottom(stack, 12);
        detail = box(true, 15, 0);
        detailScroll = scroll(detail);
        results = scroll(pane);
        auto catalog = box(true, 18);
        auto heading = add(catalog, box(false, 10));
        categoryBack = add(heading, button("‹", [this] { back(); }));
        style(categoryBack, "categoryback");
        gtk_widget_set_no_show_all(categoryBack, true);
        gtk_widget_set_tooltip_text(categoryBack, "Volver (Alt + Izquierda)");
        atk_object_set_name(gtk_widget_get_accessible(categoryBack), "Volver");
        title = add(heading, label("Descubrir", true), true);
        style(title, "pagetitle");
        gtk_label_set_line_wrap(GTK_LABEL(title), false);
        gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
        refresh = add(heading, gtk_button_new_from_icon_name("view-refresh-symbolic", GTK_ICON_SIZE_MENU));
        style(refresh, "browse");
        gtk_widget_set_no_show_all(refresh, true);
        gtk_widget_set_margin_end(heading, 130);
        style(heading, "shop-heading");
        describe(refresh, "Actualizar la lista de apps instaladas");
        on(refresh, "clicked", [this] { inventory(); });
        add(catalog, results, true);
        gtk_stack_add_named(GTK_STACK(stack), catalog, "catalog");
        auto page = box(true, 12);
        backButton = add(page, button("‹   Volver", [this] { back(); }));
        gtk_widget_set_tooltip_text(backButton, "Volver (Alt + Izquierda)");
        style(backButton, "browse");
        gtk_widget_set_halign(backButton, GTK_ALIGN_START);
        gtk_widget_set_size_request(backButton, -1, 36);
        add(page, detailScroll, true);
        gtk_stack_add_named(GTK_STACK(stack), page, "detail");
        g_signal_connect(win, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, gpointer data) -> gboolean {
            auto shop = static_cast<Store *>(data);
            if (gtk_widget_has_focus(shop->search)) {
                if (e->keyval == GDK_KEY_Escape && !value(shop->search).empty()) return FALSE;
                if (e->keyval == GDK_KEY_Down && shop->firstResult && !shop->browsingDetail) {
                    gtk_widget_grab_focus(shop->firstResult);
                    return TRUE;
                }
            }
            if (!(e->state & gtk_accelerator_get_default_mod_mask()) &&
                (e->keyval == GDK_KEY_Down || e->keyval == GDK_KEY_Up)) {
                auto focused = gtk_window_get_focus(GTK_WINDOW(win));
                auto &results = shop->matches;
                auto result = find(results.begin(), results.end(), focused);
                if (!shop->browsingDetail && result != results.end()) {
                    if (e->keyval == GDK_KEY_Up)
                        gtk_widget_grab_focus(result == results.begin() ? shop->search : *prev(result));
                    else if (next(result) != results.end())
                        gtk_widget_grab_focus(*next(result));
                    return TRUE;
                }
            }
            if ((shop->browsingDetail || !shop->history.empty()) && (e->keyval == GDK_KEY_Escape ||
                    (e->keyval == GDK_KEY_Left && (e->state & GDK_MOD1_MASK)))) {
                shop->back();
                return TRUE;
            }
            return FALSE;
        }), this);
        findkey(search, [this] { if (browsingDetail) back(); });
        setup = box(true, 12, 6);
        auto preferences = box(true, 12);
        style(add(preferences, label("Predeterminadas", true)), "pagetitle");
        preferencesScroll = add(preferences, scroll(setup), true);
        gtk_stack_add_named(GTK_STACK(stack), preferences, "setup");
        updatePage = box(true, 14, 6);
        gtk_stack_add_named(GTK_STACK(stack), updatePage, "updates");
        style(add(updatePage, label("Actualizaciones", true)), "pagetitle");
        auto panel = add(updatePage, box(), true);
        updateMessage = add(updatePage, label(""));
        update_panel(panel, updateMessage);
        Strings categories = {"Descubrir", "Categorías", "Todas", "Instaladas", "Predeterminadas", "Actualizaciones"};
        auto list = catalogList = box();
        on(list, "map", [this] { loadLogos(); });
        g_signal_connect_after(list, "size-allocate", G_CALLBACK(+[](W, GtkAllocation *, gpointer data) {
            static_cast<Store *>(data)->loadLogos();
        }), this);
        auto offset = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(results));
        g_signal_connect(offset, "value-changed", G_CALLBACK(+[](GtkAdjustment *, gpointer data) {
            static_cast<Store *>(data)->loadLogos();
        }), this);
        for (auto line : split(readfile(base + "catalogo.tsv"))) {
            auto a = split(line, '\t');
            if (a.size() != 12 && a.size() != 13)
                continue;
            if (a.size() == 12)
                a.push_back("-");
            if (++totals[a[2]] == 1)
                categories.push_back(a[2]);
            auto row = add(list, box(false, 12, 6));
            if (a[6] != "0")
                featured.push_back(products.size());
            style(row, "product");
            W slot;
            auto hit = link(row, products.size(), a, 56, a[3], &slot);
            auto action = add(row, button("…", [this, a] { act(a); }));
            gtk_widget_set_valign(action, GTK_ALIGN_CENTER);
            style(action, "getapp");
            string keywords = a[0] + " " + a[1] + " " + a[2] + " " + a[3];
            if (a[10] == "flatpak")
                keywords += " flatpak " + a[11] + (a[12] == "-" ? " flathub" : "");
            products.push_back({a, row, hit, action, norm(keywords), norm(a[1]), slot});
        }
        W group = nullptr;
        const map<string, string> symbols = {
            {"Descubrir", "find-location"}, {"Categorías", "view-grid"}, {"Todas", "view-app-grid"}, {"Actualizaciones", "view-refresh"},
            {"Instaladas", "emblem-ok"}, {"Predeterminadas", "preferences-system"}, {"Navegadores", "web-browser"},
            {"Documentos", "x-office-document"}, {"Editores de texto", "accessories-text-editor"},
            {"Fotos", "camera-photo"}, {"Editores de fotos", "applications-graphics"},
            {"Dibujo vectorial", "color-select"}, {"Reproductores", "media-playback-start"},
            {"Edición de video", "video-x-generic"}, {"Edición de audio", "audio-x-generic"},
            {"Desarrollo", "applications-engineering"}, {"Correo", "mail-unread"},
            {"Utilidades", "applications-utilities"}, {"Terminal", "utilities-terminal"},
            {"Web en terminal", "utilities-terminal"}, {"Web alternativa", "network-workgroup"},
            {"Apps web", "application-x-addon"}, {"Mensajería", "user-available"},
            {"Producción musical", "audio-x-generic"}, {"Música", "audio-speakers"},
            {"Diseño 3D", "package-x-generic"}, {"ArtCraft", "applications-graphics"},
            {"Juegos", "applications-games"},
            {"Visual Studio Code", "text-x-generic"}, {"JetBrains", "applications-development"}};
        auto sidebar = box(true, 2);
        const vector<pair<string, Strings>> groups = {
            {"", {"Descubrir", "Categorías", "Todas", "Instaladas", "Predeterminadas", "Actualizaciones"}},
            {"Internet", {"Navegadores", "Correo", "Mensajería", "Apps web", "Web alternativa", "Web en terminal"}},
            {"Creatividad", {"ArtCraft", "Fotos", "Editores de fotos", "Dibujo vectorial", "Diseño 3D", "Edición de video", "Edición de audio", "Producción musical"}},
            {"Productividad", {"Documentos", "Editores de texto", "Utilidades"}},
            {"Entretenimiento", {"Música", "Reproductores", "Juegos"}},
            {"Programación", {"Desarrollo", "Visual Studio Code", "JetBrains", "Terminal"}}};
        map<string, string> headers;
        Strings ordered;
        for (auto &[heading, names] : groups) {
            for (auto &name : names) {
                if (find(categories.begin(), categories.end(), name) != categories.end()) {
                    headers[name] = heading;
                    ordered.push_back(name);
                }
            }
        }
        for (auto &name : categories) {
            if (!headers.count(name)) {
                headers[name] = "Otras categorías";
                ordered.push_back(name);
            }
        }
        add(menu, scroll(sidebar), true);
        string previous;
        for (auto &name : ordered) {
            auto heading = headers.at(name);
            if (heading != previous) {
                style(add(sidebar, label(heading)), "groupname");
                sections.emplace_back(heading, Strings{});
                previous = heading;
            }
            if (!heading.empty())
                sections.back().second.push_back(name);
            group = choice(sidebar, group, name, [this, name] {
                browsingDetail = false;
                if (!followingLink)
                    history.clear();
                category = name;
                if (name == "Descubrir" || name == "Categorías" ||
                    name == "Predeterminadas" || name == "Actualizaciones")
                    gtk_entry_set_text(GTK_ENTRY(search), "");
                if (name == "Predeterminadas")
                    defaults();
                filter();
            });
            nav[name] = group;
            on(group, "clicked", [this, name] {
                if (browsingDetail && name == category)
                    back();
            });
            string icon = (symbols.count(name) ? symbols.at(name) : "folder") + "-symbolic";
            if (!gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), icon.c_str()))
                icon = "folder-symbolic";
            categoryIcons[name] = icon;
            gtk_widget_destroy(gtk_bin_get_child(GTK_BIN(group)));
            auto item = box(false, 11);
            gtk_container_add(GTK_CONTAINER(group), item);
            add(item, gtk_image_new_from_icon_name(icon.c_str(), GTK_ICON_SIZE_MENU));
            add(item, label(name == "Todas" ? "Todas las apps" : name), true);
            atk_object_set_name(gtk_widget_get_accessible(group), name.c_str());
            style(group, "shopnav");
        }
        discover(pane);
        empty = add(pane, box(true, 12));
        style(empty, "catalog-empty");
        emptyIcon = add(empty, gtk_image_new());
        style(emptyIcon, "caption");
        emptyMessage = add(empty, label(""));
        gtk_label_set_xalign(GTK_LABEL(emptyMessage), .5);
        gtk_label_set_justify(GTK_LABEL(emptyMessage), GTK_JUSTIFY_CENTER);
        style(emptyMessage, "empty-state");
        searchAll = add(empty, button("Buscar en todas las apps", [this] {
            navigate("Todas");
            gtk_widget_grab_focus(search);
        }));
        style(searchAll, "getapp");
        gtk_widget_set_halign(searchAll, GTK_ALIGN_CENTER);
        clearSearch = add(empty, button("Limpiar búsqueda", [this] {
            gtk_entry_set_text(GTK_ENTRY(search), "");
            gtk_widget_grab_focus(search);
        }));
        style(clearSearch, "browse");
        gtk_widget_set_halign(clearSearch, GTK_ALIGN_CENTER);
        gtk_widget_show_all(empty);
        gtk_widget_set_no_show_all(empty, true);
        add(pane, list);
        gtk_widget_show_all(list);
        gtk_widget_set_no_show_all(list, true);
        on(search, "changed", [this] { browsingDetail = false; filter(); });
        on(search, "activate", [this] {
            if (firstResult && !browsingDetail)
                gtk_button_clicked(GTK_BUTTON(firstResult));
        });
        gtk_widget_grab_focus(search);
        inventory();
    }
};
void store(const Strings &args) {
    static Store shop;
    shop.show();
    if (args.size()==2 && args[0]=="--ficha") shop.productPage(args[1]);
}

struct Creator {
    creator::Editor editor;
    J groups = nullptr;
    map<string, GAppInfo *> apps;
    map<string, W> checks;
    map<string, guint> timers;
    W saved, name, search;
    bool launch(string key) {
        J ids = get(groups, key);
        if (!ids)
            return false;
        for (size_t i = 0; i < json_object_array_length(ids); i++) {
            auto id = str(json_object_array_get_idx(ids, i));
            if (!apps.count(id) || !g_app_info_launch(apps[id], nullptr, nullptr, nullptr)) {
                text(status, "Aplicación no disponible: " + id);
                gtk_window_present(GTK_WINDOW(win));
                return false;
            }
        }
        return true;
    }
    void schedule(string key) {
        auto d = dialog("Programar " + key, "Programar",
                        "Elegí cada cuánto tiempo se abre este grupo.");
        gtk_window_set_default_size(GTK_WINDOW(d), 460, 340);
        auto b = modal_body(d);
        auto card = add(b, box(true, 10));
        style(card, "settings-card");
        auto delayLabel = add(card, label("Intervalo"));
        style(delayLabel, "field-label");
        auto delay =
            add(card, combo({"1 minuto", "5 minutos", "15 minutos", "30 minutos", "60 minutos"}, 2));
        auto repeat = add(card, check("Repetir con este intervalo"));
        auto note = add(b, label("Al cerrar, Creator sigue activo en segundo plano. Volvé a abrirlo para detener la tarea."));
        style(note, "modal-hint");
        if (accept(d)) {
            int minutes = stoi(selected(delay));
            bool again = active(repeat);
            timers[key] = every(minutes * 60, [this, key, again] {
                if (launch(key) && again)
                    return true;
                timers.erase(key);
                refresh();
                if (timers.empty() && !editor.planner.calendar.active() && !busy && !gtk_widget_get_visible(win))
                    gtk_widget_destroy(win);
                return false;
            });
            refresh();
        }
        gtk_widget_destroy(d);
    }
    void stop(string key) {
        if (timers.count(key)) {
            g_source_remove(timers[key]);
            timers.erase(key);
        }
    }
    void refresh() {
        clear(saved);
        json_object_object_foreach(groups, k, v) {
            string key = k;
            auto row = add(saved, box(false));
            add(row, button("Abrir " + key, [this, key] { launch(key); }), true);
            add(row, button(timers.count(key) ? "Detener" : "Programar", [this, key] {
                    if (timers.count(key)) {
                        stop(key);
                        refresh();
                    } else
                        schedule(key);
                }));
            add(row, button("Eliminar", [this, key] {
                    if (!confirm("¿Eliminar el grupo " + key + "?", "Eliminar",true))
                        return;
                    stop(key);
                    json_object_object_del(groups, key.c_str());
                    persist();
                }));
        }
        gtk_widget_show_all(saved);
    }
    void persist() {
        if (!save(groups, conf + "creator.json")) {
            text(status, "No se pudo guardar el grupo.");
            json_object_put(groups);
            groups = obj(conf + "creator.json");
        }
        refresh();
    }
    void choose() {
        Strings options;
        json_object_object_foreach(groups, k, v) { options.push_back(k); }
        if (options.empty()) {
            text(status, "Creá un grupo para abrirlo desde Archivos.");
            return;
        }
        auto d = dialog("Abrir con Creator", "Abrir grupo",
                        "Elegí el grupo de aplicaciones que querés abrir.");
        gtk_window_set_default_size(GTK_WINDOW(d), 420, 240);
        auto c = add(modal_body(d), combo(options));
        gtk_widget_set_margin_top(c, 6);
        if (accept(d))
            launch(selected(c));
        gtk_widget_destroy(d);
    }
    void show() {
        window("Creator", 1040, 720);
        auto header = page_header(body, "Creator");
        groups = obj(conf + "creator.json");
        g_signal_connect(win, "delete-event",
                         G_CALLBACK(+[](W w, GdkEvent *, gpointer data) -> gboolean {
                             if (static_cast<Creator *>(data)->editor.planner.calendar.active()) {
                                 gtk_widget_hide(w);
                                 return true;
                             }
                             if (static_cast<Creator *>(data)->timers.empty() &&
                                 !static_cast<Creator *>(data)->editor.discard()) return true;
                             if (static_cast<Creator *>(data)->timers.empty())
                                 return false;
                             gtk_widget_hide(w);
                             return true;
                         }),
                         this);
        auto tabs = add(body, gtk_notebook_new(), true);
        gtk_notebook_set_show_tabs(GTK_NOTEBOOK(tabs), false);
        gtk_notebook_set_show_border(GTK_NOTEBOOK(tabs), false);
        auto switches = add(header, box(false, 0));
        style(switches, "segmented");
        W first = nullptr;
        int index = 0;
        for (auto title : {"Flujos", "Grupos", "Agenda", "Sistema"}) {
            auto tab = add(switches, gtk_radio_button_new_with_label_from_widget(
                first ? GTK_RADIO_BUTTON(first) : nullptr, title));
            if (!first) first = tab;
            gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(tab), false);
            on(tab, "toggled", [=] { if (active(tab)) gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs), index); });
            g_object_set_data(G_OBJECT(tab), "index", GINT_TO_POINTER(index++));
            g_signal_connect_object(tabs, "switch-page", G_CALLBACK(+[](GtkNotebook *, W, guint page, W b) {
                if (page == GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(b), "index")))
                    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b), true);
            }), tab, GConnectFlags(0));
        }
        auto page = [tabs](string title) {
            auto b = box(true, 8, 12);
            gtk_notebook_append_page(GTK_NOTEBOOK(tabs), scroll(b), label(title));
            return b;
        };
        editor.build(tabs);
        auto main = page("Grupos");
        add(main, label("Elegí aplicaciones para abrirlas juntas o programar su inicio."));
        saved = add(main, box());
        refresh();
        name = add(main, entry("Nombre del grupo"));
        gtk_entry_set_max_length(GTK_ENTRY(name), 32);
        add(main, button("Guardar grupo", [this] {
                string key = trim(value(name));
                if (key.empty() || get(groups, key)) {
                    text(status, "Elegí un nombre nuevo.");
                    return;
                }
                auto ids = json_object_new_array();
                for (auto &[id, c] : checks)
                    if (active(c))
                        json_object_array_add(ids, json_object_new_string(id.c_str()));
                if (!json_object_array_length(ids)) {
                    json_object_put(ids);
                    text(status, "Seleccioná aplicaciones.");
                    return;
                }
                put(groups, key, ids);
                persist();
                for (auto &[id, c] : checks)
                    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(c), false);
                gtk_entry_set_text(GTK_ENTRY(name), "");
                gtk_entry_set_text(GTK_ENTRY(search), "");
            }));
        search = add(main, entry("Buscar aplicaciones…", true));
        findkey(search, [tabs] { gtk_notebook_set_current_page(GTK_NOTEBOOK(tabs), 1); });
        GList *all = g_app_info_get_all();
        map<pair<string, string>, GAppInfo *> sorted;
        for (auto l = all; l; l = l->next) {
            auto app = G_APP_INFO(l->data);
            auto id = g_app_info_get_id(app);
            if (id && g_app_info_should_show(app) && string(id) != "fuyi.desktop")
                sorted[{ajustes::nombreApp(app), id}] = app;
        }
        for (auto &[key, app] : sorted) {
            apps[key.second] = G_APP_INFO(g_object_ref(app));
            checks[key.second] = add(main, check(key.first));
        }
        g_list_free_full(all, g_object_unref);
        on(search, "changed", [this] {
            for (auto &[id, c] : checks)
                gtk_widget_set_visible(
                    c, norm(gtk_button_get_label(GTK_BUTTON(c))).find(norm(value(search))) != string::npos);
        });
        editor.planner.build(page("Agenda"),editor.lib,[this]{editor.program(true);});
        editor.runner.logChanged=[this]{editor.planner.reloadLog();};
        g_signal_connect(tabs,"switch-page",G_CALLBACK(+[](GtkNotebook *,W,guint page,Creator *self){
            if (page==2) self->editor.planner.reloadLog();
        }),this);
        auto sys = page("Sistema");
        add(sys, button("Abrir Apps Lib", [] { start("fuyi-tienda"); }));
        for (auto a : vector<Strings>{{"Centro de control", "fuyi-control"},
                                      {"Discos", "gnome-disks"},
                                      {"Fuentes", "font-manager"},
                                      {"Actualizaciones", "fuyi-actualizaciones"}})
            if (!take(g_find_program_in_path(a[1].c_str())).empty())
                add(sys, button(a[0], [a] { start(a[1]); }));
        if (!installedSystem()) add(sys, label("Sesión Live · Los cambios se pierden al apagar."));
    }
};

static void install_css() {
auto css = gtk_css_provider_new();
gtk_css_provider_load_from_data(css, R"(
 @define-color store_accent #0969ed;
 @define-color store_accent_text mix(@theme_fg_color, @store_accent, .58);
 .fuyi.drivers {font-family:Inter;color:@theme_fg_color;}
 .drivers .driver-hero {background:linear-gradient(115deg,mix(@theme_base_color,#1888ff,.15),mix(@theme_base_color,#1888ff,.05));border:1px solid alpha(#278af4,.19);border-radius:17px;}
 .drivers .muted,.drivers .driver-status {color:alpha(@theme_fg_color,.76);}
 .drivers .driver-status {margin:0 22px 18px;font-size:9.5pt;}
 .drivers button.check-drivers {background:linear-gradient(#177efa,#0963dc);color:white;font-weight:600;text-shadow:none;box-shadow:0 2px 4px alpha(#0c4589,.15);border:1px solid #0969dc;min-width:110px;min-height:26px;}
 .drivers button.check-drivers:hover {background:#0959c8;}
 .drivers button.check-drivers:disabled {background:alpha(@theme_fg_color,.10);color:alpha(@theme_fg_color,.67);box-shadow:none;border-color:transparent;}
 .drivers button.switch-drivers {background:alpha(#1888ff,.10);box-shadow:none;border:none;color:mix(@theme_fg_color,#1888ff,.56);padding:3px 10px;text-shadow:none;}
 .drivers button.switch-drivers:hover {background:alpha(#1888ff,.22);}
 .drivers button:focus {outline:2px solid #449aff;outline-offset:2px;}
 .drivers .device-list {border:1px solid alpha(@theme_fg_color,.12);border-radius:14px;}
 .drivers .device {padding:10px 16px;border-bottom:1px solid alpha(@theme_fg_color,.08);}
 .drivers .device:last-child {border-bottom:none;}
 .drivers .device-title {font-weight:600;font-size:10.5pt;}
 .drivers .device-icon {color:mix(@theme_fg_color,#1486ff,.74);}
 .drivers .right-note {color:alpha(@theme_fg_color,.83);font-size:9.5pt;}
 .fuyi,window.spot,.launchpad {font-family:Inter;}
 .guide .navigation button:checked {transition:none;}
 .guide .navigation button:checked:focus {outline:2px solid white;outline-offset:-4px;}
 .guide .live-note {color:mix(@theme_fg_color,#2475eb,.32);padding:10px 14px;border-radius:10px;background:alpha(#428df3,.12);}
 .guide .suggested-action {font-weight:600;padding:8px 16px;}
 .welcome .download-note {font-size:10pt;padding:9px 12px;border-radius:10px;background:alpha(#428df3,.09);}
 .welcome .preference {padding:9px 12px;border-radius:12px;background:alpha(@theme_base_color,.64);}
 .welcome .preference button {padding:4px 12px;}
 .welcome .preference button:focus {outline:none;box-shadow:inset 0 0 0 2px #3788ef;}
 .welcome .welcome-title {font-size:18pt;font-weight:700;letter-spacing:-.6px;}
 .welcome .welcome-symbol {border-radius:50%;padding:16px;background:alpha(#428df3,.12);color:mix(@theme_fg_color,#1888ff,.72);}
 .welcome .live-tag,.welcome .category {font-size:9.5pt;color:alpha(@theme_fg_color,.7);}
 .welcome .live-tag {border-radius:10px;background:alpha(@theme_fg_color,.08);padding:3px 9px;}
 .welcome button {padding:7px 15px;border-radius:10px;}
 .welcome button.suggested-action {background:#1269d6;border-color:transparent;color:white;font-weight:600;text-shadow:none;}
 .welcome button.suggested-action:hover {background:#0b5bbd;}
 .welcome button.suggested-action:disabled {background:alpha(@theme_fg_color,.1);color:alpha(@theme_fg_color,.55);}
 .welcome button.suggested-action:focus {outline:none;box-shadow:inset 0 0 0 2px white,0 0 0 2px #3788ef;}
 .welcome button.installer {color:mix(@theme_fg_color,#1888ff,.48);font-weight:600;text-shadow:none;}
 .welcome button.installer:hover {background:alpha(#428df3,.12);}
 .welcome checkbutton.option {padding:10px 12px;border:1px solid alpha(@theme_fg_color,.14);border-radius:14px;background:alpha(@theme_base_color,.68);transition:background-color 120ms ease-out,border-color 120ms ease-out;}
 .welcome checkbutton.option:hover {background:alpha(#428df3,.12);}
 .welcome checkbutton.option:checked {background:alpha(#428df3,.17);border-color:#3788ef;}
 .welcome checkbutton.option:focus {outline:none;box-shadow:inset 0 0 0 2px #3788ef;}
 .welcome checkbutton.option check {margin-right:8px;}
 .fuyi.creator-strip {background:@theme_base_color;border:1px solid alpha(@theme_fg_color,.28);border-radius:12px;}
 .fuyi .creator-red image {color:#eb3c44;}
 .fuyi .flow-page entry,.fuyi .flow-page spinbutton button {padding:3px 7px;border-radius:7px;min-height:24px;}
 .fuyi .flow-page .flow-tool image {margin-right:5px;}
 .fuyi .flow-page .flow-tool {padding:4px 9px;}
 .fuyi .flow-library {background:@theme_base_color;padding:12px;border:1px solid alpha(@theme_fg_color,.12);border-radius:12px 0 0 12px;}
 .fuyi .flow-workspace {background:mix(@theme_base_color,#858fb8,.14);padding:12px;border-radius:0 12px 12px 0;}
 .fuyi .flow-card,.fuyi .flow-input {background:@theme_base_color;padding:9px 12px;border-radius:10px;border:1px solid alpha(@theme_fg_color,.17);box-shadow:0 1px 2px alpha(black,.06);}
 .fuyi .flow-card:drop(active),.fuyi .flow-drop:drop(active) {border-color:#2782ed;background:mix(@theme_base_color,#2782ed,.13);}
 .fuyi .flow-input {padding:7px 12px;}
 .fuyi .flow-drop {margin-top:10px;padding:12px;border:1px dashed alpha(@theme_fg_color,.26);border-radius:10px;color:alpha(@theme_fg_color,.72);}
 .fuyi .flow-log {background:@theme_base_color;border-radius:8px;border:1px solid alpha(@theme_fg_color,.12);font-size:9pt;}
 .fuyi .flow-detail {font-size:9.5pt;color:alpha(@theme_fg_color,.78);}
 .fuyi .flow-library .flow-detail {border-top:1px solid alpha(@theme_fg_color,.13);padding-top:8px;}
 .fuyi button.flow-icon,.fuyi button.flow-group,.fuyi button.flow-action {background:transparent;padding:4px 6px;min-height:23px;min-width:20px;box-shadow:none;border:none;border-radius:7px;text-shadow:none;}
 .fuyi button.flow-action {padding:7px;}
 .fuyi button.flow-action image {margin-right:6px;}
 .fuyi button.flow-group {padding:7px 10px;}
 .fuyi button.flow-icon:hover,.fuyi button.flow-action:hover,.fuyi button.flow-group:hover {background:alpha(#2782ed,.13);}
 .fuyi button.flow-group:checked {color:white;background:#2469db;}
 .fuyi .status-line {color:alpha(@theme_fg_color,.8);font-size:10pt;margin:3px 8px;}
 .fuyi button:focus,.fuyi switch:focus,.fuyi scale:focus {outline:2px solid #3487ef;outline-offset:-2px;}
 .fuyi button:active {box-shadow:inset 0 2px 3px alpha(black,.14);}
 .fuyi entry:focus {border-color:#3885ea;box-shadow:0 0 0 2px alpha(#3885ea,.18);}
 .fuyi.centro progressbar text {color:alpha(@theme_fg_color,.78);font-weight:500;font-size:9.5pt;margin-bottom:4px;}
 .fuyi.centro progressbar trough {background:alpha(@theme_fg_color,.11);border:0;}
 .fuyi.centro progressbar progress {background:#2782ed;border:none;}
 .fuyi.centro .grupo-ajustes {font-weight:600;font-size:11pt;margin:7px 4px 3px;}
 .fuyi.centro button.quick {
    background:alpha(@theme_base_color,.78);border:1px solid alpha(@theme_fg_color,.10);
    box-shadow:0 1px 2px alpha(black,.035);font-weight:500;text-shadow:none;
    transition:background-color 100ms ease-out,border-color 100ms ease-out;
 }
 .fuyi.centro button.quick {padding:9px 12px;}
 .fuyi.centro button.quick image {margin-right:8px;}
 .fuyi.centro button.quick.on {background:alpha(#3081ef,.17);border-color:alpha(#3081ef,.55);}
 .fuyi.centro button.quick:disabled {opacity:.65;}
 .fuyi.centro button.ajuste,.fuyi.centro button.resultado {
    background:transparent;border:1px solid transparent;box-shadow:none;text-shadow:none;
    font-weight:500;padding:5px 3px;
 }
 .fuyi.centro button.ajuste {min-width:122px;}
 .fuyi.centro button.ajuste:focus {background:alpha(#428df3,.12);border-color:#3788ef;}
 .fuyi.centro button.ajuste:hover,.fuyi.centro button.quick:hover {background:alpha(#428df3,.12);border-color:alpha(#428df3,.40);}
 .fuyi.centro button.ajuste:active,.fuyi.centro button.quick:active {background:alpha(#428df3,.24);}
 .fuyi.centro button.ajuste image {-gtk-icon-shadow:0 1px 1px alpha(black,.1);}
 .fuyi.centro button.resultado {padding:8px 12px;transition:none;border-radius:10px;}
 .fuyi.centro button.resultado:hover {background:alpha(#428df3,.12);}
 .fuyi.centro .categoria {font-size:9.5pt;font-weight:400;color:alpha(@theme_fg_color,.74);}
 .fuyi.centro button.resultado.elegido {background:#2469db;color:white;outline-color:white;}
 .fuyi.centro button.resultado.elegido label,.fuyi.centro button.resultado.elegido image {color:white;}
 window.spot {
    background:mix(@theme_bg_color,@theme_base_color,.53);color:@theme_fg_color;
    border:1px solid alpha(@theme_fg_color,.19);box-shadow:inset 0 1px alpha(white,.28);
 }
 window.spot.floating {border-radius:21px;}
 .spot entry,.spot entry:focus {
    font:500 17pt Inter;letter-spacing:-.45px;background:transparent;color:@theme_fg_color;
    box-shadow:none;border:0;border-bottom:1px solid alpha(@theme_fg_color,.11);
    border-radius:0;padding:14px 21px;min-height:34px;caret-color:#2685ff;
 }
 .spot entry image {color:alpha(@theme_fg_color,.7);-gtk-icon-shadow:none;min-width:26px;}
 .spot entry image.left {margin-right:10px;}
 .spot .results {margin:12px 22px 8px;font-size:9.5pt;color:alpha(@theme_fg_color,.72);font-weight:600;}
 .spot scrolledwindow {margin:0 9px;border:0;}
 .spot viewport {background:transparent;}
 .spot button {background:transparent;box-shadow:none;text-shadow:none;color:@theme_fg_color;border:0;border-radius:12px;padding:8px 13px;font-size:11pt;font-weight:500;transition:background-color 85ms ease-out;}
 .spot button:hover {background:alpha(@theme_fg_color,.08);}
 .spot button .kind {font-size:9.5pt;color:alpha(@theme_fg_color,.68);font-weight:400;}
 .spot button.chosen {background:#1266da;}
 .spot button.chosen label,.spot button.chosen image {color:white;}
 .spot button.chosen .kind {color:alpha(white,.9);}
 .spot button .kind.source {font-weight:600;padding:3px 8px;border-radius:7px;background:alpha(#2878ed,.1);}
 .spot button.chosen .kind.source {background:alpha(white,.17);color:white;}
 .spot button .go {opacity:0;}
 .spot button.chosen .go,.spot button:hover .go {opacity:1;}
 .spot button:active {background:#0c54b8;}
 .spot button:active label,.spot button:active image {color:white;}
 .spot .shortcuts,.spot .failure {border-top:1px solid alpha(@theme_fg_color,.1);margin-top:9px;padding:10px 21px;color:alpha(@theme_fg_color,.74);font-size:9.5pt;}
 .spot .key {font-size:9pt;font-weight:600;padding:2px 6px;background:alpha(@theme_fg_color,.06);border:1px solid alpha(@theme_fg_color,.11);border-radius:6px;}
 .spot button.clear-query {background:alpha(#428df3,.14);margin:0 12px 18px;padding:8px 16px;}
 .spot button.clear-query:hover,.spot button.clear-query:focus {background:alpha(#428df3,.3);}
 .spot .empty {padding:22px 22px 12px;color:alpha(@theme_fg_color,.76);}
 .launchpad entry {border-radius:22px;min-height:28px;padding:5px 16px;color:white;background:rgba(8,18,40,.34);border:1px solid rgba(255,255,255,.36);box-shadow:none;caret-color:white;font-size:12pt;}
 .launchpad entry image,.launchpad entry placeholder {color:rgba(255,255,255,.85);}
 .launchpad entry:focus {border-color:rgba(255,255,255,.8);}
 .launchpad label {color:white;text-shadow:0 1px 3px rgba(0,0,0,.85);font-size:11pt;font-weight:500;}
 .launchpad button {border:none;box-shadow:none;background:rgba(255,255,255,.14);color:white;border-radius:22px;font-size:18pt;padding:0;min-width:36px;min-height:36px;}
 .launchpad button:disabled {opacity:.3;}
 .launchpad button.page-dot {min-width:25px;min-height:32px;padding:0;background:radial-gradient(circle at center,rgba(255,255,255,.47) 3px,transparent 4px);}
 .launchpad button.page-dot:hover,.launchpad button.page-dot:focus {background:radial-gradient(circle at center,white 4px,transparent 5px);}
 .launchpad button.page-dot.current {background:radial-gradient(circle at center,white 5px,transparent 6px);}
 .launchpad button.launch {background:transparent;border-radius:22px;margin:3px 6px;transition:background-color 140ms ease-out;}
 .launchpad button.launch image {-gtk-icon-shadow:0 3px 6px rgba(2,10,30,.36);}
 .launchpad button:hover,.launchpad button.launch:hover,.launchpad button.launch:focus {background:rgba(255,255,255,.11);}
 .launchpad button.launch:active {background:rgba(255,255,255,.27);}
 .launchpad button:focus {outline:2px solid white;outline-offset:-2px;}
 .fuyi headerbar {border-radius:20px 20px 0 0; padding:4px 10px;}
 .fuyi entry,.fuyi button {border-radius:12px;padding:6px 10px;}
 .fuyi .heading {font-weight:600;font-size:12pt;}
 .fuyi .section {font-size:16pt;font-weight:bold;}
 .fuyi .fuyi-pill {background:alpha(@theme_fg_color,.08);padding:2px;border-radius:19px;}
 .fuyi .fuyi-pill button {border:none;padding:0;margin:0;min-width:36px;min-height:30px;box-shadow:none;background:transparent;border-radius:15px;}
 .fuyi .fuyi-pill button:hover {background:alpha(@theme_fg_color,.12);}
 .fuyi .fuyi-pill button:last-child:hover {background:#d73a46;color:white;}
 .fuyi .page-header {margin:0 134px 3px 8px;min-height:34px;}
 .fuyi .page-header entry {min-height:24px;padding:5px 10px;border-radius:10px;background:alpha(@theme_base_color,.72);border:1px solid alpha(@theme_fg_color,.14);box-shadow:inset 0 1px 2px alpha(black,.04);}
 .fuyi .page-header entry:focus {border-color:#438de3;box-shadow:0 0 0 2px alpha(#408fed,.18);}
 .fuyi.centro .page-header.compact {margin:0 6px;}
 .fuyi.centro .page-header.compact .page-heading {margin-right:130px;min-height:34px;}
 .fuyi .page-heading {font:700 16pt Inter;letter-spacing:-.5px;}
 .fuyi .frameless {background:transparent;border:0;min-height:0;padding:0;margin:0;box-shadow:none;}
 window.fuyi.store,window.fuyi.store:backdrop {background:@theme_base_color;border-radius:17px;}
 window.fuyi.store.maximized,window.fuyi.store.tiled,window.fuyi.store.fullscreen,
 window.fuyi.maximized .shopmenu,window.fuyi.tiled .shopmenu,window.fuyi.fullscreen .shopmenu,
 window.fuyi.maximized .widget-main,window.fuyi.tiled .widget-main,window.fuyi.fullscreen .widget-main,
 window.fuyi.maximized .widget-sidebar,window.fuyi.tiled .widget-sidebar,window.fuyi.fullscreen .widget-sidebar {border-radius:0;}
 .fuyi.store .shopmenu {background:mix(@theme_base_color,@theme_fg_color,.055);border-radius:17px 0 0 17px;color:@theme_fg_color;padding:23px 18px 20px;border-right:1px solid alpha(@theme_fg_color,.09);}
 .fuyi.store .shopmenu .section {margin:0 8px 2px;}
 .fuyi.store .shopmenu .groupname {margin:18px 13px 5px;}
 .fuyi.store .shopmenu entry {background:@theme_base_color;color:@theme_fg_color;padding:7px 12px;border:1px solid alpha(@theme_fg_color,.14);}
 .fuyi.store .shopmenu entry:focus {border-color:@store_accent;}
 .fuyi.store button.applink {background:transparent;border:none;box-shadow:none;text-shadow:none;padding:4px;color:@theme_fg_color;}
 .fuyi.store button.applink:hover {background:alpha(@theme_fg_color,.05);}
 .fuyi.store button.screenshot {background:alpha(@theme_fg_color,.05);padding:8px;border:1px solid alpha(@theme_fg_color,.09);box-shadow:none;}
 .fuyi.store button.screenshot:hover {border-color:@store_accent;}
 .fuyi.store .pagetitle {margin-right:130px;min-height:36px;}
 .fuyi.store .shop-heading .pagetitle {margin-right:0;}
 .fuyi.store .catalog-empty {margin:54px 12px 12px;}
 .fuyi.store .catalog-empty label.empty-state {font-weight:600;font-size:12pt;margin:0 0 6px;padding:6px 8px;color:alpha(@theme_fg_color,.8);}
 .fuyi.store .compact .pagetitle {font-size:16pt;}
 .fuyi.store .applink .appname {font-weight:600;}
 .fuyi.store .origin {font-size:9.5pt;font-weight:500;color:@store_accent_text;}
 /* El texto, el ícono y el fondo cambian juntos aunque el tema anime los botones. */
 .fuyi .shopmenu .shopnav,.fuyi .shopmenu .shopnav label,.fuyi .shopmenu .shopnav image {transition:none;}
 .fuyi .shopmenu .shopnav {background:transparent;color:@theme_fg_color;box-shadow:none;border:none;text-shadow:none;border-radius:9px;padding:7px 13px;}
 .fuyi .shopmenu .shopnav:hover {background:alpha(@theme_fg_color,.085);}
 .fuyi .shopmenu .shopnav:checked {background:@store_accent;color:white;}
 .fuyi .shopmenu .shopnav:checked:focus {outline:2px solid white;outline-offset:-4px;}
 .fuyi .shopmenu .shopnav label,.fuyi .shopmenu .shopnav image {color:@theme_fg_color;-gtk-icon-shadow:none;}
 .fuyi .shopmenu .shopnav:checked label,.fuyi .shopmenu .shopnav:checked image {color:white;}
 .fuyi button.browse {background:transparent;box-shadow:none;border:none;color:@store_accent_text;padding:4px 8px;text-shadow:none;}
 .fuyi button.browse:hover {color:white;background:@store_accent;}
 .fuyi.store .categorygrid flowboxchild {padding:0;background:transparent;}
 .fuyi.store button.categorycard {border:none;box-shadow:none;border-radius:14px;padding:12px 16px;text-shadow:none;outline-offset:-4px;}
 .fuyi.store button.categorycard:focus {outline:2px solid white;}
 .fuyi.store button.categorycard label {color:white;}
 .fuyi.store .categoryname {font-size:12pt;font-weight:700;}
 .fuyi.store .categorycount {font-size:10pt;opacity:.89;}
 .fuyi.store button.categorycard image {color:white;opacity:.78;-gtk-icon-shadow:none;}
 .fuyi.store button.categoryback {border:0;box-shadow:none;background:alpha(@theme_fg_color,.07);color:@theme_fg_color;font-size:17pt;min-width:34px;padding:0;border-radius:50%;}
 .fuyi.store button.categoryback:hover {background:alpha(@theme_fg_color,.14);}
 .fuyi .cover label {color:white;text-shadow:0 1px 3px rgba(0,0,0,.45);}
 .fuyi .tagline {font-size:11pt;font-weight:500;}
 .fuyi .covername {font-size:19pt;font-weight:700;}
 .fuyi .pagetitle {font-size:22pt;font-weight:700;}
 .fuyi .appname {font-size:11pt;font-weight:600;}
 .fuyi .caption {color:alpha(@theme_fg_color,.71);font-size:10pt;}
 .fuyi .groupname {font-size:9pt;color:alpha(@theme_fg_color,.64);font-weight:600;margin:14px 10px 3px;}
 .fuyi .pages button {background:transparent;min-width:22px;min-height:22px;padding:0;border:none;box-shadow:none;font-size:15pt;color:@theme_fg_color;}
 .fuyi .pages button:hover {background:alpha(@theme_fg_color,.08);}
 .fuyi.store .pages button.featured-dot {min-width:22px;min-height:26px;background:radial-gradient(circle at center,alpha(@theme_fg_color,.34) 3px,transparent 4px);}
 .fuyi.store .pages button.featured-dot:hover {background:radial-gradient(circle at center,@store_accent_text 4px,transparent 5px);}
 .fuyi.store .pages button.featured-dot:checked {background:radial-gradient(circle at center,@store_accent 5px,transparent 6px);}
 .fuyi.store .pages button:focus,.fuyi.store .applink:focus,.fuyi.store .screenshot:focus {outline:2px solid #3788ef;outline-offset:-2px;}
 .fuyi.store button.cover:focus {outline:2px solid white;outline-offset:-5px;}
 .fuyi.store button.cover:hover label {text-shadow:0 1px 4px alpha(black,.8);}
 .fuyi button.getapp {border:none;background:alpha(@store_accent,.12);color:@store_accent_text;font-weight:bold;border-radius:18px;min-width:64px;min-height:24px;padding:4px 14px;box-shadow:none;text-shadow:none;}
 .fuyi button.getapp:hover {color:white;background:@store_accent;}
 .fuyi button.getapp:active {color:white;background:#0052ae;}
 .fuyi button.getapp:disabled {background:alpha(@theme_fg_color,.08);color:alpha(@theme_fg_color,.58);}
 .fuyi .shopmenu entry {min-height:24px;box-shadow:none;background:@theme_base_color;color:@theme_fg_color;border:1px solid alpha(@theme_fg_color,.14);}
 .fuyi .product {border-bottom:1px solid alpha(@theme_fg_color,.1);padding:6px;}
 .fuyi progressbar trough,.fuyi progressbar progress {border-radius:8px;min-height:6px;}
 .fuyi button:hover {background-color:alpha(@theme_selected_bg_color,.16);}
 .fuyi.iconoteca {font-family:Inter;background:@theme_bg_color;}
 .fuyi .titulo-iconos {font-size:20pt;font-weight:700;}
 .fuyi .grilla-iconos flowboxchild,.fuyi .paletas flowboxchild {padding:0;}
 .fuyi .paletas button.estilo {background:alpha(@theme_base_color,.56);border:1px solid alpha(@theme_fg_color,.13);padding:9px 6px;box-shadow:none;font:500 9pt Inter;text-shadow:none;}
 .fuyi .paletas button.estilo:hover {background:alpha(@theme_base_color,.85);}
 .fuyi .paletas button.estilo:checked {background:alpha(#2283ff,.13);border-color:#2885ff;box-shadow:inset 0 0 0 1px #2885ff;}
 .fuyi .paletas button.estilo:focus {outline:1px solid alpha(@theme_fg_color,.56);outline-offset:-5px;}
 .fuyi.iconoteca button.tono {min-width:28px;min-height:28px;padding:0;border-radius:50%;border:1px solid alpha(black,.16);box-shadow:inset 0 1px alpha(white,.34);text-shadow:none;}
 .fuyi.iconoteca button.tono label {opacity:0;color:white;font-weight:bold;font-size:12pt;text-shadow:0 1px 2px alpha(black,.7);}
 .fuyi.iconoteca button.tono:checked label {opacity:1;}
 .fuyi.iconoteca button.tono:checked {box-shadow:0 0 0 2px @theme_base_color,0 0 0 3px alpha(@theme_fg_color,.55);}
 .fuyi.iconoteca button.tono:hover,.fuyi.iconoteca button.tono:focus {outline:none;box-shadow:0 0 0 1px @theme_base_color,0 0 0 3px @theme_fg_color;}
 .fuyi .paletas image {-gtk-icon-shadow:0 1px 2px alpha(black,.14);}
 .fuyi button.celda-icono {background:alpha(@theme_base_color,.42);border:1px solid alpha(@theme_fg_color,.08);border-radius:13px;box-shadow:none;padding:10px 8px 14px;}
 .fuyi button.celda-icono:hover {background:alpha(#2885ff,.09);}
 .fuyi button.celda-icono:focus {outline:2px solid #2283ff;outline-offset:-3px;background:alpha(#2283ff,.14);}
 .fuyi .celda-icono image, .fuyi .comparacion image {-gtk-icon-shadow:0 3px 4px rgba(12,26,51,.18);}
 .fuyi .marca-icono {font-size:8pt;font-weight:600;background:#1369d5;color:white;border-radius:10px;padding:2px 7px;}
 .fuyi .comparacion {background:alpha(@theme_base_color,.55);border-radius:18px;border:1px solid alpha(@theme_fg_color,.08);}
 .fuyi button.modal-primary:disabled {background:alpha(@theme_fg_color,.10);color:alpha(@theme_fg_color,.48);border-color:transparent;}
 /* Modales FuyiOS */
 window.fuyi.fuyi-modal, window.fuyi.fuyi-modal:backdrop {background:transparent;}
 window.fuyi.fuyi-modal headerbar, window.fuyi.fuyi-modal .titlebar {background:transparent;box-shadow:none;border:none;}
 .fuyi .modal-title {font-size:16pt;font-weight:700;color:@theme_fg_color;}
 .fuyi .modal-subtitle {font-size:10pt;color:alpha(@theme_fg_color,.72);margin-top:2px;}
 .fuyi .modal-body {font-size:11pt;}
 .fuyi .modal-footer {padding-top:12px;border-top:1px solid alpha(@theme_fg_color,.12);}
 .fuyi button.modal-secondary:focus {outline:2px solid #498ce6;outline-offset:2px;}
 .fuyi button.modal-primary.destructive-action {background:#b72334;border-color:#a31b2c;}
 .fuyi button.modal-primary.destructive-action:hover {background:#97192a;}
 .fuyi .flow-choice {border:1px solid alpha(@theme_fg_color,.13);border-radius:12px;background:alpha(@theme_base_color,.52);box-shadow:none;}
 .fuyi .flow-choice:hover {background:alpha(#2682ef,.13);}
 .fuyi .flow-choice:checked {border-color:#2472d6;background:alpha(#2682ef,.18);}
 .fuyi .flow-choice:focus {outline:2px solid #3789ed;outline-offset:-3px;}
 .fuyi .modal-hint {font-size:10pt;color:alpha(@theme_fg_color,.68);margin-top:6px;}
 .fuyi .modal-footer button {min-height:30px;min-width:96px;padding:5px 16px;border-radius:10px;}
 .fuyi button.modal-primary {background:#2469db;color:white;border:1px solid #1a5bc6;box-shadow:none;text-shadow:none;font-weight:600;}
 .fuyi button.modal-primary:hover {background:#1d5fcc;}
 .fuyi button.modal-primary:focus {outline:2px solid alpha(#2469db,.45);outline-offset:2px;}
 .fuyi button.modal-secondary {background:alpha(@theme_fg_color,.07);color:@theme_fg_color;border:1px solid alpha(@theme_fg_color,.10);box-shadow:none;}
 .fuyi button.modal-secondary:hover {background:alpha(@theme_fg_color,.12);}
 .fuyi .segmented {background:alpha(@theme_fg_color,.08);border-radius:10px;padding:3px;}
 .fuyi .segmented button {background:transparent;border:none;box-shadow:none;border-radius:8px;padding:6px 18px;min-height:28px;color:alpha(@theme_fg_color,.78);font-weight:600;}
 .fuyi .segmented button:checked,.fuyi .segmented button:hover {background:@theme_base_color;color:@theme_fg_color;box-shadow:0 1px 3px rgba(0,0,0,.12);}
 .fuyi .settings-card {background:alpha(@theme_base_color,.38);border:1px solid alpha(@theme_fg_color,.09);border-radius:14px;padding:14px 16px;}
 .fuyi .settings-title {font-size:10pt;font-weight:700;color:@theme_fg_color;margin-bottom:2px;}
 .fuyi .field-label {font-size:9pt;font-weight:600;color:alpha(@theme_fg_color,.72);margin-top:4px;}
 window.fuyi.gallery, window.fuyi.gallery:backdrop {background:transparent;font-family:Inter;color:@theme_fg_color;}
 .gallery .widget-main {background:alpha(mix(@theme_base_color,#7b92bb,.08),.52);border-radius:0 17px 17px 0;}
 .gallery .widget-sidebar {padding:14px 12px;background:alpha(mix(@theme_base_color,#7588ae,.46),.32);border-radius:17px 0 0 17px;border-right:1px solid alpha(@theme_fg_color,.1);}
 .gallery .widget-search {min-height:24px;padding:5px 10px;background:alpha(@theme_base_color,.74);border-radius:10px;border:1px solid alpha(@theme_fg_color,.12);box-shadow:none;margin-bottom:4px;}
 .gallery .widget-search:focus {border-color:#408fed;box-shadow:0 0 0 2px alpha(#408fed,.18);}
 .gallery button.widget-link {padding:6px 10px;min-height:23px;background:transparent;border-radius:8px;border:0;box-shadow:none;font-size:10pt;font-weight:500;text-shadow:none;}
 .gallery button.widget-link label {color:@theme_fg_color;}
 .gallery button.widget-link image {color:mix(#087aff,@theme_fg_color,.14);-gtk-icon-shadow:none;}
 .gallery button.widget-link:hover {background:alpha(@theme_fg_color,.06);}
 .gallery button.widget-link:checked {background:linear-gradient(#2985f6,#0865d9);box-shadow:0 1px 2px alpha(#174c99,.15);}
 .gallery button.widget-link:checked label, .gallery button.widget-link:checked image {color:white;}
 .gallery button:focus {outline:2px solid #449aff;outline-offset:-2px;}
 .gallery button.widget-link:checked:focus {outline:1px solid white;outline-offset:-3px;}
 .gallery .widget-header {margin:12px 148px 12px 22px;}
 .gallery .widget-title {font-size:16pt;font-weight:700;letter-spacing:-.5px;}
 .gallery .segmented {padding:2px;border-radius:10px;}
 .gallery .segmented button {padding:4px 13px;min-height:22px;font-size:9.5pt;}
 .gallery .segmented button:hover {background:alpha(@theme_fg_color,.05);box-shadow:none;}
 .gallery .segmented button:checked {background:@theme_base_color;color:@theme_fg_color;box-shadow:0 1px 3px rgba(0,0,0,.19);}
 .gallery .widget-grid {padding:0 12px 12px;}
 .gallery .widget-grid flowboxchild {background:transparent;padding:0;}
 .gallery button.widget-card {background:transparent;border:1px solid transparent;border-radius:17px;padding:6px 7px 10px;box-shadow:none;text-shadow:none;transition:background-color 120ms ease-out;}
 .gallery button.widget-card:hover {background:alpha(@theme_fg_color,.055);}
 .gallery button.widget-card:focus {background:alpha(#2985f6,.085);}
 .gallery .widget-name {font-size:10pt;font-weight:600;color:@theme_fg_color;}
 .gallery button.widget-action {margin:0;min-width:24px;min-height:24px;padding:0;background:#126fed;color:white;border:2px solid @theme_base_color;border-radius:50%;box-shadow:0 1px 4px rgba(20,35,55,.16);}
 .gallery button.widget-action image {color:white;-gtk-icon-shadow:none;}
 .gallery button.widget-action:hover {background:#0053c9;}
 .gallery button.widget-action.installed {background:#128454;}
 .gallery button.widget-action.installed:hover, .gallery button.widget-action.installed:focus {background:#cb3644;}
 .gallery button.widget-action:focus {outline:2px solid #449aff;outline-offset:1px;}
 .gallery .widget-footer {padding:12px 22px;border-top:1px solid alpha(@theme_fg_color,.10);}
 .gallery .widget-footer .modal-primary {min-width:58px;min-height:22px;padding:5px 14px;border-radius:9px;}
 .gallery .widget-footer .browse {padding:4px 8px;}
 .fuyi .empty-state {color:alpha(@theme_fg_color,.62);padding:28px 10px;}
 .fuyi .picker-button {min-height:34px;padding:6px 14px;}
 .fuyi .modal-chooser {background:transparent;}
 .fuyi .modal-chooser .view, .fuyi .modal-chooser placessidebar {background:transparent;}
 .fuyi button.engine-row {background:alpha(@theme_base_color,.38);border:1px solid alpha(@theme_fg_color,.10);border-radius:12px;padding:10px 14px;box-shadow:none;}
 .fuyi button.engine-row:hover {background:alpha(@theme_base_color,.58);border-color:alpha(#2469db,.35);}
 .fuyi button.engine-row.selected {border-color:#2469db;background:alpha(#2469db,.10);}
 .fuyi .engine-check {color:#2469db;font-weight:700;}
 .fuyi .result-card {background:alpha(@theme_base_color,.42);border:1px solid alpha(@theme_fg_color,.10);border-radius:14px;padding:14px 16px;margin-top:6px;}
 .fuyi .result-label {font-size:9pt;color:alpha(@theme_fg_color,.65);font-weight:600;}
 .fuyi .result-value {font-size:24pt;font-weight:700;color:@theme_fg_color;}
 .fuyi .screenshot-preview {margin:4px;}
 /* Paneles dentro de widgets */
 .widget-panel {background:transparent;}
 .widget-panel .panel-title {font-size:13pt;font-weight:700;color:@theme_fg_color;}
 .widget-panel .panel-subtitle,.widget-panel .panel-status,.widget-panel .panel-message {font-size:9pt;color:alpha(@theme_fg_color,.72);}
 .widget-panel .panel-close {background:alpha(@theme_fg_color,.08);border:none;box-shadow:none;border-radius:12px;min-width:28px;min-height:28px;padding:0;}
 .widget-panel .panel-close:hover {background:alpha(@theme_fg_color,.14);}
 .widget-panel .panel-icon {min-width:30px;min-height:30px;padding:0;border-radius:10px;}
 .widget-panel button.panel-primary {background:#2469db;color:white;border:1px solid #1a5bc6;box-shadow:none;text-shadow:none;font-weight:600;min-height:32px;border-radius:10px;}
 .widget-panel button.panel-primary:hover {background:#1d5fcc;}
 .widget-panel button.panel-secondary {background:alpha(@theme_fg_color,.08);color:@theme_fg_color;border:1px solid alpha(@theme_fg_color,.10);box-shadow:none;min-height:32px;border-radius:10px;}
 .widget-panel button.panel-secondary:hover {background:alpha(@theme_fg_color,.13);}
 .widget-panel .panel-scroll {background:alpha(@theme_base_color,.35);border:1px solid alpha(@theme_fg_color,.10);border-radius:12px;}
 .widget-panel textview.panel-text, .widget-panel textview.panel-text text {background:transparent;color:@theme_fg_color;}
 )",
                                -1, nullptr);
gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 600);
g_object_unref(css);
}

#include "musica.hpp"
int main(int argc, char **argv) {
    string cmd = take(g_path_get_basename(argv[0]));
    if (cmd == "fuyi-aplicaciones" || cmd == "fuyi-buscar" || cmd == "fuyi-iconos" ||
        cmd == "fuyi-bienvenida" || cmd == "fuyi-tienda") {
        // Incluir las apps exportadas por Flatpak en la misma sesión en que se instalaron.
        auto current = g_getenv("XDG_DATA_DIRS");
        string paths = string(g_get_user_data_dir()) + "/flatpak/exports/share:/var/lib/flatpak/exports/share:" +
                       (current && *current ? current : "/usr/local/share:/usr/share");
        g_setenv("XDG_DATA_DIRS", paths.c_str(), true);
    }
    gtk_init(&argc, &argv);
    Strings args(argv + 1, argv + argc);
    conf = string(g_get_user_config_dir()) + "/fuyi/";
    g_mkdir_with_parents(conf.c_str(), 0700);
    smoke = getenv("FUYI_SMOKE");
    if ((smoke || getenv("FUYI_DEMO")) && getenv("FUYI_DATA"))
        base = getenv("FUYI_DATA");
    if (cmd == "fuyi-tienda" && (args == Strings{"--web"} || args == Strings{"--texto"} ||
                                  (args.size()==2 && args[0]=="--web"))) {
        bool web = args[0] == "--web";
        auto app = g_app_info_get_default_for_type(web ? "x-scheme-handler/https" : "text/plain", false);
        if (app && !g_strcmp0(g_app_info_get_id(app),"xfce4-web-browser.desktop"))
            g_clear_object(&app);
        if (args.size()==2) {
            GList uri{args[1].data(),nullptr,nullptr};
            if (!app || !g_app_info_launch_uris(app,&uri,nullptr,nullptr)) {
                auto fallback = g_subprocess_new(G_SUBPROCESS_FLAGS_NONE,nullptr,"/usr/bin/firefox-esr","--",args[1].c_str(),nullptr);
                g_clear_object(&fallback);
            }
        } else if (!app || !g_app_info_launch(app,nullptr,nullptr,nullptr))
            start(web ? "firefox-esr" : "mousepad");
        g_clear_object(&app);
        return 0;
    }
    if (smoke) {
        g_timeout_add(
            550,
            [](gpointer) -> gboolean {
                if (gtk_main_level())
                    gtk_main_quit();
                return false;
            },
            nullptr);
    }
    install_css();
    if (cmd == "fuyi-musica") return musica::run(argc, argv);
    if (cmd == "fuyi-aplicaciones" && args == Strings{"--inicio"}) return inicio::run(argv);
    if (cmd == "fuyi-aplicaciones")
        return lanzador::run(argc, argv);
    if (cmd == "fuyi-buscar") return buscar::run(argc,argv);
    if (cmd == "fuyi-widgets") {
        widgets(args);
        return 0;
    }
    if (cmd == "fuyi") {
        if (args == Strings{"--agenda"}) {
            creator::Calendar calendar;
            if (!calendar.load() || !calendar.active()) return 0;
        }
        static Creator home;
        auto app = gtk_application_new(smoke ? nullptr : "com.arcynox.fuyios.creator",
                                       G_APPLICATION_HANDLES_COMMAND_LINE);
        g_signal_connect(app, "command-line",
                         G_CALLBACK(+[](GtkApplication *a, GApplicationCommandLine *l, gpointer) -> int {
                             g_auto(GStrv) args = g_application_command_line_get_arguments(l, nullptr);
                             if (!win) {
                                 home.show();
                                 gtk_application_add_window(a, GTK_WINDOW(win));
                                 gtk_widget_show_all(gtk_bin_get_child(GTK_BIN(win)));
                             }
                             if (g_strv_contains(args, "--agenda") || home.editor.recorder.panel ||
                                 home.editor.runner.hidden) return 0;
                             gtk_widget_show(win);
                             gtk_window_present(GTK_WINDOW(win));
                             if (g_strv_contains(args, "--elegir")) {
                                 gtk_notebook_set_current_page(GTK_NOTEBOOK(home.editor.tabs), 1);
                                 home.choose();
                             } else if (g_strv_length(args) == 3 && !strcmp(args[1], "--nueva-accion"))
                                 home.editor.create(args[2]);
                             return 0;
                         }),
                         nullptr);
        if (smoke)
            g_timeout_add(
                420,
                [](gpointer p) -> gboolean {
                    g_application_quit(G_APPLICATION(p));
                    return false;
                },
                app);
        return g_application_run(G_APPLICATION(app), argc, argv);
    }
    if (cmd == "fuyi-bienvenida" && args == Strings{"--ayuda"}) {
        ayuda::mostrar(installedSystem());
    } else if (cmd == "fuyi-bienvenida") {
        static bienvenida::Welcome welcome;
        welcome.show(args==Strings{"--instalar"}, args==Strings{"--retomar"});
        on(win,"destroy",[] { if (!welcome.pending && usable()) g_file_set_contents((conf+"bienvenida").c_str(),"1",1,nullptr); });
    } else if (cmd == "fuyi-iconos") {
        static iconos::Galeria galeria;
        galeria.abrir();
    } else if (cmd == "fuyi-control")
        control(args);
    else if (cmd == "fuyi-novedades")
        news();
    else if (cmd == "fuyi-fondos")
        gallery();
    else if (cmd == "fuyi-drivers") {
        static drivers::Center center;
        center.open(usable());
    }
    else if (cmd == "fuyi-actualizaciones")
        updates();
    else if (cmd == "fuyi-tienda")
        store(args);
    else if (cmd == "fuyi-acciones" && args.size() >= 2 &&
             (args[0] == "programado" || (args[0] == "ejecutar" && args.size() >= 3))) {
        static creator::Runner runner;
        runner.contextual(args[1], Strings(args.begin() + 2, args.end()), args[0]=="programado");
        if (runner.hidden) { gtk_widget_show_all(gtk_bin_get_child(GTK_BIN(win))); gtk_main(); return 0; }
    }
    else if (cmd == "fuyi-acciones" && args.size() == 2 && args[0] == "vista")
        acciones::preview(args[1]);
    else if (cmd == "fuyi-acciones" && args.size() == 2 && args[0] == "reducir")
        acciones::show(true, {args[1]}, true);
    else if (cmd == "fuyi-acciones" && args.size() >= 2 &&
             (args[0] == "comprimir" || args[0] == "convertir"))
        acciones::show(args.front() == "convertir", Strings(args.begin() + 1, args.end()));
    else
        return 64;
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
