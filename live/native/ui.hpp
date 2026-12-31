#pragma once
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include "glass.h"
#include <iostream>
#include <json-c/json.h>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <sys/statvfs.h>
#include <vector>

using namespace std;
using W = GtkWidget *;
using J = json_object *;
using Fn = function<void()>;
using Strings = vector<string>;
namespace fs = std::filesystem;
inline string base = "/usr/local/share/fuyi/", conf;
inline W win, body, status;
inline bool busy = false, smoke = false;
inline string take(char *s) {
    string t = s ? s : "";
    g_free(s);
    return t;
}
inline string readfile(string p) {
    ifstream f(p);
    return string(istreambuf_iterator<char>(f), {});
}
inline Strings split(string s, char sep = '\n') {
    Strings a;
    istringstream in(s);
    while (getline(in, s, sep))
        a.push_back(s);
    return a;
}
inline string trim(string s) {
    if (!s.empty())
        g_strstrip(s.data());
    return s.c_str();
}
inline string norm(string s) {
    auto u = take(g_utf8_casefold(s.c_str(), -1));
    auto n = take(g_utf8_normalize(u.c_str(), -1, G_NORMALIZE_NFD));
    string out;
    for (auto p = n.c_str(); *p; p = g_utf8_next_char(p))
        if (!g_unichar_combining_class(g_utf8_get_char(p)))
            out.append(p, g_utf8_next_char(p) - p);
    return out;
}
// Normalizar cada consulta una vez y comparar con el índice de cada app.
inline Strings searchTerms(const string &query) {
    istringstream words(norm(query));
    Strings terms;
    for (string word; words >> word;)
        terms.push_back(word);
    return terms;
}
inline bool containsTerms(const string &index, const Strings &terms) {
    return all_of(terms.begin(), terms.end(), [&](const string &term) {
        return index.find(term) != string::npos;
    });
}
// Los nombres de las apps tienen prioridad sobre las menciones en otra ficha.
inline string appPhrase(const Strings &terms) {
    string phrase;
    for (const auto &word : terms) {
        if (!phrase.empty()) phrase += ' ';
        phrase += word;
    }
    return phrase;
}
inline int appRank(const string &name, const string &phrase, const Strings &terms) {
    if (name == phrase) return 0;
    if (name.rfind(phrase, 0) == 0) return 1;
    if (name.find(" " + phrase) != string::npos) return 2;
    return containsTerms(name, terms) ? 3 : 4;
}
inline J obj(string path) {
    J j = json_object_from_file(path.c_str());
    if (json_object_is_type(j, json_type_object))
        return j;
    json_object_put(j);
    return json_object_new_object();
}
inline J get(J o, string k) { return json_object_object_get(o, k.c_str()); }
inline string str(J o) {
    auto t = json_object_get_string(o);
    return t ? t : "";
}
inline void put(J o, string k, J v) { json_object_object_add(o, k.c_str(), v); }
inline bool save(J j, string file) {
    return g_file_set_contents(file.c_str(), json_object_to_json_string_ext(j, JSON_C_TO_STRING_PRETTY),
                               -1, nullptr);
}
inline void on(W w, const char *signal, Fn f) {
    g_signal_connect_data(
        w, signal, G_CALLBACK(+[](W, gpointer p) {
            Fn copy = *static_cast<Fn *>(p);
            copy();
        }),
        new Fn(f), [](gpointer p, GClosure *) { delete static_cast<Fn *>(p); }, GConnectFlags(0));
}
inline guint every(int seconds, function<bool()> f) {
    using F = function<bool()>;
    return g_timeout_add_seconds_full(
        G_PRIORITY_DEFAULT, seconds, [](gpointer p) -> gboolean { return (*static_cast<F *>(p))(); },
        new F(f), [](gpointer p) { delete static_cast<F *>(p); });
}
inline W box(bool vertical = true, int gap = 9, int margin = 0) {
    W w = gtk_box_new(vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL, gap);
    gtk_container_set_border_width(GTK_CONTAINER(w), margin);
    return w;
}
inline W add(W b, W w, bool expand = false) {
    gtk_box_pack_start(GTK_BOX(b), w, expand, expand, 0);
    return w;
}
inline void clear(W b) {
    gtk_container_foreach(GTK_CONTAINER(b), [](W w, gpointer) { gtk_widget_destroy(w); }, nullptr);
}
inline void text(W l, string s) { gtk_label_set_text(GTK_LABEL(l), s.c_str()); }
inline void style(W w, const char *s) {
    gtk_style_context_add_class(gtk_widget_get_style_context(w), s);
}
inline W label(string s, bool title = false) {
    auto l = gtk_label_new(s.c_str());
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), true);
    gtk_label_set_line_wrap_mode(GTK_LABEL(l), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(l), 65);
    if (title)
        style(l, "heading");
    return l;
}
inline W button(string name, Fn cb) {
    W b = gtk_button_new_with_label(name.c_str());
    on(b, "clicked", cb);
    return b;
}
inline W entry(string hint, bool search = false) {
    W w = search ? gtk_search_entry_new() : gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(w), hint.c_str());
    atk_object_set_name(gtk_widget_get_accessible(w), hint.c_str());
    return w;
}
inline string value(W e) { return gtk_entry_get_text(GTK_ENTRY(e)); }
inline W check(string name, bool v = false) {
    W w = gtk_check_button_new_with_label(name.c_str());
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w), v);
    return w;
}
inline bool active(W w) { return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)); }
inline W combo(Strings items, int idx = 0) {
    W c = gtk_combo_box_text_new();
    for (auto &s : items)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c), s.c_str());
    gtk_combo_box_set_active(GTK_COMBO_BOX(c), idx);
    return c;
}
inline string selected(W w) { return take(gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(w))); }
inline W scroll(W child) {
    W w = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(w), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(w), child);
    return w;
}
// La navegación queda fija mientras se desplaza el contenido.
inline W navigation(W row, int width) {
    auto list = box(true, 3, 8);
    auto sidebar = add(row, scroll(list));
    style(sidebar, "navigation");
    gtk_widget_set_size_request(sidebar, width, -1);
    return list;
}
// Con el indicador de radio oculto, GTK mueve el foco sin cambiar de página.
// Las flechas recorren las opciones en el orden visible, saltando los títulos.
inline gboolean choiceKey(W current, GdkEventKey *e, gpointer) {
    if ((e->state & gtk_accelerator_get_default_mod_mask()) ||
        (e->keyval != GDK_KEY_Up && e->keyval != GDK_KEY_Down))
        return FALSE;
    auto children = gtk_container_get_children(GTK_CONTAINER(gtk_widget_get_parent(current)));
    auto item = g_list_find(children, current);
    while (item) {
        item = e->keyval == GDK_KEY_Up ? item->prev : item->next;
        if (!item) break;
        auto next = GTK_WIDGET(item->data);
        if (!GTK_IS_RADIO_BUTTON(next) || !gtk_widget_get_visible(next) || !gtk_widget_is_sensitive(next))
            continue;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(next), true);
        gtk_widget_grab_focus(next);
        break;
    }
    g_list_free(children);
    return TRUE;
}
inline W choice(W list, W group, string name, Fn select) {
    auto w = add(list, gtk_radio_button_new_with_label_from_widget(
                           group ? GTK_RADIO_BUTTON(group) : nullptr, name.c_str()));
    gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(w), false);
    g_signal_connect(w, "key-press-event", G_CALLBACK(choiceKey), nullptr);
    gtk_label_set_xalign(GTK_LABEL(gtk_bin_get_child(GTK_BIN(w))), 0);
    on(w, "toggled", [w, select] {
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)))
            select();
    });
    return w;
}

#include "ventanas.hpp"

inline W dialog(string name, string action, string subtitle = "", bool cancel = true) {
    auto d = gtk_dialog_new();
    gtk_window_set_title(GTK_WINDOW(d), name.c_str());
    gtk_window_set_modal(GTK_WINDOW(d), true);
    if (win) {
        gtk_window_set_transient_for(GTK_WINDOW(d), GTK_WINDOW(win));
        gtk_window_set_position(GTK_WINDOW(d), GTK_WIN_POS_CENTER_ON_PARENT);
    } else
        gtk_window_set_position(GTK_WINDOW(d), GTK_WIN_POS_CENTER);
    style(d, "fuyi");
    style(d, "fuyi-modal");
    setup_glass(d);
    if (auto area = gtk_dialog_get_action_area(GTK_DIALOG(d))) {
        gtk_widget_set_no_show_all(area, true);
        gtk_widget_hide(area);
    }
    auto content = gtk_dialog_get_content_area(GTK_DIALOG(d));
    style(content, "modal-content");
    gtk_container_set_border_width(GTK_CONTAINER(content), 0);
    gtk_box_set_spacing(GTK_BOX(content), 0);
    // La ventana se mueve desde el encabezado, sin una barra de título aparte.
    W titlebar = box(false, 0);
    style(titlebar, "frameless");
    gtk_window_set_titlebar(GTK_WINDOW(d), titlebar);
    W overlay = gtk_overlay_new();
    style(overlay, "modal-shell");
    gtk_box_pack_start(GTK_BOX(content), overlay, true, true, 0);
    W root = box(true, 0);
    gtk_container_add(GTK_CONTAINER(overlay), root);

    W header = box(false, 16);
    gtk_widget_set_margin_start(header, 26);
    gtk_widget_set_margin_end(header, 22);
    gtk_widget_set_margin_top(header, 20);
    gtk_widget_set_margin_bottom(header, 12);
    W titles = box(true, 2);
    auto heading = add(titles, label(name));
    style(heading, "modal-title");
    gtk_label_set_line_wrap(GTK_LABEL(heading), false);
    gtk_label_set_ellipsize(GTK_LABEL(heading), PANGO_ELLIPSIZE_END);
    if (!subtitle.empty()) {
        auto sub = add(titles, label(subtitle));
        style(sub, "modal-subtitle");
    }
    add(header, titles, true);
    W pill = fuyi_controls(d);
    gtk_widget_set_valign(pill, GTK_ALIGN_START);
    add(header, pill);
    add(root, header);

    W bodybox = box(true, 10);
    style(bodybox, "modal-body");
    gtk_widget_set_margin_start(bodybox, 26);
    gtk_widget_set_margin_end(bodybox, 26);
    add(root, bodybox, true);

    W footer = box(false, 10);
    style(footer, "modal-footer");
    gtk_widget_set_margin_start(footer, 26);
    gtk_widget_set_margin_end(footer, 26);
    gtk_widget_set_margin_top(footer, 14);
    gtk_widget_set_margin_bottom(footer, 20);
    gtk_widget_set_halign(footer, GTK_ALIGN_END);
    if (cancel) {
        W c = button("Cancelar", [d] { gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_CANCEL); });
        g_object_set_data(G_OBJECT(d),"modal-cancel",c);
        style(c, "modal-secondary");
        add(footer, c);
    }
    W ok = button(action, [d] { gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_OK); });
    style(ok, "modal-primary");
    gtk_widget_set_can_default(ok, true);
    add(footer, ok);
    add(root, footer);
    gtk_window_set_default(GTK_WINDOW(d), ok);

    g_object_set_data(G_OBJECT(d), "modal-body", bodybox);
    g_object_set_data(G_OBJECT(d), "modal-action", ok);
    g_object_set_data(G_OBJECT(d), "modal-title", heading);
    ventanas::header(d, header);
    return d;
}
inline W modal_body(W d) { return GTK_WIDGET(g_object_get_data(G_OBJECT(d), "modal-body")); }
inline W modal_action(W d) { return GTK_WIDGET(g_object_get_data(G_OBJECT(d), "modal-action")); }
inline void modal_sensitive(W d, bool sensitive) {
    if (auto action = modal_action(d))
        gtk_widget_set_sensitive(action, sensitive);
}
inline bool accept(W d) {
    gtk_widget_show_all(d);
    return gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK;
}
inline void destructive_dialog(W d) {
    style(modal_action(d),"destructive-action");
    auto cancel = GTK_WIDGET(g_object_get_data(G_OBJECT(d),"modal-cancel"));
    gtk_widget_set_can_default(cancel, TRUE);
    gtk_window_set_default(GTK_WINDOW(d),cancel);
    gtk_window_set_focus(GTK_WINDOW(d),cancel);
}
inline bool confirm(string question, string action, bool destructive=false) {
    auto d = dialog(action, action);
    gtk_window_set_resizable(GTK_WINDOW(d),false);
    auto row=add(modal_body(d),box(false,14));
    auto icon=add(row,gtk_image_new_from_icon_name(destructive ? "dialog-warning-symbolic" :
        "dialog-question-symbolic",GTK_ICON_SIZE_DND));
    gtk_widget_set_valign(icon,GTK_ALIGN_START);
    auto message=add(row,label(question),true);
    gtk_label_set_max_width_chars(GTK_LABEL(message),46);
    if (destructive) destructive_dialog(d);
    bool yes = accept(d);
    gtk_widget_destroy(d);
    return yes;
}
inline void start(string command) {
    GError *err = nullptr;
    if (!g_spawn_command_line_async(command.c_str(), &err)) {
        if (status)
            text(status, err->message);
        g_error_free(err);
    }
}
using Done = function<void(int, string)>;
inline void run(Strings args, Done done) {
    vector<const char *> argv;
    for (auto &a : args)
        argv.push_back(a.c_str());
    argv.push_back(nullptr);
    GSubprocess *proc = g_subprocess_newv(
        argv.data(),
        GSubprocessFlags(G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE), nullptr);
    if (!proc) {
        done(-1, "");
        return;
    }
    g_subprocess_communicate_utf8_async(
        proc, nullptr, nullptr,
        [](GObject *p, GAsyncResult *r, gpointer data) {
            unique_ptr<Done> cb(static_cast<Done *>(data));
            auto proc = G_SUBPROCESS(p);
            char *out = nullptr;
            bool ok = g_subprocess_communicate_utf8_finish(proc, r, &out, nullptr, nullptr);
            (*cb)(ok &&g_subprocess_get_if_exited(proc) ? g_subprocess_get_exit_status(proc) : -1,
                  take(out));
        },
        new Done(done));
    g_object_unref(proc);
}
inline void findkey(W search, Fn reveal = [] {}) {
    g_object_set_data_full(G_OBJECT(win), "reveal", new Fn(reveal),
                           [](gpointer p) { delete static_cast<Fn *>(p); });
    g_signal_connect(win, "key-press-event",
                     G_CALLBACK(+[](W w, GdkEventKey *e, gpointer p) -> gboolean {
                         W s = GTK_WIDGET(p);
                         if (e->keyval == GDK_KEY_f && (e->state & GDK_CONTROL_MASK)) {
                             (*static_cast<Fn *>(g_object_get_data(G_OBJECT(w), "reveal")))();
                             gtk_widget_grab_focus(s);
                             gtk_editable_select_region(GTK_EDITABLE(s), 0, -1);
                             return true;
                         }
                         if (e->keyval == GDK_KEY_Escape && gtk_widget_has_focus(s)) {
                             gtk_entry_set_text(GTK_ENTRY(s), "");
                             return true;
                         }
                         return false;
                     }),
                     search);
}
inline void window(string title, int width, int height, bool solid = false) {
    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), title.c_str());
    style(win, "fuyi");
    if (solid) {
        // El contenido es opaco. Solo las esquinas y la sombra necesitan alfa.
        auto screen = gtk_widget_get_screen(win);
        if (auto visual = gdk_screen_get_rgba_visual(screen); visual && gdk_screen_is_composited(screen))
            gtk_widget_set_visual(win, visual);
        style(win, "store");
    } else
        setup_glass(win);
    // Decoración propia, sin repetir el título de la página en una barra.
    W header = box(false, 0);
    style(header, "frameless");
    W pill = fuyi_controls(win);
    gtk_widget_set_valign(pill, GTK_ALIGN_START);
    gtk_widget_set_halign(pill, GTK_ALIGN_END);
    gtk_widget_set_margin_top(pill, 13);
    gtk_widget_set_margin_end(pill, 18);
    gtk_window_set_titlebar(GTK_WINDOW(win), header);
    // El lienzo ocupa toda la ventana. El margen pertenece al contenido interior.
    W overlay = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(win), overlay);
    W root = box(true, solid ? 0 : 6, solid ? 0 : 14);
    gtk_container_add(GTK_CONTAINER(overlay), root);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), pill);
    ventanas::header(win, pill);
    ventanas::place(win, title, width, height);
    body = add(root, box(), true);
    status = add(root, label(""));
    // Al aparecer, GTK calcula el alto mínimo con el ancho mínimo de la
    // etiqueta. Evitar que mida el aviso como una columna de una sola letra.
    gtk_label_set_width_chars(GTK_LABEL(status),clamp(width/14,14,32));
    gtk_label_set_selectable(GTK_LABEL(status), true);
    gtk_widget_set_no_show_all(status, true);
    style(status, "status-line");
    atk_object_set_role(gtk_widget_get_accessible(status), ATK_ROLE_STATUSBAR);
    g_signal_connect(status, "notify::label", G_CALLBACK(+[](W l, GParamSpec *, gpointer) {
        gtk_widget_set_visible(l, *gtk_label_get_text(GTK_LABEL(l)) != 0);
    }), nullptr);
    g_signal_connect(win, "delete-event", G_CALLBACK(+[](W, GdkEvent *, gpointer) -> gboolean {
                         if (busy)
                             text(status, "Esperá a que termine la operación.");
                         return busy;
                     }),
                     nullptr);
    // Primero se ofrecen las teclas al editor o al control que tiene el foco.
    g_signal_connect_after(win, "key-press-event", G_CALLBACK(+[](W w, GdkEventKey *e, gpointer) -> gboolean {
        auto mods = e->state & gtk_accelerator_get_default_mod_mask();
        if (mods != GDK_CONTROL_MASK || e->keyval != GDK_KEY_w ||
            !gtk_window_get_deletable(GTK_WINDOW(w))) return FALSE;
        gtk_window_close(GTK_WINDOW(w));
        return TRUE;
    }), nullptr);
    on(win, "destroy", [] {
        if (gtk_main_level())
            gtk_main_quit();
    });
}
// La misma zona de arrastre y separación de los tres controles en las vistas nativas.
inline void reserve_controls(W row) {
    gtk_widget_set_margin_end(row,132);
    gtk_widget_set_size_request(row,-1,34);
}
// Reservar el extremo derecho sin crear una segunda barra de título.
inline W page_header(W parent, const string &title) {
    auto row = add(parent, box(false, 14));
    style(row, "page-header");
    auto name = add(row, label(title), true);
    gtk_label_set_line_wrap(GTK_LABEL(name), false);
    gtk_label_set_ellipsize(GTK_LABEL(name), PANGO_ELLIPSIZE_END);
    style(name, "page-heading");
    return row;
}
inline vector<pair<string, double>> resources() {
    ifstream mem("/proc/meminfo");
    string line, key;
    double total = 1, free = 0, v;
    while (getline(mem, line)) {
        istringstream in(line);
        if (in >> key >> v) {
            if (key == "MemTotal:")
                total = v;
            if (key == "MemAvailable:")
                free = v;
        }
    }
    struct statvfs st {};
    statvfs(g_get_home_dir(), &st);
    vector<pair<string, double>> result = {
        {"Memoria", 1 - free / total},
        {"Espacio", st.f_blocks ? 1. - double(st.f_bfree) / st.f_blocks : 0}};
    error_code ec;
    for (auto &it : fs::directory_iterator("/sys/class/power_supply", ec))
        if (trim(readfile(it.path() / "type")) == "Battery") {
            int n;
            if (ifstream(it.path() / "capacity") >> n) {
                result.push_back({"Batería", n / 100.});
                break;
            }
        }
    return result;
}
void widgets(Strings args);
void store();
void updates();
