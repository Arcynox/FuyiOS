#pragma once
#include <glib.h>

static inline int dock_size(int w, int h) {
    if (w < 740 || h < 550) return 36;
    if (w < 1024 || h < 700) return 42;
    if (w < 1240 || h < 780) return 48;
    if (w >= 1920 && h >= 1080) return 64;
    return 56;
}

static inline double clock_scale(int w, int h) {
    return CLAMP(MIN(w/1160., h/710.), .62, 1.35);
}

static inline int search_top(int w, int h) {
    return CLAMP(h/12,46,96) + (int)(122*clock_scale(w,h)) + 13;
}
