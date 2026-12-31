#include <gtk/gtk.h>

static void text_path(cairo_t *cr, const char *text, int size, int weight,
                      double spacing, double cx, double cy) {
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *font = pango_font_description_new();
    pango_font_description_set_family(font, "Inter, Sans");
    pango_font_description_set_weight(font, weight);
    pango_font_description_set_absolute_size(font, size * PANGO_SCALE);
    pango_layout_set_font_description(layout, font);
    PangoAttrList *attrs = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_letter_spacing_new(spacing * PANGO_SCALE));
    pango_attr_list_insert(attrs, pango_attr_font_features_new("tnum=1"));
    pango_layout_set_attributes(layout, attrs);
    pango_layout_set_text(layout, text, -1);
    PangoRectangle ink;
    pango_layout_get_pixel_extents(layout, &ink, NULL);
    cairo_move_to(cr, cx - ink.width/2.0 - ink.x, cy - ink.height/2.0 - ink.y);
    pango_cairo_layout_path(cr, layout);
    pango_attr_list_unref(attrs);
    pango_font_description_free(font);
    g_object_unref(layout);
}

static GdkRGBA tint = {.62, .85, 1, 1};

static void render_clock(cairo_t *cr, const char *time, const char *date, gboolean glass) {
    // Centros fijos para que un cambio de dígito no desplace el resto.
    const int centers[] = {89, 151, 196, 241, 303};
    for (int i = 0; i < 5; ++i) {
        char glyph[] = {time[i], 0};
        text_path(cr, glyph, 108, 400, 0, centers[i], i == 2 ? 52 : 47);
    }
    text_path(cr, date, 22, 600, 0, 196, 106);
    double shade = .213*tint.red + .715*tint.green + .072*tint.blue;
    double shadow = shade > .5 ? 0 : 1;
    if (glass) {
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        for (int i = 1; i <= 5; i++) {
            cairo_set_line_width(cr, i*2);
            cairo_set_source_rgba(cr, shadow, shadow, shadow, .20/i);
            cairo_stroke_preserve(cr);
        }
    }
    double lift = shadow ? 0 : .20;
    cairo_set_source_rgb(cr, tint.red*(1-lift)+lift, tint.green*(1-lift)+lift, tint.blue*(1-lift)+lift);
    cairo_fill(cr);
}
