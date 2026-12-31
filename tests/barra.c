// El panel se prueba sin iniciar XFCE ni cambiar las preferencias del anfitrión.
#include "../live/barra.c"
GType xfce_panel_plugin_get_type(void) { return GTK_TYPE_BOX; }

static GtkWidget *find_item(GtkWidget *menu,const char *name) {
    g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(menu));
    for (GList *it=rows;it;it=it->next)
        if (!g_strcmp0(atk_object_get_name(gtk_widget_get_accessible(it->data)),name)) return it->data;
    return NULL;
}

static void check_dock_actions(void) {
    g_autoptr(GKeyFile) keyfile = g_key_file_new();
    const char *file = "[Desktop Entry]\nType=Application\nName=Demo\nExec=/bin/true\n"
                       "Actions=open;settings;\n[Desktop Action open]\nName=Abrir <A> & B\nExec=/bin/true\n"
                       "[Desktop Action settings]\nName=Preferencias\nExec=/bin/true\n";
    g_assert_true(g_key_file_load_from_data(keyfile,file,-1,G_KEY_FILE_NONE,NULL));
    GAppInfo *app = G_APP_INFO(g_desktop_app_info_new_from_keyfile(keyfile));
    g_assert_nonnull(app);
    GtkWidget *button = g_object_ref_sink(gtk_button_new());
    Harbour h = {.key = "demo", .app = app, .fixed = TRUE};
    g_object_set_data(G_OBJECT(button),"harbour",&h);
    GtkWidget *menu = g_object_ref_sink(dock_menu(button));
    g_clear_object(&h.app);
    GtkWidget *action = find_item(menu,"Abrir <A> & B");
    g_assert_nonnull(action);
    g_assert_true(G_IS_DESKTOP_APP_INFO(g_object_get_data(G_OBJECT(action),"source")));
    g_assert_nonnull(find_item(menu,"Preferencias"));
    g_assert_nonnull(find_item(menu,"Quitar del dock"));
    g_assert_null(find_item(menu,"Cerrar aplicación"));
    g_object_unref(menu);
    menu = g_object_ref_sink(dock_menu(button));
    g_assert_null(find_item(menu,"Preferencias"));
    g_assert_nonnull(find_item(menu,"Abrir"));
    g_object_unref(menu);
    dock_layout = TASKBAR;
    menu = g_object_ref_sink(dock_menu(button));
    g_assert_nonnull(find_item(menu,"Desanclar de la barra"));
    g_autofree char *tasks = dock_path();
    g_assert_true(g_str_has_suffix(tasks,"/tareas.ini"));
    g_object_unref(menu);
    dock_layout = DOCK_BOTTOM;
    g_autofree char *dock = dock_path();
    g_assert_true(g_str_has_suffix(dock,"/harbour.ini"));
    g_object_unref(button);
}

int main(int argc, char **argv) {
    browser = "firefox-esr";
    editor = "org.xfce.mousepad";
    g_assert_cmpint(pinned("firefox",""), ==, 13);
    g_assert_cmpint(pinned("mousepad",""), ==, 14);
    g_assert_cmpint(pinned("thunar","Papelera - Thunar"), ==, 26);
    g_assert_cmpint(pinned("thunar","Documentos"), ==, 12);
    g_assert_cmpint(pinned("fuyi-tienda","Apps Lib"), ==, 17);
    g_assert_cmpint(pinned("otra","Apps Lib"), ==, 0);
    browser = editor = NULL;
    g_assert_cmpfloat(harbour_ease(-1), ==, 0);
    g_assert_cmpfloat(harbour_ease(.5), >, .5);
    g_assert_cmpfloat(harbour_ease(2), ==, 1);
    g_assert_cmpfloat(harbour_hop(.5), ==, 1);
    g_assert_cmpfloat(harbour_hop(1), ==, 0);
    double level=0, speed=0, slow=0, v=0;
    for (int i=0;i<6;i++) harbour_step(&level,&speed,1.,1./120,42.);
    for (int i=0;i<3;i++) harbour_step(&slow,&v,1.,1./60,42.);
    g_assert_cmpfloat_with_epsilon(level,slow,1e-9);
    g_assert_cmpfloat_with_epsilon(speed,v,1e-9);
    double before=level;
    harbour_step(&level,&speed,0.,.001,42.);
    g_assert_cmpfloat(level,>,before);
    g_assert_cmpfloat(speed,>,0);
    g_assert_false(harbour_step(&level,&speed,0.,1.,42.));
    g_assert_cmpfloat(level,==,0);
    g_assert_cmpfloat(speed,==,0);
    g_assert_cmpint(dock_slot(68,640,0), ==, 68);
    g_assert_cmpint(dock_slot(68,640,11)*11, <=, 600);
    g_assert_cmpint(dock_slot(42,800,20)*20, <=, 760);
    g_assert_cmpint(dock_slot(42,800,11), ==, 42);
    g_assert_cmpint(dock_slot(68,1600,18), ==, 68);
    g_autofree char *home = g_dir_make_tmp("fuyi-dock-XXXXXX",NULL);
    g_assert_nonnull(home);
    g_setenv("XDG_CONFIG_HOME",home,TRUE);
    g_autofree char *dirs = g_build_filename(home,"user-dirs.dirs",NULL);
    g_assert_true(g_file_set_contents(dirs,
        "XDG_DOWNLOAD_DIR=\"$HOME/Mis descargas\"\nXDG_DOCUMENTS_DIR=\"$HOME/\"\n",-1,NULL));
    if (!gtk_init_check(&argc, &argv))
    {
        unlink(dirs);
        rmdir(home);
        return g_getenv("FUYI_REQUIRE_GUI") ? 1 : 0;
    }
    GtkWidget *inicio = g_object_ref_sink(inicio_button());
    g_assert_cmpstr(atk_object_get_name(gtk_widget_get_accessible(inicio)),==,"Inicio");
    g_assert_null(gtk_button_get_label(GTK_BUTTON(inicio)));
    gtk_widget_destroy(inicio);
    g_object_unref(inicio);
    GtkWidget *choice = g_object_ref_sink(window_entry("Carpeta <A> & B",NULL,FALSE,TRUE));
    g_assert_cmpstr(atk_object_get_name(gtk_widget_get_accessible(choice)),==,"Carpeta <A> & B, Minimizada");
    g_object_unref(choice);
    choice = g_object_ref_sink(window_entry("Descargas",NULL,TRUE,FALSE));
    g_assert_cmpstr(atk_object_get_name(gtk_widget_get_accessible(choice)),==,"Descargas, Activa");
    g_object_unref(choice);
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_move(GTK_WINDOW(window),240,190);
    GtkWidget *button = shortcut("preferences-system-symbolic", "Accesos rápidos", NULL);
    gtk_container_add(GTK_CONTAINER(window), button);
    gtk_widget_show_all(window);
    // La capa de animación es más ancha que el botón para alojar los nombres.
    // Comprobar los píxeles de la capa real, sin depender de que Xvfb tenga compositor.
    if (gdk_screen_get_rgba_visual(gtk_widget_get_screen(button))) {
        Harbour raised = {.button = button, .level = 1, .target = 1};
        raised.icon = gdk_pixbuf_new(GDK_COLORSPACE_RGB,TRUE,8,48,48);
        gdk_pixbuf_fill(raised.icon,0xff0102ff);
        harbour_position(button,&raised);
        g_assert_nonnull(raised.overlay);
        int width = gdk_window_get_width(raised.overlay);
        int height = gdk_window_get_height(raised.overlay);
        int x, y;
        gdk_window_get_origin(raised.overlay,&x,&y);
        int bx, by;
        gdk_window_get_origin(gtk_widget_get_window(window),&bx,&by);
        g_assert_cmpint(x+width/2, ==, bx+gtk_widget_get_allocated_width(button)/2);
        int cy = height - raised.side - 2;
        g_autoptr(GdkPixbuf) frame = gdk_pixbuf_get_from_window(raised.overlay,0,cy,width,1);
        g_assert_nonnull(frame);
        guchar *pixels = gdk_pixbuf_get_pixels(frame);
        int stride = gdk_pixbuf_get_n_channels(frame);
        g_assert_cmpint(pixels[(width/2)*stride], >, 200);
        g_assert_cmpint(pixels[(width/2-raised.side)*stride], ==, 0);
        raised.offset = .13;
        raised.level = .29;
        harbour_position(button,&raised);
        harbour_hide(button,&raised);
        g_assert_false(gdk_window_is_visible(raised.overlay));
        gdk_window_destroy(raised.overlay);
        g_object_unref(raised.icon);
    }
    g_assert_false(quick_event(NULL, "otro", NULL, button));
    g_assert_true(quick_event(NULL, "accesos", NULL, button));
    GtkMenu *popup = gtk_menu_button_get_popup(GTK_MENU_BUTTON(button));
    g_assert_true(gtk_widget_get_visible(GTK_WIDGET(popup)));
    GtkWidget *menu = GTK_WIDGET(popup);
    g_assert_false(gtk_menu_get_reserve_toggle_size(popup));
    if (gdk_screen_get_rgba_visual(gtk_widget_get_screen(menu)))
        g_assert_true(gtk_widget_get_visual(gtk_widget_get_toplevel(menu)) ==
                      gdk_screen_get_rgba_visual(gtk_widget_get_screen(menu)));
    GtkWidget *items[] = {find_item(menu,"Editar widgets…"),find_item(menu,"Centro de control…")};
    g_assert_cmpstr(g_object_get_data(G_OBJECT(items[0]),"command"),==,"fuyi-widgets --editar");
    g_assert_cmpstr(g_object_get_data(G_OBJECT(items[1]),"command"),==,"fuyi-control");
    g_assert_cmpstr(g_object_get_data(G_OBJECT(find_item(menu,"Personalizar…")),"command"),==,"fuyi-fondo --elegir");
    g_assert_cmpint(gtk_image_get_pixel_size(GTK_IMAGE(gtk_button_get_image(GTK_BUTTON(button)))), ==, 18);
    GtkWidget *first = gtk_menu_shell_get_selected_item(GTK_MENU_SHELL(popup));
    g_assert_true(first == find_item(menu,"Ventanas"));
    GtkWidget *tasks = gtk_menu_item_get_submenu(GTK_MENU_ITEM(first));
    g_assert_nonnull(find_item(tasks,"Buscar aplicaciones…"));
    GtkWidget *places_menu = gtk_menu_item_get_submenu(GTK_MENU_ITEM(find_item(menu,"Carpetas")));
    g_assert_nonnull(find_item(places_menu,"Descargas"));
    g_assert_null(find_item(places_menu,"Documentos"));
    g_assert_null(find_item(places_menu,"Imágenes"));
    GtkWidget *bar = find_item(menu,"Barra superior");
    GtkWidget *picker = gtk_menu_item_get_submenu(GTK_MENU_ITEM(bar));
    const char *commands[] = {"fuyi-fondo --ajuste metal", "fuyi-fondo --ajuste glass-light",
                              "fuyi-fondo --ajuste glass-dark"};
    for (unsigned i = 0; i < G_N_ELEMENTS(commands); ++i) {
        GtkWidget *item = find_item(picker,styles[i].label);
        g_assert_true(GTK_IS_RADIO_MENU_ITEM(item));
        g_assert_true(gtk_widget_get_sensitive(item));
        g_assert_cmpint(gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item)), ==, i == 0);
        g_assert_cmpstr(g_object_get_data(G_OBJECT(item), "command"), ==, commands[i]);
    }
    g_assert_true(quick_event(NULL, "accesos", NULL, button));
    g_assert_false(gtk_widget_get_visible(menu));
    // La selección sigue los cambios de Personalizar al volver a abrir el menú.
    g_autofree char *prefs = g_build_filename(home,"fuyi",NULL);
    g_assert_cmpint(g_mkdir_with_parents(prefs,0700),==,0);
    g_autofree char *bar_path = g_build_filename(prefs,"barra",NULL);
    g_assert_true(g_file_set_contents(bar_path,"glass-dark\n",-1,NULL));
    g_object_set(gtk_widget_get_settings(button),"gtk-enable-animations",FALSE,NULL);
    g_assert_true(quick_event(NULL,"accesos",NULL,button));
    g_assert_nonnull(find_item(menu,"Activar efectos"));
    g_assert_cmpstr(atk_object_get_description(gtk_widget_get_accessible(bar)),==,"Vidrio negro");
    g_assert_true(gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(find_item(picker,"Vidrio negro"))));
    g_assert_true(gtk_style_context_has_class(
        gtk_widget_get_style_context(g_object_get_data(G_OBJECT(bar),"sample")),"glass-dark"));
    g_assert_true(quick_event(NULL,"accesos",NULL,button));
    unlink(bar_path);
    check_dock_actions();
    Harbour hover = {0};
    Harbour left = {.button = items[0]}, right = {.button = items[1]};
    hover.button = button;
    harbour_icons = g_list_append(harbour_icons, &left);
    harbour_icons = g_list_append(harbour_icons, &hover);
    harbour_icons = g_list_append(harbour_icons, &right);
    GtkSettings *settings = gtk_widget_get_settings(button);
    g_object_set(settings, "gtk-enable-animations", TRUE, NULL);
    gtk_widget_set_state_flags(button, GTK_STATE_FLAG_PRELIGHT, FALSE);
    harbour_state(button, GTK_STATE_FLAG_ACTIVE, &hover);
    g_assert_cmpfloat(hover.target, ==, 1);
    g_assert_cmpfloat(left.target, >, 0);
    g_assert_cmpfloat(left.target, <, hover.target);
    g_assert_cmpfloat(right.target, ==, left.target);
    g_assert_cmpfloat(right.shift, ==, -left.shift);
    g_assert_cmpuint(hover.tick, !=, 0);
    g_assert_cmpint(hover.launch, >, 0);
    g_object_set(settings, "gtk-enable-animations", FALSE, NULL);
    harbour_state(button, 0, &hover);
    g_assert_cmpuint(hover.tick, ==, 0);
    g_assert_cmpint(hover.launch, ==, 0);
    g_assert_cmpuint(left.tick, ==, 0);
    g_assert_cmpuint(right.tick, ==, 0);
    g_clear_pointer(&harbour_icons,g_list_free);
    gtk_widget_destroy(window);

    for (int i=11;i<=13;++i) {
        g_autofree char *folder = g_strdup_printf("%s/xfce4/panel/launcher-%d",home,i);
        g_assert_cmpint(g_mkdir_with_parents(folder,0700),==,0);
        g_autofree char *file = g_build_filename(folder,"fuyi.desktop",NULL);
        g_assert_true(g_file_set_contents(file,"[Desktop Entry]\nType=Application\nName=Demo\nExec=/bin/true\nIcon=folder\n",-1,NULL));
    }
    running = g_object_ref_sink(gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0));
    load_dock();
    g_assert_cmpint(g_list_length(harbour_icons),==,3);
    Harbour *third = g_list_last(harbour_icons)->data;
    // Con movimiento reducido los nombres siguen disponibles y no queda una capa flotante.
    third->target = 1;
    resize_tasks(NULL,68,running);
    g_assert_cmpfloat(third->target,==,0);
    g_assert_true(gtk_widget_get_has_tooltip(third->button));
    g_autofree char *tooltip = gtk_widget_get_tooltip_text(third->button);
    g_assert_cmpstr(tooltip,==,"Demo");
    reorder_item(third,0);
    g_assert_true(harbour_icons->data == third);
    Harbour *second = g_list_last(harbour_icons)->data;
    second->fixed = FALSE;
    g_assert_true(save_dock());
    gtk_widget_destroy(running);
    g_object_unref(running);
    g_assert_null(harbour_icons);
    running = g_object_ref_sink(gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0));
    load_dock();
    g_assert_cmpint(g_list_length(harbour_icons),==,2);
    g_assert_cmpstr(((Harbour *)harbour_icons->data)->key,==,"#13");
    g_assert_cmpstr(((Harbour *)harbour_icons->next->data)->key,==,"#11");
    gtk_widget_destroy(running);
    g_object_unref(running);
    g_autofree char *path = dock_path();
    unlink(path);
    for (int i=11;i<=13;++i) {
        g_autofree char *folder = g_strdup_printf("%s/xfce4/panel/launcher-%d",home,i);
        g_autofree char *file = g_build_filename(folder,"fuyi.desktop",NULL);
        unlink(file);
        rmdir(folder);
    }
    const char *folders[] = {"xfce4/panel","xfce4","fuyi",NULL};
    for (int i=0;folders[i];i++) {
        g_autofree char *dir = g_build_filename(home,folders[i],NULL);
        rmdir(dir);
    }
    unlink(dirs);
    rmdir(home);
    return 0;
}
