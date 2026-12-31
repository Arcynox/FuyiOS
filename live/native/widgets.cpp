#include "consultas.hpp"
#include <dlfcn.h>
#include "tableros.hpp"
#include "rounded.hpp"
#include "widgets-estilo.hpp"
#include "ui.hpp"
#include "suscripciones.hpp"


namespace {
struct Card {
    string key, name;
    int w = 292, h = 140;
    W tile = nullptr;
};
Card cards[] = {{"month", "Calendario"},
                {"photo", "Foto", 140},
                {"dial", "Reloj analógico", 140},
                {"stats", "Recursos"},
                {"note", "Nota adhesiva"},
                {"weather", "Clima"},
                {"music", "Música"},
                {"agenda", "Agenda"},
                {"clock", "Hora con foto"},
                {"search", "Buscar aplicaciones", 292, 54},
                {"calc", "Calculadora", 216, 280},
                {"convert", "Conversor de unidades"},
                {"timer", "Cronómetro", 140},
                {"world", "Reloj mundial"},
                {"gif", "GIF en bucle", 292, 292},
                {"dict", "Diccionarios", 292, 92},
                {"contacts", "Contactos"},
                {"flight", "Seguimiento de vuelos", 292, 180},
                {"google", "Google", 292, 80},
                {"stock", "Bolsa", 292, 200},
                {"tiles", "Mosaico", 216, 248},
                {"mines", "Buscaminas", 216, 248},
                {"translate", "Traductor", 292, 180},
                {"web", "Web", 292, 92},
                {"subscriptions", "Suscripciones"}};
map<string, pair<string, string>> cities = {
    {"Buenos Aires", {"-34.60", "-58.38"}}, {"Córdoba", {"-31.42", "-64.19"}},
    {"Rosario", {"-32.95", "-60.65"}},      {"Mendoza", {"-32.89", "-68.84"}},
    {"Bariloche", {"-41.13", "-71.31"}},    {"Salta", {"-24.78", "-65.41"}},
    {"Ushuaia", {"-54.80", "-68.30"}},      {"Mar del Plata", {"-38.0", "-57.55"}}};
J prefs;
string path, city, forecast = "—°", condition = "Cargando…", song = "Abrir Música", artist, thumbnail;
struct Dia {
    string nombre, maxima;
    int codigo;
};
vector<Dia> dias;
int codigo = -1;
bool dark = false, playing = false;
GdkRGBA tint;
GdkPixbuf *photo = nullptr;
GdkPixbuf *album = nullptr;
double positionMusic = 0;
int albumColor = 0xff3b70;
GActionGroup *musicApp = nullptr;
guint clock_source = 0;
gint64 elapsed = 0, started = 0;
GdkRectangle screen;
vector<pair<string, double>> meters;

bool flag(string k) {
    auto v = get(prefs, k);
    return v ? json_object_get_boolean(v)
             : k == "month" || k == "photo" || k == "dial" || k == "stats" || k == "follow";
}
string pref(string k) { return str(get(prefs, k)); }
void load() {
    if (prefs)
        json_object_put(prefs);
    prefs = obj(path);
    char *name = nullptr;
    g_object_get(gtk_settings_get_default(), "gtk-theme-name", &name, nullptr);
    auto theme = norm(take(name));
    // Incluye variantes oscuras de un tema que conserva el mismo nombre.
    if (auto variant = g_getenv("GTK_THEME"))
        theme = norm(variant);
    dark = flag("follow") ? theme.find("dark") != string::npos : flag("dark");
    string wall = trim(readfile(conf + "paisaje"));
    if (wall.empty() || wall.find('/') != string::npos)
        wall = "FitzRoy";
    if (!gdk_rgba_parse(&tint, readfile(base + "vistas/" + wall + ".color").c_str()))
        gdk_rgba_parse(&tint, "#a9d9fb");
    if (photo)
        g_object_unref(photo);
    photo = nullptr;
    for (auto f : {pref("image"), base + "vistas/Bariloche.jpg", base + "Bariloche.jpg"})
        if (!f.empty() &&
            (photo = gdk_pixbuf_new_from_file_at_scale(f.c_str(), 480, 480, true, nullptr)))
            break;
    string nueva = pref("city");
    if (!cities.count(nueva))
        nueva = "Buenos Aires";
    if (city != nueva) {
        dias.clear();
        codigo = -1;
        forecast = "—°";
        condition = "Cargando…";
    }
    city = nueva;
    meters = resources();
}
void arrange();
string size_name(string k) {
    string s = str(get(get(prefs, "sizes"), k));
    if (k == "gif")
        return s == "1x1" || s == "4x4" ? s : "2x2";
    return s == "small" || s == "large" ? s : "medium";
}
double size_factor(Card &c) {
    if (c.key == "gif") {
        string s = size_name("gif");
        return s == "1x1" ? 140. / 292. : s == "4x4" ? 596. / 292. : 1.;
    }
    string s = size_name(c.key);
    return s == "small" ? .78 : s == "large" ? 1.32 : 1.;
}
using Sizes = vector<pair<string, string>>;
const Sizes &sizesFor(const string &key) {
    static const Sizes regular = {{"Pequeño", "small"}, {"Mediano", "medium"}, {"Grande", "large"}};
    static const Sizes gif = {{"1 × 1", "1x1"}, {"2 × 2", "2x2"}, {"4 × 4", "4x4"}};
    return key == "gif" ? gif : regular;
}
void option(J config, string group, string key, J data) {
    auto dict = get(config, group);
    if (!json_object_is_type(dict, json_type_object)) {
        dict = json_object_new_object();
        put(config, group, dict);
    }
    put(dict, key, data);
}
void set_size(string k, string v) {
    option(prefs, "sizes", k, json_object_new_string(v.c_str()));
    save(prefs, path);
    arrange();
}
void redraw(string k);
#include "gif.hpp"
map<string, consultas::Resultado> resultados;
map<string, unsigned> solicitudes;
#include "dashboard.hpp"

cairo_surface_t *noise = nullptr;
cairo_pattern_t *noise_pattern() {
    if (!noise) {
        noise = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 96, 96);
        auto *data = cairo_image_surface_get_data(noise);
        int stride = cairo_image_surface_get_stride(noise);
        unsigned seed = 0x9e3779b9u;
        for (int y = 0; y < 96; y++)
            for (int x = 0; x < 96; x++) {
                seed ^= seed << 13;
                seed ^= seed >> 17;
                seed ^= seed << 5;
                int v = 96 + int(seed % 65);
                auto *p = data + y * stride + x * 4;
                p[0] = p[1] = p[2] = v;
                p[3] = 255;
            }
        cairo_surface_mark_dirty(noise);
    }
    auto pattern = cairo_pattern_create_for_surface(noise);
    cairo_pattern_set_extend(pattern, CAIRO_EXTEND_REPEAT);
    cairo_pattern_set_filter(pattern, CAIRO_FILTER_NEAREST);
    return pattern;
}
string profile() {
    string s = pref("profile");
    return s == "classic" ? "classic" : "modern";
}
bool classic() { return profile() == "classic"; }
void finish_card(cairo_t *cr, double w, double h, bool dark, bool media = false) {
    bool cl = classic();
    if (media && cl) {
        // Paspartú sobre la foto o el cuadro animado.
        rrect(cr, 3, 3, w - 6, h - 6, 20);
        cairo_set_source_rgba(cr, .98, .96, .90, .92);
        cairo_set_line_width(cr, 5);
        cairo_stroke(cr);
    }
    if (!media && cl) {
        auto gloss = cairo_pattern_create_linear(0, 0, 0, h);
        cairo_pattern_add_color_stop_rgba(gloss, 0, 1, 1, 1, dark ? .10 : .18);
        cairo_pattern_add_color_stop_rgba(gloss, .25, 1, 1, 1, 0);
        cairo_pattern_add_color_stop_rgba(gloss, .65, 0, 0, 0, 0);
        cairo_pattern_add_color_stop_rgba(gloss, 1, 0, 0, 0, dark ? .13 : .09);
        cairo_set_source(cr, gloss);
        cairo_paint(cr);
        cairo_pattern_destroy(gloss);
        auto grain = noise_pattern();
        cairo_set_operator(cr, CAIRO_OPERATOR_OVERLAY);
        cairo_set_source(cr, grain);
        cairo_paint_with_alpha(cr, .06);
        cairo_pattern_destroy(grain);
        cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    }
    double r = max(0., min(23., min(w, h) / 2.));
    // Borde exterior
    rrect(cr, .5, .5, w - 1, h - 1, max(0., r - .5));
    cairo_set_source_rgba(cr, 0, 0, 0, cl ? (dark ? .58 : .28) : (dark ? .50 : .18));
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
    // Bisel interior (liquid glass = más brillo; clásico = más metálico)
    auto rim = cairo_pattern_create_linear(0, 0, 0, h);
    if (cl) {
        cairo_pattern_add_color_stop_rgba(rim, 0, 1, 1, 1, dark ? .42 : .82);
        cairo_pattern_add_color_stop_rgba(rim, .12, 1, 1, 1, dark ? .14 : .30);
        cairo_pattern_add_color_stop_rgba(rim, .5, 1, 1, 1, .04);
        cairo_pattern_add_color_stop_rgba(rim, 1, 0, 0, 0, dark ? .35 : .24);
    } else {
        cairo_pattern_add_color_stop_rgba(rim, 0, 1, 1, 1, media ? .55 : .82);
        cairo_pattern_add_color_stop_rgba(rim, .28, 1, 1, 1, .22);
        cairo_pattern_add_color_stop_rgba(rim, .68, 1, 1, 1, .06);
        cairo_pattern_add_color_stop_rgba(rim, 1, .75, .88, 1, dark ? .28 : .22);
    }
    rrect(cr, 1.1, 1.1, w - 2.2, h - 2.2, max(0., r - 1.1));
    cairo_set_source(cr, rim);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
    cairo_pattern_destroy(rim);
    if (cl && !media) {
        // Filete interno tipo Mountain Lion.
        rrect(cr, 3.5, 3.5, w - 7, h - 7, max(0., r - 3.5));
        cairo_set_source_rgba(cr, 1, 1, 1, dark ? .08 : .35);
        cairo_set_line_width(cr, 1);
        cairo_stroke(cr);
    }
}

void paint(cairo_t *cr, Card &c, bool glass, bool preview = false) {
    int w = c.w, h = c.h;
    auto k = c.key;
    static const Materiales materiales(::base + "materiales.jpg");
    using M = Material;
    bool cl = classic();
    auto textura = [&](M m, double alpha) {
        if (cl)
            materiales.pintar(cr, m, 0, 0, w, h, alpha);
    };
    time_t t = time(nullptr);
    tm now = *localtime(&t);
    static const char *semana[] = {"Domingo", "Lunes", "Martes", "Miércoles", "Jueves", "Viernes", "Sábado"};
    static const char *meses[] = {"Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio",
                                  "Julio", "Agosto", "Septiembre", "Octubre", "Noviembre", "Diciembre"};
    auto date = [&](const char *f) {
        char buf[128] = {};
        strftime(buf, sizeof buf, f, &now);
        return string(buf);
    };
    cairo_save(cr);
    rounded(cr, w, h);
    cairo_clip(cr);
    auto color = [&](int rgb, double alpha = 1.) {
        cairo_set_source_rgba(cr, ((rgb >> 16) & 255) / 255., ((rgb >> 8) & 255) / 255.,
                              (rgb & 255) / 255., alpha);
    };
    int fg = dark ? 0xffffff : 0x152033;
    auto disk = [&](double x, double y, double r, int col, double alpha = 1.) {
        cairo_new_path(cr);
        cairo_arc(cr, x, y, r, 0, 2 * G_PI);
        color(col, alpha);
        cairo_fill(cr);
    };
    auto txt = [&](string s, double x, double y, int size, int col = -1, int limit = 0,
                   int align = 0) {
        auto l = pango_cairo_create_layout(cr);
        auto font = pango_font_description_from_string(size >= 30 ? "Inter" : "Inter SemiBold");
        pango_font_description_set_absolute_size(font, size * PANGO_SCALE);
        pango_layout_set_font_description(l, font);
        pango_font_description_free(font);
        pango_layout_set_text(l, s.c_str(), -1);
        if (limit) {
            pango_layout_set_width(l, limit * PANGO_SCALE);
            pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
            pango_layout_set_alignment(l, align == 1   ? PANGO_ALIGN_LEFT
                                          : align == 2 ? PANGO_ALIGN_RIGHT
                                                       : PANGO_ALIGN_CENTER);
        }
        int a, b;
        pango_layout_get_pixel_size(l, &a, &b);
        color(col < 0 ? fg : col);
        double x0 = limit ? (align == 1 ? x : align == 2 ? x - limit : x - limit / 2.)
                          : (align == 1 ? x : align == 2 ? x - a : x - a / 2.);
        cairo_move_to(cr, x0, y - b / 2.);
        pango_cairo_show_layout(cr, l);
        cairo_new_path(cr);
        g_object_unref(l);
    };
    auto base = cairo_pattern_create_linear(0, 0, w * .35, h);
    Superficie placa{cl};
    double alpha = glass ? (cl ? .97 : dark ? .90 : .88) : 1.;
    if (cl) {
        if (dark) {
            cairo_pattern_add_color_stop_rgba(base, 0, .30, .32, .36, alpha);
            cairo_pattern_add_color_stop_rgba(base, 1, .17, .18, .21, alpha);
        } else {
            cairo_pattern_add_color_stop_rgba(base, 0, .93, .93, .91, alpha);
            cairo_pattern_add_color_stop_rgba(base, 1, .74, .76, .79, alpha);
        }
    } else if (dark) {
        cairo_pattern_add_color_stop_rgba(base, 0,  .115 + .12 * tint.red, .13 + .12 * tint.green,
                                          .155 + .12 * tint.blue, alpha);
        cairo_pattern_add_color_stop_rgba(base, 1, .06 + .12 * tint.red, .07 + .12 * tint.green,
                                          .10 + .12 * tint.blue, alpha);
    } else {
        cairo_pattern_add_color_stop_rgba(base, 0, min(1., .93 + .08 * tint.red),
                                          min(1., .94 + .08 * tint.green),
                                          min(1., .97 + .08 * tint.blue), alpha);
        cairo_pattern_add_color_stop_rgba(base, 1, .80 + .16 * tint.red, .83 + .16 * tint.green,
                                          .88 + .16 * tint.blue, alpha);
    }
    cairo_set_source(cr, base);
    cairo_paint(cr);
    cairo_pattern_destroy(base);
    if (cl && (k == "search" || k == "google" || k == "convert" || k == "stats" || k == "timer"))
        textura(M::Aluminio, dark ? .20 : .65);
    if (k == "month") {
        int suave = dark ? 0xbfc9d8 : 0x546079;
        int rojo = dark ? 0xff817b : 0xcd302c;
        if (cl) {
            // Hojas apiladas, lomo de color y anillas con reflejo metálico.
            int papel = dark ? 0x24262b : 0xfffcf5;
            for (int i = 2; i >= 0; --i) {
                soft_shadow(cr, 5, 6 + i*3, 282, 124, 14, .42, 3, 1);
                color(i ? (dark ? 0x42464e : 0xe3dfd6) : papel);
                rrect(cr, 5, 6 + i*3, 282, 124, 14);
                cairo_fill(cr);
            }
            cairo_save(cr);
            rrect(cr, 5, 6, 282, 124, 14);
            cairo_clip(cr);
            textura(dark ? M::Pizarra : M::Algodon, .26);
            placa(cr, 4, 5, 284, 28, 0, .88, .21, .17);
            materiales.pintar(cr, M::CueroRojo, 4, 5, 284, 28, .62);
            costura(cr, 8, 9, 276, 21, 8);
            cairo_restore(cr);
            for (int x : {23, 34, 97, 108, 184, 195, 258, 269}) {
                disk(x, 14, 3.6, 0x541b16);
                placa(cr, x-2, 2, 4, 13, 2, .73, .75, .77);
                color(0xffffff, .8);
                rrect(cr, x-1, 3, 1, 10, .5);
                cairo_fill(cr);
            }
            txt(semana[now.tm_wday], 66, 23, 12, 0xffffff);
            txt(meses[now.tm_mon] + date(" %Y"), 205, 23, 12, 0xffffff);
            txt(to_string(now.tm_mday), 66, 77, 62);
        } else {
            txt(semana[now.tm_wday], 62, 28, 15, rojo);
            txt(to_string(now.tm_mday), 62, 69, 56);
            txt(meses[now.tm_mon], 62, 110, 13, suave);
        }
        color(fg, .12);
        cairo_rectangle(cr, 122, cl ? 42 : 20, 1, cl ? 78 : 100);
        cairo_fill(cr);
        int year = now.tm_year + 1900, month = now.tm_mon + 1;
        set<int> marcas;
        for (auto &p : cobros::planes)
            marcas.insert(p.vence(year, month));
        if (cl)
            txt(marcas.count(now.tm_mday) ? "Cobro hoy" : "Hoy", 66, 113, 11, rojo);
        else if (marcas.count(now.tm_mday))
            disk(106, 26, 3, 0x1583ed);
        int first = ((now.tm_wday + 6) % 7 + 36 - now.tm_mday) % 7;
        int diasMes = g_date_get_days_in_month(GDateMonth(month), year);
        double paso = (cl ? 77. : 94.) / ((first + diasMes + 6) / 7);
        for (int i = 0; i < 7; i++)
            txt(string(1, "LMXJVSD"[i]), 144 + i*20, cl ? 43 : 21, 10, i >= 5 ? rojo : suave);
        for (int n = 1; n <= diasMes; n++) {
            int day = first + n - 1, x = 144 + day % 7 * 20;
            double y = (cl ? 50 : 31) + (day / 7 + .5) * paso;
            bool hoy = n == now.tm_mday;
            if (hoy)
                disk(x, y, min(8., paso/2), 0xcc352e);
            if (marcas.count(n))
                disk(x+8, y-4, 2, dark ? 0x6abaff : 0x0067cd);
            txt(to_string(n), x, y, cl ? 10 : 11, hoy ? 0xffffff : day % 7 >= 5 ? rojo : fg);
        }
    } else if (k == "subscriptions") {
        if (cl) {
            textura(M::CueroSuela, .96);
            costura(cr, 5, 5, w-10, h-10, 18);
            color(dark ? 0x1e2430 : 0xfff7e9);
            rrect(cr, 10, 9, w-20, h-18, 12);
            cairo_fill(cr);
            materiales.pintar(cr, dark ? M::Pizarra : M::Algodon, 10, 9, w-20, h-18, .38, 12);
        }
        auto ids = cobros::orden(now.tm_year+1900, now.tm_mon+1, now.tm_mday);
        txt("SUSCRIPCIONES", 18, 20, 11, -1, 132, 1);
        txt("Resta este mes", 274, 20, 11, dark ? 0xd1d7e4 : 0x48536a, 120, 2);
        if (ids.empty()) {
            txt(!cobros::legible ? "No se pudieron leer los datos" :
                cobros::planes.empty() ? "Agregá tu primera suscripción" : "Sin más cobros este mes",
                146, 69, 15, -1, 262);
            txt("Abrir calendario  ›", 146, 101, 13, dark ? 0x88caff : 0x0058bb);
        } else {
            auto suma = cobros::total(ids);
            txt(suma, 18, 47, suma.size() > 19 ? 15 : 23, -1, 256, 1);
            int y = 78;
            for (auto i : ids) {
                auto &p = cobros::planes[i];
                int dia = p.vence(now.tm_year+1900,now.tm_mon+1);
                disk(28,y,10, dia == now.tm_mday ? 0xc73632 : 0x1867bc);
                txt(to_string(dia),28,y,10,0xffffff);
                txt(p.nombre,46,y,12,-1, cobros::precio(p).size() <= 11 ? 139 : 105,1);
                txt(cobros::precio(p),274,y,11,-1,120,2);
                y += 25;
                if (y > 110)
                    break;
            }
            if (ids.size() > 2)
                txt("Ver " + to_string(ids.size()-2) + " más  ›", 274,120,10,-1,120,2);
        }
    } else if (k == "dial") {
        bool noche = dark && !cl;
        if (cl) {
            nogal(cr, ::base + "nogal.jpg", w, h, .94);
            disk(70, 70, 68, 0xc6a16b);
            disk(70, 69.5, 66, 0x191b22);
            disk(70, 69, 62, 0xf7f6f1);
            materiales.pintar(cr, M::Marmol, 8, 7, 124, 124, .64, 62);
            auto edge = cairo_pattern_create_radial(70, 69, 46, 70, 69, 62);
            cairo_pattern_add_color_stop_rgba(edge, 0, 0, 0, 0, 0);
            cairo_pattern_add_color_stop_rgba(edge, 1, .15, .09, .02, .22);
            cairo_set_source(cr, edge);
            cairo_arc(cr, 70, 69, 62, 0, 2 * G_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(edge);
        }
        for (int i = 0; i < 60; i++) {
            double a = i * G_PI / 30;
            double r1 = i % 5 == 0 ? 52 : 56.5, r2 = 58;
            color(i % 5 == 0 ? (noche ? 0xffffff : 0x242936) : 0x8f94a0, i % 5 == 0 ? .9 : .55);
            cairo_set_line_width(cr, i % 5 == 0 ? 1.6 : .9);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_move_to(cr, 70 + r1 * sin(a), 69 - r1 * cos(a));
            cairo_line_to(cr, 70 + r2 * sin(a), 69 - r2 * cos(a));
            cairo_stroke(cr);
        }
        for (int i = 1; i <= 12; i++) {
            double a = i * G_PI / 6;
            txt(to_string(i), 70 + 44 * sin(a), 69 - 44 * cos(a), cl ? 11 : 13, noche ? 0xffffff : 0x202532);
        }
        auto hand = [&](double a, double len, double width, int col, double alpha = 1.,
                        double tail = 0) {
            color(col, alpha);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_set_line_width(cr, width);
            cairo_move_to(cr, 70 - tail * sin(a), 69 + tail * cos(a));
            cairo_line_to(cr, 70 + len * sin(a), 69 - len * cos(a));
            cairo_stroke(cr);
        };
        double ah = (now.tm_hour % 12 + now.tm_min / 60.) * G_PI / 6;
        double am = (now.tm_min + now.tm_sec / 60.) * G_PI / 30;
        double as = now.tm_sec * G_PI / 30;
        hand(ah, 27, 5, 0, .16, 2);
        hand(am, 43, 3.4, 0, .14, 2);
        hand(ah, 27, 4.6, noche ? 0xffffff : 0x1d2230);
        hand(am, 43, 2.8, noche ? 0xffffff : 0x1d2230);
        hand(as, 47, 1.5, 0xff6a3d, 1, 11);
        disk(70, 69, 4.8, 0xff6a3d);
        disk(70, 69, 2, 0xffffff, .92);
    } else if (k == "photo" || k == "clock") {
        if (photo) {
            double a = gdk_pixbuf_get_width(photo), b = gdk_pixbuf_get_height(photo),
                   s = max(w / a, h / b);
            cairo_save(cr);
            cairo_scale(cr, s, s);
            gdk_cairo_set_source_pixbuf(cr, photo, (w / s - a) / 2, (h / s - b) / 2);
            cairo_paint(cr);
            cairo_restore(cr);
        } else {
            auto g = cairo_pattern_create_linear(0, 0, w, h);
            cairo_pattern_add_color_stop_rgb(g, 0, .22, .42, .62);
            cairo_pattern_add_color_stop_rgb(g, 1, .10, .18, .30);
            cairo_set_source(cr, g);
            cairo_paint(cr);
            cairo_pattern_destroy(g);
            color(0xffffff, .22);
            cairo_arc(cr, w * .68, h * .34, min(w, h) * .11, 0, 2 * G_PI);
            cairo_fill(cr);
            cairo_move_to(cr, w * .12, h * .78);
            cairo_line_to(cr, w * .38, h * .46);
            cairo_line_to(cr, w * .58, h * .68);
            cairo_line_to(cr, w * .72, h * .54);
            cairo_line_to(cr, w * .9, h * .78);
            cairo_close_path(cr);
            cairo_fill(cr);
            if (k == "photo")
                txt("Foto", w / 2., h * .88, 12, 0xffffff, 0, 0);
        }
        if (k == "clock") {
            auto scrim = cairo_pattern_create_linear(0, h * .30, 0, h);
            cairo_pattern_add_color_stop_rgba(scrim, 0, 0, 0, 0, 0);
            cairo_pattern_add_color_stop_rgba(scrim, 1, 0, 0, 0, .72);
            cairo_set_source(cr, scrim);
            cairo_paint(cr);
            cairo_pattern_destroy(scrim);
            auto top = cairo_pattern_create_linear(0, 0, 0, h * .34);
            cairo_pattern_add_color_stop_rgba(top, 0, 0, 0, 0, .26);
            cairo_pattern_add_color_stop_rgba(top, 1, 0, 0, 0, 0);
            cairo_set_source(cr, top);
            cairo_paint(cr);
            cairo_pattern_destroy(top);
            fg = 0xffffff;
            txt(semana[now.tm_wday], 18, 88, 18, 0xffffff, 140, 1);
            txt(to_string(now.tm_mday) + " de " + norm(meses[now.tm_mon]), 18, 111, 12, 0xffffff, 140, 1);
            txt(date("%H:%M"), 274, 100, 38, 0xffffff, 0, 2);
        }
    } else if (k == "stats") {
        if (!meters.empty()) {
            int i = 0;
            for (auto [name, v] : meters) {
                double x = 292 * (i++ + .5) / meters.size();
                double y = 59, r = 35, pct = clamp(v, 0., 1.);
                if (cl) {
                    soft_shadow(cr, x-42, y-42, 84, 84, 42, .44, 4, 2);
                    disk(x, y, 42, dark ? 0x141922 : 0xf3f4f6);
                    materiales.pintar(cr, dark ? M::Pizarra : M::Marmol, x-42, y-42, 84, 84, .58, 42);
                }
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                cairo_new_path(cr);
                cairo_set_line_width(cr, 7);
                color(fg, .10);
                cairo_arc(cr, x, y, r, 0, 2 * G_PI);
                cairo_stroke(cr);
                int acento = name == "Memoria" ? (dark ? 0x6bc7ff : 0x1371ca)
                            : name == "Espacio" ? (dark ? 0xbca3ff : 0x784ac7)
                            : pct < .20 ? 0xe24832 : 0x159761;
                if (pct > .001) {
                    cairo_new_path(cr);
                    cairo_set_line_width(cr, 13);
                    color(acento, .14);
                    cairo_arc(cr, x, y, r, -G_PI_2, 2 * G_PI * pct - G_PI_2);
                    cairo_stroke(cr);
                    cairo_new_path(cr);
                    cairo_set_line_width(cr, 7);
                    color(acento);
                    cairo_arc(cr, x, y, r, -G_PI_2, 2 * G_PI * pct - G_PI_2);
                    cairo_stroke(cr);
                }
                txt(to_string(int(round(pct * 100))) + "%", x, y, 18);
                txt(name, x, 116, 12, dark ? 0xdee5ee : 0x374253);
            }
            for (size_t j = 1; j < meters.size(); ++j) {
                color(fg, .10);
                cairo_rectangle(cr, round(292. * j / meters.size()), 34, 1, 72);
                cairo_fill(cr);
            }
        }
    } else if (k == "note") {
        auto g = cairo_pattern_create_linear(0, 0, w * .25, h);
        cairo_pattern_add_color_stop_rgb(g, 0, .98, .94, .79);
        cairo_pattern_add_color_stop_rgb(g, 1, .93, .85, .62);
        cairo_set_source(cr, g);
        cairo_paint(cr);
        cairo_pattern_destroy(g);
        if (!cl) {
            color(dark ? 0x342e22 : 0xfff6d8);
            cairo_paint(cr);
        }
        if (cl) {
            textura(M::Corcho, .96);
            soft_shadow(cr, 9, 7, w-18, h-15, 10, .64, 6, 3);
            color(0xffedaa);
            rrect(cr, 9, 7, w-18, h-15, 10);
            cairo_fill(cr);
            materiales.pintar(cr, M::Reciclado, 9, 7, w-18, h-15, .32, 10);
            disk(w-29, 20, 6, 0x643814, .45);
            disk(w-30, 18, 5, 0xbd3924);
            disk(w-31, 16, 2, 0xffffff, .6);
        }
        color(0xf0b232, cl ? 0 : .85);
        cairo_rectangle(cr, 0, 0, w, 31);
        cairo_fill(cr);
        color(0x8a5a18, .18);
        cairo_rectangle(cr, cl ? 9 : 0, 31, cl ? w-18 : w, 1);
        cairo_fill(cr);
        for (int y = 59; cl && y < 131; y += 22) {
            color(0x8a5a18, .11);
            cairo_rectangle(cr, 9, y, w-18, 1);
            cairo_fill(cr);
        }
        color(0xd9775a, cl ? .16 : 0);
        cairo_rectangle(cr, 31, 32, 1, h - 40);
        cairo_fill(cr);
        txt(cl ? "NOTA" : "Nota adhesiva", cl ? 44 : 18, 17, cl ? 11 : 13, 0x54390d, 0, 1);
        auto l = pango_cairo_create_layout(cr);
        auto font = pango_font_description_from_string("Inter 15px");
        pango_layout_set_font_description(l, font);
        pango_font_description_free(font);
        pango_layout_set_width(l, (cl ? 232 : 256) * PANGO_SCALE);
        pango_layout_set_height(l, -4);
        pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR);
        pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
        pango_layout_set_line_spacing(l, 1.16);
        bool vacia = pref("text").empty();
        pango_layout_set_text(l, vacia ? "Escribí una nota" : pref("text").c_str(), -1);
        if (dark && !cl)
            color(vacia ? 0xdbc99e : 0xfff7dd);
        else if (vacia)
            color(0x725627);
        else
            color(0x3a2e18);
        cairo_move_to(cr, cl ? 44 : 18, 40);
        pango_cairo_show_layout(cr, l);
        cairo_new_path(cr);
        g_object_unref(l);
    } else if (k == "agenda") {
        if (cl) {
            textura(dark ? M::Pizarra : M::Algodon, .62);
            materiales.pintar(cr, M::CueroSuela, 0, 0, w, 35, 1);
            color(0x341d0d, .42);
            cairo_rectangle(cr, 0, 0, w, 35);
            cairo_fill(cr);
            costura(cr, 6, 6, w-12, 25, 11);
        }
        int tintaSuave = dark ? 0xb8c0cf : 0x4d586b;
        txt(cl ? "AGENDA" : "Agenda", 20, 19, cl ? 11 : 14, cl ? 0xffffff : (dark ? 0x8ccaff : 0x1367c5), 0, 1);
        txt(date("%d/%m"), 272, 19, 11, cl ? 0xffffff : tintaSuave, 0, 2);
        color(fg, .10);
        cairo_rectangle(cr, 20, 34, 252, 1);
        cairo_fill(cr);
        int i = 0;
        bool vacia = pref("events").empty();
        for (auto s : split(vacia ? "" : pref("events"))) {
            if (trim(s).empty())
                continue;
            if (i == 3)
                break;
            int col = i == 0 ? 0xff5f57 : i == 1 ? 0x3b9cff : 0x2ecc8f;
            soft_shadow(cr, 20, 45 + i * 29, 3.5, 18, 1.8, .18, 3, 1);
            color(col);
            rrect(cr, 20, 45 + i * 29, 3.5, 18, 1.8);
            cairo_fill(cr);
            txt(s, 34, 54 + (i++) * 29, 14, -1, 236, 1);
        }
        if (vacia) {
            color(fg, .35);
            cairo_set_line_width(cr, 1.5);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_move_to(cr, 22, 54);
            cairo_line_to(cr, 30, 54);
            cairo_move_to(cr, 26, 50);
            cairo_line_to(cr, 26, 58);
            cairo_stroke(cr);
            txt("Agregá un evento", 38, 54, 14, tintaSuave, 220, 1);
            for (int y : {74, 103}) {
                color(fg, .09);
                cairo_rectangle(cr, 20, y, 252, 1);
                cairo_fill(cr);
            }
        }
    } else if (k == "weather") {
        auto g = cairo_pattern_create_linear(0, 0, 0, h);
        cairo_pattern_add_color_stop_rgb(g, 0, .13, .42, .78);
        cairo_pattern_add_color_stop_rgb(g, .55, .29, .62, .89);
        cairo_pattern_add_color_stop_rgb(g, 1, .10, .29, .52);
        cairo_set_source(cr, g);
        cairo_paint(cr);
        cairo_pattern_destroy(g);
        if (dark) {
            color(0x091b42, .58);
            cairo_paint(cr);
        }
        textura(M::Cielo, dark ? .44 : .9);
        color(0x082751, dark ? .32 : .40);
        cairo_paint(cr);
        auto glow = cairo_pattern_create_radial(238, 18, 0, 238, 18, 150);
        cairo_pattern_add_color_stop_rgba(glow, 0, 1, .92, .66, .26);
        cairo_pattern_add_color_stop_rgba(glow, 1, 1, .92, .66, 0);
        cairo_set_source(cr, glow);
        cairo_paint(cr);
        cairo_pattern_destroy(glow);
        fg = 0xffffff;
        auto icono = [&](double x, double y, double radio, int code) {
            if (code < 0)
                return;
            bool sol = code <= 2, nubes = code > 0, lluvia = (code >= 51 && code < 71) || (code >= 80 && code <= 82),
                 nieve = (code >= 71 && code <= 77) || (code >= 85 && code <= 86),
                 niebla = code == 45 || code == 48, tormenta = code >= 95;
            if (sol) {
                double sx = code == 0 ? x : x - radio * .28;
                double sy = code == 0 ? y : y - radio * .20;
                auto halo = cairo_pattern_create_radial(sx, sy, radio * .4, sx, sy, radio * 1.9);
                cairo_pattern_add_color_stop_rgba(halo, 0, 1, .85, .45, .45);
                cairo_pattern_add_color_stop_rgba(halo, 1, 1, .85, .45, 0);
                cairo_set_source(cr, halo);
                cairo_arc(cr, sx, sy, radio * 1.9, 0, 2 * G_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(halo);
                disk(sx, sy, radio * .62, 0xffc94a);
                disk(sx - radio * .12, sy - radio * .14, radio * .46, 0xffe18a);
            }
            if (nubes) {
                double cx = code <= 2 ? x + radio * .10 : x;
                double cy = code <= 2 ? y + radio * .08 : y;
                disk(cx + radio * .32, cy + radio * .06, radio * .60, 0xf2f7fd);
                disk(cx - radio * .40, cy + radio * .18, radio * .48, 0xffffff);
                disk(cx + radio * .66, cy + radio * .24, radio * .42, 0xffffff);
                color(0xe9f2fb, .96);
                rrect(cr, cx - radio * .82, cy + radio * .16, radio * 1.78, radio * .48,
                      radio * .24);
                cairo_fill(cr);
            }
            if (niebla) {
                color(0xffffff, .78);
                cairo_set_line_width(cr, max(1., radio * .14));
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                for (int k = -1; k <= 1; k++) {
                    cairo_move_to(cr, x - radio * .7, y + radio * (.45 + k * .35));
                    cairo_line_to(cr, x + radio * .7, y + radio * (.45 + k * .35));
                    cairo_stroke(cr);
                }
            }
            if (lluvia || tormenta)
                for (int i : {-1, 0, 1}) {
                    color(0xbfe6ff);
                    cairo_set_line_width(cr, max(1., radio * .14));
                    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                    cairo_move_to(cr, x + i * radio * .5, y + radio * .78);
                    cairo_line_to(cr, x + i * radio * .38, y + radio * 1.12);
                    cairo_stroke(cr);
                }
            if (nieve)
                for (int i : {-1, 0, 1})
                    disk(x + i * radio * .5, y + radio * .94, max(1., radio * .11), 0xffffff);
            if (tormenta) {
                color(0xffd85c);
                cairo_move_to(cr, x + radio * .10, y + radio * .42);
                cairo_line_to(cr, x - radio * .14, y + radio * .84);
                cairo_line_to(cr, x + radio * .08, y + radio * .84);
                cairo_line_to(cr, x - radio * .06, y + radio * 1.18);
                cairo_line_to(cr, x + radio * .28, y + radio * .74);
                cairo_line_to(cr, x + radio * .06, y + radio * .74);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
        };
        txt(city, 20, 24, 16, 0xffffff, 130, 1);
        txt(preview && condition == "Cargando…" ? "Pronóstico local" : condition, 20, 45, 12, 0xdbe9f8, 130, 1);
        if (codigo >= 0)
            icono(176, 40, 18, codigo);
        else if (preview)
            icono(230, 39, 26, 2);
        if (codigo >= 0 || !preview)
            txt(forecast, 272, 39, forecast.size() > 4 ? 30 : 38, 0xffffff, 90, 2);
        color(0xffffff, .18);
        cairo_rectangle(cr, 18, 78, 256, 1);
        cairo_fill(cr);
        if (dias.empty()) {
            txt(preview && condition == "Cargando…" ? "Máximas de cinco días" :
                condition == "Cargando…" ? "Cargando pronóstico…" : "Reintentar",
                146, 105, 12, 0xe4effb);
            txt("Open-Meteo", 146, 125, 10, 0xbfd7ef);
        }
        for (size_t i = 0; i < dias.size() && i < 5; i++) {
            int x = 18 + int(256 * (i + .5) / 5);
            txt(dias[i].nombre, x, 93, 9, 0xd6e6f7);
            icono(x, 108, 7.5, dias[i].codigo);
            txt(dias[i].maxima, x, 126, 12, 0xffffff);
        }
    } else if (k == "music") {
        auto g = cairo_pattern_create_linear(0, 0, w * .5, h);
        cairo_pattern_add_color_stop_rgb(g, 0, .16, .17, .23);
        cairo_pattern_add_color_stop_rgb(g, 1, .055, .06, .09);
        cairo_set_source(cr, g);
        cairo_paint(cr);
        cairo_pattern_destroy(g);
        if (cl) {
            nogal(cr, ::base + "nogal.jpg", w, h, .62);
            materiales.pintar(cr, M::Rejilla, 10, 14, 84, 84, .82, 12);
            for (int x : {18, 86})
                for (int y : {22, 90}) {
                    disk(x, y, 3, 0xbabbbe);
                    color(0x303238);
                    cairo_rectangle(cr, x-2, y-.5, 4, 1);
                    cairo_fill(cr);
                }
        }
        auto halo = cairo_pattern_create_radial(52, 62, 0, 52, 62, cl ? 100 : 280);
        cairo_pattern_add_color_stop_rgba(halo, 0, (albumColor >> 16) / 255., ((albumColor >> 8) & 255) / 255.,
                                          (albumColor & 255) / 255., cl ? .26 : .68);
        cairo_pattern_add_color_stop_rgba(halo, 1, 1, .36, .32, 0);
        cairo_set_source(cr, halo);
        cairo_paint(cr);
        cairo_pattern_destroy(halo);
        fg = 0xffffff;
        cairo_save(cr);
        cairo_translate(cr, 0, -6);
        soft_shadow(cr, 19, 29, 66, 66, 33, .45, 7, 3);
        disk(52, 62, 33, 0x2c2f3b);
        disk(52, 62, 30, 0x181a23);
        for (double r : {15., 19., 23., 26.}) {
            color(0xffffff, r > 24 ? .06 : .10);
            cairo_new_path(cr);
            cairo_set_line_width(cr, .9);
            cairo_arc(cr, 52, 62, r, 0, 2 * G_PI);
            cairo_stroke(cr);
        }
        auto label = cairo_pattern_create_linear(0, 52, 0, 72);
        cairo_pattern_add_color_stop_rgb(label, 0, .99, .44, .40);
        cairo_pattern_add_color_stop_rgb(label, 1, .86, .24, .22);
        cairo_set_source(cr, label);
        cairo_arc(cr, 52, 62, 11, 0, 2 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(label);
        disk(52, 62, 3, 0x0f1118);
        color(0xffffff, .20);
        cairo_set_line_width(cr, 1.4);
        cairo_arc(cr, 52, 62, 27.5, -2.5, -1.2);
        cairo_stroke(cr);
        cairo_restore(cr);
        if (album) {
            cairo_save(cr);
            rrect(cr, 16, 20, 72, 72, 10);
            cairo_clip(cr);
            cairo_translate(cr, 16, 20);
            cairo_scale(cr, 72. / gdk_pixbuf_get_width(album), 72. / gdk_pixbuf_get_height(album));
            gdk_cairo_set_source_pixbuf(cr, album, 0, 0);
            cairo_paint(cr);
            cairo_restore(cr);
        }
        txt("MÚSICA", 102, 24, 10, 0xf9e7e7, 0, 1);
        txt(song, 102, 45, 16, 0xffffff, 172, 1);
        txt(artist.empty() ? "Archivos y carpetas" : playing ? artist : "En pausa", 102, 64, 11,
            0xeadde3, 172, 1);
        color(0xffffff, .10);
        cairo_rectangle(cr, 102, 80, 172, 1);
        cairo_fill(cr);
        if (positionMusic > 0) {
            color(0xffffff);
            rrect(cr, 102, 79, 172 * positionMusic, 3, 1.5);
            cairo_fill(cr);
        }
        txt("Anterior", 48, 111, 12, 0xe3e6ea);
        txt("Siguiente", 244, 111, 12, 0xe3e6ea);
        soft_shadow(cr, 131, 97, 30, 30, 15, .38, 5, 2);
        auto boton = cairo_pattern_create_linear(0, 97, 0, 127);
        cairo_pattern_add_color_stop_rgb(boton, 0, 1, .42, .37);
        cairo_pattern_add_color_stop_rgb(boton, 1, .86, .24, .22);
        cairo_set_source(cr, boton);
        cairo_arc(cr, 146, 112, 15, 0, 2 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(boton);
        color(0xffffff);
        if (playing) {
            rrect(cr, 141, 105.5, 4, 13, 1.6);
            cairo_fill(cr);
            rrect(cr, 147, 105.5, 4, 13, 1.6);
            cairo_fill(cr);
        } else {
            cairo_move_to(cr, 142, 105.5);
            cairo_line_to(cr, 152.5, 112);
            cairo_line_to(cr, 142, 118.5);
            cairo_close_path(cr);
            cairo_fill(cr);
        }
    } else if (k == "timer") {
        int n = (elapsed + (started ? g_get_monotonic_time() - started : 0)) / G_USEC_PER_SEC;
        int tintaSuave = dark ? 0xaeb7c8 : 0x566175;
        txt("CRONÓMETRO", 70, 22, 10, cl ? fg : tintaSuave);
        auto tiempo = n >= 3600 ? take(g_strdup_printf("%d:%02d:%02d", n/3600, n/60%60, n%60))
                                : take(g_strdup_printf("%02d:%02d", n / 60, n % 60));
        if (cl) {
            placa(cr, 10, 35, 120, 44, 10, .09, .12, .14);
            materiales.pintar(cr, M::Carbono, 10, 35, 120, 44, .26, 10);
        }
        txt(tiempo, 70, 57, n >= 3600 ? 22 : 30, cl ? 0xc7ffa0 : -1, 114);
        color(fg, .10);
        cairo_rectangle(cr, 20, 83, 100, 1);
        cairo_fill(cr);
        soft_shadow(cr, 12, 95, 56, 28, 14, .18, 4, 1);
        if (started)
            placa(cr, 12, 95, 56, 28, 14, .62, .62, .68, .22);
        else
            placa(cr, 12, 95, 56, 28, 14, dark ? .74 : .06, dark ? .94 : .56,
                         dark ? .42 : .36, 1);
        txt(started ? "Pausa" : "Iniciar", 40, 109, 11,
            started ? fg : (dark ? 0x122016 : 0xffffff));
        placa(cr, 72, 95, 56, 28, 14, dark ? .16 : .32, dark ? .17 : .34,
                     dark ? .22 : .42, dark ? .55 : .12);
        txt("Reiniciar", 100, 109, 11, dark ? 0xc3cad8 : 0x4d586b);
    } else if (k == "search") {
        int tintaSuave = dark ? 0xaeb7c8 : 0x566175;
        soft_shadow(cr, 8, 8, 276, 38, 19, .16, 4, 1);
        placa(cr, 8, 8, 276, 38, 19, dark ? .18 : .98, dark ? .20 : .98,
                     dark ? .26 : 1., dark ? .72 : .96);
        color(dark ? 0xc3cad8 : 0x4d586b);
        cairo_set_line_width(cr, 2);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_arc(cr, 28, 26, 6.5, 0, 2 * G_PI);
        cairo_stroke(cr);
        cairo_move_to(cr, 33, 31);
        cairo_line_to(cr, 37, 35);
        cairo_stroke(cr);
        txt("Buscar aplicaciones", 46, 27, 14, tintaSuave, 150, 1);
        placa(cr, 224, 16, 48, 22, 7, dark ? .26 : .90, dark ? .28 : .92,
                     dark ? .34 : .95, 1);
        txt("Abrir", 248, 27, 11, dark ? 0xc3cad8 : 0x5b6577);
    } else
        dashboard(cr, k, w, h, color, disk, txt, placa, materiales);
    bool media = k == "photo" || k == "clock" || k == "gif";
    finish_card(cr, w, h, dark, media);
    if (media && cl) {
        cairo_save(cr);
        cairo_new_path(cr);
        rrect(cr, 1, 1, w-2, h-2, 22);
        rrect(cr, 6, 6, w-12, h-12, 17);
        cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
        cairo_clip(cr);
        textura(k == "gif" ? M::Aluminio : M::Algodon, .92);
        cairo_restore(cr);
    }
    cairo_restore(cr);
}
void redraw(string k) {
    for (auto &c : cards)
        if (c.key == k && c.tile)
            gtk_widget_queue_draw(c.tile);
}
void weather() {
    if (!flag("weather") || smoke)
        return;
    auto [lat, lon] = cities.at(city);
    string requested = city;
    run({"curl", "-fsS", "--max-time", "8", "--max-filesize", "65536",
         "https://api.open-meteo.com/v1/forecast?latitude=" + lat + "&longitude=" + lon +
             "&current=temperature_2m,weather_code&daily=temperature_2m_max,weather_code&forecast_days="
             "5&timezone=auto"},
        [requested](int err, string out) {
            if (requested != city)
                return;
            auto j = json_tokener_parse(out.c_str());
            auto cur = get(j, "current");
            auto temp = get(cur, "temperature_2m");
            dias.clear();
            codigo = -1;
            if (err || !consultas::numero(temp) || !consultas::numero(get(cur, "weather_code"))) {
                forecast = "—°";
                condition = "Sin datos";
            } else {
                forecast = to_string(int(round(json_object_get_double(temp)))) + "°";
                int code = json_object_get_int(get(cur, "weather_code"));
                codigo = code;
                auto daily = get(j, "daily");
                for (int i = 0; i < 5; i++) {
                    auto maxima = consultas::indice(get(daily, "temperature_2m_max"), i),
                         estado = consultas::indice(get(daily, "weather_code"), i);
                    auto fecha = str(consultas::indice(get(daily, "time"), i));
                    auto dt = g_date_time_new_from_iso8601((fecha + "T12:00:00Z").c_str(), nullptr);
                    if (!dt)
                        continue;
                    if (consultas::numero(maxima) && consultas::numero(estado))
                        dias.push_back({Strings{"LUN", "MAR", "MIÉ", "JUE", "VIE", "SÁB",
                                                "DOM"}[g_date_time_get_day_of_week(dt) - 1],
                                        to_string(int(round(json_object_get_double(maxima)))) + "°",
                                        json_object_get_int(estado)});
                    g_date_time_unref(dt);
                }
                condition = code == 0    ? "Despejado"
                            : code <= 2  ? "Sol y nubes"
                            : code == 3  ? "Nublado"
                            : code <= 48 ? "Niebla"
                            : code <= 57 ? "Llovizna"
                            : code <= 67 ? "Lluvia"
                            : code <= 77 ? "Nieve"
                            : code <= 82 ? "Chaparrones"
                            : code <= 86 ? "Nieve"
                                         : "Tormenta";
            }
            if (j)
                json_object_put(j);
            redraw("weather");
        });
}
string elegir_archivo(string titulo, string subtitulo, string accion, function<void(W)> filtro) {
    auto d = dialog(titulo, accion, subtitulo);
    auto mon = gdk_display_get_primary_monitor(gdk_display_get_default());
    if (!mon)
        mon = gdk_display_get_monitor(gdk_display_get_default(), 0);
    GdkRectangle r{};
    if (mon)
        gdk_monitor_get_workarea(mon, &r);
    gtk_window_set_default_size(GTK_WINDOW(d), r.width > 100 ? min(860, r.width - 100) : 760,
                                r.height > 120 ? min(620, r.height - 120) : 520);
    auto chooser = gtk_file_chooser_widget_new(GTK_FILE_CHOOSER_ACTION_OPEN);
    style(chooser, "modal-chooser");
    gtk_file_chooser_set_local_only(GTK_FILE_CHOOSER(chooser), true);
    auto folder = g_get_user_special_dir(G_USER_DIRECTORY_PICTURES);
    if (!folder || !g_file_test(folder, G_FILE_TEST_IS_DIR))
        folder = g_get_home_dir();
    if (folder && *folder)
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(chooser), folder);
    filtro(chooser);
    add(modal_body(d), chooser, true);
    auto update = [d, chooser] {
        char *f = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
        modal_sensitive(d, f && *f);
        g_free(f);
    };
    on(chooser, "selection-changed", update);
    on(chooser, "file-activated", [d, chooser] {
        char *f = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
        bool ok = f && *f;
        g_free(f);
        if (ok)
            gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_OK);
    });
    update();
    string result;
    if (accept(d))
        result = take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser)));
    gtk_widget_destroy(d);
    return result;
}

void guardar(string clave, string dato) { put(prefs, clave, json_object_new_string(dato.c_str())); }

void configurar(string k) {
    bool reloj = k == "world", calendario = k == "month";
    if (calendario || k == "subscriptions") {
        cobros::calendario(!calendario);
        redraw("month");
        redraw("subscriptions");
        return;
    }
    auto d = dialog(reloj ? "Reloj mundial" : "Contactos", "Guardar",
                    reloj ? "Elegí las dos ciudades que se muestran en el escritorio."
                          : "Elegí la ficha visible y editá sus datos.");
    auto col = modal_body(d);
    if (reloj) {
        gtk_window_set_default_size(GTK_WINDOW(d), 440, 310);
        auto card = add(col, box(true, 10));
        style(card, "settings-card");
        Strings nombres;
        for (auto &par : zonas)
            nombres.push_back(par.first);
        vector<W> campos;
        for (int i : {0, 1}) {
            auto lbl = add(card, label(i ? "Derecha" : "Izquierda"));
            style(lbl, "field-label");
            campos.push_back(add(
                card, combo(nombres, int(find(nombres.begin(), nombres.end(), ciudad(i)) - nombres.begin()))));
        }
        if (accept(d)) {
            for (int i : {0, 1})
                guardar("zone" + to_string(i), selected(campos[i]));
            save(prefs, path);
        }
    } else {
        gtk_window_set_default_size(GTK_WINDOW(d), 460, 470);
        Strings nombres, claves = {"person", "phone", "mail"};
        for (int i = 0; i < 12; i++) {
            string nombre = pref("person" + to_string(i));
            nombres.push_back(nombre.empty() ? "Ficha " + to_string(i + 1) : nombre);
        }
        auto card = add(col, box(true, 10));
        style(card, "settings-card");
        auto slotLabel = add(card, label("Contacto visible"));
        style(slotLabel, "field-label");
        auto lista = add(card, combo(nombres, clamp(atoi(pref("slot").c_str()), 0, 11)));
        vector<W> campos;
        for (auto s : {"Nombre", "Teléfono", "Correo"}) {
            auto lbl = add(card, label(s));
            style(lbl, "field-label");
            campos.push_back(add(card, entry(s)));
        }
        auto indice = [=] { return to_string(gtk_combo_box_get_active(GTK_COMBO_BOX(lista))); };
        auto cargar = [=] {
            for (int i = 0; i < 3; i++)
                gtk_entry_set_text(GTK_ENTRY(campos[i]), pref(claves[i] + indice()).c_str());
        };
        cargar();
        on(lista, "changed", cargar);
        if (accept(d)) {
            guardar("slot", indice());
            for (int i = 0; i < 3; i++)
                guardar(claves[i] + indice(), trim(value(campos[i])));
            save(prefs, path);
        }
    }
    gtk_widget_destroy(d);
}

void elegir_gif() {
    string nombre = elegir_archivo(
        "GIF en bucle",
        "Hasta 12 MB y 2048 × 2048 px · se reproduce en bucle en el escritorio.", "Elegir GIF",
        [](W chooser) {
            auto filtro = gtk_file_filter_new();
            gtk_file_filter_set_name(filtro, "Imágenes GIF");
            gtk_file_filter_add_mime_type(filtro, "image/gif");
            gtk_file_filter_add_pattern(filtro, "*.gif");
            gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(chooser), filtro);
        });
    if (nombre.empty())
        return;
    Animacion prueba;
    prueba.cargar(nombre, false);
    if (!prueba.datos) {
        auto d = dialog("No se pudo cargar el GIF", "Volver",
                        "Elegí un GIF válido de hasta 12 MB y 2048 × 2048 píxeles.", false);
        accept(d);
        gtk_widget_destroy(d);
        return;
    }
    prueba.detener();
    gif.cargar(nombre, true);
    if (gif.datos) {
        guardar("gif-file", nombre);
        save(prefs, path);
    }
    redraw("gif");
}

void elegir_motor(W w) {
    (void)w;
    auto d = dialog("Buscador", "Cerrar", "Elegí el motor de búsqueda para el widget Google.", false);
    gtk_window_set_default_size(GTK_WINDOW(d), 430, 520);
    auto list = add(modal_body(d), box(true, 8));
    auto actual = motor_actual().id;
    W selected_btn = nullptr;
    for (auto &m : motores) {
        auto item = gtk_button_new();
        style(item, "engine-row");
        if (actual == m.id) {
            style(item, "selected");
            selected_btn = item;
        }
        auto fila = box(false, 12);
        if (auto p = logo_motor(m)) {
            double s = min(22. / gdk_pixbuf_get_height(p), 104. / gdk_pixbuf_get_width(p));
            int lw = max(1, int(round(gdk_pixbuf_get_width(p) * s)));
            int lh = max(1, int(round(gdk_pixbuf_get_height(p) * s)));
            auto temp = gdk_pixbuf_scale_simple(p, lw, lh, GDK_INTERP_BILINEAR);
            auto img = gtk_image_new_from_pixbuf(temp);
            g_object_unref(temp);
            gtk_widget_set_size_request(img, 104, 24);
            gtk_widget_set_halign(img, GTK_ALIGN_CENTER);
            gtk_widget_set_valign(img, GTK_ALIGN_CENTER);
            add(fila, img);
        }
        auto nombre = add(fila, label(m.nombre), true);
        gtk_label_set_xalign(GTK_LABEL(nombre), 0);
        gtk_label_set_line_wrap(GTK_LABEL(nombre), false);
        if (actual == m.id) {
            auto marca = add(fila, label("✓"));
            style(marca, "engine-check");
        }
        gtk_container_add(GTK_CONTAINER(item), fila);
        on(item, "clicked", [m, d] {
            guardar("engine", m.id);
            save(prefs, path);
            redraw("google");
            gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_OK);
        });
        add(list, item);
    }
    gtk_widget_show_all(d);
    if (selected_btn)
        gtk_widget_grab_focus(selected_btn);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

void arrange();
void cerrar_panel(W w) {
    if (auto hijo = gtk_bin_get_child(GTK_BIN(w)))
        gtk_widget_destroy(hijo);
    gtk_window_set_accept_focus(GTK_WINDOW(w), true);
    gtk_window_set_keep_below(GTK_WINDOW(w), true);
    gtk_widget_set_has_tooltip(w, true);
    arrange();
}

W panel(W w, int ancho, int alto, string titulo = "", string subtitulo = "") {
    if (auto hijo = gtk_bin_get_child(GTK_BIN(w)))
        gtk_widget_destroy(hijo);
    auto ventana = GTK_WINDOW(w);
    gtk_window_set_accept_focus(ventana, true);
    gtk_window_set_keep_below(ventana, false);
    gtk_widget_set_has_tooltip(w, false);
    auto col = box(true, 10, 18);
    style(col, "widget-panel");
    gtk_container_add(GTK_CONTAINER(w), col);
    if (!titulo.empty()) {
        auto header = add(col, box(false, 10));
        auto titles = add(header, box(true, 2), true);
        auto heading = add(titles, label(titulo));
        style(heading, "panel-title");
        gtk_label_set_line_wrap(GTK_LABEL(heading), false);
        gtk_label_set_ellipsize(GTK_LABEL(heading), PANGO_ELLIPSIZE_END);
        if (!subtitulo.empty()) {
            auto sub = add(titles, label(subtitulo));
            style(sub, "panel-subtitle");
            gtk_label_set_line_wrap(GTK_LABEL(sub), false);
            gtk_label_set_ellipsize(GTK_LABEL(sub), PANGO_ELLIPSIZE_END);
        }
        auto close = add(header, gtk_button_new_from_icon_name("window-close-symbolic", GTK_ICON_SIZE_MENU));
        style(close, "panel-close");
        gtk_widget_set_valign(close, GTK_ALIGN_START);
        gtk_widget_set_tooltip_text(close, "Cerrar");
        atk_object_set_name(gtk_widget_get_accessible(close), "Cerrar");
        on(close, "clicked", [w] { cerrar_panel(w); });
    }
    int x, y;
    gtk_window_get_position(ventana, &x, &y);
    ancho = min(ancho, screen.width - 32);
    alto = min(alto, screen.height - 110);
    gtk_window_resize(ventana, ancho, alto);
    gtk_window_move(ventana, min(x, screen.x + screen.width - ancho - 16),
                    min(y, screen.y + screen.height - alto - 80));
    gtk_widget_realize(w);
    auto surf = cairo_image_surface_create(CAIRO_FORMAT_A8, ancho, alto);
    auto cr = cairo_create(surf);
    rrect(cr, 0, 0, ancho, alto, 22);
    cairo_fill(cr);
    auto region = gdk_cairo_region_create_from_surface(surf);
    gtk_widget_input_shape_combine_region(w, region);
    gtk_widget_shape_combine_region(w, gdk_screen_is_composited(gtk_widget_get_screen(w)) ? nullptr
                                                                                          : region);
    cairo_region_destroy(region);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
    gtk_widget_queue_draw(w);
    gtk_window_present(ventana);
    return col;
}

void consultar(string k);
void pagina_web(W w, string k, string url) {
    using Pagina = W (*)(const char *, W, W);
    static auto modulo = dlopen(
        (fs::canonical("/proc/self/exe").parent_path().parent_path() / "lib/fuyi/web-widget.so").c_str(),
        RTLD_NOW | RTLD_LOCAL);
    static auto crear = modulo ? reinterpret_cast<Pagina>(dlsym(modulo, "pagina")) : nullptr;
    string titulo = k == "google"   ? motor_actual().nombre
                    : k == "dict"   ? "Diccionarios"
                    : k == "flight" ? "Horarios de vuelo"
                                    : "Web";
    string host;
    if (auto u = g_uri_parse(url.c_str(), G_URI_FLAGS_NONE, nullptr)) {
        if (auto h = g_uri_get_host(u))
            host = h;
        g_uri_unref(u);
    }
    auto col = panel(w, 620, 490, titulo, host.empty() ? "Vista temporal dentro del widget" : host);
    auto fila = add(col, box(false, 8));
    auto atras = add(fila, gtk_button_new_with_label("‹"));
    style(atras, "panel-icon");
    gtk_widget_set_tooltip_text(atras, "Atrás");
    atk_object_set_name(gtk_widget_get_accessible(atras), "Atrás");
    auto estado = add(fila, label("Cargando…"), true);
    style(estado, "panel-status");
    gtk_label_set_ellipsize(GTK_LABEL(estado), PANGO_ELLIPSIZE_END);
    auto buscar = add(fila, button("Buscar", [k] { consultar(k); }));
    style(buscar, "panel-secondary");
    if (crear)
        add(col, crear(url.c_str(), estado, atras), true);
    else
        text(estado, "Falta WebKit");
    gtk_widget_show_all(col);
}
void pedir(string k, string q, string url) {
    unsigned id = ++solicitudes[k];
    resultados[k] = {q, "Cargando…", "", {}};
    redraw(k);
    run({"curl", "-fsS", "--max-time", "14", "--max-filesize", "524288", "-A", "Mozilla/5.0 FuyiOS",
         url},
        [=](int err, string datos) {
            if (id != solicitudes[k] || !flag(k))
                return;
            auto j = err ? nullptr : json_tokener_parse(datos.c_str());
            resultados[k] =
                j ? consultas::interpretar(k, q, j)
                  : consultas::Resultado{"Sin respuesta", "Revisá la conexión y reintentá.", "", {}};
            if (j)
                json_object_put(j);
            redraw(k);
        });
}
W tarjeta(string k) {
    for (auto &c : cards)
        if (c.key == k)
            return c.tile;
    return nullptr;
}
map<string, int> idioma;
map<string, string> ultimo;
void consultar(string k) {
    auto w = tarjeta(k);
    if (!w)
        return;
    auto &s = servicios.at(k);
    bool buscador = k == "google";
    string titulo = buscador ? motor_actual().nombre : s.titulo;
    string pista = buscador ? "Buscar en " + motor_actual().nombre : s.pista;
    auto col = panel(w, 410, 285, titulo, pista);
    auto campo = add(col, entry(pista));
    gtk_entry_set_max_length(GTK_ENTRY(campo), k == "translate" ? 400 : 512);
    gtk_entry_set_text(GTK_ENTRY(campo), (ultimo.count(k) ? ultimo[k] : pref("query-" + k)).c_str());
    W opciones = nullptr;
    if (k == "translate")
        opciones = add(col, combo({"Al español", "Al inglés", "Al portugués", "Al francés",
                                   "Al italiano", "Al alemán"},
                                  idioma[k]));
    if (k == "dict")
        opciones =
            add(col, combo({"Español · RAE", "Inglés · Cambridge", "Español → inglés · WordReference"},
                           idioma[k]));
    auto mensaje = add(col, label(""));
    style(mensaje, "panel-message");
    auto fila = add(col, box(false, 8));
    auto cancelar = add(fila, button("Volver", [w] { cerrar_panel(w); }), true);
    style(cancelar, "panel-secondary");
    auto boton = add(fila, gtk_button_new_with_label(k == "translate" ? "Traducir" : "Consultar"), true);
    style(boton, "panel-primary");
    auto validar = [=] {
        gtk_widget_set_sensitive(boton, !trim(value(campo)).empty());
        text(mensaje, "");
    };
    on(campo, "changed", validar);
    validar();
    auto enviar = [=] {
        string q = trim(value(campo));
        if (q.empty()) {
            text(mensaje, "Completá el campo para continuar.");
            return;
        }
        int i = opciones ? gtk_combo_box_get_active(GTK_COMBO_BOX(opciones)) : 0;
        idioma[k] = i;
        string url = buscador ? motor_actual().url : servicios.at(k).url;
        if (k == "web") {
            url = q.find("://") == string::npos ? "https://" + q : q;
            GUri *u = g_uri_parse(url.c_str(), G_URI_FLAGS_NONE, nullptr);
            bool ok = u && !g_strcmp0(g_uri_get_scheme(u), "https") && g_uri_get_host(u) &&
                      *g_uri_get_host(u) && !g_uri_get_userinfo(u) &&
                      url.find_first_of(" \t\\") == string::npos;
            if (u)
                g_uri_unref(u);
            if (!ok) {
                text(mensaje, "Ingresá una dirección HTTPS válida.");
                return;
            }
        } else {
            if (k == "dict" && i)
                url = i == 1 ? "https://dictionary.cambridge.org/dictionary/english/"
                             : "https://www.wordreference.com/es/en/translation.asp?spen=";
            if (k == "flight" || k == "stock") {
                q.erase(remove(q.begin(), q.end(), ' '), q.end());
                q = take(g_ascii_strup(q.c_str(), -1));
                if (!g_regex_match_simple(k == "flight" ? "^[A-Z0-9]{2,3}[0-9]{1,4}[A-Z]?$"
                                                        : "^[A-Z0-9.^=-]{1,20}$",
                                          q.c_str(), G_REGEX_DEFAULT, G_REGEX_MATCH_DEFAULT)) {
                    text(mensaje, k == "flight" ? "Ejemplo de vuelo o indicativo · AR1302"
                                                : "Ejemplo de símbolo · AAPL");
                    return;
                }
            }
            if (k == "translate")
                url += Strings{"es", "en", "pt", "fr", "it", "de"}[i] + "&dt=t&q=";
            url += take(g_uri_escape_string((k == "flight" ? consultas::indicativo(q) : q).c_str(),
                                            nullptr, false));
            if (k == "stock")
                url += "?range=1mo&interval=1d";
        }
        ultimo[k] = q;
        if (k == "flight" || k == "stock" || (k == "web" && q.find_first_of("?#") == string::npos)) {
            guardar("query-" + k, q);
            save(prefs, path);
        }
        if (k == "dict" || k == "google" || k == "web")
            pagina_web(w, k, url);
        else {
            cerrar_panel(w);
            pedir(k, q, url);
        }
    };
    on(campo, "activate", enviar);
    on(boton, "clicked", enviar);
    if (k == "flight") {
        auto horarios = add(fila, gtk_button_new_with_label("Horarios"));
        style(horarios, "panel-secondary");
        on(horarios, "clicked", [=] {
            auto q = take(g_ascii_strdown(trim(value(campo)).c_str(), -1));
            if (!g_regex_match_simple("^[a-z0-9]{2,3}[0-9]{1,4}[a-z]?$", q.c_str(), G_REGEX_DEFAULT,
                                      G_REGEX_MATCH_DEFAULT)) {
                text(mensaje, "Ingresá el código del vuelo.");
                return;
            }
            pagina_web(w, k, "https://www.flightradar24.com/data/flights/" + q);
        });
    }
    gtk_widget_show_all(col);
    gtk_widget_grab_focus(campo);
    gtk_editable_select_region(GTK_EDITABLE(campo), 0, -1);
}
void tablero(string k, double x, double y) {
    int a = x * 216, b = y * (k == "calc" ? 280 : 248);
    if (k == "calc") {
        if (b < 70 && a < 60)
            cuenta.pulsar("AC");
        else if (a >= 8 && a < 208 && b >= 70 && b < 270)
            cuenta.pulsar(teclas[(a - 8) / 50 + 4 * ((b - 70) / 50)]);
    } else if (b >= 205) {
        if (k == "tiles" && a >= 108)
            mosaico = Mosaico{};
        if (k == "mines") {
            if (a >= 108)
                minas = Minas{};
            else
                minas.banderas = !minas.banderas;
        }
    } else if (a >= 10 && a < 205 && b >= 10) {
        if (k == "tiles")
            mosaico.mover((a - 10) / 65 + 3 * ((b - 10) / 65));
        else
            minas.tocar((a - 10) / 39 + 5 * ((b - 10) / 39));
    }
    redraw(k);
}

void conversor() {
    auto d = dialog("Conversor de unidades", "Mostrar en el escritorio",
                    "Convertí un valor y guardalo como widget en el escritorio.");
    gtk_window_set_default_size(GTK_WINDOW(d), 470, 350);
    auto area = modal_body(d);
    auto fila = add(area, box(false, 10));
    auto a = add(fila, entry("Valor"), true);
    gtk_entry_set_text(GTK_ENTRY(a), "1");
    auto op = add(fila, combo({"km → mi", "mi → km", "°C → °F", "°F → °C", "kg → lb", "lb → kg"}));
    auto invertir = add(fila, button("Invertir", [op] {
        auto selector = GTK_COMBO_BOX(op);
        gtk_combo_box_set_active(selector, gtk_combo_box_get_active(selector) ^ 1);
    }));
    gtk_widget_set_tooltip_text(invertir, "Intercambiar unidades de origen y destino");
    gtk_combo_box_set_active(GTK_COMBO_BOX(op), clamp(json_object_get_int(get(prefs, "unidad")), 0, 5));
    if (!pref("cantidad").empty())
        gtk_entry_set_text(GTK_ENTRY(a), pref("cantidad").c_str());
    auto card = add(area, box(true, 4));
    style(card, "result-card");
    auto caption = add(card, label("Resultado"));
    style(caption, "result-label");
    auto result = add(card, label(""));
    style(result, "result-value");
    auto update = [=] {
        auto number = [](string v) {
            replace(v.begin(), v.end(), ',', '.');
            char *end;
            double x = g_ascii_strtod(v.c_str(), &end);
            return v.empty() || *end ? NAN : x;
        };
        double x = number(trim(value(a)));
        int i = gtk_combo_box_get_active(GTK_COMBO_BOX(op));
        double n = vector<double>{x / 1.609344,   x * 1.609344,  x * 1.8 + 32,
                                  (x - 32) / 1.8, x / .45359237, x * .45359237}[i];
        modal_sensitive(d, isfinite(n));
        text(result, isfinite(n) ? take(g_strdup_printf("%.10g", n)) : "Revisá el valor");
    };
    for (auto w : {a, op})
        on(w, "changed", update);
    update();
    if (accept(d)) {
        int indice = gtk_combo_box_get_active(GTK_COMBO_BOX(op));
        Strings unidades = {"km", "mi", "°C", "°F", "kg", "lb"};
        put(prefs, "unidad", json_object_new_int(indice));
        guardar("cantidad", trim(value(a)));
        guardar("units", trim(value(a)) + " " + unidades[indice] + " = " +
                gtk_label_get_text(GTK_LABEL(result)) + " " + unidades[indice ^ 1]);
        save(prefs, path);
    }
    gtk_widget_destroy(d);
}
// La app es dueña de la cola. El widget sólo observa el estado de la sesión.
void updateMusic() {
    auto value = musicApp ? g_action_group_get_action_state(musicApp, "track") : nullptr;
    const char *name = "", *by = "", *image = "";
    gboolean running = false;
    positionMusic = 0;
    albumColor = 0xff3b70;
    if (value && g_variant_is_of_type(value, G_VARIANT_TYPE("(ssbdis)")))
        g_variant_get(value, "(&s&sbdi&s)", &name, &by, &running, &positionMusic, &albumColor, &image);
    song = *name ? name : "Abrir Música";
    artist = by;
    playing = running;
    if (thumbnail != image) {
        thumbnail = image;
        g_clear_object(&album);
        if (*image) {
            gsize size;
            auto bytes = g_base64_decode(image, &size);
            auto stream = g_memory_input_stream_new_from_data(bytes, size, g_free);
            album = gdk_pixbuf_new_from_stream_at_scale(stream, 72, 72, true, nullptr, nullptr);
            g_object_unref(stream);
        }
    }
    if (value)
        g_variant_unref(value);
    redraw("music");
}
void music(double x, double y) {
    if (y < .63 || artist.empty())
        start("fuyi-musica");
    else
        start(x < .33 ? "fuyi-musica --previous" : x > .67 ? "fuyi-musica --next" : "fuyi-musica --toggle");
}
void timer(double x) {
    if (started) {
        elapsed += g_get_monotonic_time() - started;
        started = 0;
        g_source_remove(clock_source);
    } else if (x < .5) {
        started = g_get_monotonic_time();
        clock_source = every(1, [] {
            redraw("timer");
            return true;
        });
    }
    if (x >= .5)
        elapsed = 0;
    redraw("timer");
}
void click(string k, double x, double y) {
    if (k == "note" || k == "agenda") {
        bool nota = k == "note";
        auto d = dialog(nota ? "Nota adhesiva" : "Agenda", "Guardar");
        auto b = modal_body(d);
        auto lineas = nota ? Strings{pref("text")} : split(pref("events"));
        lineas.resize(nota ? 1 : 3);
        vector<W> campos;
        for (auto &linea : lineas) {
            auto campo = add(b, entry(nota ? "Escribí una nota" : "Agregá un evento"));
            gtk_entry_set_width_chars(GTK_ENTRY(campo), 36);
            gtk_entry_set_max_length(GTK_ENTRY(campo), 100);
            gtk_entry_set_text(GTK_ENTRY(campo), linea.c_str());
            gtk_entry_set_activates_default(GTK_ENTRY(campo), nota);
            campos.push_back(campo);
        }
        auto aviso = add(b, label("Dejá el campo vacío para borrar el contenido."));
        gtk_widget_grab_focus(campos.front());
        while (accept(d)) {
            string contenido;
            for (auto campo : campos) {
                auto linea = trim(value(campo));
                if (!linea.empty())
                    contenido += (contenido.empty() ? "" : "\n") + linea;
            }
            J next = obj(path);
            put(next, nota ? "text" : "events", json_object_new_string(contenido.c_str()));
            bool ok = save(next, path);
            json_object_put(next);
            if (ok) {
                guardar(nota ? "text" : "events", contenido);
                redraw(k);
                break;
            }
            text(aviso, "No se pudo guardar. Revisá los permisos.");
        }
        gtk_widget_destroy(d);
    } else if (k == "google" && x >= 8. / 292 && x <= 112. / 292 && y >= .25 && y <= .75) {
        if (auto w = tarjeta("google"))
            elegir_motor(w);
    } else if (k == "music")
        music(x, y);
    else if (k == "timer") {
        timer(y < .64 ? 0 : x);
    } else if (k == "dial")
        configurar("world");
    else if (k == "weather" && condition == "Sin datos" && y > .55) {
        condition = "Cargando…";
        redraw(k);
        weather();
    }
    else if (k == "calc" || k == "tiles" || k == "mines")
        tablero(k, x, y);
    else if (k == "month" || k == "subscriptions" || k == "world" || k == "contacts")
        configurar(k);
    else if (k == "gif")
        elegir_gif();
    else if (k == "translate" && y > .5 && !resultados[k].detalle.empty()) {
        auto w = tarjeta(k);
        auto col = panel(w, 420, 320, "Traducción", "Resultado de Google Traductor");
        auto vista = gtk_text_view_new();
        style(vista, "panel-text");
        gtk_text_view_set_editable(GTK_TEXT_VIEW(vista), false);
        gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(vista), GTK_WRAP_WORD_CHAR);
        gtk_text_view_set_left_margin(GTK_TEXT_VIEW(vista), 12);
        gtk_text_view_set_right_margin(GTK_TEXT_VIEW(vista), 12);
        gtk_text_view_set_top_margin(GTK_TEXT_VIEW(vista), 10);
        gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(vista), 10);
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(vista)),
                                 resultados[k].detalle.c_str(), -1);
        auto wrap = add(col, scroll(vista), true);
        style(wrap, "panel-scroll");
        auto fila = add(col, box(false, 8));
        auto copiar = add(fila, gtk_button_new_with_label("Copiar"), true);
        style(copiar, "panel-primary");
        on(copiar, "clicked", [] {
            gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD),
                                   resultados["translate"].detalle.c_str(), -1);
        });
        auto volver = add(fila, gtk_button_new_with_label("Volver"), true);
        style(volver, "panel-secondary");
        on(volver, "clicked", [w] { cerrar_panel(w); });
        gtk_widget_show_all(col);
    } else if (servicios.count(k))
        consultar(k);
    else if (k == "convert")
        conversor();
    else if (k == "search")
        start("/usr/local/bin/fuyi-buscar");
    else if (k == "stats")
        start("fuyi-control");
    else
        start("fuyi-widgets --editar settings " + k);
}
struct Drag {
    double x, y;
    int origin_x, origin_y, tx, ty;
    bool moved;
    W widget;
} drag;
int snap(int n, vector<int> guides, int lo, int hi) {
    hi = max(lo, hi);
    int best = clamp(n, lo, hi);
    int dist = 8;
    for (int v : guides)
        if (v >= lo && v <= hi && abs(v - n) < dist) {
            best = v;
            dist = abs(v - n);
        }
    return best;
}
string pista(const Card &c) {
    static const map<string,string> pistas = {
        {"month","Consultá fechas y administrá tus suscripciones"},
        {"subscriptions","Agregá o editá renovaciones mensuales"},
        {"photo","Elegí la foto del escritorio"}, {"clock","Cambiá la imagen del reloj"},
        {"dial","Consultá los relojes del mundo"}, {"world","Elegí dos ciudades"},
        {"stats","Abrí el panel de control · Memoria y disco en uso"},
        {"agenda","Editá hasta tres eventos"}, {"note","Editá la nota"},
        {"weather","Elegí la ciudad · Pronóstico de Open-Meteo"},
        {"music","Abrí Música arriba · Espacio para pausar · Flechas para cambiar de tema"},
        {"timer","Espacio para iniciar o pausar · R para reiniciar"},
        {"calc","Usá el teclado numérico · Enter para calcular · Supr para borrar"},
        {"convert","Convertí valores o invertí las unidades"},
        {"tiles","Mové el hueco con las flechas · R para mezclar"},
        {"mines","Flechas para elegir · Enter para jugar · F para alternar banderas · R para reiniciar"},
        {"gif","Cambiá el archivo · Espacio para pausar o seguir"},
        {"contacts","Editá o elegí una ficha"}, {"google","Elegí el motor a la izquierda o buscá a la derecha"},
        {"flight","Consultá un vuelo o sus horarios"}, {"stock","Consultá un símbolo en Yahoo Finance"},
        {"translate","Escribí arriba o abrí el resultado para copiarlo"},
        {"dict","Buscá una palabra o elegí un diccionario"},
        {"web","Abrí una dirección HTTPS"}, {"search","Buscá una aplicación instalada"}};
    return pistas.at(c.key);
}
string ayuda(const Card &c) {
    return c.name + " · " + pista(c);
}

void place(Card &c, int x, int y);
int casilla = 0;
bool teclado(Card &c, GdkEventKey *e) {
    auto k = c.key;
    auto key = e->keyval;
    if (gtk_bin_get_child(GTK_BIN(c.tile))) {
        if (key != GDK_KEY_Escape)
            return false;
        cerrar_panel(c.tile);
        return true;
    }
    if (key == GDK_KEY_Escape && drag.widget == c.tile) {
        drag = {};
        gtk_widget_set_opacity(c.tile, 1);
        arrange();
        return true;
    }
    if (key == GDK_KEY_Tab || key == GDK_KEY_ISO_Left_Tab) {
        int paso = e->state & GDK_SHIFT_MASK ? -1 : 1;
        int n = std::size(cards), i = &c - cards;
        do {
            i = (i + paso + n) % n;
        } while (!cards[i].tile);
        gtk_window_present_with_time(GTK_WINDOW(cards[i].tile), e->time);
        return true;
    }
    bool enter = key == GDK_KEY_Return || key == GDK_KEY_KP_Enter;
    bool activar = enter || key == GDK_KEY_space;
    bool reiniciar = gdk_keyval_to_lower(key) == GDK_KEY_r;
    int dx = (key == GDK_KEY_Right) - (key == GDK_KEY_Left);
    int dy = (key == GDK_KEY_Down) - (key == GDK_KEY_Up);
    if ((e->state & GDK_CONTROL_MASK) && (dx || dy)) {
        int x, y;
        gtk_window_get_position(GTK_WINDOW(c.tile), &x, &y);
        int step = (e->state & GDK_SHIFT_MASK) ? 1 : 16;
        place(c, x - screen.x + step * dx, y - screen.y + step * dy);
        return true;
    }
    if (k == "calc") {
        auto tecla = gdk_keyval_to_unicode(key);
        string op = enter || tecla == '=' ? "=" : tecla == '*' ? "×" : tecla == '/' ? "÷" :
                    tecla == '-' ? "−" : tecla == '+' ? "+" : tecla == '.' || tecla == ',' ? "." :
                    key == GDK_KEY_Delete || key == GDK_KEY_BackSpace ? "AC" :
                    tecla >= '0' && tecla <= '9' ? string(1, char(tecla)) : "";
        if (op.empty())
            return false;
        cuenta.pulsar(op);
    } else if (k == "mines") {
        if (reiniciar)
            minas = Minas{};
        else if (key == GDK_KEY_f)
            minas.banderas = !minas.banderas;
        else if (activar)
            minas.tocar(casilla);
        else if (dx || dy)
            casilla = clamp(casilla/5 + dy, 0, 4)*5 + clamp(casilla%5 + dx, 0, 4);
        else
            return false;
    } else if (k == "tiles") {
        if (reiniciar)
            mosaico = Mosaico{};
        else if (dx || dy)
            mosaico.mover(mosaico.hueco + dx + 3*dy);
        else
            return false;
    } else if (k == "timer" && (activar || reiniciar))
        timer(reiniciar ? 1 : 0);
    else if (k == "music" && (dx || activar))
        music(.5 + .4 * dx, enter ? .2 : .8);
    else if (k == "gif" && key == GDK_KEY_space && gif.iter)
        gif.pausa();
    else if (activar)
        click(k, .5, .4);
    else
        return false;
    redraw(k);
    return true;
}

using Layout = map<string, GdkRectangle>;
Layout layout(int width, int height);

// Las esquinas de los vecinos delimitan todos los huecos posibles. Se usa
// la misma geometría para la previsualización, el escritorio y el teclado.
bool nearby(GdkRectangle &r, const Layout &others, int width, int height, int gap = 10) {
    int right = width - r.width, bottom = height - r.height - 88;
    if (right < 0 || bottom < 46)
        return false;
    auto free = [&](int x, int y) {
        GdkRectangle padded{x-gap, y-gap, r.width+2*gap, r.height+2*gap};
        for (auto &[id, other] : others)
            if (gdk_rectangle_intersect(&padded, &other, nullptr))
                return false;
        return true;
    };
    int x0 = clamp(r.x, 0, right), y0 = clamp(r.y, 46, bottom);
    if (free(x0, y0)) {
        r.x = x0;
        r.y = y0;
        return true;
    }
    set<int> xs{0, x0, right}, ys{46, y0, bottom};
    for (auto &[id, other] : others) {
        xs.insert(other.x - gap - r.width);
        xs.insert(other.x + other.width + gap);
        ys.insert(other.y - gap - r.height);
        ys.insert(other.y + other.height + gap);
    }
    double best = G_MAXDOUBLE;
    for (int x : xs)
        for (int y : ys) {
            if (x < 0 || x > right || y < 46 || y > bottom)
                continue;
            double distance = hypot(x - x0, y - y0);
            if (distance < best && free(x, y)) {
                best = distance;
                r.x = x;
                r.y = y;
            }
        }
    return best != G_MAXDOUBLE || (gap && nearby(r, others, width, height, 0));
}
void position(J config, const string &key, GdkRectangle r, const GdkRectangle &monitor) {
    auto xy = json_object_new_array();
    json_object_array_add(xy, json_object_new_double(double(r.x) / max(1, monitor.width - r.width)));
    json_object_array_add(xy, json_object_new_double(double(r.y - 46) / max(1, monitor.height - 134 - r.height)));
    option(config, "positions", key, xy);
}
void place(Card &c, int x, int y) {
    auto boxes = layout(screen.width, screen.height);
    if (!boxes.count(c.key))
        return;
    auto r = boxes.at(c.key);
    boxes.erase(c.key);
    r.x = x;
    r.y = y;
    if (nearby(r, boxes, screen.width, screen.height)) {
        position(prefs, c.key, r, screen);
        if (!save(prefs, path))
            load();
    }
    arrange();
}

void create(Card &c) {
    W w = c.tile = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    auto window = GTK_WINDOW(w);
    gtk_window_set_title(window, c.name.c_str());
    gtk_window_set_decorated(window, false);
    gtk_window_set_accept_focus(window, true);
    gtk_window_set_focus_on_map(window, false);
    gtk_widget_set_tooltip_text(w, ayuda(c).c_str());
    atk_object_set_name(gtk_widget_get_accessible(w), c.name.c_str());
    atk_object_set_description(gtk_widget_get_accessible(w), ayuda(c).c_str());
    g_signal_connect(w, "notify::is-active", G_CALLBACK(+[](W w, GParamSpec *, gpointer) {
        gtk_widget_queue_draw(w);
    }), nullptr);
    gtk_window_set_keep_below(window, true);
    gtk_window_set_skip_taskbar_hint(window, true);
    gtk_window_set_skip_pager_hint(window, true);
    gtk_window_set_type_hint(window, GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_stick(window);
    auto visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(w));
    if (visual)
        gtk_widget_set_visual(w, visual);
    gtk_widget_set_app_paintable(w, true);
    gtk_widget_add_events(w, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON1_MOTION_MASK);
    g_signal_connect(w, "key-press-event", G_CALLBACK(+[](W w, GdkEventKey *e, gpointer p) -> gboolean {
                         (void)w;
                         return teclado(*static_cast<Card *>(p), e);
                     }), &c);
    g_signal_connect(w, "delete-event", G_CALLBACK(gtk_true), nullptr);
    g_signal_connect(w, "draw", G_CALLBACK(+[](W w, cairo_t *cr, gpointer p) -> gboolean {
                         auto &c = *static_cast<Card *>(p);
                         cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
                         cairo_paint(cr);
                         cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
                         if (gtk_bin_get_child(GTK_BIN(w))) {
                             cairo_set_source_rgb(cr, dark ? .14 : .94, dark ? .15 : .94,
                                                  dark ? .17 : .96);
                             cairo_paint(cr);
                             return false;
                         }
                         cairo_scale(cr, double(gtk_widget_get_allocated_width(w)) / c.w,
                                     double(gtk_widget_get_allocated_height(w)) / c.h);
                         paint(cr, c, gdk_screen_is_composited(gtk_widget_get_screen(w)));
                         if (gtk_window_is_active(GTK_WINDOW(w))) {
                             if (c.key == "mines")
                                 rrect(cr, 11 + casilla%5*39, 11 + casilla/5*39, 37, 37, 9);
                             else
                                 rrect(cr, 2, 2, c.w-4, c.h-4, 21);
                             cairo_set_source_rgba(cr, 1, 1, 1, .9);
                             cairo_set_line_width(cr, 3);
                             cairo_stroke_preserve(cr);
                             cairo_set_source_rgb(cr, .08, .42, .93);
                             cairo_set_line_width(cr, 1.8);
                             cairo_stroke(cr);
                         }
                         return true;
                     }),
                     &c);
    auto press = +[](W w, GdkEventButton *e, gpointer p) -> gboolean {
        if (gtk_bin_get_child(GTK_BIN(w)))
            return false;
        auto &c = *static_cast<Card *>(p);
        string k = c.key;
        if (e->button == 3) {
            auto menu = gtk_menu_new();
            gtk_menu_attach_to_widget(GTK_MENU(menu), w, nullptr);
            auto item = [menu](string name, Fn cb) {
                auto i = gtk_menu_item_new_with_label(name.c_str());
                on(i, "activate", cb);
                gtk_menu_shell_append(GTK_MENU_SHELL(menu), i);
            };
            auto separator = [menu] {
                gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
            };
            item("Editar widgets…", [] { start("fuyi-widgets --editar"); });
            item("Personalizar…", [k] { start("fuyi-widgets --editar settings " + k); });
            auto submenu = gtk_menu_new();
            auto sizeItem = gtk_menu_item_new_with_label("Tamaño");
            gtk_menu_item_set_submenu(GTK_MENU_ITEM(sizeItem), submenu);
            gtk_menu_shell_append(GTK_MENU_SHELL(menu), sizeItem);
            for (auto &[name, size] : sizesFor(k)) {
                auto check = gtk_check_menu_item_new_with_label(name.c_str());
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(check),
                                               size_name(k) == size);
                on(check, "activate", [k, size] { set_size(k, size); });
                gtk_menu_shell_append(GTK_MENU_SHELL(submenu), check);
            }
            separator();
            item("Cambiar fondo…", [] { start("fuyi-fondos"); });
            item("Ajustes del escritorio…", [] { start("fuyi-fondo --elegir"); });
            separator();
            item("Quitar " + c.name, [k] {
                put(prefs, k, json_object_new_boolean(false));
                save(prefs, path);
            });
            on(menu, "selection-done", [menu] { gtk_widget_destroy(menu); });
            gtk_widget_show_all(menu);
            gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)e);
        } else if (e->button == 1) {
            if (k == "mines" && e->x >= 0 && e->y >= 0) {
                int x = e->x * 216 / gtk_widget_get_allocated_width(w);
                int y = e->y * 248 / gtk_widget_get_allocated_height(w);
                if (x >= 10 && x < 205 && y >= 10 && y < 205)
                    casilla = (x-10)/39 + 5*((y-10)/39);
            }
            drag = {};
            drag.x = e->x_root;
            drag.y = e->y_root;
            drag.widget = w;
            gtk_window_get_position(GTK_WINDOW(w), &drag.origin_x, &drag.origin_y);
        }
        return true;
    };
    g_signal_connect(w, "button-press-event", G_CALLBACK(press), &c);
    auto move = +[](W w, GdkEventMotion *e, gpointer) -> gboolean {
        if (w != drag.widget)
            return false;
        double dx = e->x_root - drag.x, dy = e->y_root - drag.y;
        if (!drag.moved && abs(dx) + abs(dy) < 5)
            return true;
        if (!drag.moved && gdk_screen_is_composited(gtk_widget_get_screen(w)))
            gtk_widget_set_opacity(w, .84);
        drag.moved = true;
        int a = gtk_widget_get_allocated_width(w), b = gtk_widget_get_allocated_height(w);
        vector<int> xs = {16, screen.width - a - 16}, ys = {46};
        for (auto &o : cards)
            if (o.tile && o.tile != w) {
                int x, y, u, v;
                gtk_window_get_position(GTK_WINDOW(o.tile), &x, &y);
                gtk_window_get_size(GTK_WINDOW(o.tile), &u, &v);
                x -= screen.x;
                y -= screen.y;
                xs.insert(xs.end(), {x, x + u - a, x + u + 12, x - a - 12});
                ys.insert(ys.end(), {y, y + v - b, y + v + 12, y - b - 12});
            }
        drag.tx = snap(drag.origin_x + dx - screen.x, xs, 0, screen.width - a);
        drag.ty = snap(drag.origin_y + dy - screen.y, ys, 46, screen.height - b - 88);
        gtk_window_move(GTK_WINDOW(w), screen.x + drag.tx, screen.y + drag.ty);
        return true;
    };
    g_signal_connect(w, "motion-notify-event", G_CALLBACK(move), nullptr);
    auto release = +[](W w, GdkEventButton *e, gpointer p) -> gboolean {
        if (w != drag.widget || e->button != 1)
            return false;
        drag.widget = nullptr;
        string k = static_cast<Card *>(p)->key;
        int a = gtk_widget_get_allocated_width(w), b = gtk_widget_get_allocated_height(w);
        if (!drag.moved) {
            click(k, e->x / a, e->y / b);
            return true;
        }
        gtk_widget_set_opacity(w, 1);
        place(*static_cast<Card *>(p), drag.tx, drag.ty);
        return true;
    };
    g_signal_connect(w, "button-release-event", G_CALLBACK(release), &c);
}
Layout posiciones(Layout boxes, int width, int usable) {
    const int height = usable + 134;
    Layout placed;
    // Las posiciones elegidas tienen prioridad. Al cambiar de pantalla o de
    // tamaño, se busca el espacio libre más cercano sin perder el anclaje.
    for (bool pinned : {true, false}) {
        for (auto &[key, box] : boxes) {
            auto r = box;
            J point = get(get(prefs, "positions"), key);
            bool saved = json_object_is_type(point, json_type_array) && json_object_array_length(point) == 2;
            if (saved != pinned)
                continue;
            if (saved) {
                double x = json_object_get_double(json_object_array_get_idx(point, 0));
                double y = json_object_get_double(json_object_array_get_idx(point, 1));
                if (x >= 0 && x <= 1 && y >= 0 && y <= 1) {
                    r.x = round(x * (width - r.width));
                    r.y = 46 + round(y * (usable - r.height));
                }
            }
            if (!nearby(r, placed, width, height, 0))
                return boxes; // El mosaico original siempre entra completo.
            placed[key] = r;
        }
    }
    return placed;
}
Layout layout(int width, int height) {
    if (width < 64 || height < 150)
        return {};
    int usable = height - 134;
    double scale = min(flag("small") ? .86 : 1.25, width / 1280.);
    // Con muchas tarjetas, aprovechar el centro antes de reducir toda la interfaz.
    int cantidad = count_if(begin(cards), end(cards), [](auto &c) { return flag(c.key); });
    if (cantidad > 8) {
        for (double f = scale; f >= .15; f *= .96) {
            Layout mosaico;
            int gap = max(3, int(round(f * 10)));
            for (auto &c : cards) {
                if (!flag(c.key))
                    continue;
                int w = round(c.w * f * size_factor(c)), h = round(c.h * f * size_factor(c));
                set<int> filas{46}, columnas{16};
                for (auto &[id, r] : mosaico) {
                    filas.insert(r.y + r.height + gap);
                    columnas.insert(r.x + r.width + gap);
                }
                for (int y : filas) {
                    if (y + h > 46 + usable)
                        break;
                    for (int x : columnas) {
                        if (x + w > width - 16)
                            break;
                        bool libre = true;
                        for (auto &[id, r] : mosaico)
                            if (x < r.x + r.width + gap && x + w + gap > r.x &&
                                y < r.y + r.height + gap && y + h + gap > r.y) {
                                libre = false;
                                break;
                            }
                        if (libre) {
                            mosaico[c.key] = {x, y, w, h};
                            break;
                        }
                    }
                    if (mosaico.count(c.key))
                        break;
                }
                if (!mosaico.count(c.key))
                    break;
            }
            if (int(mosaico.size()) == cantidad) {
                if (!flag("left"))
                    for (auto &[id, r] : mosaico)
                        r.x = width - r.x - r.width;
                return posiciones(mosaico, width, usable);
            }
        }
    }
    for (;; scale *= .94) {
        double sides[2] = {};
        double left_edge = 16, right_edge = width - 16;
        Layout boxes;
        bool retry = false;
        int gap = max(1, int(round(12 * scale)));
        for (auto &c : cards) {
            string k = c.key;
            if (!flag(k))
                continue;
            double f = size_factor(c);
            int w = round(c.w * scale * f), h = round(c.h * scale * f);
            int col = (&c >= &cards[5]) ? 1 : 0;
            if (k == "dial" && boxes.count("photo")) {
                auto pic = boxes.at("photo");
                int x = pic.x + pic.width + gap;
                boxes[k] = {x, pic.y, w, h};
                bool left = pic.x + pic.width / 2. < width / 2.;
                int pic_col = left != flag("left") ? 1 : 0;
                sides[pic_col] = max(sides[pic_col], double(pic.y - 46) + h + gap);
                if (sides[pic_col] > usable) {
                    retry = true;
                    break;
                }
                if (left)
                    left_edge = max(left_edge, double(x + w));
                else
                    right_edge = min(right_edge, double(x));
                if (x < 16 || x + w > width - 16)
                    retry = true;
                continue;
            }
            if (sides[col] + h > usable)
                col = 1 - col;
            if (sides[col] + h > usable) {
                retry = true;
                break;
            }
            bool left = bool(col) != flag("left");
            if (k == "photo" && flag("dial")) {
                int dw = 0;
                for (auto &d : cards)
                    if (d.key == "dial")
                        dw = round(d.w * scale * size_factor(d));
                int gw = w + gap + dw;
                double x = left ? 16 : width - 16 - gw;
                boxes[k] = {int(round(x)), 46 + int(round(sides[col])), w, h};
                sides[col] += h + gap;
                if (left)
                    left_edge = max(left_edge, x + gw);
                else
                    right_edge = min(right_edge, x);
                if (x < 16 || x + gw > width - 16)
                    retry = true;
                continue;
            }
            double x = left ? 16 : width - 16 - w;
            boxes[k] = {int(round(x)), 46 + int(round(sides[col])), w, h};
            sides[col] += h + gap;
            if (left)
                left_edge = max(left_edge, boxes[k].x + double(w));
            else
                right_edge = min(right_edge, double(boxes[k].x));
            if (boxes[k].x < 16 || boxes[k].x + w > width - 16)
                retry = true;
        }
        if (retry || left_edge + 12 > right_edge)
            continue;
        return posiciones(boxes, width, usable);
    }
}
void arrange() {
    auto display = gdk_display_get_default();
    auto monitor = gdk_display_get_primary_monitor(display);
    if (!monitor)
        monitor = gdk_display_get_monitor(display, 0);
    if (!monitor)
        return;
    gdk_monitor_get_geometry(monitor, &screen);
    // Reservá el lateral también al arrastrar, sin modificar posiciones guardadas.
    auto dock = trim(readfile(conf + "disposicion"));
    if (dock == "derecha" || dock == "izquierda") {
        constexpr int side = 64;
        screen.width -= side;
        if (dock == "izquierda") screen.x += side;
    }
    if (screen.width < 64 || screen.height < 150)
        return;
    gif.cargar(flag("gif") ? pref("gif-file") : "", true);
    auto boxes = layout(screen.width, screen.height);
    for (auto &c : cards) {
        if (!boxes.count(c.key)) {
            if (servicios.count(c.key)) {
                resultados.erase(c.key);
                ultimo.erase(c.key);
                ++solicitudes[c.key];
            }
            if (c.tile) {
                if (c.tile == drag.widget)
                    drag.widget = nullptr;
                gtk_widget_destroy(c.tile);
                c.tile = nullptr;
            }
            continue;
        }
        bool appearing = !c.tile;
        if (appearing)
            create(c);
        if (gtk_bin_get_child(GTK_BIN(c.tile)))
            continue;
        auto r = boxes.at(c.key);
        auto w = c.tile;
        gtk_window_resize(GTK_WINDOW(w), r.width, r.height);
        gtk_window_move(GTK_WINDOW(w), screen.x + r.x, screen.y + r.y);
        gtk_widget_realize(w);
        auto surf = cairo_image_surface_create(CAIRO_FORMAT_A8, r.width, r.height);
        auto cr = cairo_create(surf);
        cairo_scale(cr, double(r.width) / c.w, double(r.height) / c.h);
        rounded(cr, c.w, c.h);
        cairo_fill(cr);
        auto region = gdk_cairo_region_create_from_surface(surf);
        gtk_widget_input_shape_combine_region(w, region);
        gtk_widget_shape_combine_region(w, gdk_screen_is_composited(gtk_widget_get_screen(w)) ? nullptr
                                                                                              : region);
        cairo_region_destroy(region);
        cairo_destroy(cr);
        cairo_surface_destroy(surf);
        gboolean animations = false;
        g_object_get(gtk_widget_get_settings(w), "gtk-enable-animations", &animations, nullptr);
        if (appearing && animations && gdk_screen_is_composited(gtk_widget_get_screen(w))) {
            gtk_widget_set_opacity(w, 0);
            gtk_widget_add_tick_callback(w, [](W widget, GdkFrameClock *clock, gpointer data) -> gboolean {
                auto &start = *static_cast<gint64 *>(data);
                auto now = gdk_frame_clock_get_frame_time(clock);
                if (!start)
                    start = now;
                double t = clamp((now-start)/180000., 0., 1.);
                gtk_widget_set_opacity(widget, 1 - (1-t)*(1-t)*(1-t));
                return t < 1;
            }, g_new0(gint64, 1), g_free);
        }
        gtk_widget_show(w);
        gtk_widget_queue_draw(w);
    }
}
void reload() {
    bool was = flag("weather");
    auto before = city;
    load();
    if (!flag("timer") && started)
        timer(1);
    arrange();
    if (!was || city != before)
        weather();
}
bool refresh_time() {
    cobros::recordar();
    for (string k : {"month", "subscriptions", "clock", "agenda"})
        redraw(k);
    every(60 - time(nullptr) % 60, refresh_time);
    return false;
}
#include "widgets-galeria.hpp"
} // namespace
void widgets(Strings args) {
    path = conf + "widgets.json";
    cobros::cargar();
    load();
    if (!args.empty() && args[0] == "--editar") {
        gif.cargar(pref("gif-file"), false);
        editor(args.size() > 1 && args[1] == "settings" ? "settings" : "gallery",
               args.size() > 2 ? args[2] : "");
        return;
    }
    g_bus_watch_name(G_BUS_TYPE_SESSION, "com.arcynox.fuyios.music", G_BUS_NAME_WATCHER_FLAGS_NONE,
        [](GDBusConnection *bus, const char *, const char *owner, gpointer) {
            musicApp = G_ACTION_GROUP(g_dbus_action_group_get(bus, owner, "/com/arcynox/fuyios/music"));
            g_signal_connect(musicApp, "action-added", G_CALLBACK(+[](GActionGroup *, const char *, gpointer) {
                updateMusic();
            }), nullptr);
            g_signal_connect(musicApp, "action-state-changed",
                G_CALLBACK(+[](GActionGroup *, const char *, GVariant *, gpointer) { updateMusic(); }), nullptr);
            updateMusic();
        },
        [](GDBusConnection *, const char *, gpointer) {
            g_clear_object(&musicApp);
            updateMusic();
        }, nullptr, nullptr);
    auto file = g_file_new_for_path(conf.c_str());
    auto monitor = g_file_monitor_directory(file, G_FILE_MONITOR_NONE, nullptr, nullptr);
    g_object_unref(file);
    if (monitor)
        g_signal_connect(
            monitor, "changed",
            G_CALLBACK(+[](GFileMonitor *, GFile *f, GFile *other, GFileMonitorEvent, gpointer) {
                string name = take(g_file_get_basename(other ? other : f));
                if (name == "widgets.json" || name == "paisaje" || name == "disposicion") {
                    static guint pending = 0;
                    if (pending)
                        g_source_remove(pending);
                    pending = g_timeout_add(
                        80,
                        [](gpointer) -> gboolean {
                            pending = 0;
                            reload();
                            return false;
                        },
                        nullptr);
                }
            }),
            nullptr);
    auto screen = gdk_screen_get_default();
    for (auto signal : {"monitors-changed", "composited-changed"})
        g_signal_connect(screen, signal, G_CALLBACK(+[](GdkScreen *, gpointer) { arrange(); }), nullptr);
    g_signal_connect(gtk_settings_get_default(), "notify::gtk-theme-name",
                     G_CALLBACK(+[](GObject *, GParamSpec *, gpointer) { reload(); }), nullptr);
    arrange();
    weather();
    refresh_time();
    every(1, [] {
        for (const char *k : {"dial", "world"})
            if (flag(k))
                redraw(k);
        return true;
    });
    every(1800, [] {
        weather();
        return true;
    });
    every(10, [] {
        if (flag("stats")) {
            meters = resources();
            redraw("stats");
        }
        return true;
    });
    gtk_main();
}
