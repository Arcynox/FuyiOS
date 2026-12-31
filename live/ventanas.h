#pragma once
// ABI de libwnck 3 incluida en la sesión XFCE de Debian.
typedef struct _WnckScreen WnckScreen;
typedef struct _WnckWindow WnckWindow;
typedef struct _WnckWorkspace WnckWorkspace;
extern WnckScreen *wnck_screen_get_default(void);
extern void wnck_screen_force_update(WnckScreen *);
extern GList *wnck_screen_get_windows_stacked(WnckScreen *);
extern WnckWindow *wnck_screen_get_active_window(WnckScreen *);
extern gboolean wnck_screen_get_showing_desktop(WnckScreen *);
extern void wnck_screen_toggle_showing_desktop(WnckScreen *,gboolean);
extern WnckWindow *wnck_window_get_transient(WnckWindow *);
extern const char *wnck_window_get_class_group_name(WnckWindow *);
extern const char *wnck_window_get_class_instance_name(WnckWindow *);
extern const char *wnck_window_get_name(WnckWindow *);
extern gboolean wnck_window_is_skip_tasklist(WnckWindow *);
extern gboolean wnck_window_is_minimized(WnckWindow *);
extern GdkPixbuf *wnck_window_get_icon(WnckWindow *);
extern WnckWorkspace *wnck_window_get_workspace(WnckWindow *);
extern void wnck_workspace_activate(WnckWorkspace *,guint32);
extern void wnck_window_activate_transient(WnckWindow *,guint32);
extern void wnck_window_set_icon_geometry(WnckWindow *,int,int,int,int);
extern void wnck_window_minimize(WnckWindow *);
extern void wnck_window_unminimize(WnckWindow *,guint32);

static WnckScreen *desktop;
static GtkWidget *running;
static int panel_size = 56, task_size = 56;
static guint refresh_id;
static gchar *browser, *editor;

static gchar *preferred(const char *type,const char *fallback) {
    GAppInfo *app = g_app_info_get_default_for_type(type,FALSE);
    const char *id = app ? g_app_info_get_id(app) : NULL;
    gchar *name = g_ascii_strdown(id ? id : fallback,-1);
    if (g_str_has_suffix(name,".desktop")) name[strlen(name)-8] = 0;
    g_clear_object(&app);
    return name;
}

static gboolean matches_app(const char *id,const char *cls) {
    if (!id || !*cls) return FALSE;
    const char *last = strrchr(id,'.');
    return !strcmp(id,cls) || (last && !strcmp(last+1,cls)) ||
        (!strcmp(id,"firefox-esr") && !strcmp(cls,"firefox")) ||
        (!strcmp(id,"google-chrome") && !strcmp(cls,"google-chrome-stable")) ||
        (!strcmp(id,"org.xfce.mousepad") && !strcmp(cls,"mousepad"));
}

static int pinned(const char *cls,const char *title) {
    if (!strcmp(cls,"thunar"))
        return g_str_has_prefix(title,"Papelera") || g_str_has_prefix(title,"Trash") ? 26 : 12;
    if (!strcmp(cls,"xfce4-terminal")) return 15;
    if (!strcmp(cls,"xfce4-notes")) return 16;
    if (!strcmp(cls,"fuyi-tienda")) return 17;
    if (!strcmp(cls,"fuyi")) return 18;
    if (!strcmp(cls,"zenity") && !strcmp(title,"Personalizar FuyiOS")) return 19;
    if (!strcmp(cls,"fuyi-control")) return 20;
    if (matches_app(browser,cls)) return 13;
    if (matches_app(editor,cls)) return 14;
    return 0;
}

static gchar *group_key(WnckWindow *w) {
    if (wnck_window_is_skip_tasklist(w)) return NULL;
    const char *key = wnck_window_get_class_group_name(w);
    if (!key || !*key) key = wnck_window_get_class_instance_name(w);
    if (!key || !*key) return NULL;
    g_autofree gchar *cls = g_ascii_strdown(key,-1);
    if (!strcmp(cls,"fuyi-aplicaciones") || !strcmp(cls,"fuyi-buscar") ||
        !strcmp(cls,"xfdesktop") || !strcmp(cls,"xfce4-panel")) return NULL;
    int id = pinned(cls,wnck_window_get_name(w));
    return id ? g_strdup_printf("#%d",id) : g_strdup(cls);
}

// Un diálogo sin botón propio conserva la marca de foco de la ventana que lo abrió.
static WnckWindow *active_task(WnckScreen *screen) {
    WnckWindow *w = wnck_screen_get_active_window(screen);
    // Limitar el recorrido por si una aplicación publica vínculos circulares.
    for (GList *it=wnck_screen_get_windows_stacked(screen);it && w && wnck_window_is_skip_tasklist(w);it=it->next)
        w = wnck_window_get_transient(w);
    return w;
}

// Orden visual, desde la ventana superior. No guardar la lista prestada por Wnck.
static GList *window_choices(WnckScreen *screen, const char *group) {
    GList *result = NULL;
    if (!screen) return NULL;
    for (GList *it=wnck_screen_get_windows_stacked(screen); it; it=it->next) {
        g_autofree char *key = group_key(it->data);
        if (key && (!group || !strcmp(group,key))) result = g_list_prepend(result,it->data);
    }
    return result;
}

static void show_choice(WnckWindow *w) {
    // Una ventana puede haberse cerrado con el menú abierto.
    WnckScreen *screen = wnck_screen_get_default();
    if (!screen || !g_list_find(wnck_screen_get_windows_stacked(screen),w)) return;
    guint32 time = gtk_get_current_event_time();
    WnckWorkspace *space = wnck_window_get_workspace(w);
    if (space) wnck_workspace_activate(space,time);
    if (wnck_window_is_minimized(w)) wnck_window_unminimize(w,time);
    wnck_window_activate_transient(w,time);
}

static GtkWidget *window_entry(const char *title, GdkPixbuf *icon, gboolean active, gboolean minimized) {
    GtkWidget *item = gtk_menu_item_new();
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,10);
    gtk_container_add(GTK_CONTAINER(item),row);
    if (icon) {
        g_autoptr(GdkPixbuf) small = gdk_pixbuf_scale_simple(icon,18,18,GDK_INTERP_BILINEAR);
        gtk_box_pack_start(GTK_BOX(row),gtk_image_new_from_pixbuf(small),FALSE,FALSE,0);
    }
    GtkWidget *label = gtk_label_new(title);
    gtk_label_set_ellipsize(GTK_LABEL(label),PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_max_width_chars(GTK_LABEL(label),34);
    gtk_label_set_single_line_mode(GTK_LABEL(label),TRUE);
    gtk_label_set_xalign(GTK_LABEL(label),0);
    gtk_box_pack_start(GTK_BOX(row),label,TRUE,TRUE,0);
    const char *state = minimized ? "Minimizada" : active ? "Activa" : "";
    if (minimized || active) {
        GtkWidget *mark = minimized ? gtk_label_new(state)
            : gtk_image_new_from_icon_name("object-select-symbolic",GTK_ICON_SIZE_MENU);
        gtk_style_context_add_class(gtk_widget_get_style_context(mark),"window-state");
        gtk_box_pack_end(GTK_BOX(row),mark,FALSE,FALSE,0);
    }
    g_autofree char *name = *state ? g_strdup_printf("%s, %s",title,state) : g_strdup(title);
    atk_object_set_name(gtk_widget_get_accessible(item),name);
    gtk_widget_set_tooltip_text(item,title);
    return item;
}

static void append_choices(GtkWidget *menu, GList *choices) {
    WnckWindow *active = active_task(wnck_screen_get_default());
    for (GList *it=choices;it;it=it->next) {
        WnckWindow *w = it->data;
        const char *name = wnck_window_get_name(w);
        GtkWidget *item = window_entry(name && *name ? name : "Sin título",wnck_window_get_icon(w),
                                       w == active,wnck_window_is_minimized(w));
        g_signal_connect_object(item,"activate",G_CALLBACK(show_choice),w,G_CONNECT_SWAPPED);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu),item);
    }
}

#include "dock-actions.h"

static GdkMonitor *panel_monitor(GtkWidget *widget) {
    GdkDisplay *display = gtk_widget_get_display(widget);
    GdkWindow *window = gtk_widget_get_window(widget);
    GdkMonitor *monitor = window ? gdk_display_get_monitor_at_window(display,window) : NULL;
    if (!monitor) monitor = gdk_display_get_primary_monitor(display);
    return monitor ? monitor : gdk_display_get_monitor(display,0);
}

static void bar_composition(GtkWidget *widget) {
    GtkStyleContext *style = gtk_widget_get_style_context(gtk_widget_get_toplevel(widget));
    if (gdk_screen_is_composited(gtk_widget_get_screen(widget)))
        gtk_style_context_remove_class(style,"bar-solid");
    else
        gtk_style_context_add_class(style,"bar-solid");
}

// Conservar el tamaño elegido salvo cuando los botones desbordarían el panel.
static int dock_slot(int preferred_size, int width, int count) {
    // El borde, el relleno y un margen a ambos lados ocupan unos 40 px.
    return count ? MIN(preferred_size,MAX(1,(width-40)/count)) : preferred_size;
}

static void layout_dock(GtkWidget *box) {
    GdkMonitor *monitor = panel_monitor(box);
    if (!monitor) return;
    GdkRectangle rect;
    gdk_monitor_get_geometry(monitor,&rect);
    int count = g_list_length(harbour_icons);
    int length = dock_vertical() ? rect.height-54 : rect.width;
    task_size = dock_slot(panel_size,length,count);
    // Espacio reservado para Inicio, búsqueda, bandeja y reloj.
    if (dock_layout==TASKBAR) task_size = dock_slot(48, MAX(41,length-390),count);
    gboolean motion = FALSE;
    g_object_get(gtk_widget_get_settings(box),"gtk-enable-animations",&motion,NULL);
    gboolean composited = gdk_screen_is_composited(gtk_widget_get_screen(box));
    bar_composition(box);
    for (GList *it=harbour_icons;it;it=it->next) {
        Harbour *h = it->data;
        // La capa elevada conserva coordenadas absolutas aunque se mueva el panel.
        harbour_hide(h->button,h);
        int width = task_size;
        gtk_widget_set_size_request(h->button,dock_vertical()?-1:width,dock_vertical()?task_size:-1);
        if (h->label) gtk_widget_set_tooltip_text(h->button,
            motion && composited && dock_layout==DOCK_BOTTOM ? NULL : pango_layout_get_text(h->label));
    }
}

// Publicar el destino EWMH también al reordenar y al mover el panel.
static void dock_geometry(void) {
    if (!desktop || !running || !gtk_widget_get_mapped(running)) return;
    GtkWidget *panel = gtk_widget_get_toplevel(running);
    int ox,oy;
    gdk_window_get_origin(gtk_widget_get_window(panel),&ox,&oy);
    for (GList *it=wnck_screen_get_windows_stacked(desktop);it;it=it->next) {
        g_autofree char *key = group_key(it->data);
        if (!key) continue;
        for (GList *node=harbour_icons;node;node=node->next) {
            Harbour *h = node->data;
            int x,y;
            if (g_strcmp0(h->key,key) || !gtk_widget_translate_coordinates(h->button,panel,0,0,&x,&y)) continue;
            wnck_window_set_icon_geometry(it->data,ox+x,oy+y,gtk_widget_get_allocated_width(h->button),
                                          gtk_widget_get_allocated_height(h->button));
            break;
        }
    }
}

static gboolean refresh_tasks(gpointer unused) {
    refresh_id = 0;
    if (!running || dragged) return G_SOURCE_REMOVE;
    gboolean changed = FALSE;
    WnckWindow *active = active_task(desktop);
    g_autofree char *active_key = active ? group_key(active) : NULL;
    GHashTable *windows = g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
    for (GList *it=wnck_screen_get_windows_stacked(desktop);it;it=it->next) {
        char *key = group_key(it->data);
        if (key) g_hash_table_replace(windows,key,it->data);
    }
    for (GList *it=harbour_icons,*next;it;it=next) {
        next = it->next;
        Harbour *h = it->data;
        gboolean found = g_hash_table_remove(windows,h->key);
        gboolean focused = found && g_strcmp0(active_key,h->key) == 0;
        if (!found && !h->fixed) {
            gtk_widget_destroy(h->button);
            changed = TRUE;
        } else if (h->open != found || h->focused != focused) {
            h->focused = focused;
            h->open = found;
            gtk_widget_queue_draw(h->button);
        }
    }
    GHashTableIter iter;
    gpointer key,value;
    g_hash_table_iter_init(&iter,windows);
    while (g_hash_table_iter_next(&iter,&key,&value)) {
        g_autoptr(GAppInfo) app = installed_app(key);
        add_dock_item(key,app,value);
        changed = TRUE;
    }
    g_hash_table_destroy(windows);
    if (changed) layout_dock(running);
    dock_geometry();
    return G_SOURCE_REMOVE;
}

static void schedule_tasks(void) {
    if (!refresh_id) refresh_id = g_idle_add(refresh_tasks,NULL);
}

static void preferences_changed(void) {
    g_free(browser);
    g_free(editor);
    browser = preferred("x-scheme-handler/https","firefox-esr");
    editor = preferred("text/plain","mousepad");
    actualizar_iconos();
    schedule_tasks();
}

static void watch_window(WnckScreen *screen,WnckWindow *w,gpointer data) {
    g_signal_connect_swapped(w,"class-changed",G_CALLBACK(schedule_tasks),NULL);
    // Solo estas ventanas cambian de grupo según el título.
    const char *cls = wnck_window_get_class_group_name(w);
    if (!cls || !g_ascii_strcasecmp(cls,"thunar") || !g_ascii_strcasecmp(cls,"zenity"))
        g_signal_connect_swapped(w,"name-changed",G_CALLBACK(schedule_tasks),NULL);
    g_signal_connect_swapped(w,"state-changed",G_CALLBACK(schedule_tasks),NULL);
    schedule_tasks();
}

static gboolean resize_tasks(GtkWidget *plugin,int size,GtkWidget *box) {
    panel_size = size;
    layout_dock(box);
    return TRUE;
}

static GtkWidget *task_box(GtkWidget *plugin) {
    g_autofree char *file = g_build_filename(g_get_user_config_dir(),"fuyi","disposicion",NULL);
    g_autofree char *value = NULL;
    if (g_file_get_contents(file,&value,NULL,NULL)) g_strchomp(value);
    dock_layout = !g_strcmp0(value,"izquierda") ? DOCK_LEFT :
                  !g_strcmp0(value,"derecha") ? DOCK_RIGHT :
                  !g_strcmp0(value,"tareas") ? TASKBAR : DOCK_BOTTOM;
    running = gtk_box_new(dock_vertical()?GTK_ORIENTATION_VERTICAL:GTK_ORIENTATION_HORIZONTAL,0);
    g_object_add_weak_pointer(G_OBJECT(running),(gpointer *)&running);
    g_signal_connect(plugin,"size-changed",G_CALLBACK(resize_tasks),running);
    if (!desktop) {
        desktop = wnck_screen_get_default();
        wnck_screen_force_update(desktop);
        for (GList *it=wnck_screen_get_windows_stacked(desktop);it;it=it->next)
            watch_window(desktop,it->data,NULL);
        g_signal_connect_swapped(desktop,"active-window-changed",G_CALLBACK(schedule_tasks),NULL);
        g_signal_connect(desktop,"window-opened",G_CALLBACK(watch_window),NULL);
        g_signal_connect_swapped(desktop,"window-closed",G_CALLBACK(schedule_tasks),NULL);
        GAppInfoMonitor *monitor = g_app_info_monitor_get();
        g_signal_connect_swapped(monitor,"changed",G_CALLBACK(preferences_changed),NULL);
    }
    g_signal_connect(running,"map",G_CALLBACK(dock_mapped),NULL);
    g_signal_connect(running,"map",G_CALLBACK(layout_dock),NULL);
    g_signal_connect(running,"composited-changed",G_CALLBACK(layout_dock),NULL);
    g_signal_connect_object(gtk_widget_get_screen(running),"monitors-changed",
                            G_CALLBACK(layout_dock),running,G_CONNECT_SWAPPED);
    g_signal_connect_object(gtk_widget_get_settings(running),"notify::gtk-enable-animations",
                            G_CALLBACK(layout_dock),running,G_CONNECT_SWAPPED);
    observar_iconos(running);
    g_signal_connect_after(running,"size-allocate",G_CALLBACK(dock_geometry),NULL);
    load_dock();
    preferences_changed();
    return running;
}
