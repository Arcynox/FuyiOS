// El reloj deja pasar los clics salvo en el acceso al buscador.
#include "cristal.h"
#include "pantalla.h"

static GtkWidget *window;
static cairo_surface_t *cache;
static guint next_minute, pending;
static int width, height, clock_height;
static cairo_rectangle_int_t field;
static gboolean hovering;
static cairo_surface_t *previous;
static char current[6];
static int first_digit;
static gint64 roll_start;
static double roll;

static gboolean clock_motion(void) {
    gboolean motion = FALSE;
    g_object_get(gtk_widget_get_settings(window),"gtk-enable-animations",&motion,NULL);
    return motion && gtk_widget_get_mapped(window) && gdk_screen_is_composited(gtk_widget_get_screen(window));
}

static gboolean clock_frame(GtkWidget *w, GdkFrameClock *clock, gpointer data) {
    double t = CLAMP((gdk_frame_clock_get_frame_time(clock)-roll_start)/260000.,0.,1.);
    roll = 1-(1-t)*(1-t)*(1-t);
    gtk_widget_queue_draw(w);
    if (t < 1 && clock_motion()) return G_SOURCE_CONTINUE;
    g_clear_pointer(&previous,cairo_surface_destroy);
    return G_SOURCE_REMOVE;
}

static void refresh(void) {
    gboolean glass = gdk_screen_is_composited(gtk_widget_get_screen(window));
    int scale = gtk_widget_get_scale_factor(window);
    GDateTime *now = g_date_time_new_now_local();
    char *time = g_date_time_format(now, "%H:%M");
    if (cache && !previous && strcmp(current,time) && clock_motion() &&
        cairo_image_surface_get_width(cache) == width*scale &&
        cairo_image_surface_get_height(cache) == height*scale) {
        first_digit = 0;
        while (current[first_digit] == time[first_digit]) first_digit++;
        previous = cache;
        cache = NULL;
        roll_start = g_get_monotonic_time();
        roll = 0;
        gtk_widget_add_tick_callback(window,clock_frame,NULL,NULL);
    }
    g_strlcpy(current,time,sizeof current);
    if (cache) cairo_surface_destroy(cache);
    cache = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width*scale, height*scale);
    cairo_surface_set_device_scale(cache, scale, scale);
    cairo_t *cr = cairo_create(cache);
    cairo_save(cr);
    cairo_scale(cr, width/392., clock_height/122.);
    char *date = g_date_time_format(now, "%A, %-d de %B");
    date[0] = g_ascii_toupper(date[0]);
    render_clock(cr, time, date, glass);
    cairo_restore(cr);
    double x = field.x, y = field.y + 21;
    cairo_set_source_rgba(cr,.045,.085,.15,glass ? (hovering ? .87 : .69) : 1);
    cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr,42);
    cairo_move_to(cr,x+21,y);
    cairo_line_to(cr,x+field.width-21,y);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr,1,1,1,hovering ? .65 : .26);
    cairo_set_line_width(cr,1.2);
    cairo_arc(cr,x+field.width-21,y,20.3,-G_PI_2,G_PI_2);
    cairo_arc(cr,x+21,y,20.3,G_PI_2,3*G_PI_2);
    cairo_close_path(cr);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr,1,1,1,.96);
    cairo_set_line_width(cr,1.8);
    cairo_arc(cr,x+24,y-2,6,0,2*G_PI);
    cairo_move_to(cr,x+29,y+3);
    cairo_line_to(cr,x+34,y+8);
    cairo_stroke(cr);
    text_path(cr,"Buscar apps y ajustes",15,500,0,x+131,y);
    cairo_fill(cr);
    if (field.width >= 344) {
        cairo_set_source_rgba(cr,1,1,1,.78);
        text_path(cr,"Super + Espacio",12,500,0,x+field.width-68,y);
        cairo_fill(cr);
    }
    cairo_destroy(cr);
    g_free(time);
    g_free(date);
    g_date_time_unref(now);
    // Sin compositor se recorta la ventana a la tinta para evitar el rectángulo negro.
    cairo_region_t *shape = glass ? NULL : gdk_cairo_region_create_from_surface(cache);
    gtk_widget_shape_combine_region(window, shape);
    if (shape) cairo_region_destroy(shape);
    cairo_region_t *input = cairo_region_create_rectangle(&field);
    gtk_widget_input_shape_combine_region(window, input);
    cairo_region_destroy(input);
    gtk_widget_queue_draw(window);
}

static gboolean update_clock(gpointer unused) {
    refresh();
    GDateTime *now = g_date_time_new_now_local();
    next_minute = g_timeout_add_seconds(60 - g_date_time_get_second(now), update_clock, NULL);
    g_date_time_unref(now);
    return G_SOURCE_REMOVE;
}

static gboolean paint(GtkWidget *widget, cairo_t *cr, gpointer data) {
    if (!cache) return FALSE;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(cr, cache, 0, 0);
    cairo_paint(cr);
    if (previous) {
        const int edges[] = {48,120,182,210,272};
        double x = edges[first_digit]*width/392., band = clock_height*91/122.;
        cairo_rectangle(cr,x,0,width-x,band);
        cairo_clip(cr);
        cairo_set_source_rgba(cr,0,0,0,0);
        cairo_paint(cr);
        cairo_set_operator(cr,CAIRO_OPERATOR_OVER);
        cairo_set_source_surface(cr,previous,0,-band*roll);
        cairo_paint_with_alpha(cr,1-roll);
        cairo_set_source_surface(cr,cache,0,band*(1-roll));
        cairo_paint_with_alpha(cr,roll);
    }
    return TRUE;
}

static void position(void) {
    GdkDisplay *display = gtk_widget_get_display(window);
    GdkMonitor *monitor = gdk_display_get_primary_monitor(display);
    if (!monitor) monitor = gdk_display_get_monitor(display, 0);
    if (!monitor) return;
    GdkRectangle rect;
    gdk_monitor_get_geometry(monitor, &rect);
    double factor = clock_scale(rect.width, rect.height);
    width = (int)(392*factor);
    clock_height = (int)(122*factor);
    height = clock_height + 56;
    int bar = MIN(width-2, CLAMP(rect.width/4,240,368));
    field = (cairo_rectangle_int_t){(width-bar)/2,clock_height+13,bar,42};
    gtk_widget_set_size_request(window, width, height);
    gtk_window_resize(GTK_WINDOW(window), width, height);
    gtk_window_move(GTK_WINDOW(window), rect.x+(rect.width-width)/2, rect.y+CLAMP(rect.height/12, 46, 96));
    if (gtk_widget_get_realized(window)) refresh();
}

static gboolean reposition(gpointer unused) {
    pending = 0;
    position();
    return G_SOURCE_REMOVE;
}

static void schedule_position(void) {
    if (pending) g_source_remove(pending);
    pending = g_timeout_add(120, reposition, NULL);
}

static gboolean hover_search(GtkWidget *w, GdkEventCrossing *event, gpointer data) {
    hovering = event->type == GDK_ENTER_NOTIFY;
    refresh();
    return FALSE;
}

static gboolean open_search(GtkWidget *w, GdkEventButton *e, gpointer data) {
    if (e->button != 1 || e->type != GDK_BUTTON_PRESS || e->y < field.y) return FALSE;
    return g_spawn_command_line_async("/usr/local/bin/fuyi-buscar",NULL);
}

static int command(GtkApplication *app, GApplicationCommandLine *line, gpointer data) {
    int argc;
    char **args = g_application_command_line_get_arguments(line, &argc);
    gboolean hide = argc == 2 && g_str_equal(args[1], "ocultar");
    g_strfreev(args);
    if (hide) {
        if (window) gtk_widget_destroy(window);
        return 0;
    }
    g_autofree char *prefs = g_build_filename(g_get_user_config_dir(), "fuyi", "paisaje", NULL);
    g_autofree char *name = NULL;
    if (!g_file_get_contents(prefs, &name, NULL, NULL)) name = g_strdup("FitzRoy");
    g_strstrip(name);
    if (!strchr(name, '/')) {
        g_autofree char *path = g_strdup_printf("/usr/local/share/fuyi/vistas/%s.color", name);
        g_autofree char *color = NULL;
        if (g_file_get_contents(path, &color, NULL, NULL)) gdk_rgba_parse(&tint, color);
    }
    if (window) {
        refresh();
        return 0;
    }
    window = gtk_application_window_new(app);
    GtkWindow *w = GTK_WINDOW(window);
    gtk_window_set_title(w, "Reloj de FuyiOS");
    gtk_window_set_type_hint(w, GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_set_decorated(w, FALSE);
    gtk_window_set_keep_below(w, TRUE);
    gtk_window_set_resizable(w, FALSE);
    gtk_window_set_accept_focus(w, FALSE);
    gtk_window_set_focus_on_map(w, FALSE);
    gtk_window_set_skip_taskbar_hint(w, TRUE);
    gtk_window_set_skip_pager_hint(w, TRUE);
    gtk_window_stick(w);
    GdkScreen *screen = gtk_widget_get_screen(window);
    GdkVisual *visual = gdk_screen_get_rgba_visual(screen);
    if (visual) gtk_widget_set_visual(window, visual);
    gtk_widget_set_app_paintable(window, TRUE);
    gtk_widget_add_events(window,GDK_BUTTON_PRESS_MASK | GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(window,"enter-notify-event",G_CALLBACK(hover_search),NULL);
    g_signal_connect(window,"leave-notify-event",G_CALLBACK(hover_search),NULL);
    g_signal_connect(window,"button-press-event",G_CALLBACK(open_search),NULL);
    g_signal_connect(window, "draw", G_CALLBACK(paint), NULL);
    g_signal_connect_swapped(screen, "monitors-changed", G_CALLBACK(schedule_position), NULL);
    g_signal_connect_swapped(screen, "composited-changed", G_CALLBACK(refresh), NULL);
    g_signal_connect_swapped(window, "notify::scale-factor", G_CALLBACK(schedule_position), NULL);
    position();
    gtk_widget_realize(window);
    g_autoptr(GdkCursor) cursor = gdk_cursor_new_from_name(gtk_widget_get_display(window),"pointer");
    gdk_window_set_cursor(gtk_widget_get_window(window),cursor);
    update_clock(NULL);
    gtk_widget_show(window);
    return 0;
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("com.arcynox.fuyios.clock", G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(app, "command-line", G_CALLBACK(command), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    if (next_minute) g_source_remove(next_minute);
    if (pending) g_source_remove(pending);
    g_clear_pointer(&previous,cairo_surface_destroy);
    if (cache) cairo_surface_destroy(cache);
    g_object_unref(app);
    return status;
}
