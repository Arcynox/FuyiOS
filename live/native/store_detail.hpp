#pragma once
#include "ui.hpp"
#include <unistd.h>

namespace store_detail {
inline string aptSource(const string &key) {
    return key == "powershell" || key == "code-insiders" ? "Microsoft (APT)" : "APT del sistema";
}

inline string host(string url) {
    auto start = url.find("://");
    if (start == string::npos)
        return "";
    start += 3;
    auto end = url.find('/', start);
    auto name = url.substr(start, end == string::npos ? end : end - start);
    if (name.rfind("www.", 0) == 0)
        name = name.substr(4);
    return name;
}

inline string flatpakSource(const Strings &a) {
    auto ref = a.size() > 12 ? a[12] : "-";
    if (ref == "-")
        return "Flathub";
    auto name = host(ref);
    if (name == "getartcraft.com")
        return "ArtCraft";
    return name.empty() ? "Flatpak del proyecto" : name;
}

inline string recipeHost(const string &key) {
    auto recipe = obj(base + "recetas/" + key + ".json");
    auto repo = str(get(recipe, "repo"));
    json_object_put(recipe);
    auto name = host(repo);
    return name.empty() ? "el código fuente del proyecto" : name;
}

inline string recipeSource(const string &key) {
    auto recipe = obj(base + "recetas/" + key + ".json");
    auto repo = str(get(recipe, "repo"));
    auto commit = str(get(recipe, "commit"));
    json_object_put(recipe);
    auto name = host(repo);
    if (name.empty())
        return "Compilación local   ·   Código fuente del proyecto";
    return "Código fuente   ·   " + name + (commit.size() >= 7 ? "   ·   " + commit.substr(0, 7) : "");
}

inline string captureSource(const string &src) {
    if (src.find("screenshots.debian.net") != string::npos)
        return "Galería de paquetes APT";
    if (src.find("raw.githubusercontent.com") != string::npos)
        return "GitHub";
    if (src.find("dl.flathub.org") != string::npos)
        return "Flathub";
    if (src.find("getartcraft.com") != string::npos)
        return "ArtCraft";
    auto name = host(src);
    return name.empty() ? "Captura local" : name;
}

struct Capture {
    string file, source;
};

inline void screenshot(const vector<Capture> &photos, size_t index) {
    auto d = dialog("Vista previa", "Cerrar", "", false);
    auto monitor = gdk_display_get_monitor_at_window(gdk_display_get_default(), gtk_widget_get_window(win));
    GdkRectangle bounds{0, 0, 1280, 800};
    if (monitor) gdk_monitor_get_workarea(monitor, &bounds);
    auto picture = add(modal_body(d), gtk_image_new(), true);
    style(picture, "screenshot-preview");
    auto controls = add(modal_body(d), box(false, 14));
    gtk_widget_set_halign(controls, GTK_ALIGN_CENTER);
    auto prev = add(controls, gtk_button_new_from_icon_name("go-previous-symbolic", GTK_ICON_SIZE_BUTTON));
    auto caption = add(controls, label(""));
    auto next = add(controls, gtk_button_new_from_icon_name("go-next-symbolic", GTK_ICON_SIZE_BUTTON));
    describe(prev, "Captura anterior (←)");
    describe(next, "Captura siguiente (→)");
    for (auto b : {prev, next}) gtk_widget_set_no_show_all(b, photos.size() == 1);
    auto render = [&] {
        const auto &photo = photos[index];
        auto image = gdk_pixbuf_new_from_file_at_scale(photo.file.c_str(), max(210, bounds.width - 120),
                                                       max(100, bounds.height - 220), true, nullptr);
        gtk_image_set_from_pixbuf(GTK_IMAGE(picture), image);
        text(caption, image ? to_string(index + 1) + " de " + to_string(photos.size()) + "   ·   " + photo.source
                            : "No pudimos abrir la captura.");
        g_clear_object(&image);
        gtk_widget_set_sensitive(prev, index > 0);
        gtk_widget_set_sensitive(next, index + 1 < photos.size());
    };
    on(prev, "clicked", [&] { if (index) { --index; render(); } });
    on(next, "clicked", [&] { if (index + 1 < photos.size()) { ++index; render(); } });
    W arrows[] = {prev, next};
    g_signal_connect(d, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, gpointer data) -> gboolean {
        if ((e->state & gtk_accelerator_get_default_mod_mask()) ||
            (e->keyval != GDK_KEY_Left && e->keyval != GDK_KEY_Right)) return false;
        auto target = static_cast<W *>(data)[e->keyval == GDK_KEY_Right];
        if (gtk_widget_is_sensitive(target)) gtk_button_clicked(GTK_BUTTON(target));
        return true;
    }), arrows);
    render();
    gtk_widget_show_all(d);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

inline bool permitida(const string &url) {
    for (auto prefix : {"https://dl.flathub.org/", "https://screenshots.debian.net/",
                        "https://raw.githubusercontent.com/"})
        if (url.rfind(prefix, 0) == 0) return true;
    return false;
}

inline bool imagenValida(const string &path) {
    int w = 0, h = 0;
    auto format = gdk_pixbuf_get_file_info(path.c_str(), &w, &h);
    if (!format || w <= 0 || h <= 0 || gint64(w)*h > 12000000) return false;
    auto type = take(gdk_pixbuf_format_get_name(format));
    return type == "png" || type == "jpeg";
}

inline void gallery(W parent, J meta) {
    auto photos = get(meta, "capturas");
    auto list = make_shared<vector<Capture>>();
    auto strip = box(false, 14);
    auto viewport = add(parent, gtk_scrolled_window_new(nullptr, nullptr));
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(viewport), GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    gtk_container_add(GTK_CONTAINER(viewport), strip);
    size_t count = json_object_is_type(photos, json_type_array) ? json_object_array_length(photos) : 0;
    const string cache = string(g_get_user_cache_dir()) + "/fuyi/appslib";
    for (size_t i = 0; i < count; ++i) {
        auto url = str(json_object_array_get_idx(photos, i));
        if (!permitida(url)) continue;
        auto path = cache + "/" + take(g_compute_checksum_for_string(G_CHECKSUM_SHA256, url.c_str(), -1));
        auto source = captureSource(url);
        auto thumb = add(strip, gtk_button_new(), true);
        style(thumb, "screenshot");
        auto load = [list, path, source](W b) {
            if (!imagenValida(path)) return false;
            auto pix = gdk_pixbuf_new_from_file_at_scale(path.c_str(), 368, 222, true, nullptr);
            if (!pix) return false;
            auto index = list->size();
            list->push_back({path, source});
            gtk_button_set_label(GTK_BUTTON(b), "");
            gtk_button_set_image(GTK_BUTTON(b), gtk_image_new_from_pixbuf(pix));
            gtk_button_set_always_show_image(GTK_BUTTON(b), true);
            g_object_unref(pix);
            describe(b, ("Ampliar captura · " + source).c_str());
            on(b, "clicked", [list, index] { screenshot(*list, index); });
            return true;
        };
        if (load(thumb)) continue;
        string title = "Ver captura " + to_string(i+1) + " · " + source;
        gtk_button_set_label(GTK_BUTTON(thumb), title.c_str());
        on(thumb, "clicked", [=] {
            if (gtk_button_get_image(GTK_BUTTON(thumb))) return;
            auto retry = "Reintentar · " + source;
            auto tmp = path + ".XXXXXX";
            int fd = g_mkdir_with_parents(cache.c_str(), 0700) ? -1 : g_mkstemp(tmp.data());
            if (fd < 0) {
                gtk_button_set_label(GTK_BUTTON(thumb), "No se pudo guardar la captura");
                return;
            }
            close(fd);
            gtk_widget_set_sensitive(thumb, false);
            gtk_button_set_label(GTK_BUTTON(thumb), "Cargando…");
            // La persona puede cerrar la ficha antes de recibir la respuesta.
            auto weak = shared_ptr<GWeakRef>(new GWeakRef, [](GWeakRef *w){ g_weak_ref_clear(w); delete w; });
            g_weak_ref_init(weak.get(), thumb);
            run({"/usr/bin/curl", "-q", "-fsS", "--proto", "=https", "--max-time", "15",
                 "--max-filesize", "4194304", "--output", tmp, "--url", url}, [=](int code, string) {
                bool ok = !code && imagenValida(tmp) && !rename(tmp.c_str(), path.c_str());
                if (!ok) unlink(tmp.c_str());
                auto b = GTK_WIDGET(g_weak_ref_get(weak.get()));
                if (!b) return;
                gtk_widget_set_sensitive(b, true);
                if (!ok || !load(b)) gtk_button_set_label(GTK_BUTTON(b), retry.c_str());
                g_object_unref(b);
            });
        });
    }
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(strip));
    if (!children) {
        gtk_widget_destroy(viewport);
        style(add(parent, label("Sin capturas disponibles para esta aplicación.")), "caption");
    }
}

inline string rating(J meta) {
    auto votes = get(meta, "votos");
    int total = 0, score = 0;
    if (votes && json_object_is_type(votes, json_type_array))
        for (int i = 0; i < 5; ++i) {
            int n = json_object_get_int(json_object_array_get_idx(votes, i));
            total += n;
            score += (i + 1) * n;
        }
    if (!total)
        return "Sin valoraciones públicas";
    int tenths = int(round(10. * score / total));
    return "★  " + to_string(tenths / 10) + "," + to_string(tenths % 10) + " de 5   ·   " +
           to_string(total) + (total == 1 ? " voto" : " votos") + " en GNOME ODRS";
}

inline void review(W parent, string id, string name, J meta) {
    auto head = add(parent, box(false, 12));
    style(add(head, label("Valoraciones y reseñas", true), true), "section");
    auto edit = add(head, gtk_button_new_with_label("Mi reseña"));
    style(edit, "browse");
    add(parent, label(rating(meta)));
    auto note = add(parent, label(""));
    string file = conf + "resenas.json";
    auto refresh = [=] {
        auto reviews = obj(file);
        auto mine = get(reviews, id);
        if (mine)
            text(note, "Tu reseña   ·   " + str(get(mine, "estrellas")) + " de 5\n" + str(get(mine, "texto")));
        else
            text(note, "Todavía no escribiste una reseña. Se guarda en tu cuenta y no se publica.");
        json_object_put(reviews);
    };
    refresh();
    on(edit, "clicked", [=] {
        auto reviews = obj(file);
        auto mine = get(reviews, id);
        auto d = dialog("Tu reseña de " + name, "Guardar",
                        "Dejá una valoración corta para esta aplicación.");
        gtk_window_set_default_size(GTK_WINDOW(d), 500, 420);
        auto content = modal_body(d);
        add(content, label("¿Cómo fue tu experiencia con " + name + "?"));
        auto lbl = add(content, label("Valoración"));
        style(lbl, "field-label");
        auto stars = add(content, combo({"1 estrella", "2 estrellas", "3 estrellas", "4 estrellas", "5 estrellas"},
                                         mine ? json_object_get_int(get(mine, "estrellas")) - 1 : -1));
        auto noteLabel = add(content, label("Comentario"));
        style(noteLabel, "field-label");
        auto input = add(content, entry("Escribí un comentario corto"));
        gtk_entry_set_max_length(GTK_ENTRY(input), 500);
        gtk_widget_set_size_request(input, 350, -1);
        if (mine)
            gtk_entry_set_text(GTK_ENTRY(input), str(get(mine, "texto")).c_str());
        auto hint = add(content, label("Reseña local. No se publica ni se envía a terceros."));
        style(hint, "modal-hint");
        auto check = [=] {
            modal_sensitive(d, gtk_combo_box_get_active(GTK_COMBO_BOX(stars)) >= 0 &&
                                   !trim(value(input)).empty());
        };
        on(stars, "changed", check);
        on(input, "changed", check);
        check();
        if (accept(d)) {
            J entry = json_object_new_object();
            put(entry, "texto", json_object_new_string(trim(value(input)).c_str()));
            put(entry, "estrellas", json_object_new_int(gtk_combo_box_get_active(GTK_COMBO_BOX(stars)) + 1));
            put(reviews, id, entry);
            if (save(reviews, file))
                refresh();
            else
                text(status, "No se pudo guardar la reseña.");
        }
        json_object_put(reviews);
        gtk_widget_destroy(d);
    });
}

inline void page(W detail, const Strings &a, W icon, W action) {
    auto meta = obj(base + "fichas/" + a[0] + ".json");
    auto catalog = obj(base + "catalogo.json");
    auto header = add(detail, box(false, 16));
    add(header, icon);
    auto info = add(header, box(true, 5), true);
    gtk_widget_set_valign(info, GTK_ALIGN_CENTER);
    style(add(info, label(a[1], true)), "covername");
    auto author = str(get(meta, "autor"));
    if (a[0] == "ristretto" && author == "Xfce Developers")
        author = "Equipo de Ristretto";
    auto appmeta = get(catalog, a[0]);
    if (author.empty() && appmeta)
        author = str(get(appmeta, "desarrollador"));
    style(add(info, label(a[2] + (author.empty() ? "" : "   ·   " + author))), "caption");
    string source = a[10] == "apt" ? aptSource(a[0]) + "   ·   " + (a[0] == "xfce4-terminal" ? a[1] : a[0]) :
                    a[10] == "flatpak" ? flatpakSource(a) + "   ·   " + a[11] :
                    a[10] == "receta" ? recipeSource(a[0]) :
                    "Enlace externo   ·   Este proyecto no tiene instalación integrada.";
    style(add(info, label(source)), "origin");
    add(header, action);
    gtk_widget_set_valign(action, GTK_ALIGN_CENTER);
    style(action, "getapp");
    add(detail, label(a[3], true));
    gallery(detail, meta);
    auto description = str(get(get(catalog, a[0]), "detalle"));
    if (!description.empty()) {
        auto copy = add(detail, label(description));
        gtk_label_set_max_width_chars(GTK_LABEL(copy), 96);
    }
    for (auto [field, heading] : vector<pair<string, string>>{{"sistema", "Sistema"}, {"requisitos", "Requisitos"}}) {
        string content = str(get(meta, field));
        if (!content.empty()) {
            auto line = add(detail, label(heading + " · " + content));
            gtk_label_set_max_width_chars(GTK_LABEL(line), 96);
            style(line, "caption");
        }
    }
    if (a[10] == "receta") {
        auto note = add(detail, label("Se instala con sus herramientas de compilación. Queda disponible como una app normal en esta sesión."));
        gtk_label_set_max_width_chars(GTK_LABEL(note), 96);
        style(note, "caption");
    }
    add(detail, gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    review(detail, a[0], a[1], meta);
    json_object_put(meta);
    json_object_put(catalog);
}
}
