// Contenido de las tarjetas de escritorio. Usa el mismo dibujo en la biblioteca.
#include "widgets-estilo.hpp"
Mosaico mosaico;
Minas minas;
Cuenta cuenta;
const Strings teclas = {"7", "8", "9", "÷", "4", "5", "6", "×", "1", "2", "3", "−", "0", ".", "=", "+"};
const map<string, string> zonas = {{"Buenos Aires", "America/Argentina/Buenos_Aires"},
                                   {"Bogotá", "America/Bogota"},
                                   {"Ciudad de México", "America/Mexico_City"},
                                   {"Londres", "Europe/London"},
                                   {"Los Ángeles", "America/Los_Angeles"},
                                   {"Madrid", "Europe/Madrid"},
                                   {"Montevideo", "America/Montevideo"},
                                   {"Nueva York", "America/New_York"},
                                   {"París", "Europe/Paris"},
                                   {"Roma", "Europe/Rome"},
                                   {"Santiago", "America/Santiago"},
                                   {"Sídney", "Australia/Sydney"},
                                   {"São Paulo", "America/Sao_Paulo"},
                                   {"Tokio", "Asia/Tokyo"}};
string ciudad(int i) {
    string s = pref("zone" + to_string(i));
    return zonas.count(s) ? s : i ? "Tokio" : "Buenos Aires";
}
struct Servicio {
    string titulo, pista, url;
    int arriba, abajo;
};
struct Motor {
    string id, nombre, url, logo;
};
const vector<Motor> motores = {
    {"google", "Google", "https://www.google.com/search?q=", "motores/google.png"},
    {"bing", "Bing", "https://www.bing.com/search?q=", "motores/bing.png"},
    {"duckduckgo", "DuckDuckGo", "https://duckduckgo.com/?q=", "motores/duckduckgo.png"},
    {"brave", "Brave", "https://search.brave.com/search?q=", "motores/brave.png"},
    {"ecosia", "Ecosia", "https://www.ecosia.org/search?q=", "motores/ecosia.png"},
    {"startpage", "Startpage", "https://www.startpage.com/sp/search?query=",
     "motores/startpage.png"}};
const Motor &motor_actual() {
    string id = pref("engine");
    for (auto &m : motores)
        if (m.id == id)
            return m;
    return motores.front();
}
GdkPixbuf *logo_motor(const Motor &m) {
    static map<string, GdkPixbuf *> cache;
    auto it = cache.find(m.logo);
    if (it != cache.end())
        return it->second;
    auto p = gdk_pixbuf_new_from_file((base + m.logo).c_str(), nullptr);
    cache[m.logo] = p;
    return p;
}
const map<string, Servicio> servicios = {
    {"dict", {"Diccionarios", "Buscá una palabra", "https://dle.rae.es/", 0x7d3329, 0x3c1411}},
    {"google", {"Google", "Buscar en Google", "https://www.google.com/search?q=", 0xfafafa, 0xb7bfc9}},
    {"flight",
     {"adsb.lol", "Vuelo o indicativo", "https://api.adsb.lol/v2/callsign/", 0x1f3a5c, 0x0a1526}},
    {"stock",
     {"Yahoo Finance", "Símbolo bursátil", "https://query1.finance.yahoo.com/v8/finance/chart/",
      0x172b36, 0x090f14}},
    {"translate",
     {"Google Traductor", "Texto para traducir",
      "https://translate.googleapis.com/translate_a/single?client=gtx&sl=auto&tl=", 0x2f7fd0, 0x153f78}},
    {"web", {"Web", "Dirección HTTPS", "", 0x2c7a7d, 0x102f35}}};

template <class Color, class Disk, class Text>
void dashboard(cairo_t *cr, string k, int w, int h, Color color, Disk disk, Text txt, Superficie placa,
               const Materiales &materiales) {
    using M = Material;
    bool cl = placa.clasica;
    auto textura = [&](M m, double alpha) {
        if (cl)
            materiales.pintar(cr, m, 0, 0, w, h, alpha);
    };
    constexpr int blanco = 0xffffff, tinta = 0x202633, oro = 0xffc760;
    int tintaSuave = dark ? 0xb8c0cf : 0x4d586b;
    auto fondo = [&](int a, int b) {
        auto g = cairo_pattern_create_linear(0, 0, cl ? 0 : w * .72, h);
        int n = 0;
        for (int v : {a, b})
            cairo_pattern_add_color_stop_rgb(g, n++, (v >> 16) / 255., (v >> 8 & 255) / 255.,
                                             (v & 255) / 255.);
        cairo_set_source(cr, g);
        cairo_paint(cr);
        cairo_pattern_destroy(g);
    };
    auto halo = [&](double x, double y, double r, double red, double green, double blue,
                    double alpha) {
        auto p = cairo_pattern_create_radial(x, y, 0, x, y, r);
        cairo_pattern_add_color_stop_rgba(p, 0, red, green, blue, alpha);
        cairo_pattern_add_color_stop_rgba(p, 1, red, green, blue, 0);
        cairo_set_source(cr, p);
        cairo_paint(cr);
        cairo_pattern_destroy(p);
    };
    if (k == "world") {
        fondo(0x2b303c, 0x0e1017);
        textura(M::Lino, .52);
        if (cl)
            costura(cr, 6, 6, w-12, h-12, 18);
        halo(146, 4, 190, .60, .74, .94, .12);
        color(blanco, .10);
        cairo_rectangle(cr, 146, 20, 1, h - 40);
        cairo_fill(cr);
        for (int i : {0, 1}) {
            auto nombre = ciudad(i);
            auto z = g_time_zone_new_identifier(zonas.at(nombre).c_str());
            if (!z) {
                txt("Sin zona", 73 + i * 146, 70, 13, 0xb8c0cf);
                continue;
            }
            auto dt = g_date_time_new_now(z);
            int hora = g_date_time_get_hour(dt), minutos = g_date_time_get_minute(dt);
            int segundos = g_date_time_get_second(dt);
            double x = 73 + i * 146, y = 49;
            bool dia = hora >= 6 && hora < 19;
            soft_shadow(cr, x - 38, y - 36, 76, 76, 38, .40, 6, 3);
            disk(x, y + 1, 38, 0x363b48);
            disk(x, y, 36, 0x1a1d26);
            disk(x, y - .5, 34.5, dia ? 0xf6f5f0 : 0x151a25);
            if (dia) {
                auto esf = cairo_pattern_create_radial(x - 10, y - 14, 1, x, y, 36);
                cairo_pattern_add_color_stop_rgba(esf, 0, 1, 1, 1, .95);
                cairo_pattern_add_color_stop_rgba(esf, 1, .62, .66, .72, .30);
                cairo_set_source(cr, esf);
                cairo_arc(cr, x, y, 34.5, 0, 2 * G_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(esf);
            }
            int fgReloj = dia ? 0x1c2130 : 0xffffff;
            for (int j = 0; j < 60; j++) {
                if (j % 5)
                    continue;
                double a = j * G_PI / 30;
                color(fgReloj, j % 15 == 0 ? .85 : .45);
                cairo_set_line_width(cr, j % 15 == 0 ? 1.7 : 1.2);
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                cairo_move_to(cr, x + 27 * sin(a), y - 27 * cos(a));
                cairo_line_to(cr, x + 31 * sin(a), y - 31 * cos(a));
                cairo_stroke(cr);
            }
            for (int j = 0; j < 12; j++) {
                if (j % 3 == 0)
                    continue;
                double a = j * G_PI / 6;
                disk(x + 29 * sin(a), y - 29 * cos(a), 1, fgReloj, .55);
            }
            auto aguja = [&](double a, double largo, double ancho, int col, double alpha = 1.) {
                color(col, alpha);
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                cairo_set_line_width(cr, ancho);
                cairo_move_to(cr, x, y);
                cairo_line_to(cr, x + largo * sin(a), y - largo * cos(a));
                cairo_stroke(cr);
            };
            aguja((hora % 12 + minutos / 60.) * G_PI / 6, 16, 3.4, fgReloj);
            aguja((minutos + segundos / 60.) * G_PI / 30, 24, 2.2, fgReloj);
            aguja(segundos * G_PI / 30, 26, 1.1, 0xff7a45, .95);
            disk(x, y, 3.2, 0xff7a45);
            disk(x, y, 1.2, dia ? 0xffffff : 0x1a1d26, .9);
            txt(nombre, x, 100, 12, 0xf1f4fa, 136);
            txt(take(g_date_time_format(dt, "%H:%M  ·  %d/%m")), x, 119, 11, cl ? 0xffdc98 : 0x8edaff);
            g_date_time_unref(dt);
            g_time_zone_unref(z);
        }
    } else if (k == "calc") {
        auto g = cairo_pattern_create_linear(0, 0, w * .4, h);
        cairo_pattern_add_color_stop_rgb(g, 0, .17, .18, .23);
        cairo_pattern_add_color_stop_rgb(g, 1, .065, .07, .095);
        cairo_set_source(cr, g);
        cairo_paint(cr);
        cairo_pattern_destroy(g);
        textura(M::Carbono, .32);
        halo(108, 0, 170, .70, .78, .95, .10);
        rrect(cr, 10, 10, 196, 58, 17);
        cairo_set_source_rgba(cr, 0, 0, 0, .32);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1, 1, 1, .09);
        cairo_set_line_width(cr, 1);
        cairo_stroke(cr);
        disk(32, 39, 14, 0x3a3f4c, .95);
        color(blanco, .20);
        cairo_set_line_width(cr, 1);
        cairo_arc(cr, 32, 39, 13.5, -2.6, -.6);
        cairo_stroke(cr);
        txt("AC", 32, 39, 9, 0xe3e7ef);
        auto numero = cuenta.visor;
        replace(numero.begin(), numero.end(), '.', ',');
        string muestra = cuenta.op + numero;
        txt(muestra, 194, 42, muestra.size() > 9 ? 16 : 25, blanco, 142, 2);
        for (int i = 0; i < 16; i++) {
            double x = 33 + 50 * (i % 4), y = 95 + 50 * (i / 4);
            bool operador = i % 4 == 3 || i == 14;
            soft_shadow(cr, x - 21, y - 19, 42, 42, 21, .38, 5, 2);
            auto tecla = cairo_pattern_create_linear(0, y - 21, 0, y + 21);
            if (operador) {
                cairo_pattern_add_color_stop_rgb(tecla, 0, 1., .60, .25);
                cairo_pattern_add_color_stop_rgb(tecla, 1, .88, .42, .08);
            } else {
                cairo_pattern_add_color_stop_rgb(tecla, 0, .29, .31, .37);
                cairo_pattern_add_color_stop_rgb(tecla, 1, .16, .18, .22);
            }
            if (cl)
                cairo_set_source(cr, tecla);
            else
                color(operador ? 0x146edd : 0x404756);
            rrect(cr, x-21, y-21, 42, 42, cl ? 12 : 21);
            cairo_fill(cr);
            cairo_pattern_destroy(tecla);
            if (cl)
                materiales.pintar(cr, M::Aluminio, x-21, y-21, 42, 42, .19, 12);
            color(blanco, cl ? 0 : .16);
            cairo_set_line_width(cr, 1);
            cairo_arc(cr, x, y, 20.4, -2.55, -.59);
            cairo_stroke(cr);
            txt(i == 13 ? "," : teclas[i], x, y, 20, operador ? blanco : 0xf0f3f9);
        }
    } else if (k == "tiles" || k == "mines") {
        bool puzzle = k == "tiles";
        if (puzzle) {
            fondo(0x35445e, 0x101826);
            if (cl)
                nogal(cr, base + "nogal.jpg", w, h, .94);

            halo(108, 0, 180, 1, .78, .55, .12);
        } else {
            fondo(0x1b4254, 0x091822);
            textura(M::Fieltro, .80);
            halo(108, 0, 180, .45, .85, .95, .10);
        }
        int n = puzzle ? 3 : 5, lado = puzzle ? 65 : 39;
        for (int i = 0; i < n * n; i++) {
            int cx = 10 + i % n * lado, cy = 10 + i / n * lado;
            if (puzzle) {
                int p = mosaico.piezas[i];
                if (p == 8 && !mosaico.completo())
                    continue;
                double x = cx + 1.5, y = cy + 1.5, s = lado - 4;
                soft_shadow(cr, x, y, s, s, 13, .32, 4, 2);
                rrect(cr, x, y, s, s, 13);
                if (photo) {
                    cairo_save(cr);
                    cairo_clip_preserve(cr);
                    double a = gdk_pixbuf_get_width(photo), b = gdk_pixbuf_get_height(photo);
                    double e = 195 / min(a, b);
                    cairo_translate(cr, cx - p % 3 * lado + (195 - a * e) / 2,
                                    cy - p / 3 * lado + (195 - b * e) / 2);
                    cairo_scale(cr, e, e);
                    gdk_cairo_set_source_pixbuf(cr, photo, 0, 0);
                    cairo_paint(cr);
                    cairo_restore(cr);
                    rrect(cr, x + .5, y + .5, s - 1, s - 1, 12.5);
                    cairo_set_source_rgba(cr, 1, 1, 1, .22);
                    cairo_set_line_width(cr, 1);
                    cairo_stroke(cr);
                } else {
                    auto tg = cairo_pattern_create_linear(0, y, 0, y + s);
                    cairo_pattern_add_color_stop_rgb(tg, 0, .98, .93, .83);
                    cairo_pattern_add_color_stop_rgb(tg, 1, .82, .72, .55);
                    if (cl)
                        cairo_set_source(cr, tg);
                    else
                        color(0x317997);
                    cairo_fill(cr);
                    cairo_pattern_destroy(tg);
                    rrect(cr, x + .5, y + .5, s - 1, s - 1, 12.5);
                    cairo_set_source_rgba(cr, 1, 1, 1, .45);
                    cairo_set_line_width(cr, 1);
                    cairo_stroke(cr);
                }
                if (!mosaico.completo() || !photo) {
                    disk(x + 15, y + 15, 9.5, 0x1d1712, .82);
                    txt(to_string(p + 1), x + 15, y + 15, 10, blanco);
                }
            } else {
                bool bomba = minas.fin() && minas.mina[i];
                double x = cx + 2, y = cy + 2, s = lado - 4;
                if (!minas.abierta[i] && !minas.fin()) {
                    soft_shadow(cr, x, y, s, s, 9, .35, 3, 1.5);
                    auto tg = cairo_pattern_create_linear(0, y, 0, y + s);
                    cairo_pattern_add_color_stop_rgb(tg, 0, .26, .49, .58);
                    cairo_pattern_add_color_stop_rgb(tg, 1, .12, .29, .37);
                    if (cl)
                        cairo_set_source(cr, tg);
                    else
                        color(0x317997);
                    rrect(cr, x, y, s, s, 9);
                    cairo_fill(cr);
                    cairo_pattern_destroy(tg);
                    rrect(cr, x + .5, y + .5, s - 1, s - 1, 8.5);
                    cairo_set_source_rgba(cr, 1, 1, 1, .20);
                    cairo_set_line_width(cr, 1);
                    cairo_stroke(cr);
                } else if (bomba) {
                    auto bg = cairo_pattern_create_linear(0, y, 0, y + s);
                    cairo_pattern_add_color_stop_rgb(bg, 0, .95, .42, .34);
                    cairo_pattern_add_color_stop_rgb(bg, 1, .72, .20, .16);
                    cairo_set_source(cr, bg);
                    rrect(cr, x, y, s, s, 9);
                    cairo_fill(cr);
                    cairo_pattern_destroy(bg);
                } else {
                    color(0x0c202b, .72);
                    rrect(cr, x, y, s, s, 9);
                    cairo_fill(cr);
                    rrect(cr, x + .5, y + .5, s - 1, s - 1, 8.5);
                    color(blanco, .05);
                    cairo_set_line_width(cr, 1);
                    cairo_stroke(cr);
                }
                int v = minas.vecinas(i);
                double mx = cx + lado / 2., my = cy + lado / 2.;
                if (bomba) {
                    disk(mx, my, 6.5, 0x2a1412);
                    disk(mx - 2, my - 2, 1.8, blanco, .65);
                } else if (minas.marca[i]) {
                    color(oro);
                    cairo_set_line_width(cr, 1.5);
                    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                    cairo_move_to(cr, mx - 4, my - 7);
                    cairo_line_to(cr, mx - 4, my + 7);
                    cairo_stroke(cr);
                    cairo_move_to(cr, mx - 4, my - 7);
                    cairo_line_to(cr, mx + 6, my - 4);
                    cairo_line_to(cr, mx - 4, my - 1);
                    cairo_close_path(cr);
                    cairo_fill(cr);
                    cairo_move_to(cr, mx - 7, my + 7);
                    cairo_line_to(cr, mx - 1, my + 7);
                    cairo_stroke(cr);
                } else if (minas.abierta[i] && v) {
                    int col = v == 1 ? 0x74c7ff : v == 2 ? 0x7fe0a2 : v == 3 ? 0xffb45e : 0xff7f76;
                    txt(to_string(v), mx, my, 15, col);
                }
            }
        }
        string estado = puzzle ? (mosaico.completo() ? "¡Listo!" : to_string(mosaico.pasos) + " pasos")
                        : minas.perdida ? "¡Mina!"
                        : !minas.faltan
                            ? "¡Ganaste!"
                            : (minas.banderas ? "Marcar  " : "Abrir  ") + to_string(minas.libres);
        txt(estado, 18, 226, 12,
            (!puzzle && minas.banderas) ? oro : (puzzle ? 0xf6e7d0 : 0xd9e7ee), 105, 1);
        soft_shadow(cr, 134, 214, 64, 24, 12, .25, 4, 1);
        if (puzzle) {
            placa(cr, 134, 214, 64, 24, 12, cl ? .96 : .64, cl ? .74 : .86, cl ? .46 : 1.);
            txt("Mezclar", 166, 226, 11, 0x2a1908);
        } else {
            placa(cr, 134, 214, 64, 24, 12, .24, .30, .38, .92);
            txt("Reiniciar", 166, 226, 11, 0xf2f5fa);
        }
    } else if (k == "contacts") {
        if (dark) {
            fondo(0x252a35, 0x12141b);
            halo(54, 30, 140, .55, .72, 1., .12);
        } else {
            fondo(0xfcfcfe, 0xe7ecf4);
            halo(54, 26, 140, 1., 1., 1., .45);
        }

        if (cl) {
            textura(dark ? M::Pizarra : M::Algodon, .78);
            materiales.pintar(cr, M::CueroRojo, 0, 0, 89, h, .88);
            costura(cr, 6, 6, 77, h-12, 16);
            color(0x765436, .35);
            cairo_rectangle(cr, 88, 15, 1, 110);
            cairo_fill(cr);
            for (int y : {66, 90, 114}) {
                color(0x697887, .20);
                cairo_rectangle(cr, 98, y, 175, 1);
                cairo_fill(cr);
            }
        }
        int principal = dark ? 0xf4f6fb : 0x172033;
        txt("CONTACTO", 20, 21, 9, cl ? blanco : tintaSuave, 0, 1);
        double ax = cl ? 45 : 54, ay = 79;
        soft_shadow(cr, ax - 29, ay - 27, 58, 58, 29, .30, 5, 2);
        auto av = cairo_pattern_create_linear(0, ay - 29, 0, ay + 29);
        cairo_pattern_add_color_stop_rgb(av, 0, .42, .69, 1.);
        cairo_pattern_add_color_stop_rgb(av, 1, .20, .43, .84);
        cairo_set_source(cr, av);
        cairo_arc(cr, ax, ay, 29, 0, 2 * G_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(av);
        color(blanco, .22);
        cairo_set_line_width(cr, 1);
        cairo_arc(cr, ax, ay, 28.5, -2.5, -.8);
        cairo_stroke(cr);
        disk(ax, ay - 7, 9.5, blanco, .95);
        cairo_new_path(cr);
        cairo_arc(cr, ax, ay + 25, 19, G_PI * 1.12, G_PI * 1.88);
        cairo_line_to(cr, ax + 17, ay + 27);
        cairo_line_to(cr, ax - 17, ay + 27);
        cairo_close_path(cr);
        color(blanco, .95);
        cairo_fill(cr);
        bool vacio = pref("person" + pref("slot")).empty();
        string nombre = vacio ? "Contactos" : pref("person" + pref("slot"));
        string telefono = pref("phone" + pref("slot"));
        if (telefono.empty())
            telefono = vacio ? "Editar ficha" : "Sin teléfono";
        txt(nombre, 102, 55, 17, principal, 170, 1);
        txt(telefono, 102, 80, 12, tintaSuave, 170, 1);
        txt(pref("mail" + pref("slot")), 102, 100, 11, tintaSuave, 170, 1);
    } else if (k == "convert") {
        for (int i = 0; i < 33; i++) {
            double x = 18 + i * 8;
            color(dark ? 0xd9dfea : 0x3b4557, i % 4 == 0 ? .28 : .14);
            cairo_rectangle(cr, x, 0, 1, i % 4 == 0 ? 12 : 7);
            cairo_fill(cr);
        }
        txt("Conversor de unidades", 146, 36, 12, tintaSuave);
        soft_shadow(cr, 16, 53, 260, 46, 16, .16, 5, 2);
        if (dark)
            placa(cr, 16, 53, 260, 46, 16, .18, .20, .26, .78);
        else
            placa(cr, 16, 53, 260, 46, 16, 1., 1., 1., .94);
        txt(pref("units").empty() ? "km  ⇄  mi" : pref("units"), 146, 76, pref("units").size() > 20 ? 14 : 19, -1, 236);
        txt("Distancia  ·  Peso  ·  Temperatura", 146, 119, 11, tintaSuave);
    } else if (k == "gif") {
        if (auto frame = gif.cuadro()) {
            int a = gdk_pixbuf_get_width(frame), b = gdk_pixbuf_get_height(frame);
            double s = max(w / double(a), h / double(b));
            cairo_save(cr);
            cairo_translate(cr, (w - s * a) / 2, (h - s * b) / 2);
            cairo_scale(cr, s, s);
            gdk_cairo_set_source_pixbuf(cr, frame, 0, 0);
            cairo_paint(cr);
            cairo_restore(cr);
        } else {
            fondo(0x282c37, 0x0c0e14);
            textura(M::Rejilla, .22);
            halo(w * .5, h * .36, max(w, h) * .6, .86, .93, .45, .10);
            if (cl) {
                color(0x10141e, .84);
                rrect(cr, 45, 157, w-90, 78, 16);
                cairo_fill(cr);
            }
            double k = w / 292.;
            bool chico = w < 200;
            double cy = chico ? h * .37 : h * .40;
            double bs = chico ? 38 : 62 * k;
            double r = bs * .30;
            soft_shadow(cr, w / 2. - bs / 2., cy - bs / 2., bs, bs, r, .35, 6 * k + 2, 3);
            auto bg = cairo_pattern_create_linear(0, cy - bs / 2., 0, cy + bs / 2.);
            cairo_pattern_add_color_stop_rgb(bg, 0, .86, .96, .56);
            cairo_pattern_add_color_stop_rgb(bg, 1, .56, .80, .26);
            cairo_set_source(cr, bg);
            rrect(cr, w / 2. - bs / 2., cy - bs / 2., bs, bs, r);
            cairo_fill(cr);
            cairo_pattern_destroy(bg);
            color(0x1c2a0c);
            cairo_move_to(cr, w / 2. - bs * .12, cy - bs * .19);
            cairo_line_to(cr, w / 2. + bs * .21, cy);
            cairo_line_to(cr, w / 2. - bs * .12, cy + bs * .19);
            cairo_close_path(cr);
            cairo_fill(cr);
            int tsize = chico ? 10 : max(11, int(round(16 * k)));
            int ssize = chico ? 9 : max(10, int(round(12 * k)));
            txt("GIF en bucle", w / 2., cy + bs / 2. + (chico ? 18 : 28 * k), tsize, blanco);
            string sub = gif.aviso.empty() ? "Elegí un archivo" : gif.aviso;
            txt(sub, w / 2., cy + bs / 2. + (chico ? 34 : 48 * k), ssize,
                gif.aviso.empty() ? 0xaeb7c8 : 0xffb3a8, max(60, w - 28));
            if (!chico)
                txt("Hasta 12 MB", w / 2., cy + bs / 2. + 70 * k, max(10, int(round(11 * k))),
                    0xb6becb);
        }
    } else if (servicios.count(k)) {
        auto &s = servicios.at(k);
        auto &r = resultados[k];
        string q = pref("query-" + k);
        if (q.empty())
            q = s.pista;
        auto campo = [&](int y, int alto) {
            if (dark && !cl)
                placa(cr, 12, y, 268, alto, 13, .045, .085, .15, .82);
            else
                placa(cr, 12, y, 268, alto, 13, 1., 1., 1., .97);
        };
        int pista = dark && !cl ? 0xbad0ec : 0x505c70;
        int texto = dark && !cl ? blanco : tinta;
        if (k == "google") {
            auto &m = motor_actual();
            soft_shadow(cr, 8, 22, 104, 40, 14, .18, 4, 2);
            placa(cr, 8, 20, 104, 40, 14, 1., 1., 1., .96);
            if (auto p = logo_motor(m)) {
                double a = gdk_pixbuf_get_width(p), b = gdk_pixbuf_get_height(p);
                double sc = min(76. / a, 26. / b);
                double lw = a * sc, lh = b * sc;
                cairo_save(cr);
                cairo_translate(cr, 14 + (78 - lw) / 2, 40 - lh / 2);
                cairo_scale(cr, sc, sc);
                gdk_cairo_set_source_pixbuf(cr, p, 0, 0);
                cairo_paint(cr);
                cairo_restore(cr);
            } else
                txt(m.nombre, 54, 40, 13, tinta, 74);
            color(0x55606f);
            cairo_move_to(cr, 97, 37);
            cairo_line_to(cr, 104, 37);
            cairo_line_to(cr, 100.5, 42);
            cairo_close_path(cr);
            cairo_fill(cr);
            soft_shadow(cr, 118, 22, 166, 40, 14, .16, 4, 2);
            if (dark) {
                rrect(cr, 118, 20, 166, 40, 14);
                cairo_set_source_rgba(cr, 1, 1, 1, .11);
                cairo_fill_preserve(cr);
                cairo_set_source_rgba(cr, 1, 1, 1, .16);
                cairo_set_line_width(cr, 1);
                cairo_stroke(cr);
            } else {
                placa(cr, 118, 20, 166, 40, 14, 1., 1., 1., .96);
            }
            txt("Buscar en " + m.nombre, 132, 40, m.nombre.size() > 8 ? 11 : 13,
                dark ? 0xd6dbe6 : 0x5b6577, 138, 1);
        } else if (k == "translate") {
            fondo(s.arriba, s.abajo);
            textura(M::Denim, .38);
            halo(40, 0, 190, 1, 1, 1, .16);
            txt("Traductor", 18, 20, 13, blanco, 0, 1);
            txt("Google", 274, 20, 11, 0xdbe9fb, 0, 2);
            soft_shadow(cr, 12, 34, 268, 40, 13, .20, 5, 2);
            campo(34, 40);
            txt(r.titulo.empty() ? "Escribí para traducir" : r.titulo, 26, 54, 13,
                r.titulo.empty() ? pista : texto, 240, 1);
            disk(146, 84, 9.5, 0xffffff, .16);
            color(blanco, .90);
            cairo_set_line_width(cr, 1.6);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_move_to(cr, 142, 82);
            cairo_line_to(cr, 146, 86);
            cairo_line_to(cr, 150, 82);
            cairo_stroke(cr);
            soft_shadow(cr, 12, 96, 268, 72, 14, .20, 5, 2);
            campo(96, 72);
            auto l = pango_cairo_create_layout(cr);
            auto f = pango_font_description_from_string("Inter 14px");
            pango_layout_set_font_description(l, f);
            pango_font_description_free(f);
            pango_layout_set_width(l, 238 * PANGO_SCALE);
            pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR);
            pango_layout_set_height(l, 56 * PANGO_SCALE);
            pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
            pango_layout_set_text(l, r.detalle.empty() ? "Traducción" : r.detalle.c_str(), -1);
            if (r.detalle.empty())
                color(pista);
            else
                color(texto);
            cairo_move_to(cr, 27, 106);
            pango_cairo_show_layout(cr, l);
            g_object_unref(l);
        } else if (k == "flight") {
            fondo(s.arriba, s.abajo);
            textura(M::Lino, .34);
            halo(252, 74, 150, .55, .78, 1., .16);
            for (int i = 0; i < 4; i++) {
                color(blanco, .07);
                cairo_set_line_width(cr, 1);
                cairo_arc(cr, 252, 74, 20 + i * 20, G_PI * .55, G_PI * 1.45);
                cairo_stroke(cr);
            }
            txt("SEGUIMIENTO DE VUELO", 18, 20, 9, 0xc3d1ed, 0, 1);
            txt(q, 274, 20, 10, 0xd6e5f6, 0, 2);
            soft_shadow(cr, 238 - 27, 74 - 27, 54, 54, 27, .30, 5, 2);
            disk(238, 74, 27, blanco, .10);
            color(blanco, .22);
            cairo_set_line_width(cr, 1);
            cairo_arc(cr, 238, 74, 27, 0, 2 * G_PI);
            cairo_stroke(cr);
            cairo_save(cr);
            cairo_translate(cr, 238, 74);
            cairo_rotate(cr, .72);
            cairo_scale(cr, .95, .95);
            color(oro);
            cairo_move_to(cr, 0, -15);
            cairo_curve_to(cr, 2.2, -15, 3, -10, 3, -5);
            cairo_line_to(cr, 14, 3);
            cairo_line_to(cr, 14, 6);
            cairo_line_to(cr, 3, 1.5);
            cairo_line_to(cr, 2.5, 10);
            cairo_line_to(cr, 6.5, 13);
            cairo_line_to(cr, 6.5, 15);
            cairo_line_to(cr, 0, 13.5);
            cairo_line_to(cr, -6.5, 15);
            cairo_line_to(cr, -6.5, 13);
            cairo_line_to(cr, -2.5, 10);
            cairo_line_to(cr, -3, 1.5);
            cairo_line_to(cr, -14, 6);
            cairo_line_to(cr, -14, 3);
            cairo_line_to(cr, -3, -5);
            cairo_curve_to(cr, -3, -10, -2.2, -15, 0, -15);
            cairo_fill(cr);
            cairo_restore(cr);
            txt(r.titulo.empty() ? "Buscar vuelo" : r.titulo, 18, 56, 20, blanco, 186, 1);
            string detalle = r.detalle.empty() ? "Ingresá el número o\nel indicativo ICAO" : r.detalle;
            auto l = pango_cairo_create_layout(cr);
            auto f = pango_font_description_from_string("Inter SemiBold");
            pango_font_description_set_absolute_size(f, 12.5 * PANGO_SCALE);
            pango_layout_set_font_description(l, f);
            pango_font_description_free(f);
            pango_layout_set_width(l, 186 * PANGO_SCALE);
            pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR);
            pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
            pango_layout_set_spacing(l, 3 * PANGO_SCALE);
            pango_layout_set_text(l, detalle.c_str(), -1);
            color(0xd7e4f3);
            cairo_move_to(cr, 18, 78);
            pango_cairo_show_layout(cr, l);
            g_object_unref(l);
            rrect(cr, 16, 142, 260, 26, 13);
            cairo_set_source_rgba(cr, 0, 0, 0, .28);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 1, 1, 1, .08);
            cairo_set_line_width(cr, 1);
            cairo_stroke(cr);
            txt(r.fuente.empty() ? "adsb.lol   ·   Horarios" : r.fuente, 146, 155, 11, 0xdbe6f2,
                240);
        } else if (k == "stock") {
            fondo(s.arriba, s.abajo);
            textura(M::Pizarra, .38);
            bool alcista = r.serie.size() > 1 && r.serie.back() >= r.serie.front();
            halo(230, 20, 160, alcista ? .35 : 1., alcista ? .85 : .45, alcista ? .60 : .40, .12);
            txt("BOLSA", 18, 20, 9, 0x9fb4c4, 0, 1);
            txt("1 MES", 274, 20, 9, 0x8fa4b4, 0, 2);
            string titulo = r.titulo.empty() ? q : r.titulo;
            txt(titulo, 18, 51, 18, blanco, r.fuente.size() ? 116 : 250, 1);
            if (r.fuente.size())
                txt(r.detalle, 274, 51, 17, blanco, 130, 2);
            double top = 80, bottom = 156, left = 18, right = 274;
            for (int i = 0; i < 5; i++) {
                color(blanco, .07);
                cairo_rectangle(cr, left, top + i * (bottom - top) / 4, right - left, 1);
                cairo_fill(cr);
            }
            if (r.serie.size() > 1) {
                auto [lo, hi] = minmax_element(r.serie.begin(), r.serie.end());
                auto yDe = [&](double v) {
                    return *hi == *lo ? (top + bottom) / 2 : bottom - (bottom - top) * (v - *lo) / (*hi - *lo);
                };
                int linea = alcista ? 0x65f5ac : 0xff9385;
                cairo_new_path(cr);
                for (size_t i = 0; i < r.serie.size(); i++) {
                    double x = left + (right - left) * i / (r.serie.size() - 1);
                    double y = yDe(r.serie[i]);
                    if (i)
                        cairo_line_to(cr, x, y);
                    else
                        cairo_move_to(cr, x, y);
                }
                cairo_line_to(cr, right, bottom);
                cairo_line_to(cr, left, bottom);
                cairo_close_path(cr);
                auto relleno = cairo_pattern_create_linear(0, top, 0, bottom);
                cairo_pattern_add_color_stop_rgba(relleno, 0, ((linea >> 16) & 255) / 255.,
                                                  ((linea >> 8) & 255) / 255., (linea & 255) / 255.,
                                                  .24);
                cairo_pattern_add_color_stop_rgba(relleno, 1, ((linea >> 16) & 255) / 255.,
                                                  ((linea >> 8) & 255) / 255., (linea & 255) / 255.,
                                                  0);
                cairo_set_source(cr, relleno);
                cairo_fill(cr);
                cairo_pattern_destroy(relleno);
                cairo_new_path(cr);
                for (size_t i = 0; i < r.serie.size(); i++) {
                    double x = left + (right - left) * i / (r.serie.size() - 1);
                    double y = yDe(r.serie[i]);
                    if (i)
                        cairo_line_to(cr, x, y);
                    else
                        cairo_move_to(cr, x, y);
                }
                color(linea);
                cairo_set_line_width(cr, 2.2);
                cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
                cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
                cairo_stroke(cr);
                double lx = left + (right - left), ly = yDe(r.serie.back());
                disk(lx, ly, 5, linea, .25);
                disk(lx, ly, 2.6, linea);
            } else {
                txt(r.detalle.empty()  ? "Consultar símbolo"
                    : r.fuente.empty() ? r.detalle
                                       : "Sin historial",
                    146, 118, 13, 0xbfd0dc, 236);
            }
            txt(r.fuente.empty() ? "Yahoo Finance" : r.fuente, 146, 182, 10, 0x93a7b6, 250);
        } else {
            fondo(s.arriba, s.abajo);
            halo(40, 0, 180, 1, 1, 1, .16);
            bool dic = k == "dict";
            if (cl) {
                textura(dic ? M::CueroRojo : M::Denim, .48);
                costura(cr, 6, 6, w-12, h-12, 17);
            }
            disk(28, 22, 11, blanco, .14);
            color(blanco, .92);
            cairo_set_line_width(cr, 1.3);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            if (dic) {
                cairo_move_to(cr, 28, 18);
                cairo_curve_to(cr, 25, 16.5, 22, 16.5, 20, 17.5);
                cairo_line_to(cr, 20, 27);
                cairo_curve_to(cr, 22, 26, 25, 26, 28, 27.5);
                cairo_curve_to(cr, 31, 26, 34, 26, 36, 27);
                cairo_line_to(cr, 36, 17.5);
                cairo_curve_to(cr, 34, 16.5, 31, 16.5, 28, 18);
                cairo_stroke(cr);
                cairo_move_to(cr, 28, 18);
                cairo_line_to(cr, 28, 27.5);
                cairo_stroke(cr);
            } else {
                cairo_arc(cr, 28, 22, 6.5, 0, 2 * G_PI);
                cairo_stroke(cr);
                cairo_move_to(cr, 21.5, 22);
                cairo_line_to(cr, 34.5, 22);
                cairo_stroke(cr);
                cairo_save(cr);
                cairo_translate(cr, 28, 22);
                cairo_scale(cr, .45, 1);
                cairo_arc(cr, 0, 0, 6.5, 0, 2 * G_PI);
                cairo_restore(cr);
                cairo_stroke(cr);
            }
            txt(dic ? "Diccionarios" : "Web", 46, 22, 13, blanco, 0, 1);
            txt(dic ? "RAE y más" : "HTTPS", 274, 22, 10, 0xd6e2ec, 0, 2);
            soft_shadow(cr, 12, 42, 268, 36, 12, .20, 4, 2);
            campo(42, 36);
            bool vacio = pref("query-" + k).empty();
            txt(q, 26, 60, 13, vacio ? pista : texto, 240, 1);
        }
    }
}
