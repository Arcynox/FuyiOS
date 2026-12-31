#pragma once
#include <gtk/gtk.h>

typedef struct { const char *name, *bar, *accent, *light; } InicioColor;
static const InicioColor inicio_colors[] = {
    {"Océano", "#16263a", "#175dc2", "#78bdff"},
    {"Bosque", "#12312e", "#096957", "#65ddba"},
    {"Ciruela", "#302440", "#7544ac", "#d2a8ff"},
    {"Arcilla", "#392522", "#a73d26", "#ffa990"},
    {"Grafito", "#23272d", "#475363", "#d6dce6"}
};

static inline char *inicio_path(void) {
    return g_build_filename(g_get_user_config_dir(),"fuyi","color-inicio",NULL);
}
static inline guint inicio_index(void) {
    g_autofree char *path = inicio_path();
    g_autofree char *name = NULL;
    if (g_file_get_contents(path,&name,NULL,NULL))
        for (guint i=0;i<G_N_ELEMENTS(inicio_colors);++i)
            if (!g_strcmp0(name,inicio_colors[i].name)) return i;
    return 0;
}
