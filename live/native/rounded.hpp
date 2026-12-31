#pragma once
#include <algorithm>
#include <cairo.h>
#include <glib.h>

// Arcos en sentido horario desde la esquina superior derecha, en coordenadas de Cairo.
inline void rounded(cairo_t *cr, double w, double h) {
    const double r = std::min({23., w / 2, h / 2});
    cairo_new_path(cr);
    cairo_arc(cr, w - r, r, r, -G_PI_2, 0);
    cairo_arc(cr, w - r, h - r, r, 0, G_PI_2);
    cairo_arc(cr, r, h - r, r, G_PI_2, G_PI);
    cairo_arc(cr, r, r, r, G_PI, 3 * G_PI_2);
    cairo_close_path(cr);
}
