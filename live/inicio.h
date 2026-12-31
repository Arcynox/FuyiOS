#pragma once
#include "colores.h"

// Cuadrícula de aplicaciones. El botón conserva su nombre para lectores de pantalla.
static gboolean draw_inicio(GtkWidget *w,cairo_t *cr,gpointer unused) {
    cairo_translate(cr,gtk_widget_get_allocated_width(w)/2.,gtk_widget_get_allocated_height(w)/2.);
    cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr,4);
    GdkRGBA ink;
    gtk_style_context_get_color(gtk_widget_get_style_context(w),GTK_STATE_FLAG_NORMAL,&ink);
    for (int y=-1;y<=1;y++) for (int x=-1;x<=1;x++) {
        if (!x && !y) gdk_cairo_set_source_rgba(cr,&ink);
        else cairo_set_source_rgb(cr,1,1,1);
        cairo_arc(cr,7*x,7*y,2.35,0,2*G_PI);
        cairo_fill(cr);
    }
    return TRUE;
}
static void panel_palette(GtkCssProvider *css) {
    const InicioColor *c = &inicio_colors[inicio_index()];
    // La bandeja externa usa el fondo de barra/tareas.css en otro proceso.
    g_autofree char *rules = g_strdup_printf(
        ".xfce4-panel.harbour.tareas {background:linear-gradient(to right,%s 12%%,#20252c 57%%);}"
        ".xfce4-panel.harbour.tareas button:hover {background:shade(%s,1.42);}"
        ".xfce4-panel.harbour.tareas button.task, #inicio-glyph {color:%s;}"
        ".xfce4-panel.harbour.tareas button.inicio {padding:0 12px;}",c->bar,c->bar,c->light);
    gtk_css_provider_load_from_data(css,rules,-1,NULL);
}
static void release_palette(GtkWidget *button,GtkCssProvider *css) {
    gtk_style_context_remove_provider_for_screen(gtk_widget_get_screen(button),GTK_STYLE_PROVIDER(css));
    g_object_unref(css);
}

static GtkWidget *inicio_button(void) {
    GtkWidget *b = gtk_button_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(b),"inicio");
    gtk_widget_set_tooltip_text(b,"Inicio · Super");
    atk_object_set_name(gtk_widget_get_accessible(b),"Inicio");
    GtkWidget *icon = gtk_drawing_area_new();
    gtk_widget_set_name(icon,"inicio-glyph");
    gtk_widget_set_size_request(icon,24,24);
    gtk_container_add(GTK_CONTAINER(b),icon);
    g_signal_connect(icon,"draw",G_CALLBACK(draw_inicio),NULL);
    g_signal_connect(b,"clicked",G_CALLBACK(launch),"/usr/local/bin/fuyi-aplicaciones --inicio");
    GtkCssProvider *css = gtk_css_provider_new();
    panel_palette(css);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(b),GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_USER+1);
    g_signal_connect(b,"destroy",G_CALLBACK(release_palette),css);
    g_autofree char *path = inicio_path();
    g_autoptr(GFile) file = g_file_new_for_path(path);
    GFileMonitor *monitor = g_file_monitor_file(file,G_FILE_MONITOR_NONE,NULL,NULL);
    if (monitor) {
        g_signal_connect_object(monitor,"changed",G_CALLBACK(panel_palette),css,G_CONNECT_SWAPPED);
        g_object_set_data_full(G_OBJECT(b),"palette-monitor",monitor,g_object_unref);
    }
    return b;
}
