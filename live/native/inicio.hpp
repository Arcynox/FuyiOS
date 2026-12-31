#pragma once
#include "lanzador.hpp"
#include "../colores.h"

namespace inicio {
using lanzador::Item;
struct Category { const char *name, *symbol, *key; };
inline const Category groups[] = {
    {"Favoritas","starred-symbolic",""},
    {"Todas","view-grid-symbolic",""},
    {"Internet","network-workgroup-symbolic","Network"},
    {"Oficina","x-office-document-symbolic","Office"},
    {"Multimedia","audio-x-generic-symbolic","AudioVideo"},
    {"Gráficos","image-x-generic-symbolic","Graphics"},
    {"Juegos","applications-games-symbolic","Game"},
    {"Desarrollo","utilities-terminal-symbolic","Development"},
    {"Accesorios","applications-utilities-symbolic","Utility"},
    {"Sistema","preferences-system-symbolic","System"}
};

inline string id(const Item &item) { return g_app_info_get_id(item.app.get()); }
inline bool belongs(const Item &item, unsigned group) {
    if (group==1) return true;
    if (!G_IS_DESKTOP_APP_INFO(item.app.get())) return false;
    auto cats = g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(item.app.get()));
    string tags = ";" + string(cats ? cats : "");
    return tags.find(";" + string(groups[group].key) + ";") != string::npos ||
           (group==9 && tags.find(";Settings;")!=string::npos);
}

struct Menu {
    lanzador::Launcher catalog;
    W root, query, list, viewport, heading;
    vector<W> selectors, results;
    struct Row { W line, app; };
    map<const Item *,Row> rows;
    W empty = nullptr;
    set<string> favorites;
    unsigned section = 0;
    GtkCssProvider *theme = nullptr;
    ~Menu() {
        if (theme) {
            gtk_style_context_remove_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(theme));
            g_object_unref(theme);
        }
    }
    void paint(unsigned selected) {
        auto accent = string(inicio_colors[selected].accent);
        GdkRGBA ink;
        gtk_style_context_get_color(gtk_widget_get_style_context(root),GTK_STATE_FLAG_NORMAL,&ink);
        auto mark = ink.red+ink.green+ink.blue>1.5 ? string(inicio_colors[selected].light) : accent;
        string rules = R"(
        window.inicio {background:@theme_base_color; color:@theme_text_color; font:10pt Inter;}
        window.inicio.round {background:transparent;}
        .inicio.round .card {background:@theme_base_color;border-radius:17px;
          box-shadow:inset 0 0 0 1px alpha(@theme_text_color,.15);}
        .inicio .side button {min-height:23px;padding:4px 9px;}
        .inicio button {background:transparent; color:@theme_text_color; border:none;
          box-shadow:none; text-shadow:none; border-radius:8px; padding:5px 9px; min-height:25px; min-width:0;}
        .inicio button:hover {background:alpha(@theme_text_color,.09);}
        .inicio button:focus {outline:2px solid @startAccent;outline-offset:-2px;}
        .inicio button.section-on {background:@startAccent;color:white;}
        .inicio button.section-on:focus {outline-color:white;outline-offset:-4px;}
        .inicio .side {background:transparent;}
        .inicio .star {color:alpha(@theme_text_color,.52);}
        .inicio .star.saved {color:@startMark;}
        .inicio .rail {background:alpha(@startMark,.085);border-radius:12px;}
        .inicio .detail {font-size:9pt;color:alpha(@theme_text_color,.70);}
        .inicio .rail button {padding:7px 6px;min-width:20px;min-height:20px;}
        .inicio .rail button:hover {background:alpha(@startMark,.16);}
        .inicio .rail button.power:hover {background:#b73434;color:white;}
        .inicio .section-title {font:bold 12pt Inter;}
        .inicio entry {border-radius:11px;min-height:36px;padding:0 12px;box-shadow:none;}
        .inicio entry:focus {border-color:@startAccent;}
        )";
        rules = "@define-color startAccent " + accent + ";\n@define-color startMark " + mark + ";\n" + rules;
        gtk_css_provider_load_from_data(theme,rules.c_str(),-1,nullptr);
    }
    void open(const Item &item) {
        auto ctx = gdk_display_get_app_launch_context(gtk_widget_get_display(root));
        gdk_app_launch_context_set_timestamp(ctx,gtk_get_current_event_time());
        bool ok = g_app_info_launch(item.app.get(),nullptr,G_APP_LAUNCH_CONTEXT(ctx),nullptr);
        g_object_unref(ctx);
        if (ok) gtk_widget_destroy(root);
        else text(heading,"No se pudo abrir la aplicación");
    }
    void save(const Item &item) {
        auto next = favorites;
        if (!next.erase(id(item))) next.insert(id(item));
        string data;
        for (auto &key:next) data += key+"\n";
        if (!g_file_set_contents((conf+"favoritas").c_str(),data.c_str(),data.size(),nullptr)) {
            text(heading,"No se pudieron guardar las favoritas");
            return;
        }
        favorites.swap(next);
        auto it=rows.find(&item);
        if (it!=rows.end()) {
            gtk_widget_destroy(it->second.line);
            rows.erase(it);
        }
        render(false);
    }
    void row(const Item &item) {
        // Conservar los botones y las imágenes entre búsquedas.
        auto found=rows.find(&item);
        int index=int(results.size());
        if (found!=rows.end()) {
            gtk_box_reorder_child(GTK_BOX(list),found->second.line,index);
            gtk_widget_show(found->second.line);
            results.push_back(found->second.app);
            return;
        }
        auto line = add(list,box(false,4));
        gtk_box_reorder_child(GTK_BOX(list),line,index);
        auto app = add(line,gtk_button_new(),true);
        auto content = box(false,10);
        gtk_container_add(GTK_CONTAINER(app),content);
        auto image = add(content,gtk_image_new());
        gtk_widget_set_size_request(image,32,32);
        on(image,"map",[this,image,&item] {
            if (gtk_image_get_storage_type(GTK_IMAGE(image))==GTK_IMAGE_EMPTY)
                gtk_image_set_from_pixbuf(GTK_IMAGE(image),catalog.pixbuf(item));
        });
        auto captions=add(content,box(true,2),true);
        auto name = add(captions,gtk_label_new(item.name.c_str()));
        auto desc=g_app_info_get_description(item.app.get());
        if (desc && *desc && item.name!=desc) {
            auto detail=add(captions,gtk_label_new(desc));
            gtk_label_set_single_line_mode(GTK_LABEL(detail),true);
            gtk_label_set_ellipsize(GTK_LABEL(detail),PANGO_ELLIPSIZE_END);
            gtk_label_set_xalign(GTK_LABEL(detail),0);
            style(detail,"detail");
            gtk_widget_set_tooltip_text(app,desc);
        }
        gtk_label_set_xalign(GTK_LABEL(name),0);
        gtk_label_set_ellipsize(GTK_LABEL(name),PANGO_ELLIPSIZE_END);
        gtk_label_set_max_width_chars(GTK_LABEL(name),22);
        atk_object_set_name(gtk_widget_get_accessible(app),item.name.c_str());
        on(app,"clicked",[this,&item]{open(item);});
        results.push_back(app);
        bool saved = favorites.count(id(item));
        auto star = add(line,gtk_button_new_from_icon_name(saved?"starred-symbolic":"non-starred-symbolic",GTK_ICON_SIZE_MENU));
        style(star,"star");
        if (saved) style(star,"saved");
        auto tip = (saved?"Quitar de favoritas · ":"Agregar a favoritas · ")+item.name;
        gtk_widget_set_tooltip_text(star,tip.c_str());
        atk_object_set_name(gtk_widget_get_accessible(star),tip.c_str());
        on(star,"clicked",[this,&item]{save(item);});
        rows[&item]={line,app};
        gtk_widget_show_all(line);
    }
    void render(bool reset=true) {
        auto terms=searchTerms(gtk_entry_get_text(GTK_ENTRY(query)));
        auto phrase=appPhrase(terms);
        for (auto &pair:rows) gtk_widget_hide(pair.second.line);
        if (empty) { gtk_widget_destroy(empty); empty=nullptr; }
        results.clear();
        vector<const Item *> matches[5];
        for (auto &item:catalog.items) {
            if (terms.empty()) {
                if (section ? belongs(item,section) : favorites.count(id(item))) matches[0].push_back(&item);
            } else if (containsTerms(item.keywords,terms))
                matches[appRank(item.titleKey,phrase,terms)].push_back(&item);
        }
        for (auto &rank:matches) for (auto item:rank) row(*item);
        text(heading,terms.empty()?groups[section].name:"Resultados");
        for (unsigned i=0;i<selectors.size();i++) {
            if (!selectors[i]) continue;
            auto ctx=gtk_widget_get_style_context(selectors[i]);
            if (terms.empty() && i==section) gtk_style_context_add_class(ctx,"section-on");
            else gtk_style_context_remove_class(ctx,"section-on");
        }
        if (results.empty())
            empty=add(list,label(!terms.empty()?"No hay coincidencias. Probá con otro nombre.":
                section?"No hay aplicaciones en esta categoría.":"En Todas, tocá la estrella junto a una aplicación para agregarla acá."));
        if (empty) gtk_widget_show(empty);
        if (reset) gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(viewport)),0);
    }
    void show(GtkApplication *app) {
        catalog.load();
        catalog.iconSize=32;
        if (g_file_test((conf+"favoritas").c_str(),G_FILE_TEST_EXISTS)) {
            for (auto &key:split(readfile(conf+"favoritas"))) if (!key.empty()) favorites.insert(key);
        } else favorites={"thunar.desktop","firefox-esr.desktop","firefox.desktop","fuyi-tienda.desktop",
                          "fuyi.desktop","xfce4-terminal.desktop","fuyi-musica.desktop"};
        root=gtk_application_window_new(app);
        auto window=GTK_WINDOW(root);
        gtk_window_set_title(window,"Inicio");
        gtk_window_set_decorated(window,false);
        gtk_window_set_skip_taskbar_hint(window,true);
        gtk_window_set_skip_pager_hint(window,true);
        gtk_window_set_keep_above(window,true);
        gtk_window_set_resizable(window,false);
        style(root,"inicio");
        auto screen=gtk_widget_get_screen(root);
        if (auto visual=gdk_screen_get_rgba_visual(screen); visual && gdk_screen_is_composited(screen)) {
            gtk_widget_set_visual(root,visual);
            style(root,"round");
        }
        GdkRectangle area;
        gdk_monitor_get_workarea(ventanas::target(gtk_widget_get_display(root),nullptr),&area);
        int width=min(738,area.width-20), height=min(486,area.height-20);
        gtk_window_set_default_size(window,width,height);
        auto card=box();
        style(card,"card");
        gtk_container_add(GTK_CONTAINER(root),card);
        auto main=add(card,box(true,12,15),true);
        auto shell=add(main,box(false,10),true);
        auto rail=add(shell,box(true,4,7));
        bool wide=width>=680;
        if (wide) {
            auto profile=add(rail,box(true,6,10));
            auto avatar=add(profile,gtk_image_new_from_icon_name("avatar-default-symbolic",GTK_ICON_SIZE_DIALOG));
            gtk_image_set_pixel_size(GTK_IMAGE(avatar),38);
            string user=g_get_real_name();
            if (user.empty() || user=="Unknown") user=g_get_user_name();
            auto account=add(profile,gtk_label_new(user.c_str()));
            gtk_label_set_max_width_chars(GTK_LABEL(account),14);
            gtk_label_set_ellipsize(GTK_LABEL(account),PANGO_ELLIPSIZE_END);
            style(account,"section-title");
            add(rail,gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
        }
        style(rail,"rail");
        auto shortcut=[this,rail,wide](const char *icon,const string &name,Fn action) {
            auto b=add(rail,gtk_button_new());
            auto row=box(false,8);
            gtk_container_add(GTK_CONTAINER(b),row);
            add(row,gtk_image_new_from_icon_name(icon,GTK_ICON_SIZE_LARGE_TOOLBAR));
            if (wide) add(row,label(name=="Opciones de sesión"?"Sesión":name=="Carpeta personal"?"Mis archivos":name));
            gtk_widget_set_tooltip_text(b,name.c_str());
            atk_object_set_name(gtk_widget_get_accessible(b),name.c_str());
            on(b,"clicked",action);
            return b;
        };
        auto folder=[&](const char *icon,const string &name,const char *path) {
            if (!path || !g_file_test(path,G_FILE_TEST_IS_DIR)) return;
            shortcut(icon,name,[this,dir=string(path)] {
                const char *args[]={"thunar","--",dir.c_str(),nullptr};
                if (g_spawn_async(nullptr,const_cast<char **>(args),nullptr,G_SPAWN_SEARCH_PATH,nullptr,nullptr,nullptr,nullptr))
                    gtk_widget_destroy(root);
                else text(heading,"No se pudo abrir la carpeta");
            });
        };
        folder("user-home","Carpeta personal",g_get_home_dir());
        folder("folder-download","Descargas",g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD));
        folder("folder-documents","Documentos",g_get_user_special_dir(G_USER_DIRECTORY_DOCUMENTS));
        folder("folder-pictures","Imágenes",g_get_user_special_dir(G_USER_DIRECTORY_PICTURES));
        folder("folder-music","Música",g_get_user_special_dir(G_USER_DIRECTORY_MUSIC));
        add(rail,box(),true);
        auto power=shortcut("system-shutdown-symbolic","Opciones de sesión",[this] {
            if (g_spawn_command_line_async("xfce4-session-logout",nullptr)) gtk_widget_destroy(root);
            else text(heading,"No se pudo abrir el menú de sesión");
        });
        style(power,"power");

        auto panel=add(shell,box(true,12),true);
        query=add(panel,entry("Buscar aplicaciones",true));
        lanzador::mostrarPista(query);
        auto center=add(panel,box(false,8),true);
        auto side=box(true,3,6);
        auto nav=add(center,scroll(side));
        style(nav,"side");
        gtk_widget_set_size_request(nav,164,-1);
        add(center,gtk_separator_new(GTK_ORIENTATION_VERTICAL));
        auto right=add(center,box(true,6),true);
        heading=add(right,label(""));
        style(heading,"section-title");
        list=box(true,3);
        viewport=add(right,scroll(list),true);
        for (unsigned i=0;i<G_N_ELEMENTS(groups);i++) {
            if (i>1 && none_of(catalog.items.begin(),catalog.items.end(),[i](auto &v){return belongs(v,i);})) continue;
            auto b=add(side,gtk_button_new());
            auto line=box(false,9);
            gtk_container_add(GTK_CONTAINER(b),line);
            add(line,gtk_image_new_from_icon_name(groups[i].symbol,GTK_ICON_SIZE_MENU));
            add(line,label(groups[i].name));
            atk_object_set_name(gtk_widget_get_accessible(b),groups[i].name);
            selectors.resize(i+1,nullptr);
            selectors[i]=b;
            on(b,"clicked",[this,i] {
                section=i;
                if (*gtk_entry_get_text(GTK_ENTRY(query))) gtk_entry_set_text(GTK_ENTRY(query),"");
                else render();
            });
        }
        theme=gtk_css_provider_new();
        gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(root),GTK_STYLE_PROVIDER(theme),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION+10);
        paint(inicio_index());
        on(query,"changed",[this]{render();});
        on(query,"activate",[this]{if (!results.empty()) gtk_button_clicked(GTK_BUTTON(results.front()));});
        g_signal_connect(root,"key-press-event",G_CALLBACK(+[](W w,GdkEventKey *e,Menu *m)->gboolean {
            if (e->keyval==GDK_KEY_Escape) {gtk_widget_destroy(w);return true;}
            if (e->keyval==GDK_KEY_Up && !m->results.empty() && gtk_widget_has_focus(m->results.front())) {
                gtk_widget_grab_focus(m->query);return true;
            }
            if (e->keyval==GDK_KEY_Down && gtk_widget_has_focus(m->query) && !m->results.empty()) {
                gtk_widget_grab_focus(m->results.front());return true;
            }
            if ((e->state&GDK_CONTROL_MASK) && e->keyval==GDK_KEY_f) {
                gtk_widget_grab_focus(m->query);return true;
            }
            return false;
        }),this);
        g_signal_connect(root,"focus-out-event",G_CALLBACK(+[](W w,GdkEvent *,gpointer)->gboolean {
            // XFCE toma el foco antes de entregar Super. Darle tiempo a la
            // segunda activación para cerrar esta ventana sin abrir otra.
            g_timeout_add_full(G_PRIORITY_DEFAULT,220,[](gpointer data)->gboolean {
                W window=GTK_WIDGET(data);
                if (gtk_widget_get_visible(window) && !gtk_window_is_active(GTK_WINDOW(window)))
                    gtk_widget_destroy(window);
                return G_SOURCE_REMOVE;
            },g_object_ref(w),g_object_unref);
            return false;
        }),nullptr);
        render();
        gtk_widget_show_all(card);
        gtk_widget_grab_focus(query);
        gtk_window_move(window,area.x+10,area.y+area.height-height-10);
        gtk_window_present(window);
    }
};
inline int run(char **argv) {
    auto app=gtk_application_new(smoke?nullptr:"com.arcynox.fuyios.start",GApplicationFlags(0));
    Menu menu;
    g_signal_connect(app,"activate",G_CALLBACK(+[](GtkApplication *a,Menu *m) {
        if (auto windows=gtk_application_get_windows(a)) gtk_widget_destroy(GTK_WIDGET(windows->data));
        else m->show(a);
    }),&menu);
    if (smoke) g_timeout_add(550,[](gpointer p)->gboolean {g_application_quit(G_APPLICATION(p));return false;},app);
    char *args[]={argv[0],nullptr};
    int result=g_application_run(G_APPLICATION(app),1,args);
    g_object_unref(app);
    return result;
}
}
