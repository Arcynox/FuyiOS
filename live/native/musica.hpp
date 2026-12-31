#pragma once
#include "ui.hpp"
#include <atomic>
#include <gst/gst.h>
#include <sys/stat.h>
#include <thread>

// El SDK mínimo de la compilación incluye sólo las cabeceras de GStreamer Core.
// API pública de GstDiscoverer en libgstpbutils-1.0.
extern "C" {
struct _GstDiscoverer;
struct _GstDiscovererInfo;
_GstDiscoverer *gst_discoverer_new(GstClockTime, GError **);
_GstDiscovererInfo *gst_discoverer_discover_uri(_GstDiscoverer *, const gchar *, GError **);
const GstTagList *gst_discoverer_info_get_tags(const _GstDiscovererInfo *);
GstClockTime gst_discoverer_info_get_duration(const _GstDiscovererInfo *);
}

namespace musica {
using Image = shared_ptr<GdkPixbuf>;
struct Track {
    string file, title, artist, album;
    Image thumb;
    int seconds = 0;
    time_t modified = 0;
    string date;
};
vector<Track> queue;
int current = -1, tab = 0;
string group;
atomic_uint generation{0};
GstElement *player;
guint watch;
bool playing, ended, scanning;
W art, title, detail, toggle, seek, elapsed, total, rows, summary, back, layout, library, transport;
W head, panel, pill;
bool byDate = false, hover = false, failed = false;
void reveal() {
    auto focus = gtk_window_get_focus(GTK_WINDOW(win));
    bool keyboard = focus && gtk_window_get_focus_visible(GTK_WINDOW(win));
    auto show = [&](W w, bool force) {
        bool visible = force || hover || (keyboard && gtk_widget_is_ancestor(focus, w));
        gtk_widget_set_opacity(w, visible ? 1 : 0);
    };
    show(head, current < 0 || failed);
    show(panel, current < 0 || failed);
    show(pill, current < 0 || failed);
}
GtkCssProvider *css;
GSimpleAction *state;
Image cover;
string miniature;
int accent;
double progress;
string timeLabel(int s) { return to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + to_string(s % 60); }
string tag(const GstTagList *tags, const char *key, string fallback) {
    gchar *v = nullptr;
    if (tags && gst_tag_list_get_string(tags, key, &v)) {
        auto value = trim(take(v));
        if (!value.empty())
            return value;
    }
    return fallback;
}
Image picture(const GstTagList *tags, const fs::path &dir, int size) {
    GstSample *sample = nullptr;
    if (tags && (gst_tag_list_get_sample(tags, GST_TAG_IMAGE, &sample) ||
                 gst_tag_list_get_sample(tags, GST_TAG_PREVIEW_IMAGE, &sample))) {
        auto buffer = gst_sample_get_buffer(sample);
        GstMapInfo map;
        GdkPixbuf *pic = nullptr;
        if (buffer && gst_buffer_map(buffer, &map, GST_MAP_READ)) {
            auto stream = g_memory_input_stream_new_from_data(map.data, map.size, nullptr);
            pic = gdk_pixbuf_new_from_stream_at_scale(stream, size, size, true, nullptr, nullptr);
            g_object_unref(stream);
            gst_buffer_unmap(buffer, &map);
        }
        gst_sample_unref(sample);
        if (pic)
            return Image(pic, g_object_unref);
    }
    for (auto name : {"cover.jpg", "Cover.jpg", "folder.jpg", "Folder.jpg", "cover.png", "front.jpg"})
        if (auto pic = gdk_pixbuf_new_from_file_at_scale((dir / name).c_str(), size, size, true, nullptr))
            return Image(pic, g_object_unref);
    return {};
}
Image metadata(_GstDiscoverer *reader, Track &t, int size) {
    fs::path file(t.file);
    auto uri = take(g_filename_to_uri(t.file.c_str(), nullptr, nullptr));
    auto info = reader ? gst_discoverer_discover_uri(reader, uri.c_str(), nullptr) : nullptr;
    auto tags = info ? gst_discoverer_info_get_tags(info) : nullptr;
    t.title = tag(tags, GST_TAG_TITLE, take(g_filename_display_name(file.stem().c_str())));
    t.artist = tag(tags, GST_TAG_ARTIST, "Artista desconocido");
    t.album = tag(tags, GST_TAG_ALBUM, take(g_filename_display_name(file.parent_path().filename().c_str())));
    struct stat st {};
    if (stat(t.file.c_str(), &st) == 0) {
        t.modified = st.st_mtime;
        if (auto date = g_date_time_new_from_unix_local(t.modified)) {
            static const char *months[] = {"ene", "feb", "mar", "abr", "may", "jun",
                                           "jul", "ago", "sep", "oct", "nov", "dic"};
            t.date = to_string(g_date_time_get_day_of_month(date)) + " " +
                     months[g_date_time_get_month(date) - 1] + " " + to_string(g_date_time_get_year(date));
            g_date_time_unref(date);
        }
    }
    auto pic = picture(tags, file.parent_path(), size);
    if (info) {
        auto d = gst_discoverer_info_get_duration(info);
        if (GST_CLOCK_TIME_IS_VALID(d))
            t.seconds = d / GST_SECOND;
        g_object_unref(info);
    }
    return pic;
}
void post(Fn f) {
    g_idle_add_full(
        G_PRIORITY_DEFAULT_IDLE,
        [](gpointer p) -> gboolean {
            (*static_cast<Fn *>(p))();
            return false;
        },
        new Fn(move(f)), [](gpointer p) { delete static_cast<Fn *>(p); });
}
void publish() {
    string name = current < 0 ? "" : queue[current].title;
    string subtitle = current < 0 ? "" : queue[current].artist;
    g_simple_action_set_state(state, g_variant_new("(ssbdis)", name.c_str(), subtitle.c_str(), playing,
                                                   progress, accent, miniature.c_str()));
}
void tint(Image pic) {
    cover = pic;
    miniature.clear();
    accent = 0xd47491;
    if (pic) {
        auto small = gdk_pixbuf_scale_simple(pic.get(), 64, 64, GDK_INTERP_BILINEAR);
        gchar *png = nullptr;
        gsize length = 0;
        if (gdk_pixbuf_save_to_buffer(small, &png, &length, "png", nullptr, nullptr)) {
            miniature = take(g_base64_encode((guchar *)png, length));
            g_free(png);
        }
        // Agrupar tonos cercanos evita que dos colores opuestos se anulen.
        struct Bucket {
            double r = 0, g = 0, b = 0, weight = 0;
        };
        Bucket buckets[64]{};
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x) {
                auto p = gdk_pixbuf_get_pixels(small) + y * gdk_pixbuf_get_rowstride(small) +
                         x * gdk_pixbuf_get_n_channels(small);
                if (gdk_pixbuf_get_has_alpha(small) && p[3] < 128)
                    continue;
                auto &bin = buckets[(p[0] >> 6) * 16 + (p[1] >> 6) * 4 + (p[2] >> 6)];
                double w = 12 + max({p[0], p[1], p[2]}) - min({p[0], p[1], p[2]});
                bin.r += w * p[0];
                bin.g += w * p[1];
                bin.b += w * p[2];
                bin.weight += w;
            }
        auto &bin =
            *max_element(begin(buckets), end(buckets), [](auto &a, auto &b) { return a.weight < b.weight; });
        if (bin.weight)
            accent =
                (int(bin.r / bin.weight) << 16) | (int(bin.g / bin.weight) << 8) | int(bin.b / bin.weight);
        g_object_unref(small);
    }
    auto color = take(g_strdup_printf("#%06x", accent));
    string rules = ".music-library {background:linear-gradient(to bottom,mix(@theme_base_color," + color +
                   ",.42),@theme_base_color 86%);} .music-player {background:mix(@theme_base_color," + color +
                   ",.36);}";
    gtk_css_provider_load_from_data(css, rules.c_str(), -1, nullptr);
    gtk_widget_queue_draw(art);
    publish();
}
gboolean paint(W w, cairo_t *cr, gpointer) {
    double width = gtk_widget_get_allocated_width(w), height = gtk_widget_get_allocated_height(w);
    double side = min(width, height);
    if (!gtk_window_is_maximized(GTK_WINDOW(win))) {
        double r = 22;
        cairo_arc(cr, r, r, r, G_PI, 1.5 * G_PI);
        cairo_arc(cr, width - r, r, r, 1.5 * G_PI, 2 * G_PI);
        cairo_line_to(cr, width, height);
        cairo_line_to(cr, 0, height);
        cairo_clip(cr);
    }
    cairo_translate(cr, (width - side) / 2, (height - side) / 2);
    if (cover) {
        double x = gdk_pixbuf_get_width(cover.get()), y = gdk_pixbuf_get_height(cover.get());
        double s = max(width / x, height / y);
        cairo_scale(cr, s, s);
        gdk_cairo_set_source_pixbuf(cr, cover.get(), (side / s - x) / 2, (side / s - y) / 2);
        cairo_paint(cr);
    } else {
        cairo_scale(cr, side, side);
        cairo_translate(cr, .5, .5);
        auto disk = [&](double radius, double r, double g, double b) {
            cairo_arc(cr, 0, 0, radius, 0, 2 * G_PI);
            cairo_set_source_rgb(cr, r, g, b);
            cairo_fill(cr);
        };
        disk(.445, .11, .095, .15);
        for (int i = 0; i < 37; i++) {
            cairo_arc(cr, 0, 0, .175 + i * .007, 0, 2 * G_PI);
            cairo_set_source_rgba(cr, 1, 1, 1, .09);
            cairo_set_line_width(cr, .002);
            cairo_stroke(cr);
        }
        auto shine = cairo_pattern_create_linear(-.32, -.28, .32, .28);
        for (double n : {0., .38, .5, .62, 1.})
            cairo_pattern_add_color_stop_rgba(shine, n, .8, .85, 1, n == .5 ? .22 : .0);
        cairo_arc(cr, 0, 0, .44, 0, 2 * G_PI);
        cairo_set_source(cr, shine);
        cairo_fill(cr);
        cairo_pattern_destroy(shine);
        disk(.157, .98, .42, .48);
        disk(.112, 1, .66, .49);
        disk(.025, .15, .12, .17);
    }
    return false;
}
W line(string s) {
    auto l = label(s);
    gtk_label_set_line_wrap(GTK_LABEL(l), false);
    gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_END);
    return l;
}
void play(int i);
map<int, W> trackRows;
void list() {
    trackRows.clear();
    clear(rows);
    bool grouped = tab != 2 && group.empty();
    auto key = [](const Track &t) -> const string & { return tab == 0 ? t.artist : t.album; };
    vector<int> order;
    map<string, int> newest;
    for (int i = 0; i < int(queue.size()); ++i) {
        auto &t = queue[i];
        if (grouped) {
            auto item = newest.emplace(key(t), i).first;
            if (queue[item->second].modified < t.modified)
                item->second = i;
        } else if (group.empty() || key(t) == group)
            order.push_back(i);
    }
    for (auto &item : newest)
        order.push_back(item.second);
    auto name = [&](int i) -> const string & { return grouped ? key(queue[i]) : queue[i].title; };
    vector<string> sortKeys(queue.size());
    for (int i : order)
        sortKeys[i] = take(g_utf8_collate_key(norm(name(i)).c_str(), -1));
    stable_sort(order.begin(), order.end(), [&](int a, int b) {
        if (byDate && queue[a].modified != queue[b].modified)
            return queue[a].modified > queue[b].modified;
        return sortKeys[a] < sortKeys[b];
    });
    int count = order.size();
    for (int i : order) {
        auto &t = queue[i];
        auto b = add(rows, gtk_button_new());
        if (!grouped)
            trackRows[i] = b;
        on(b, "clicked", [i, grouped, key] {
            if (grouped) {
                group = key(queue[i]);
                list();
                gtk_widget_grab_focus(back);
            } else
                play(i);
        });
        style(b, !grouped && current == i ? "current" : "track");
        gtk_widget_set_tooltip_text(b, t.file.c_str());
        auto row = box(false, 10);
        gtk_container_add(GTK_CONTAINER(b), row);
        if (t.thumb) {
            auto image = add(row, gtk_drawing_area_new());
            gtk_widget_set_size_request(image, 30, 30);
            g_signal_connect(image, "draw", G_CALLBACK(+[](W w, cairo_t *cr, gpointer data) -> gboolean {
                                 auto pic = GDK_PIXBUF(data);
                                 cairo_translate(cr, 0, (gtk_widget_get_allocated_height(w) - 30) / 2.);
                                 cairo_arc(cr, 5, 5, 5, G_PI, 1.5 * G_PI);
                                 cairo_arc(cr, 25, 5, 5, 1.5 * G_PI, 2 * G_PI);
                                 cairo_arc(cr, 25, 25, 5, 0, .5 * G_PI);
                                 cairo_arc(cr, 5, 25, 5, .5 * G_PI, G_PI);
                                 cairo_clip(cr);
                                 double x = gdk_pixbuf_get_width(pic);
                                 double y = gdk_pixbuf_get_height(pic);
                                 double s = 30 / min(x, y);
                                 cairo_scale(cr, s, s);
                                 gdk_cairo_set_source_pixbuf(cr, pic, (30 / s - x) / 2, (30 / s - y) / 2);
                                 cairo_paint(cr);
                                 return false;
                             }),
                             t.thumb.get());
        } else {
            auto icon =
                add(row, gtk_image_new_from_icon_name("audio-x-generic-symbolic", GTK_ICON_SIZE_BUTTON));
            gtk_widget_set_size_request(icon, 30, 30);
            style(icon, "missing");
        }
        auto main = add(row, line(name(i)), true);
        style(main, "row-name");
        auto date = add(row, label(grouped || byDate ? t.date : (t.seconds ? timeLabel(t.seconds) : "—")));
        style(date, "date");
    }
    gtk_widget_set_sensitive(transport, !queue.empty());
    gtk_widget_set_sensitive(seek, !queue.empty());
    gtk_widget_set_visible(back, !group.empty());
    text(summary, group.empty() ? to_string(count) + (count == 1 ? " elemento" : " elementos") : group);
    gtk_widget_show_all(rows);
}
void icon(W b, const char *name, const char *tip) {
    gtk_button_set_always_show_image(GTK_BUTTON(b), true);
    gtk_button_set_image(GTK_BUTTON(b), gtk_image_new_from_icon_name(name, GTK_ICON_SIZE_BUTTON));
    gtk_widget_set_tooltip_text(b, tip);
    atk_object_set_name(gtk_widget_get_accessible(b), tip);
}
void setPlaying(bool value) {
    playing = value;
    icon(toggle, value ? "media-playback-pause-symbolic" : "media-playback-start-symbolic",
         value ? "Pausar" : "Reproducir");
    publish();
}
void stop() {
    if (watch)
        g_source_remove(watch);
    watch = 0;
    if (player) {
        gst_element_set_state(player, GST_STATE_NULL);
        gst_object_unref(player);
        player = nullptr;
    }
    progress = 0;
    gtk_range_set_value(GTK_RANGE(seek), 0);
    text(elapsed, "0:00");
    text(total, "—");
    setPlaying(false);
}
void failure() {
    stop();
    failed = true;
    reveal();
    text(detail, "No se pudo reproducir el audio. Elegí otro tema.");
}
gboolean message(GstBus *, GstMessage *m, gpointer) {
    switch (GST_MESSAGE_TYPE(m)) {
    case GST_MESSAGE_EOS:
        watch = 0;
        if (current + 1 < int(queue.size()))
            play(current + 1);
        else {
            stop();
            ended = true;
        }
        return false;
    case GST_MESSAGE_ERROR:
        watch = 0;
        failure();
        return false;
    case GST_MESSAGE_ASYNC_DONE: {
        gint n = 0;
        g_object_get(player, "n-audio", &n, nullptr);
        if (!n) {
            watch = 0;
            failure();
            return false;
        }
        break;
    }
    default:
        break;
    }
    return true;
}
void play(int i) {
    if (i < 0 || i >= int(queue.size()))
        return;
    stop();
    if (trackRows.count(current)) {
        auto ctx = gtk_widget_get_style_context(trackRows.at(current));
        gtk_style_context_remove_class(ctx, "current");
        gtk_style_context_add_class(ctx, "track");
    }
    current = i;
    failed = false;
    reveal();
    if (trackRows.count(i))
        style(trackRows.at(i), "current");

    ended = false;
    auto &t = queue[i];
    text(title, t.title);
    text(detail, t.artist + "  ·  " + t.album);
    gtk_widget_set_tooltip_text(title, t.file.c_str());
    tint(t.thumb);
    player = gst_element_factory_make("playbin", nullptr);
    if (!player)
        return failure();
    auto uri = take(g_filename_to_uri(t.file.c_str(), nullptr, nullptr));
    // GstPlayFlags: audio y conversión de volumen, sin video ni subtítulos.
    guint flags;
    g_object_get(player, "flags", &flags, nullptr);
    g_object_set(player, "uri", uri.c_str(), "flags", flags & ~5u, nullptr);
    auto bus = gst_element_get_bus(player);
    watch = gst_bus_add_watch(bus, message, nullptr);
    gst_object_unref(bus);
    if (gst_element_set_state(player, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
        return failure();
    setPlaying(true);
    unsigned id = generation;
    thread([id, i, track = t]() mutable {
        auto reader = gst_discoverer_new(3 * GST_SECOND, nullptr);
        auto pic = metadata(reader, track, 800);
        if (reader)
            g_object_unref(reader);
        post([id, i, pic] {
            if (generation == id && current == i)
                tint(pic);
        });
    }).detach();
}
void control(int delta) {
    if (queue.empty())
        return;
    if (delta)
        play((current + delta + int(queue.size())) % int(queue.size()));
    else if (!player)
        play(ended ? 0 : max(current, 0));
    else if (gst_element_set_state(player, playing ? GST_STATE_PAUSED : GST_STATE_PLAYING) ==
             GST_STATE_CHANGE_FAILURE)
        failure();
    else
        setPlaying(!playing);
}
void load(Strings paths) {
    unsigned id = ++generation;
    stop();
    current = -1;
    reveal();
    ended = false;
    scanning = true;
    queue.clear();
    group.clear();
    tint({});
    list();
    text(title, "Leyendo archivos…");
    text(detail, "Buscando canciones y portadas");
    thread([id, paths = move(paths)] {
        Strings files;
        for (auto &p : paths) {
            error_code ec;
            if (!fs::is_directory(p, ec)) {
                files.push_back(p);
                continue;
            }
            Strings sorted;
            for (fs::recursive_directory_iterator it(p, fs::directory_options::skip_permission_denied, ec),
                 end;
                 it != end && !ec; it.increment(ec)) {
                if (id != generation)
                    return;
                static const set<string> formats = {".mp3", ".mp4", ".m4a",  ".flac", ".ogg", ".opus",
                                                    ".wav", ".aac", ".webm", ".mka",  ".oga"};
                if (it->is_regular_file(ec) &&
                    formats.count(take(g_ascii_strdown(it->path().extension().c_str(), -1))))
                    sorted.push_back(it->path());
            }
            sort(sorted.begin(), sorted.end());
            files.insert(files.end(), sorted.begin(), sorted.end());
        }
        auto reader = gst_discoverer_new(3 * GST_SECOND, nullptr);
        vector<Track> batch;
        for (size_t i = 0; i < files.size() && id == generation; i++) {
            Track t;
            t.file = files[i];
            t.thumb = metadata(reader, t, 32);
            batch.push_back(move(t));
            if (i == 0 || batch.size() == min<size_t>(100, i / 2 + 1) || i + 1 == files.size()) {
                post([id, batch = move(batch), count = files.size()] {
                    if (id != generation)
                        return;
                    queue.insert(queue.end(), batch.begin(), batch.end());
                    bool resume = ended && scanning;
                    scanning = queue.size() < count;
                    list();
                    if (resume)
                        play(current + 1);
                    else if (current < 0)
                        play(0);
                    if (queue.size() < count)
                        text(summary, "Leyendo " + to_string(queue.size()) + " de " + to_string(count) + "…");
                });
                batch.clear();
            }
        }
        if (reader)
            g_object_unref(reader);
        if (files.empty())
            post([id] {
                if (id == generation) {
                    scanning = false;
                    text(title, "No encontramos canciones");
                    text(detail, "Probá con otra carpeta o elegí archivos.");
                }
            });
    }).detach();
}
void choose(bool folder) {
    auto d = gtk_file_chooser_native_new(
        folder ? "Elegí una carpeta" : "Elegí uno o varios archivos", GTK_WINDOW(win),
        folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER : GTK_FILE_CHOOSER_ACTION_OPEN, "Reproducir",
        "Cancelar");
    if (!folder) {
        gtk_file_chooser_set_select_multiple(GTK_FILE_CHOOSER(d), true);
        auto filter = gtk_file_filter_new();
        gtk_file_filter_set_name(filter, "Audio y MP4");
        for (auto mime : {"audio/*", "video/mp4", "video/webm", "application/ogg"})
            gtk_file_filter_add_mime_type(filter, mime);
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), filter);
    }
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        auto names = gtk_file_chooser_get_filenames(GTK_FILE_CHOOSER(d));
        Strings files;
        for (auto node = names; node; node = node->next)
            files.emplace_back((char *)node->data);
        g_slist_free_full(names, g_free);
        if (!files.empty())
            load(move(files));
    }
    g_object_unref(d);
}
// Glifos de la biblioteca. Usan el color del botón en ambos temas.
W glyph(int index) {
    auto drawing = gtk_drawing_area_new();
    gtk_widget_set_size_request(drawing, 18, 18);
    gtk_widget_set_valign(drawing, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_end(drawing, 3);
    g_signal_connect(drawing, "draw", G_CALLBACK(+[](W w, cairo_t *cr, gpointer data) -> gboolean {
                         auto button = gtk_widget_get_ancestor(w, GTK_TYPE_BUTTON);
                         GdkRGBA color;
                         gtk_style_context_get_color(gtk_widget_get_style_context(button),
                                                     gtk_widget_get_state_flags(button), &color);
                         gdk_cairo_set_source_rgba(cr, &color);
                         cairo_set_line_width(cr, 1.6);
                         cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
                         cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                         auto stroke = [&](double x, double y, double u, double v) {
                             cairo_move_to(cr, x, y);
                             cairo_line_to(cr, u, v);
                             cairo_stroke(cr);
                         };
                         switch (GPOINTER_TO_INT(data)) {
                         case 0:
                             cairo_arc(cr, 12, 5, 3, 0, 2 * G_PI);
                             cairo_fill(cr);
                             cairo_move_to(cr, 9, 6);
                             cairo_line_to(cr, 2, 15);
                             cairo_line_to(cr, 12, 9);
                             cairo_stroke(cr);
                             stroke(12, 10, 15, 15);
                             break;
                         case 1:
                             stroke(6, 1.5, 12, 1.5);
                             stroke(4.5, 4, 13.5, 4);
                             cairo_rectangle(cr, 3, 7, 12, 10);
                             cairo_stroke(cr);
                             break;
                         case 2:
                             cairo_arc(cr, 6, 13.5, 2.7, 0, 2 * G_PI);
                             cairo_fill(cr);
                             stroke(8, 13, 8, 4);
                             stroke(8, 4, 14, 2);
                             stroke(8, 6, 14, 4);
                             break;
                         default:
                             cairo_rectangle(cr, 2.5, 3, 13, 12);
                             cairo_stroke(cr);
                             stroke(3, 6, 15, 6);
                             for (int x : {5, 9, 13})
                                 for (int y : {9, 12}) {
                                     cairo_rectangle(cr, x - 1, y - 1, 1.5, 1.5);
                                     cairo_fill(cr);
                                 }
                         }
                         return false;
                     }),
                     GINT_TO_POINTER(index));
    return drawing;
}
void build(GtkApplication *app) {
    window("Música", 396, 1028, true);
    pill = static_cast<ventanas::Drag *>(g_object_get_data(G_OBJECT(win), "fuyi-drag"))->region;
    style(win, "music-window");
    gtk_application_add_window(app, GTK_WINDOW(win));
    gtk_widget_set_no_show_all(status, true);
    gtk_box_set_spacing(GTK_BOX(body), 0);
    css = gtk_css_provider_new();
    auto screen = gdk_screen_get_default();
    gtk_style_context_add_provider_for_screen(screen, GTK_STYLE_PROVIDER(css), 610);
    auto sheet = gtk_css_provider_new();
    gtk_css_provider_load_from_data(sheet, R"(
 window.fuyi.music-window,window.fuyi.music-window:backdrop {border-radius:22px;}
 .music-player {border-radius:22px 22px 0 0;}
 .music-library {border-radius:0 0 22px 22px;}
 .music-player, .music-library {font-family:Inter,sans-serif;color:@theme_fg_color;}
 .music-player button,.music-library button {background:transparent;color:@theme_fg_color;text-shadow:none;box-shadow:none;border:none;padding:4px 8px;border-radius:16px;}
 .music-player button:hover,.music-library button:hover {background:alpha(@theme_fg_color,.09);}
 .music-player button:focus,.music-library button:focus {outline:2px solid #2583fa;outline-offset:-2px;}
 .music-player button.open, .music-player .controls {background:alpha(@theme_base_color,.91);border-radius:18px;box-shadow:0 2px 10px alpha(black,.13);}
 .music-player .controls {padding:10px 14px;}
 .music-player button.primary {min-width:36px;min-height:36px;padding:3px;background:alpha(@theme_fg_color,.09);border-radius:50%;}
 .music-player .song {font-size:16px;font-weight:700;}
 .music-library .strip {border-top:1px solid alpha(white,.52);border-bottom:1px solid alpha(@theme_fg_color,.22);}
 .music-library .tabs {padding:3px;background:alpha(@theme_fg_color,.085);border:1px solid alpha(@theme_fg_color,.09);border-radius:24px;box-shadow:inset 0 1px 2px alpha(black,.035);}
 .music-library .tabs button {font-size:16px;font-weight:600;min-height:36px;padding:0 3px;color:alpha(@theme_fg_color,.72);border:1px solid transparent;border-radius:20px;}
 .music-library .tabs button:checked {background:linear-gradient(to bottom,alpha(@theme_fg_color,.10),alpha(white,.13));color:@theme_fg_color;border-color:alpha(@theme_fg_color,.18);box-shadow:inset 0 1px 1px alpha(white,.6),0 1px 4px alpha(black,.11);}
 .music-library .sort button {min-height:28px;min-width:38px;font-size:15px;}
 .music-library .row-name {font-size:16px;font-weight:600;}
 .music-library .date {font-size:14px;color:alpha(@theme_fg_color,.51);}
 .music-library .summary {font-size:15px;font-weight:500;color:alpha(@theme_fg_color,.76);}
 .music-library .missing {border-radius:5px;background:alpha(@theme_fg_color,.09);}
 .music-library button.current {background:alpha(@theme_fg_color,.12);}
 .music-library button.track,.music-library button.current {padding:4px 5px;min-height:30px;border-radius:9px;}
 .music-library scrolledwindow,.music-library viewport {background:transparent;}
 .music-player scale {padding:6px 10px;}
 .music-player scale highlight {background:@theme_fg_color;}
 )",
                                    -1, nullptr);
    gtk_style_context_add_provider_for_screen(screen, GTK_STYLE_PROVIDER(sheet), 615);
    g_object_unref(sheet);
    state =
        g_simple_action_new_stateful("track", nullptr, g_variant_new("(ssbdis)", "", "", false, 0., 0, ""));
    g_simple_action_set_enabled(state, false);
    g_action_map_add_action(G_ACTION_MAP(app), G_ACTION(state));
    layout = add(body, box(true, 0), true);
    auto left = gtk_overlay_new();
    gtk_box_pack_start(GTK_BOX(layout),left,false,true,0);
    style(left, "music-player");
    art = gtk_drawing_area_new();
    gtk_container_add(GTK_CONTAINER(left), art);
    g_signal_connect(art, "draw", G_CALLBACK(paint), nullptr);
    head = box(false, 6, 12);
    gtk_overlay_add_overlay(GTK_OVERLAY(left), head);
    gtk_widget_set_valign(head, GTK_ALIGN_START);
    gtk_widget_set_halign(head, GTK_ALIGN_START);
    for (bool folder : {false, true}) {
        auto b = add(head, button(folder ? "Carpeta" : "Archivos", [folder] { choose(folder); }));
        style(b, "open");
        gtk_widget_set_tooltip_text(b, folder ? "Reemplazar la cola con una carpeta"
                                              : "Reemplazar la cola con uno o varios archivos");
    }
    panel = box(true, 3);
    style(panel, "controls");
    gtk_overlay_add_overlay(GTK_OVERLAY(left), panel);
    gtk_widget_set_valign(panel, GTK_ALIGN_END);
    gtk_widget_set_margin_bottom(panel, 12);
    gtk_widget_set_margin_start(panel, 12);
    gtk_widget_set_margin_end(panel, 12);
    title = add(panel, line("Tu música"));
    style(title, "song");
    detail = add(panel, line("Elegí archivos o una carpeta para empezar."));
    style(detail, "dim-label");
    for (auto l : {title, detail})
        gtk_label_set_xalign(GTK_LABEL(l), .5);
    auto timeline = add(panel, box(false, 4));
    elapsed = add(timeline, label("0:00"));
    seek = add(timeline, gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 1, .01), true);
    gtk_scale_set_draw_value(GTK_SCALE(seek), false);
    total = add(timeline, label("—"));
    g_signal_connect(
        seek, "change-value", G_CALLBACK(+[](GtkRange *, GtkScrollType, double n, gpointer) -> gboolean {
            gint64 d;
            if (player && gst_element_query_duration(player, GST_FORMAT_TIME, &d) && d > 0)
                gst_element_seek_simple(player, GST_FORMAT_TIME, GST_SEEK_FLAG_FLUSH, clamp(n, 0., 1.) * d);
            return false;
        }),
        nullptr);
    transport = add(panel, box(false, 16));
    gtk_widget_set_halign(transport, GTK_ALIGN_CENTER);
    for (int i : {-1, 0, 1}) {
        auto b = add(transport, gtk_button_new());
        on(b, "clicked", [i] { control(i); });
        if (i)
            icon(b, i < 0 ? "media-skip-backward-symbolic" : "media-skip-forward-symbolic",
                 i < 0 ? "Anterior" : "Siguiente");
        else {
            toggle = b;
            style(b, "primary");
            setPlaying(false);
        }
    }
    auto surface = add(layout, box(true, 0), true);
    style(surface, "music-library");
    library = add(surface, box(true, 0), true);
    auto strip = add(library, box(true, 0));
    style(strip, "strip");
    auto pad = add(strip, box(true, 0, 7));
    auto tabs = add(pad, box(false, 0));
    gtk_widget_set_margin_start(tabs, 5);
    gtk_widget_set_margin_end(tabs, 5);
    style(tabs, "tabs");
    gtk_box_set_homogeneous(GTK_BOX(tabs), true);
    W first = nullptr;
    for (int i : {0, 1, 2}) {
        auto b = add(tabs,
                     gtk_radio_button_new_with_label_from_widget(
                         first ? GTK_RADIO_BUTTON(first) : nullptr,
                         Strings{"Artistas", "Álbumes", "Canciones"}[i].c_str()),
                     true);
        if (!first)
            first = b;
        gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(b), false);
        gtk_button_set_always_show_image(GTK_BUTTON(b), true);
        auto symbol = glyph(i);
        gtk_button_set_image(GTK_BUTTON(b), symbol);
        if (i == 0)
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b), true);
        on(b, "toggled", [b, i] {
            if (active(b)) {
                tab = i;
                group.clear();
                list();
            }
        });
    }
    auto inset = add(library, box(true, 0), true);
    gtk_widget_set_margin_top(inset, 5);
    gtk_widget_set_margin_start(inset, 10);
    gtk_widget_set_margin_end(inset, 10);
    gtk_widget_set_margin_bottom(inset, 6);
    auto header = add(inset, box(false, 6));
    gtk_widget_set_margin_start(header, 5);
    gtk_widget_set_margin_end(header, 5);
    back = add(header, button("‹ Volver", [] {
                   group.clear();
                   list();
                   gtk_widget_child_focus(rows, GTK_DIR_TAB_FORWARD);
               }));
    gtk_widget_set_no_show_all(back, true);
    summary = add(header, line("Sin canciones"), true);
    style(summary, "summary");
    auto sort = add(header, box(false, 0));
    style(sort, "tabs");
    style(sort, "sort");
    auto alpha = add(sort, gtk_radio_button_new_with_label(nullptr, "Aa"));
    auto date = add(sort, gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(alpha)));
    icon(date, "x-office-calendar-symbolic", "Fecha de modificación · Más recientes primero");
    gtk_button_set_image(GTK_BUTTON(date), glyph(3));
    gtk_widget_set_tooltip_text(alpha, "Orden alfabético");
    for (auto b : {alpha, date})
        gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(b), false);
    on(date, "toggled", [date] {
        byDate = active(date);
        list();
    });
    rows = box(true, 1);
    auto scroller = add(inset, scroll(rows), true);
    gtk_widget_set_margin_top(scroller, 7);
    gtk_widget_add_events(win, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(win, "motion-notify-event",
                     G_CALLBACK(+[](W w, GdkEventMotion *e, gpointer) -> gboolean {
                         int x;
                         int y;
                         int ox;
                         int oy;
                         gtk_widget_translate_coordinates(art, w, 0, 0, &x, &y);
                         gdk_window_get_origin(gtk_widget_get_window(w), &ox, &oy);
                         bool inside = (e->x_root - ox < x + gtk_widget_get_allocated_width(art) &&
                                        e->y_root - oy < y + gtk_widget_get_allocated_height(art)) ||
                                       e->y_root - oy < 55;
                         if (hover != inside) {
                             hover = inside;
                             reveal();
                         }
                         return false;
                     }),
                     nullptr);
    g_signal_connect(win, "leave-notify-event", G_CALLBACK(+[](W, GdkEventCrossing *e, gpointer) -> gboolean {
                         if (e->detail != GDK_NOTIFY_INFERIOR) {
                             hover = false;
                             reveal();
                         }
                         return false;
                     }),
                     nullptr);
    g_signal_connect_after(win, "set-focus", G_CALLBACK(+[](GtkWindow *, W, gpointer) { reveal(); }),
                           nullptr);
    g_signal_connect(win, "notify::focus-visible", G_CALLBACK(+[](W, GParamSpec *, gpointer) { reveal(); }),
                     nullptr);
    g_signal_connect(layout, "size-allocate", G_CALLBACK(+[](W w, GtkAllocation *a, gpointer) {
                         bool wide = a->width >= 820;
                         gtk_orientable_set_orientation(GTK_ORIENTABLE(w), wide ? GTK_ORIENTATION_HORIZONTAL
                                                                                : GTK_ORIENTATION_VERTICAL);
                         gtk_box_set_homogeneous(GTK_BOX(w), wide);
                         gtk_widget_set_hexpand(gtk_widget_get_parent(art), wide);
                         gtk_widget_set_margin_top(library, wide ? 42 : 0);
                         gtk_widget_set_size_request(
                             art, 320, wide ? 220 : clamp(a->height - 240, 220, max(a->width, 220)));
                     }),
                     nullptr);
    g_signal_connect(win, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, gpointer) -> gboolean {
                         if (e->state & GDK_CONTROL_MASK) {
                             if (e->keyval == GDK_KEY_o)
                                 choose(false);
                             else if (e->keyval == GDK_KEY_Right)
                                 control(1);
                             else if (e->keyval == GDK_KEY_Left)
                                 control(-1);
                             else if (e->keyval == GDK_KEY_space)
                                 control(0);
                             else
                                 return false;
                             return true;
                         }
                         if (e->keyval == GDK_KEY_Escape && !group.empty()) {
                             group.clear();
                             list();
                             return true;
                         }
                         return false;
                     }),
                     nullptr);
    list();
    tint({});
    gtk_widget_show_all(win);
    reveal();
    every(1, [] {
        gint64 d, p;
        if (player && gst_element_query_duration(player, GST_FORMAT_TIME, &d) && d > 0 &&
            gst_element_query_position(player, GST_FORMAT_TIME, &p)) {
            progress = clamp(double(p) / d, 0., 1.);
            gtk_range_set_value(GTK_RANGE(seek), progress);
            text(elapsed, timeLabel(p / GST_SECOND));
            text(total, timeLabel(d / GST_SECOND));
            publish();
        }
        return true;
    });
}
int command(GtkApplication *app, GApplicationCommandLine *line, gpointer) {
    if (!win)
        build(app);
    char **args = g_application_command_line_get_arguments(line, nullptr);
    Strings files;
    bool show = true;
    for (int i = 1; args[i]; i++) {
        string s = args[i];
        if (s == "--toggle" || s == "--next" || s == "--previous") {
            control(s == "--toggle" ? 0 : s == "--next" ? 1 : -1);
            show = queue.empty();
        } else {
            auto f = g_application_command_line_create_file_for_arg(line, args[i]);
            auto name = take(g_file_get_path(f));
            g_object_unref(f);
            if (!name.empty())
                files.push_back(name);
        }
    }
    g_strfreev(args);
    if (!files.empty())
        load(move(files));
    if (show)
        gtk_window_present(GTK_WINDOW(win));
    if (smoke)
        g_timeout_add(
            500,
            [](gpointer a) -> gboolean {
                g_application_quit(G_APPLICATION(a));
                return false;
            },
            app);
    return 0;
}
int run(int argc, char **argv) {
    gst_init(nullptr, nullptr);
    auto app = gtk_application_new("com.arcynox.fuyios.music", G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(app, "command-line", G_CALLBACK(command), nullptr);
    int result = g_application_run(G_APPLICATION(app), argc, argv);
    ++generation;
    if (player)
        gst_element_set_state(player, GST_STATE_NULL);
    return result;
}
} // namespace musica
