#pragma once
#include <gdk/gdk.h>
#include <string>
#include <algorithm>
#include <cairo.h>
#include <cmath>

// Rectángulo redondeado con radio libre para piezas internas de las tarjetas.
inline void rrect(cairo_t *cr, double x, double y, double w, double h, double r) {
    r = std::max(0., std::min({r, w / 2, h / 2}));
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -G_PI_2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, G_PI_2);
    cairo_arc(cr, x + r, y + h - r, r, G_PI_2, G_PI);
    cairo_arc(cr, x + r, y + r, r, G_PI, 3 * G_PI_2);
    cairo_close_path(cr);
}

// Sombra suave aproximada con capas para teclas, botones y placas.
inline void soft_shadow(cairo_t *cr, double x, double y, double w, double h, double r,
                        double alpha = .28, double blur = 5, double dy = 2) {
    for (int i = 4; i >= 1; --i) {
        double e = blur * i / 4.;
        rrect(cr, x - e, y + dy - e, w + 2 * e, h + 2 * e, r + e);
        cairo_set_source_rgba(cr, 0, 0, 0, alpha * .22 / i);
        cairo_fill(cr);
    }
}

// Placa clara con relieve: luz superior, sombra inferior y borde interior.
inline void relief_plate(cairo_t *cr, double x, double y, double w, double h, double r,
                         double red, double green, double blue, double alpha = 1.) {
    auto luz = [](double c) { return c + (1 - c) * .16; };
    auto sombra = [](double c) { return c * .84; };
    rrect(cr, x, y, w, h, r);
    auto g = cairo_pattern_create_linear(0, y, 0, y + h);
    cairo_pattern_add_color_stop_rgba(g, 0, luz(red), luz(green), luz(blue), alpha);
    cairo_pattern_add_color_stop_rgba(g, 1, sombra(red), sombra(green), sombra(blue), alpha);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    rrect(cr, x + .6, y + .6, w - 1.2, h - 1.2, std::max(0., r - .6));
    auto b = cairo_pattern_create_linear(0, y, 0, y + h);
    cairo_pattern_add_color_stop_rgba(b, 0, 1, 1, 1, .38 * alpha);
    cairo_pattern_add_color_stop_rgba(b, .5, 1, 1, 1, .05 * alpha);
    cairo_pattern_add_color_stop_rgba(b, 1, 0, 0, 0, .14 * alpha);
    cairo_set_source(cr, b);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
    cairo_pattern_destroy(b);
}

// La madera se decodifica una vez y se recorta dentro de cada tarjeta.
inline void nogal(cairo_t *cr, const std::string &ruta, double w, double h, double intensidad) {
    static GdkPixbuf *madera = gdk_pixbuf_new_from_file(ruta.c_str(), nullptr);
    if (!madera)
        return;
    cairo_save(cr);
    double escala = std::max(w / gdk_pixbuf_get_width(madera), h / gdk_pixbuf_get_height(madera));
    cairo_scale(cr, escala, escala);
    gdk_cairo_set_source_pixbuf(cr, madera, 0, 0);
    cairo_paint_with_alpha(cr, intensidad);
    cairo_restore(cr);
}

struct Superficie {
    bool clasica;
    void operator()(cairo_t *cr, double x, double y, double w, double h, double r,
                    double rojo, double verde, double azul, double opacidad = 1.) const {
        if (clasica) {
            relief_plate(cr, x, y, w, h, r, rojo, verde, azul, opacidad);
            return;
        }
        rrect(cr, x, y, w, h, r);
        cairo_set_source_rgba(cr, rojo, verde, azul, opacidad);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, .8);
        cairo_set_source_rgba(cr, 1, 1, 1, .26 * opacidad);
        cairo_stroke(cr);
    }
};
// Orden de las muestras en materiales.jpg, de izquierda a derecha y de arriba abajo.
enum class Material {
    CueroRojo, CueroSuela, Algodon, Reciclado,
    Aluminio, Carbono, Rejilla, Vidrio,
    Fieltro, Lino, Corcho, Denim,
    Cielo, Marmol, Pizarra, Nacar
};

struct Materiales {
    cairo_surface_t *atlas = nullptr;
    int lado = 0;
    explicit Materiales(const std::string &ruta) {
        auto imagen = gdk_pixbuf_new_from_file(ruta.c_str(), nullptr);
        if (!imagen)
            return;
        lado = gdk_pixbuf_get_width(imagen);
        if (lado >= 128 && lado == gdk_pixbuf_get_height(imagen)) {
            atlas = cairo_image_surface_create(CAIRO_FORMAT_RGB24, lado, lado);
            auto cr = cairo_create(atlas);
            gdk_cairo_set_source_pixbuf(cr, imagen, 0, 0);
            cairo_paint(cr);
            cairo_destroy(cr);
        }
        g_object_unref(imagen);
    }
    Materiales(const Materiales &) = delete;
    Materiales &operator=(const Materiales &) = delete;
    ~Materiales() {
        if (atlas)
            cairo_surface_destroy(atlas);
    }
    void pintar(cairo_t *cr, Material material, double x, double y, double w, double h,
                double alpha, double radio = 0) const {
        if (!atlas || alpha <= 0 || w <= 0 || h <= 0)
            return;
        // El margen evita que el filtrado mezcle los bordes de dos muestras.
        double celda = lado / 4., escala = std::max(w, h) / (celda * .94);
        int i = static_cast<int>(material);
        cairo_save(cr);
        cairo_new_path(cr);
        rrect(cr, x, y, w, h, radio);
        cairo_clip(cr);
        cairo_translate(cr, x + w/2, y + h/2);
        cairo_scale(cr, escala, escala);
        cairo_set_source_surface(cr, atlas, -(i%4 + .5)*celda, -(i/4 + .5)*celda);
        cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
        cairo_paint_with_alpha(cr, alpha);
        cairo_restore(cr);
    }
};

inline void costura(cairo_t *cr, double x, double y, double w, double h, double radio) {
    cairo_save(cr);
    double puntos[] = {3, 3};
    cairo_set_dash(cr, puntos, 2, 0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, 1);
    for (int i : {1, 0}) {
        rrect(cr, x, y+i, w, h, radio);
        if (i)
            cairo_set_source_rgba(cr, .12, .03, .01, .65);
        else
            cairo_set_source_rgba(cr, 1., .88, .65, .72);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}
