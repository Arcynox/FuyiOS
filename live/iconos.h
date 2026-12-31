#pragma once
#include <gtk/gtk.h>

// La misma clave sirve para el lanzador, el buscador y los botones de Harbour.
static inline char *fuyi_icon_dir(void) {
    return g_build_filename(g_get_user_config_dir(), "fuyi", "iconos", NULL);
}
static inline char *fuyi_icon_path(const char *id) {
    if (!id || !*id || strchr(id, '/')) return NULL;
    g_autofree char *dir = fuyi_icon_dir();
    g_autofree char *file = g_strconcat(id, ".png", NULL);
    return g_build_filename(dir, file, NULL);
}
static inline GdkPixbuf *fuyi_icon_custom(const char *id, int size) {
    g_autofree char *path = fuyi_icon_path(id);
    return path ? gdk_pixbuf_new_from_file_at_scale(path, size, size, TRUE, NULL) : NULL;
}
// Los accesos de la sesión conservan rutas absolutas como alternativa al tema GTK.
static inline char *fuyi_icon_name(const char *path) {
    if (!path || !g_str_has_suffix(path, ".svg")) return NULL;
    g_autofree char *stem = g_path_get_basename(path);
    stem[strlen(stem)-4] = 0;
    const char *key = !strcmp(stem,"edit") ? "mousepad" : !strcmp(stem,"term") ? "xfce4-terminal" :
                      !strcmp(stem,"web") ? "firefox-esr" : stem;
    return g_strconcat("fuyi-",key,NULL);
}

static inline GdkPixbuf *fuyi_icon_themed(const char *path, int size) {
    g_autofree char *name = fuyi_icon_name(path);
    if (!name) return NULL;
    return gtk_icon_theme_load_icon(gtk_icon_theme_get_default(), name, size,
                                    GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
}

static inline char *fuyi_icon_key(const char *key, GAppInfo *app) {
    if (*key != '#') return app ? g_strdup(g_app_info_get_id(app)) : NULL;
    if (!strcmp(key, "#13") || !strcmp(key, "#14")) {
        gboolean web = !strcmp(key, "#13");
        g_autoptr(GAppInfo) preferred = g_app_info_get_default_for_type(
            web ? "x-scheme-handler/https" : "text/plain", FALSE);
        const char *id = preferred ? g_app_info_get_id(preferred) : NULL;
        return g_strdup(id ? id : web ? "firefox-esr.desktop" : "org.xfce.mousepad.desktop");
    }
    static const char *pairs[][2] = {
        {"#11", "harbour.apps"}, {"#12", "thunar.desktop"},
        {"#15", "xfce4-terminal.desktop"}, {"#16", "xfce4-notes.desktop"},
        {"#17", "fuyi-tienda.desktop"}, {"#18", "fuyi.desktop"},
        {"#19", "harbour.wall"}, {"#20", "fuyi-control.desktop"}, {"#26", "harbour.trash"}};
    for (guint i = 0; i < G_N_ELEMENTS(pairs); ++i)
        if (!strcmp(key, pairs[i][0])) return g_strdup(pairs[i][1]);
    return NULL;
}
