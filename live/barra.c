// Módulo nativo del panel XFCE 4.20 de la base Debian amd64.
#include <gtk/gtk.h>
#include "pantalla.h"
#include <gmodule.h>

extern GType xfce_panel_plugin_get_type(void);
#include "harbour.h"

typedef struct { const char *label, *cmd; } Action;
static const Action files[] = {
    {"Abrir Archivos", "thunar"}, {"Nuevo texto", "mousepad"},
    {"Nueva nota", "xfce4-notes"}, {"Abrir Terminal", "/usr/local/bin/xfce4-terminal"}, {"Abrir grupo de Creator…", "fuyi --elegir"},
    {"Papelera", "thunar trash:///"}, {NULL}
};
static const Action edit[] = {
    {"Editor de texto", "mousepad"}, {"Historial del portapapeles", "xfce4-clipman-history"},
    {"Editar automatizaciones", "fuyi"}, {"Aplicaciones predeterminadas", "fuyi-control predeterminadas"}, {NULL}
};
static const Action view[] = {
    {"Mostrar escritorio", "@desktop"}, {"Editar widgets…", "fuyi-widgets --editar"},
    {"Fondos…", "fuyi-fondos"},
    {"Personalizar…", "fuyi-fondo --elegir"}, {"Pantallas…", "fuyi-control pantalla"},
    {"Capturar pantalla…", "xfce4-screenshooter"}, {NULL}
};
static const Action places[] = {
    {"Carpeta personal", "thunar"}, {"Documentos", "@docs"}, {"Descargas", "@downloads"},
    {"Imágenes", "@pictures"}, {"Red", "thunar network:///"}, {NULL}
};
static const Action windows[] = {
    {"Buscar aplicaciones…", "/usr/local/bin/fuyi-buscar"}, {"Mostrar escritorio", "@desktop"},
    {"Gestor de ventanas…", "fuyi-control ventanas"}, {"Procesos…", "xfce4-taskmanager"}, {NULL}
};
static const Action help[] = {
    {"Primeros pasos", "fuyi-bienvenida --ayuda"},
    {"Actualizaciones…", "fuyi-actualizaciones"},
    {"Novedades de FuyiOS", "fuyi-novedades"}, {"Centro de control", "fuyi-control"},
    {"Atajos de teclado…", "fuyi-control teclado"}, {"Acerca de FuyiOS", "fuyi-control acerca"},
    {"Cerrar sesión…", "xfce4-session-logout"}, {NULL}
};

static void desktop_label(GtkWidget *menu, GtkWidget *item) {
    WnckScreen *screen = wnck_screen_get_default();
    gtk_menu_item_set_label(GTK_MENU_ITEM(item),screen && wnck_screen_get_showing_desktop(screen)
                            ? "Restaurar ventanas" : "Mostrar escritorio");
}

static const char *special_folder(const char *cmd) {
    GUserDirectory dir = g_str_equal(cmd,"@docs") ? G_USER_DIRECTORY_DOCUMENTS :
        g_str_equal(cmd,"@pictures") ? G_USER_DIRECTORY_PICTURES : G_USER_DIRECTORY_DOWNLOAD;
    const char *path = g_get_user_special_dir(dir);
    // XDG usa la propia carpeta personal para indicar un destino desactivado.
    return path && *path && g_strcmp0(path,g_get_home_dir()) ? path : NULL;
}

static void launch(GtkWidget *widget, gpointer data) {
    const char *cmd = data;
    GError *error = NULL;
    if (g_str_equal(cmd, "@desktop")) {
        WnckScreen *screen = wnck_screen_get_default();
        if (screen) wnck_screen_toggle_showing_desktop(screen,!wnck_screen_get_showing_desktop(screen));
        return;
    } else if (*cmd == '@') {
        const char *path = special_folder(cmd);
        if (!path) return;
        const gchar *args[] = {"thunar", path, NULL};
        g_spawn_async(NULL, (gchar **)args, NULL, G_SPAWN_SEARCH_PATH, NULL,NULL,NULL,&error);
    } else {
        g_spawn_command_line_async(cmd, &error);
    }
    if (error) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_ERROR,
            GTK_BUTTONS_CLOSE, "%s", error->message);
        g_signal_connect_swapped(dialog, "response", G_CALLBACK(gtk_widget_destroy), dialog);
        gtk_widget_show(dialog);
        g_error_free(error);
    }
}

static void list_windows(GtkWidget *menu, gpointer unused) {
    // El menú y Harbour pueden estar en procesos distintos del panel.
    GList *old = gtk_container_get_children(GTK_CONTAINER(menu));
    for (GList *it=g_list_nth(old,G_N_ELEMENTS(windows)-1);it;it=it->next)
        gtk_widget_destroy(it->data);
    g_list_free(old);
    WnckScreen *screen = wnck_screen_get_default();
    if (!screen) return;
    wnck_screen_force_update(screen);
    g_autoptr(GList) choices = window_choices(screen,NULL);
    if (!choices) return;
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
    append_choices(menu,choices);
    gtk_widget_show_all(menu);
}

static GtkWidget *action_menu(const Action *actions) {
    GtkWidget *menu = panel_menu();
    if (actions == windows)
        g_signal_connect(menu,"show",G_CALLBACK(list_windows),NULL);
    for (const Action *a=actions; a->label; ++a) {
        if (actions == places && *a->cmd == '@' && !special_folder(a->cmd)) continue;
        GtkWidget *entry = gtk_menu_item_new_with_label(a->label);
        g_signal_connect(entry, "activate", G_CALLBACK(launch), (gpointer)a->cmd);
        if (g_str_equal(a->cmd,"@desktop"))
            g_signal_connect_object(menu,"show",G_CALLBACK(desktop_label),entry,0);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), entry);
    }
    return menu;
}

static GtkWidget *desktop_menu(gboolean compact) {
    GtkWidget *bar = gtk_menu_bar_new();
    gtk_widget_set_name(bar, "fuyi-menu");
    GtkWidget *parent = bar;
    if (compact) {
        GtkWidget *item = gtk_menu_item_new_with_label("Menú");
        parent = panel_menu();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), parent);
        gtk_menu_shell_append(GTK_MENU_SHELL(bar), item);
    }
    const char *titles[] = {"Archivo", "Editar", "Ver", "Ir", "Ventana", "Ayuda"};
    const Action *groups[] = {files, edit, view, places, windows, help};
    for (unsigned i=0; i<G_N_ELEMENTS(groups); i++) {
        GtkWidget *item = gtk_menu_item_new_with_label(titles[i]);
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item),action_menu(groups[i]));
        gtk_menu_shell_append(GTK_MENU_SHELL(parent),item);
    }
    return bar;
}

static void adapt(GtkWidget *stack) {
    GdkMonitor *monitor = panel_monitor(stack);
    if (!monitor) return;
    GdkRectangle rect;
    gdk_monitor_get_geometry(monitor, &rect);
    GtkWidget *wide = gtk_stack_get_child_by_name(GTK_STACK(stack), "wide");
    int natural = 0;
    gtk_widget_get_preferred_width(wide, NULL, &natural);
    // Reservar espacio para la marca, los indicadores y el reloj.
    gtk_stack_set_visible_child_name(GTK_STACK(stack),
        rect.width < natural + 590 ? "small" : "wide");
    char *pref = g_build_filename(g_get_user_config_dir(), "fuyi", "dock-manual", NULL);
    gboolean manual = g_file_test(pref, G_FILE_TEST_EXISTS);
    g_free(pref);
    if (manual) return;
    int size = dock_size(rect.width, rect.height);
    if (GPOINTER_TO_INT(g_object_get_data(G_OBJECT(stack), "size")) == size) return;
    g_object_set_data(G_OBJECT(stack), "size", GINT_TO_POINTER(size));
    char *cmd = g_strdup_printf("xfconf-query -c xfce4-panel -p /panels/panel-2/size -s %d", size);
    g_spawn_command_line_async(cmd, NULL);
    g_free(cmd);
}

static GtkWidget *responsive_menu(void) {
    GtkWidget *stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(stack), 140);
    gtk_stack_set_homogeneous(GTK_STACK(stack), FALSE);
    gtk_stack_add_named(GTK_STACK(stack), desktop_menu(FALSE), "wide");
    gtk_stack_add_named(GTK_STACK(stack), desktop_menu(TRUE), "small");
    g_signal_connect_object(gtk_widget_get_screen(stack), "monitors-changed",
                            G_CALLBACK(adapt), stack, G_CONNECT_SWAPPED);
    g_signal_connect_object(gtk_widget_get_settings(stack), "notify::gtk-font-name",
                            G_CALLBACK(adapt), stack, G_CONNECT_SWAPPED);
    g_signal_connect_object(stack, "notify::scale-factor", G_CALLBACK(adapt), stack, G_CONNECT_SWAPPED);
    g_signal_connect(stack, "map", G_CALLBACK(bar_composition), NULL);
    g_signal_connect(stack, "composited-changed", G_CALLBACK(bar_composition), NULL);
    g_signal_connect(stack, "map", G_CALLBACK(adapt), NULL);
    return stack;
}

static void quick_action(GtkWidget *item, gpointer unused) {
    if (GTK_IS_CHECK_MENU_ITEM(item) && !gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item)))
        return;
    launch(item, g_object_get_data(G_OBJECT(item), "command"));
}

static void section(GtkWidget *menu, const char *text) {
    GtkWidget *item = gtk_menu_item_new_with_label(text);
    gtk_style_context_add_class(gtk_widget_get_style_context(item), "heading");
    gtk_widget_set_sensitive(item, FALSE);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
}

static void quick_label(GtkWidget *item, const char *text) {
    gtk_label_set_text(g_object_get_data(G_OBJECT(item),"label"),text);
    atk_object_set_name(gtk_widget_get_accessible(item),text);
}

static GtkWidget *quick_item(GtkWidget *menu, const char *text, const char *symbol, const char *cmd) {
    GtkWidget *item = gtk_menu_item_new();
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,10);
    GtkWidget *icon = gtk_image_new_from_icon_name(symbol,GTK_ICON_SIZE_MENU);
    GtkWidget *label = gtk_label_new(NULL);
    gtk_container_add(GTK_CONTAINER(row),icon);
    gtk_container_add(GTK_CONTAINER(row),label);
    gtk_container_add(GTK_CONTAINER(item),row);
    g_object_set_data(G_OBJECT(item),"label",label);
    g_object_set_data(G_OBJECT(item),"icon",icon);
    quick_label(item,text);
    if (cmd) {
        g_object_set_data(G_OBJECT(item),"command",(gpointer)cmd);
        g_signal_connect(item,"activate",G_CALLBACK(quick_action),NULL);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),item);
    return item;
}

static const struct { const char *name, *label; } styles[] = {
    {"metal", "Metal plateado"}, {"glass-light", "Vidrio blanco"}, {"glass-dark", "Vidrio negro"}
};

static void refresh_style(GtkWidget *menu, GtkWidget *item) {
    g_autofree char *path = g_build_filename(g_get_user_config_dir(), "fuyi", "barra", NULL);
    g_autofree char *current = NULL;
    if (g_file_get_contents(path, &current, NULL, NULL)) g_strstrip(current);
    unsigned chosen = 0;
    GtkWidget *sample = g_object_get_data(G_OBJECT(item),"sample");
    GtkStyleContext *style = gtk_widget_get_style_context(sample);
    for (unsigned i = 0; i < G_N_ELEMENTS(styles); ++i) {
        if (!g_strcmp0(styles[i].name,current)) chosen = i;
        gtk_style_context_remove_class(style,styles[i].name);
    }
    gtk_style_context_add_class(style,styles[chosen].name);
    atk_object_set_description(gtk_widget_get_accessible(item),styles[chosen].label);
    // Sincronizar también los cambios de Personalizar sin volver a aplicarlos.
    GtkWidget *choice = g_object_get_data(G_OBJECT(item),styles[chosen].name);
    g_signal_handlers_block_by_func(choice,quick_action,NULL);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(choice),TRUE);
    g_signal_handlers_unblock_by_func(choice,quick_action,NULL);
}

static GtkWidget *swatch(const char *name) {
    GtkWidget *sample = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_widget_set_valign(sample,GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(sample),"swatch");
    if (name) gtk_style_context_add_class(gtk_widget_get_style_context(sample),name);
    return sample;
}

static void style_picker(GtkWidget *menu) {
    GtkWidget *parent = quick_item(menu,"Barra superior","view-list-symbolic",NULL);
    GtkWidget *current = swatch(NULL);
    gtk_box_pack_end(GTK_BOX(gtk_bin_get_child(GTK_BIN(parent))),current,FALSE,FALSE,0);
    g_object_set_data(G_OBJECT(parent),"sample",current);
    GtkWidget *picker = panel_menu();
    gtk_widget_set_name(picker,"fuyi-styles");
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(parent),picker);
    GtkRadioMenuItem *group = NULL;
    for (unsigned i = 0; i < G_N_ELEMENTS(styles); ++i) {
        GtkWidget *item = gtk_radio_menu_item_new_from_widget(group);
        group = GTK_RADIO_MENU_ITEM(item);
        gtk_check_menu_item_set_draw_as_radio(GTK_CHECK_MENU_ITEM(item),FALSE);
        GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12);
        gtk_container_add(GTK_CONTAINER(row),gtk_label_new(styles[i].label));
        gtk_box_pack_end(GTK_BOX(row),swatch(styles[i].name),FALSE,FALSE,0);
        gtk_container_add(GTK_CONTAINER(item),row);
        atk_object_set_name(gtk_widget_get_accessible(item),styles[i].label);
        g_object_set_data_full(G_OBJECT(item),"command",
            g_strdup_printf("fuyi-fondo --ajuste %s",styles[i].name),g_free);
        g_object_set_data(G_OBJECT(parent),styles[i].name,item);
        gtk_menu_shell_append(GTK_MENU_SHELL(picker),item);
        g_signal_connect(item,"toggled",G_CALLBACK(quick_action),NULL);
    }
    g_signal_connect_object(menu,"show",G_CALLBACK(refresh_style),parent,0);
}

static void refresh_theme(GtkWidget *menu, GtkWidget *item) {
    GdkRGBA surface;
    g_autofree gchar *theme = NULL;
    g_object_get(gtk_widget_get_settings(menu),"gtk-theme-name",&theme,NULL);
    gboolean dark = gtk_style_context_lookup_color(gtk_widget_get_style_context(menu),"theme_bg_color",&surface)
        ? surface.red + surface.green + surface.blue < 1.5 : theme && g_strrstr(theme,"dark");
    quick_label(item,dark ? "Usar tema claro" : "Usar tema oscuro");
    gtk_image_set_from_icon_name(g_object_get_data(G_OBJECT(item),"icon"),
        dark ? "weather-clear-symbolic" : "weather-clear-night-symbolic",GTK_ICON_SIZE_MENU);
    g_object_set_data(G_OBJECT(item),"command",
        dark ? "fuyi-fondo --ajuste Clara" : "fuyi-fondo --ajuste Oscura");
}

static void refresh_motion(GtkWidget *menu, GtkWidget *item) {
    gboolean animations = TRUE;
    g_object_get(gtk_widget_get_settings(menu),"gtk-enable-animations",&animations,NULL);
    quick_label(item,animations ? "Reducir efectos" : "Activar efectos");
    g_object_set_data(G_OBJECT(item),"command",
        animations ? "fuyi-fondo --ajuste Reducidos" : "fuyi-fondo --ajuste Suaves");
}

static GtkWidget *quick_menu(void) {
    GtkWidget *button = gtk_menu_button_new();
    GtkWidget *menu = panel_menu();
    gtk_widget_set_name(menu,"fuyi-quick");
    gtk_widget_set_halign(menu,GTK_ALIGN_END);
    section(menu,"Accesos rápidos");
    GtkWidget *tasks = quick_item(menu,"Ventanas","view-restore-symbolic",NULL);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(tasks),action_menu(windows));
    GtkWidget *folders = quick_item(menu,"Carpetas","folder-symbolic",NULL);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(folders),action_menu(places));
    quick_item(menu,"Sonido…","audio-volume-high-symbolic","pavucontrol");
    quick_item(menu,"Pantallas…","video-display-symbolic","fuyi-control pantalla");
    quick_item(menu,"Editar widgets…","view-grid-symbolic","fuyi-widgets --editar");
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
    section(menu,"Apariencia");
    GtkWidget *theme = quick_item(menu,"Tema","weather-clear-night-symbolic","fuyi-fondo --ajuste Oscura");
    GtkWidget *motion = quick_item(menu,"Efectos","preferences-desktop-accessibility-symbolic","fuyi-fondo --ajuste Reducidos");
    g_signal_connect_object(menu,"show",G_CALLBACK(refresh_theme),theme,0);
    g_signal_connect_object(menu,"show",G_CALLBACK(refresh_motion),motion,0);
    quick_item(menu,"Fondos…","image-x-generic-symbolic","fuyi-fondos");
    style_picker(menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new());
    quick_item(menu,"Personalizar…","preferences-desktop-wallpaper-symbolic","fuyi-fondo --elegir");
    quick_item(menu,"Centro de control…","preferences-system-symbolic","fuyi-control");
    gtk_menu_button_set_popup(GTK_MENU_BUTTON(button),menu);
    gtk_widget_show_all(menu);
    return button;
}

static GtkWidget *shortcut(const char *icon, const char *title, const char *cmd) {
    GtkWidget *button = cmd ? gtk_button_new() : quick_menu();
    g_autofree char *path = g_strdup_printf("/usr/local/share/fuyi/originales/%s.svg", icon);
    GtkWidget *image;
    if (g_file_test(path, G_FILE_TEST_IS_REGULAR)) {
        // Conservar el GIcon simbólico para que GTK lo tiña al cambiar de estado.
        g_autoptr(GFile) file = g_file_new_for_path(path);
        g_autoptr(GIcon) symbol = g_file_icon_new(file);
        image = gtk_image_new_from_gicon(symbol, GTK_ICON_SIZE_MENU);
    } else {
        image = gtk_image_new_from_icon_name(g_str_equal(icon, "fuyi-widgets-symbolic")
            ? "view-grid-symbolic" : icon, GTK_ICON_SIZE_MENU);
    }
    gtk_image_set_pixel_size(GTK_IMAGE(image), 18);
    gtk_button_set_image(GTK_BUTTON(button), image);
    gtk_button_set_always_show_image(GTK_BUTTON(button), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(button), "fuyi-shortcut");
    gtk_button_set_relief(GTK_BUTTON(button), GTK_RELIEF_NONE);
    gtk_widget_set_tooltip_text(button, title);
    atk_object_set_name(gtk_widget_get_accessible(button), title);
    if (cmd) g_signal_connect(button, "clicked", G_CALLBACK(launch), (gpointer)cmd);
    return button;
}

static gboolean quick_event(GtkWidget *plugin, const char *event, const GValue *value, GtkWidget *button) {
    if (!g_str_equal(event, "accesos")) return FALSE;
    GtkMenu *menu = gtk_menu_button_get_popup(GTK_MENU_BUTTON(button));
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button))) {
        gtk_menu_shell_cancel(GTK_MENU_SHELL(menu));
        return TRUE;
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), TRUE);
    gtk_menu_shell_select_first(GTK_MENU_SHELL(menu), TRUE);
    return TRUE;
}

#include "inicio.h"

// ABI del cargador de módulos de XFCE.
G_MODULE_EXPORT GtkWidget *xfce_panel_module_construct(const gchar *name, gint id,
        const gchar *title, const gchar *comment, gchar **args, GdkScreen *screen) {
    GtkWidget *plugin = g_object_new(xfce_panel_plugin_get_type(), "name", name,
        "unique-id", id, "display-name", title, "comment", comment, "arguments", args, NULL);
    GtkWidget *content;
    if (id == 29)
        content = inicio_button();
    else if (id == 27)
        content = task_box(plugin);
    else if (id == 24)
        content = shortcut("system-search-symbolic","Buscar aplicaciones · Super + Espacio","/usr/local/bin/fuyi-buscar");
    else if (id == 26)
        content = shortcut("fuyi-widgets-symbolic","Editar widgets del escritorio","fuyi-widgets --editar");
    else if (id == 25) {
        content = shortcut("preferences-system-symbolic","Accesos rápidos · Super + B",NULL);
        g_signal_connect_object(plugin, "remote-event", G_CALLBACK(quick_event), content, 0);
    } else
        content = responsive_menu();
    gtk_container_add(GTK_CONTAINER(plugin), content);
    gtk_widget_show_all(content);
    return plugin;
}
