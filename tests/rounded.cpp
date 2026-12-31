#include "../live/native/rounded.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

static void check(int w, int h, double scale) {
    int width = std::round(w * scale), height = std::round(h * scale);
    auto surface = cairo_image_surface_create(CAIRO_FORMAT_A8, width, height);
    auto cr = cairo_create(surface);
    cairo_scale(cr, double(width) / w, double(height) / h);
    rounded(cr, w, h);
    cairo_fill(cr);
    assert(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
    cairo_surface_flush(surface);
    const auto pixels = cairo_image_surface_get_data(surface);
    int stride = cairo_image_surface_get_stride(surface);
    // Contrastar cada píxel con la distancia al rectángulo interior.
    double radius = std::min(23., h / 2.);
    double tolerance = std::hypot(double(w) / width, double(h) / height) / 2;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            double dx = std::max(0., radius - (std::min(x, width-1-x) + .5) * w / width);
            double dy = std::max(0., radius - (std::min(y, height-1-y) + .5) * h / height);
            double distance = std::hypot(dx,dy);
            auto alpha = pixels[y*stride+x];
            if (distance < radius - tolerance) assert(alpha >= 250);
            if (distance > radius + tolerance) assert(alpha <= 5);
        }
    }
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
}

int main() {
    for (double scale : {.45, .86, 1., 1.25, 2.}) {
        check(292,140,scale);
        check(140,140,scale);
        check(292,70,scale);
        check(292,54,scale);
        check(136,30,scale);
    }
    puts("Contorno de widgets OK · 25 combinaciones");
}
