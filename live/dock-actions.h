#pragma once
#include "iconos.h"
#include <gio/gdesktopappinfo.h>
extern void wnck_window_close(WnckWindow *,guint32);
static void schedule_tasks(void);
static int drag_origin;
static gboolean dropped;

static Harbour *dock_item(GtkWidget *button) {
    return g_object_get_data(G_OBJECT(button),"harbour");
}

static GAppInfo *factory_app(const char *key) {
    char *end = NULL;
    long id = strtol(key+1,&end,10);
    if (*end || ((id<11 || id>20) && id!=26)) return NULL;
    g_autofree char *file = g_strdup_printf("%s/xfce4/panel/launcher-%ld/fuyi.desktop",
                                            g_get_user_config_dir(),id);
    return G_APP_INFO(g_desktop_app_info_new_from_filename(file));
}

// Nunca reconstruir una orden a partir del título o de los argumentos del proceso.
static GAppInfo *installed_app(const char *key) {
    if (key[0]=='#') return factory_app(key);
    GList *apps = g_app_info_get_all();
    GAppInfo *choice = NULL;
    int best = 0;
    for (GList *it=apps;it;it=it->next) {
        GAppInfo *app = it->data;
        const char *id = g_app_info_get_id(app);
        if (!id || !G_IS_DESKTOP_APP_INFO(app) || !g_app_info_should_show(app)) continue;
        const char *wm = g_desktop_app_info_get_startup_wm_class(G_DESKTOP_APP_INFO(app));
        g_autofree char *lower = g_ascii_strdown(id,-1);
        if (g_str_has_suffix(lower,".desktop")) lower[strlen(lower)-8]=0;
        const char *exe = g_app_info_get_executable(app);
        g_autofree char *bin = exe ? g_path_get_basename(exe) : NULL;
        int score = wm && !g_ascii_strcasecmp(wm,key) ? 4 : !strcmp(lower,key) ? 3 :
                    matches_app(lower,key) ? 2 : bin && !g_ascii_strcasecmp(bin,key) ? 1 : 0;
        if (score>best) { choice = app; best = score; }
    }
    if (choice) g_object_ref(choice);
    g_list_free_full(apps,g_object_unref);
    return choice;
}

static char *dock_path(void) {
    return g_build_filename(g_get_user_config_dir(),"fuyi",dock_layout==TASKBAR ? "tareas.ini" : "harbour.ini",NULL);
}

static void dock_error(const char *message) {
    GtkWidget *dialog = gtk_message_dialog_new(NULL,0,GTK_MESSAGE_WARNING,GTK_BUTTONS_CLOSE,"%s",message);
    g_signal_connect_swapped(dialog,"response",G_CALLBACK(gtk_widget_destroy),dialog);
    gtk_widget_show(dialog);
}

static gboolean save_dock(void) {
    g_autoptr(GKeyFile) config = g_key_file_new();
    int n = 0;
    for (GList *it=harbour_icons;it;it=it->next) {
        Harbour *h = it->data;
        if (!h->fixed) continue;
        g_autofree char *group = g_strdup_printf("Icono %d",n++);
        g_key_file_set_string(config,group,"Clave",h->key);
        if (h->key[0]!='#')
            g_key_file_set_string(config,group,"Aplicacion",g_app_info_get_id(h->app));
    }
    g_autofree char *path = dock_path();
    g_autofree char *dir = g_path_get_dirname(path);
    if (g_mkdir_with_parents(dir,0700) || !g_key_file_save_to_file(config,path,NULL)) {
        dock_error("No se pudo guardar la configuración de Harbour.");
        return FALSE;
    }
    return TRUE;
}

static void reorder_item(Harbour *h,int index) {
    index = CLAMP(index,0,(int)g_list_length(harbour_icons)-1);
    if (index == g_list_index(harbour_icons,h)) return;
    harbour_icons = g_list_remove(harbour_icons,h);
    harbour_icons = g_list_insert(harbour_icons,h,index);
    gtk_box_reorder_child(GTK_BOX(running),h->button,index);
}

static void dock_show_menu(GtkWidget *button, GtkWidget *menu) {
    gtk_menu_attach_to_widget(GTK_MENU(menu),button,NULL);
    for (GList *it=harbour_icons;it;it=it->next) {
        Harbour *icon = it->data;
        harbour_hide(icon->button,icon);
    }
    gtk_widget_show_all(menu);
    g_signal_connect_swapped(menu,"selection-done",G_CALLBACK(gtk_widget_destroy),menu);
    GdkGravity origin = dock_layout==DOCK_LEFT ? GDK_GRAVITY_EAST :
                        dock_layout==DOCK_RIGHT ? GDK_GRAVITY_WEST : GDK_GRAVITY_NORTH;
    GdkGravity anchor = dock_layout==DOCK_LEFT ? GDK_GRAVITY_WEST :
                        dock_layout==DOCK_RIGHT ? GDK_GRAVITY_EAST : GDK_GRAVITY_SOUTH;
    gtk_menu_popup_at_widget(GTK_MENU(menu),button,origin,anchor,NULL);
}

static void dock_launch(GtkWidget *button) {
    Harbour *h = dock_item(button);
    if (dragged) return;
    g_autoptr(GList) choices = window_choices(desktop,h->key);
    if (choices) {
        if (dock_layout==TASKBAR && !choices->next && choices->data==active_task(desktop) &&
            !wnck_window_is_minimized(choices->data))
            wnck_window_minimize(choices->data);
        else if (!choices->next)
            show_choice(choices->data);
        else {
            GtkWidget *menu = panel_menu();
            append_choices(menu,choices);
            dock_show_menu(button,menu);
        }
        return;
    }
    if (!h->app) return;
    GdkAppLaunchContext *ctx = gdk_display_get_app_launch_context(gtk_widget_get_display(button));
    gdk_app_launch_context_set_timestamp(ctx,gtk_get_current_event_time());
    if (!g_app_info_launch(h->app,NULL,G_APP_LAUNCH_CONTEXT(ctx),NULL))
        dock_error("No se pudo abrir la aplicación.");
    g_object_unref(ctx);
}

static void toggle_pin(GtkWidget *button) {
    Harbour *h = dock_item(button);
    h->fixed = !h->fixed;
    if (!save_dock()) h->fixed = !h->fixed;
    schedule_tasks();
}

static void dock_close(GtkWidget *button) {
    Harbour *h = dock_item(button);
    guint32 time = gtk_get_current_event_time();
    for (GList *it=wnck_screen_get_windows_stacked(desktop);it;it=it->next) {
        g_autofree char *key = group_key(it->data);
        if (!g_strcmp0(key,h->key)) wnck_window_close(it->data,time);
    }
}

static void dock_move(GtkWidget *button,gpointer direction) {
    Harbour *h = dock_item(button);
    int from = g_list_index(harbour_icons,h);
    reorder_item(h,from+GPOINTER_TO_INT(direction));
    if (!save_dock()) reorder_item(h,from);
}

static void move_left(GtkWidget *b) { dock_move(b,GINT_TO_POINTER(-1)); }
static void move_right(GtkWidget *b) { dock_move(b,GINT_TO_POINTER(1)); }

static void dock_option(GtkWidget *menu,GtkWidget *button,const char *label,const char *icon,GCallback cb,gboolean enabled) {
    GtkWidget *item = gtk_menu_item_new();
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    gtk_container_add(GTK_CONTAINER(item),row);
    gtk_container_add(GTK_CONTAINER(row),gtk_image_new_from_icon_name(icon,GTK_ICON_SIZE_MENU));
    gtk_container_add(GTK_CONTAINER(row),gtk_label_new(label));
    atk_object_set_name(gtk_widget_get_accessible(item),label);
    gtk_widget_set_sensitive(item,enabled);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),item);
    g_signal_connect_object(item,"activate",cb,button,G_CONNECT_SWAPPED);
}

// Los accesos de fábrica son intermediarios. Consultar la app que abrirían
// ahora, incluso si el usuario acaba de cambiar el navegador o el editor.
static GAppInfo *dock_action_source(Harbour *h) {
    if (h->key[0]!='#') return h->app ? g_object_ref(h->app) : NULL;
    g_autofree char *id = fuyi_icon_key(h->key,h->app);
    if (!id || !g_str_has_suffix(id,".desktop")) return NULL;
    if (!strcmp(id,"xfce4-web-browser.desktop"))
        return G_APP_INFO(g_desktop_app_info_new("firefox-esr.desktop"));
    return G_APP_INFO(g_desktop_app_info_new(id));
}

static void dock_app_action(GtkWidget *item,gpointer action) {
    GDesktopAppInfo *app = g_object_get_data(G_OBJECT(item),"source");
    g_autoptr(GdkAppLaunchContext) ctx = gdk_display_get_app_launch_context(gtk_widget_get_display(item));
    gdk_app_launch_context_set_timestamp(ctx,gtk_get_current_event_time());
    g_desktop_app_info_launch_action(app,action,G_APP_LAUNCH_CONTEXT(ctx));
}

static gboolean dock_app_options(GtkWidget *menu,Harbour *h) {
    g_autoptr(GAppInfo) app = dock_action_source(h);
    if (!G_IS_DESKTOP_APP_INFO(app)) return FALSE;
    // Tanto los nombres traducidos como la ejecución pertenecen a GIO.
    const char *const *actions = g_desktop_app_info_list_actions(G_DESKTOP_APP_INFO(app));
    gboolean added = FALSE;
    for (int i=0;actions && actions[i];++i) {
        g_autofree char *name = g_desktop_app_info_get_action_name(G_DESKTOP_APP_INFO(app),actions[i]);
        if (!name || !*name) continue;
        if (!added) gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
        added = TRUE;
        GtkWidget *item = gtk_menu_item_new_with_label(name);
        GtkLabel *label = GTK_LABEL(gtk_bin_get_child(GTK_BIN(item)));
        gtk_label_set_ellipsize(label,PANGO_ELLIPSIZE_END);
        gtk_label_set_max_width_chars(label,36);
        gtk_label_set_single_line_mode(label,TRUE);
        gtk_widget_set_tooltip_text(item,name);
        // El identificador de la acción vive mientras exista su lanzador.
        g_object_set_data_full(G_OBJECT(item),"source",g_object_ref(app),g_object_unref);
        g_signal_connect(item,"activate",G_CALLBACK(dock_app_action),(gpointer)actions[i]);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu),item);
    }
    return added;
}

static GtkWidget *dock_menu(GtkWidget *button) {
    Harbour *h = dock_item(button);
    GList *pos = g_list_find(harbour_icons,h);
    GtkWidget *menu = panel_menu();
    g_autoptr(GList) choices = window_choices(desktop,h->key);
    if (choices && choices->next)
        append_choices(menu,choices);
    else
        dock_option(menu,button,choices ? "Mostrar ventana" : "Abrir","document-open-symbolic",G_CALLBACK(dock_launch),TRUE);
    gboolean actions = dock_app_options(menu,h);
    if (strcmp(h->key,"#11")) {
        if (actions || (choices && choices->next))
            gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
        dock_option(menu,button,dock_layout==TASKBAR ?
                    (h->fixed ? "Desanclar de la barra" : "Anclar a la barra") :
                    (h->fixed ? "Quitar del dock" : "Fijar en el dock"),
                    h->fixed ? "list-remove-symbolic":"list-add-symbolic",G_CALLBACK(toggle_pin),h->app!=NULL);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
    dock_option(menu,button,dock_vertical()?"Mover arriba":"Mover a la izquierda",dock_vertical()?"go-up-symbolic":"go-previous-symbolic",G_CALLBACK(move_left),pos && pos->prev);
    dock_option(menu,button,dock_vertical()?"Mover abajo":"Mover a la derecha",dock_vertical()?"go-down-symbolic":"go-next-symbolic",G_CALLBACK(move_right),pos && pos->next);
    if (h->open) {
        gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
        dock_option(menu,button,"Cerrar aplicación","window-close-symbolic",G_CALLBACK(dock_close),TRUE);
    }
    return menu;
}

static gboolean dock_popup(GtkWidget *button) {
    dock_show_menu(button,dock_menu(button));
    return TRUE;
}

static gboolean dock_press(GtkWidget *button,GdkEventButton *event,gpointer unused) {
    return event->type==GDK_BUTTON_PRESS &&
        (event->button==3 || (event->button==1 && (event->state&GDK_CONTROL_MASK))) &&
        dock_popup(button);
}

static void drag_begin(GtkWidget *button,GdkDragContext *ctx,gpointer unused) {
    dragged = dock_item(button);
    dropped = FALSE;
    drag_origin = g_list_index(harbour_icons,dragged);
    for (GList *it=harbour_icons;it;it=it->next) {
        Harbour *icon = it->data;
        harbour_hide(icon->button,icon);
    }
    int size = task_size;
    g_autoptr(GdkPixbuf) pix = gdk_pixbuf_scale_simple(dragged->icon,size,size,GDK_INTERP_BILINEAR);
    gtk_drag_set_icon_pixbuf(ctx,pix,size/2,size/2);
    gtk_widget_set_opacity(button,.25);
}

static gboolean drag_motion(GtkWidget *target,GdkDragContext *ctx,int x,int y,guint time,gpointer unused) {
    if (!dragged || gtk_drag_get_source_widget(ctx)!=dragged->button) return FALSE;
    reorder_item(dragged,g_list_index(harbour_icons,dock_item(target)));
    gdk_drag_status(ctx,GDK_ACTION_MOVE,time);
    return TRUE;
}

static gboolean drag_drop(GtkWidget *target,GdkDragContext *ctx,int x,int y,guint time,gpointer unused) {
    if (!drag_motion(target,ctx,x,y,time,NULL)) return FALSE;
    dropped = save_dock();
    gtk_drag_finish(ctx,dropped,FALSE,time);
    return TRUE;
}

static void drag_end(GtkWidget *button,GdkDragContext *ctx,gpointer unused) {
    if (!dragged) return;
    if (!dropped) reorder_item(dragged,drag_origin);
    gtk_widget_set_opacity(button,1);
    dragged = NULL;
    schedule_tasks();
}

static void connect_dock(GtkWidget *b) {
    static GtkTargetEntry targets[] = {{"application/x-fuyi-harbour",GTK_TARGET_SAME_APP,0}};
    g_signal_connect(b,"clicked",G_CALLBACK(dock_launch),NULL);
    g_signal_connect(b,"button-press-event",G_CALLBACK(dock_press),NULL);
    g_signal_connect(b,"popup-menu",G_CALLBACK(dock_popup),NULL);
    gtk_drag_source_set(b,GDK_BUTTON1_MASK,targets,1,GDK_ACTION_MOVE);
    gtk_drag_dest_set(b,0,targets,1,GDK_ACTION_MOVE);
    g_signal_connect(b,"drag-begin",G_CALLBACK(drag_begin),NULL);
    g_signal_connect(b,"drag-motion",G_CALLBACK(drag_motion),NULL);
    g_signal_connect(b,"drag-drop",G_CALLBACK(drag_drop),NULL);
    g_signal_connect(b,"drag-end",G_CALLBACK(drag_end),NULL);
}

static gboolean papelera_llena;

static void actualizar_icono(Harbour *h) {
    g_autofree char *id = fuyi_icon_key(h->key, h->app);
    g_autoptr(GdkPixbuf) custom = fuyi_icon_custom(id, 136);
    g_autoptr(GdkPixbuf) themed = NULL;
    GIcon *source = h->app ? g_app_info_get_icon(h->app) : NULL;
    if (!custom && papelera_llena && !strcmp(h->key,"#26")) {
        themed = fuyi_icon_themed("trash-full.svg",136);
    } else if (!custom && source && G_IS_FILE_ICON(source)) {
        g_autofree char *file = g_file_get_path(g_file_icon_get_file(G_FILE_ICON(source)));
        if (file && g_str_has_prefix(file,"/usr/local/share/fuyi/"))
            themed = fuyi_icon_themed(file,136);
    } else if (!custom && source && G_IS_THEMED_ICON(source)) {
        GtkIconInfo *info = gtk_icon_theme_lookup_by_gicon(gtk_icon_theme_get_default(),source,
                                                          136,GTK_ICON_LOOKUP_FORCE_SIZE);
        if (info) {
            themed = gtk_icon_info_load_icon(info,NULL);
            g_object_unref(info);
        }
    }
    GdkPixbuf *pix = custom ? custom : themed ? themed : h->original;
    if (pix) {
        g_set_object(&h->icon, pix);
        gtk_widget_queue_draw(h->button);
    }
}

static void actualizar_iconos(void) {
    for (GList *it = harbour_icons; it; it = it->next)
        actualizar_icono(it->data);
}

// GIO suma las papeleras de los volúmenes montados. Una sola consulta en vuelo,
// incluso si se vacían muchos archivos juntos.
static gboolean consultando_papelera, repetir_consulta;
static void consultar_papelera(GFile *papelera);

static void estado_papelera(GObject *origen, GAsyncResult *resultado, gpointer datos) {
    g_autoptr(GFileInfo) info = g_file_query_info_finish(G_FILE(origen),resultado,NULL);
    consultando_papelera = FALSE;
    if (info) {
        gboolean llena = g_file_info_get_attribute_uint32(info,G_FILE_ATTRIBUTE_TRASH_ITEM_COUNT) > 0;
        if (llena != papelera_llena) {
            papelera_llena = llena;
            for (GList *it=harbour_icons; it; it=it->next) {
                Harbour *h=it->data;
                if (!strcmp(h->key,"#26")) actualizar_icono(h);
            }
        }
    }
    if (repetir_consulta) consultar_papelera(G_FILE(origen));
}

static void consultar_papelera(GFile *papelera) {
    repetir_consulta = consultando_papelera;
    if (consultando_papelera) return;
    consultando_papelera = TRUE;
    g_file_query_info_async(papelera,G_FILE_ATTRIBUTE_TRASH_ITEM_COUNT,G_FILE_QUERY_INFO_NONE,
                            G_PRIORITY_LOW,NULL,estado_papelera,NULL);
}

static void observar_iconos(GtkWidget *box) {
    g_signal_connect_object(gtk_icon_theme_get_default(), "changed", G_CALLBACK(actualizar_iconos),
                            box, G_CONNECT_SWAPPED);
    g_autoptr(GFile) papelera = g_file_new_for_uri("trash:///");
    GFileMonitor *cambios = g_file_monitor_directory(papelera,G_FILE_MONITOR_NONE,NULL,NULL);
    if (cambios) {
        g_object_set_data_full(G_OBJECT(cambios),"papelera",g_object_ref(papelera),g_object_unref);
        g_signal_connect_swapped(cambios,"changed",G_CALLBACK(consultar_papelera),papelera);
        g_object_set_data_full(G_OBJECT(box),"papelera-monitor",cambios,g_object_unref);
    }
    consultar_papelera(papelera);
    g_autofree char *dir = fuyi_icon_dir();
    if (g_mkdir_with_parents(dir, 0700)) return;
    g_autoptr(GFile) file = g_file_new_for_path(dir);
    GFileMonitor *monitor = g_file_monitor_directory(file, G_FILE_MONITOR_NONE, NULL, NULL);
    if (!monitor) return;
    g_signal_connect_swapped(monitor, "changed", G_CALLBACK(actualizar_iconos), NULL);
    g_object_set_data_full(G_OBJECT(box), "iconos-monitor", monitor, g_object_unref);
}

static void add_dock_item(const char *key,GAppInfo *app,WnckWindow *window) {
    GdkPixbuf *pix = NULL;
    if (app && g_app_info_get_icon(app)) {
        GtkIconInfo *info = gtk_icon_theme_lookup_by_gicon(gtk_icon_theme_get_default(),
            g_app_info_get_icon(app),136,GTK_ICON_LOOKUP_FORCE_SIZE);
        if (info) {
            pix = gtk_icon_info_load_icon(info,NULL);
            g_object_unref(info);
        }
    }
    if (!pix && window && wnck_window_get_icon(window)) pix = g_object_ref(wnck_window_get_icon(window));
    if (!pix) pix = gtk_icon_theme_load_icon(gtk_icon_theme_get_default(),"application-x-executable",64,0,NULL);
    if (!pix) return;
    const char *name = app ? g_app_info_get_display_name(app) : wnck_window_get_class_group_name(window);
    GtkWidget *b = gtk_button_new();
    gtk_widget_set_size_request(b,dock_vertical()?-1:task_size,dock_vertical()?task_size:-1);
    if (dock_layout==TASKBAR) gtk_style_context_add_class(gtk_widget_get_style_context(b),"task");
    gtk_box_pack_start(GTK_BOX(running),b,FALSE,FALSE,0);
    GList *last = g_list_last(harbour_icons);
    Harbour *h = attach_icon(b,pix,name ? name : key,key,window!=NULL);
    h->fixed = window==NULL;
    h->focused = window && desktop && window == wnck_screen_get_active_window(desktop);
    h->app = app ? g_object_ref(app) : NULL;
    h->original = g_object_ref(pix);
    actualizar_icono(h);
    if (window && last && !strcmp(((Harbour *)last->data)->key,"#26"))
        reorder_item(h,g_list_position(harbour_icons,last));
    connect_dock(b);
    gtk_widget_show(b);
}

static void load_dock(void) {
    g_autofree char *path = dock_path();
    g_autoptr(GKeyFile) config = g_key_file_new();
    gboolean loaded = g_key_file_load_from_file(config,path,G_KEY_FILE_NONE,NULL);
    g_auto(GStrv) groups = g_key_file_get_groups(config,NULL);
    g_autoptr(GHashTable) seen = g_hash_table_new_full(g_str_hash,g_str_equal,g_free,NULL);
    for (int i=0;loaded && groups[i];++i) {
        g_autofree char *key = g_key_file_get_string(config,groups[i],"Clave",NULL);
        if (!key || !*key || g_hash_table_contains(seen,key)) continue;
        g_autofree char *id = g_key_file_get_string(config,groups[i],"Aplicacion",NULL);
        g_autoptr(GAppInfo) app = key[0]=='#' ? factory_app(key) :
            id && !strchr(id,'/') ? G_APP_INFO(g_desktop_app_info_new(id)) : NULL;
        if (!app) continue;
        add_dock_item(key,app,NULL);
        g_hash_table_add(seen,g_strdup(key));
    }
    if (dock_layout==TASKBAR) {
        if (loaded) return;
        const char *pins[] = {"#12", "#13", "#17", "#15"};
        for (guint i=0;i<G_N_ELEMENTS(pins);i++) {
            g_autoptr(GAppInfo) app = factory_app(pins[i]);
            if (app) add_dock_item(pins[i],app,NULL);
        }
        return;
    }
    if (g_hash_table_contains(seen,"#11")) return;
    for (int i=11;i<=21;i++) {
        g_autofree char *key = g_strdup_printf("#%d",i==21 ? 26 : i);
        if (g_hash_table_contains(seen,key)) continue;
        g_autoptr(GAppInfo) app = factory_app(key);
        if (app) add_dock_item(key,app,NULL);
    }
}

static void dock_mapped(GtkWidget *box,gpointer unused) {
    GtkStyleContext *ctx=gtk_widget_get_style_context(gtk_widget_get_toplevel(box));
    gtk_style_context_add_class(ctx,"harbour");
    if (dock_vertical()) gtk_style_context_add_class(ctx,"lateral");
    if (dock_layout==TASKBAR) gtk_style_context_add_class(ctx,"tareas");
}
