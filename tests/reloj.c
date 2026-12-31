#include "../live/cristal.h"
#include <stdint.h>
#include "../live/pantalla.h"

int main(void) {
    g_assert_cmpint(dock_size(640, 480), ==, 36);
    g_assert_cmpint(dock_size(800, 600), ==, 42);
    g_assert_cmpint(dock_size(1280, 800), ==, 56);
    g_assert_cmpint(dock_size(1920, 1080), ==, 64);
    g_assert_cmpfloat(clock_scale(2560, 600), <, 1.0);
    g_assert_cmpfloat(clock_scale(3840, 2160), ==, 1.35);
    for (int glass = 0; glass <= 1; glass++) {
        cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 392, 122);
        cairo_t *cr = cairo_create(s);
        render_clock(cr, "06:29", "viernes 18 de diciembre", glass);
        cairo_surface_flush(s);
        unsigned date = 0, solid = 0, translucent = 0;
        for (int y = 0; y < 122; y++) {
            uint32_t *row = (uint32_t *)(cairo_image_surface_get_data(s)
                                         + y * cairo_image_surface_get_stride(s));
            for (int x = 0; x < 392; x++) {
                unsigned a = row[x] >> 24;
                if (x < 12 || x >= 380) g_assert_cmpuint(a, ==, 0);
                if (y >= 92) date += a > 200;
                else {
                    solid += a > 235;
                    translucent += a > 55 && a < 190;
                }
            }
        }
        g_assert_cmpuint(date, >, 100);
        g_assert_cmpuint(solid, >, 300);
        if (glass) g_assert_cmpuint(translucent, >, 300);
        cairo_destroy(cr);
        cairo_surface_destroy(s);
    }
}
