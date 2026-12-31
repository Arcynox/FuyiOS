#pragma once
#include "ui.hpp"
#include "ajustes.hpp"
#include "../iconos.h"
#include <deque>
#include <gio/gdesktopappinfo.h>

namespace lanzador {
inline void mostrarPista(W input) {
    // GtkSearchEntry oculta la pista al recibir el foco, incluso con el campo vacío.
    g_signal_connect_after(input, "draw", G_CALLBACK(+[](W input, cairo_t *cr, gpointer) -> gboolean {
        if (!gtk_widget_has_focus(input) || *gtk_entry_get_text(GTK_ENTRY(input))) return false;
        int x;
        int y;
        gtk_entry_get_layout_offsets(GTK_ENTRY(input), &x, &y);
        auto layout = gtk_widget_create_pango_layout(input, gtk_entry_get_placeholder_text(GTK_ENTRY(input)));
        cairo_push_group(cr);
        gtk_render_layout(gtk_widget_get_style_context(input), cr, x+5, y, layout);
        cairo_pop_group_to_source(cr);
        cairo_paint_with_alpha(cr, .58);
        g_object_unref(layout);
        return false;
    }), nullptr);
}

struct Item {
    shared_ptr<GAppInfo> app;
    string name, keywords, icon;
    string group = {}, panel = {}, setting = {}, product = {};
    string titleKey = {}, uri = {};
    bool installed = false;
};

struct Launcher {
    W root, search, grid, previous, next, dots, message;
    vector<W> indicators;
    int pageCount = 0;
    vector<Item> items, offers;
    struct Slot {
        W button, image, title;
        const Item *item = nullptr;
    };
    vector<Slot> slots;
    int shownColumns = 0;
    double scrollDelta = 0;
    bool turned = false;
    guint slide = 0;
    gint64 slidingSince = 0;
    double displacement = 0, distance = 0;
    vector<const Item *> matches;
    vector<W> tiles;
    // Tres páginas como máximo. Los widgets visibles retienen su propia referencia.
    map<const Item *, shared_ptr<GdkPixbuf>> icons;
    deque<const Item *> iconOrder;
    int columns = 0, rows = 0, iconSize = 0, page = 0;
    guint32 lastScroll = 0;

    bool closing = false;
    guint tick = 0;
    gint64 start = 0;
    double progress = 1, initial = 0;

    void transition(bool exit) {
        if (closing==exit && tick) return;
        bool reverse = closing && !exit;
        closing = exit;
        gboolean motion = false;
        g_object_get(gtk_widget_get_settings(root), "gtk-enable-animations", &motion, nullptr);
        if (!motion) {
            if (closing)
                gtk_widget_destroy(root);
            return;
        }
        initial = closing || reverse ? progress : 0;
        progress = initial;
        start = g_get_monotonic_time();
        if (!closing) {
            gtk_widget_set_opacity(grid,initial);
            gtk_widget_set_opacity(root,1.);
        }
        if (tick)
            return;
        tick = gtk_widget_add_tick_callback(root, [](W window, GdkFrameClock *clock, gpointer data) -> gboolean {
            auto &self = *static_cast<Launcher *>(data);
            double t = clamp((gdk_frame_clock_get_frame_time(clock) - self.start) /
                             (self.closing ? 115000. : 210000.), 0., 1.);
            double rest = 1 - t;
            self.progress = self.closing ? self.initial * (1 - t*t) : 1 - (1-self.initial)*rest*rest*rest;
            gtk_widget_set_opacity(self.grid, self.progress);
            if (self.closing && gdk_screen_is_composited(gtk_widget_get_screen(window)))
                gtk_widget_set_opacity(window, 1 - t*t);
            gtk_widget_queue_draw(self.grid);
            if (t < 1)
                return G_SOURCE_CONTINUE;
            self.tick = 0;
            if (self.closing)
                gtk_widget_destroy(window);
            return G_SOURCE_REMOVE;
        }, this, nullptr);
    }

    void load(bool incluirAjustes = false) {
        items.clear();
        offers.clear();
        matches.clear();
        icons.clear();
        iconOrder.clear();
        map<string, string> logos, aliases;
        vector<Strings> store;
        for (const auto &row : split(readfile(base + "catalogo.tsv"))) {
            auto a = split(row, '\t');
            if (a.size() != 12 && a.size() != 13)
                continue;
            if (a[10] == "web")
                continue;
            if (incluirAjustes) store.push_back(a);
            auto id = (a[10] == "flatpak" ? a[11] : a[0]) + ".desktop";
            if (a[8] == "1") logos[id] = base + "originales/" + a[0] + ".svg";
            aliases[id] = a[1] + " " + a[2];
        }
        set<string> installed;
        GList *apps = g_app_info_get_all();
        for (auto l = apps; l; l = l->next) {
            auto info = G_APP_INFO(l->data);
            auto id = g_app_info_get_id(info);
            if (id) {
                installed.insert(id);
                if (auto exe = g_app_info_get_executable(info))
                    installed.insert(fs::path(exe).filename().string());
            }
            if (!id || !g_app_info_should_show(info) || ajustes::agrupado(id))
                continue;
            // Evitar ofrecer otro buscador dentro de Aplicaciones.
            if (g_strcmp0(g_app_info_get_executable(info), "xfce4-appfinder") == 0)
                continue;
            string original = g_app_info_get_display_name(info);
            string name = ajustes::nombreApp(info);
            const char *desc = g_app_info_get_description(info);
            if (G_IS_DESKTOP_APP_INFO(info)) {
                auto keys = g_desktop_app_info_get_keywords(G_DESKTOP_APP_INFO(info));
                for (; keys && *keys; ++keys) aliases[id] += string(" ") + *keys;
            }
            items.push_back({shared_ptr<GAppInfo>(G_APP_INFO(g_object_ref(info)), g_object_unref),
                             name, norm(name + " " + original + " " + id + " " + aliases[id] + " " + (desc ? desc : "")), logos[id]});
        }
        g_list_free_full(apps, g_object_unref);
        if (incluirAjustes) {
            for (const auto &row : store) {
                bool present=installed.count(row[0]+".desktop") || installed.count(row[11]+".desktop") ||
                             installed.count(row[0]);
                offers.push_back({{},row[1],norm(row[1]+" "+row[0]),row[8]=="1" ? base+"originales/"+row[0]+".svg" : "",
                                   "", "", "", row[0],norm(row[1]),"",present});
            }
            auto place=[this](string name, string keywords, string icon, string uri) {
                if (!uri.empty())
                    items.push_back({{},name,norm(name+" "+keywords),base+"compactos/"+icon+".svg",
                                     "","","","","",uri});
            };
            auto folder=[&](GUserDirectory dir, string name, string keywords, string icon) {
                auto path=g_get_user_special_dir(dir);
                if (!path || !g_strcmp0(path,g_get_home_dir()) || !g_path_is_absolute(path)) return;
                place(name,keywords,icon,take(g_filename_to_uri(path,nullptr,nullptr)));
            };
            folder(G_USER_DIRECTORY_DOWNLOAD,"Descargas","abrir mis descargas archivos descargados","downloads");
            folder(G_USER_DIRECTORY_DOCUMENTS,"Mis documentos","abrir mis documentos carpeta","documents");
            folder(G_USER_DIRECTORY_PICTURES,"Mis imágenes","abrir mis fotos carpeta","pictures");
            folder(G_USER_DIRECTORY_VIDEOS,"Mis videos","abrir mis videos carpeta","videos");
            place("Papelera","abrir papelera recuperar archivos borrados eliminados","trash","trash:///");
            for (const auto &p : ajustes::paneles) {
                // Un acceso propio ya visible como app se presenta aquí como ajuste.
                if (p.desktop.empty()) {
                    auto binary=split(p.comando,' ').front();
                    items.erase(remove_if(items.begin(),items.end(),[&](auto &item) {
                        if (!item.app || !item.setting.empty()) return false;
                        auto exe=g_app_info_get_executable(item.app.get());
                        return exe && fs::path(exe).filename()==binary;
                    }),items.end());
                }
                // Los paneles externos se abren directamente, sin dejar otra ventana detrás.
                auto cmd = p.integrado || p.id=="acerca" ? "fuyi-control " + p.id : p.comando;
                auto nombre = "Ajustes · " + p.nombre;
                auto info = g_app_info_create_from_commandline(cmd.c_str(), nombre.c_str(),
                                                               G_APP_INFO_CREATE_NONE, nullptr);
                if (info)
                    items.push_back({shared_ptr<GAppInfo>(info, g_object_unref), nombre,
                                     norm(nombre) + " " + ajustes::terminos(p), ajustes::ilustracion(p, true), p.grupo, p.nombre, p.id});
            }
        }
        for (auto &item : items) item.titleKey = norm(item.name);
        sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
            return g_utf8_collate(a.name.c_str(), b.name.c_str()) < 0;
        });
    }

    static GdkPixbuf *original(const Item &item, int size) {
        auto source = item.app ? g_app_info_get_icon(item.app.get()) : nullptr;
        auto file = item.icon;
        if (file.empty() && source && G_IS_FILE_ICON(source))
            file = take(g_file_get_path(g_file_icon_get_file(G_FILE_ICON(source))));
        if (!file.empty() && file.rfind(base, 0) == 0)
            if (auto themed = fuyi_icon_themed(file.c_str(), size))
                return themed;
        if (!file.empty() && size <= 48 && file.rfind(base, 0) == 0) {
            auto small = base + "compactos/" + fs::path(file).filename().string();
            if (g_file_test(small.c_str(), G_FILE_TEST_IS_REGULAR))
                file = small;
        }
        auto pix = file.empty() ? nullptr : gdk_pixbuf_new_from_file_at_scale(
            file.c_str(), size, size, true, nullptr);
        if (!pix && source && take(g_icon_to_string(source)).find("blank.svg") == string::npos) {
            auto info = gtk_icon_theme_lookup_by_gicon(gtk_icon_theme_get_default(), source,
                                                       size, GTK_ICON_LOOKUP_FORCE_SIZE);
            if (info) {
                pix = gtk_icon_info_load_icon(info, nullptr);
                g_object_unref(info);
            }
        }
        if (!pix)
            pix = gdk_pixbuf_new_from_file_at_scale((base + "tienda/no-icon.svg").c_str(),
                                                     size, size, true, nullptr);
        return pix;
    }

    GdkPixbuf *pixbuf(const Item &item) {
        auto cached = icons.find(&item);
        if (cached != icons.end())
            return cached->second.get();
        auto pix = item.app ? fuyi_icon_custom(g_app_info_get_id(item.app.get()), iconSize) : nullptr;
        if (!pix)
            pix = original(item, iconSize);
        if (!pix)
            return nullptr;
        if (iconOrder.size() >= 120) {
            icons.erase(iconOrder.front());
            iconOrder.pop_front();
        }
        iconOrder.push_back(&item);
        icons.emplace(&item, shared_ptr<GdkPixbuf>(pix, g_object_unref));
        return pix;
    }

    W icon(const Item &item) {
        auto pix = pixbuf(item);
        return pix ? gtk_image_new_from_pixbuf(pix)
                   : gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_DIALOG);
    }

    void launch(const Item *item) {
        if (closing) return;
        auto ctx = gdk_display_get_app_launch_context(gtk_widget_get_display(root));
        gdk_app_launch_context_set_timestamp(ctx, gtk_get_current_event_time());
        GError *error = nullptr;
        bool ok = g_app_info_launch(item->app.get(), nullptr, G_APP_LAUNCH_CONTEXT(ctx), &error);
        g_object_unref(ctx);
        if (ok)
            transition(true);
        else {
            text(message, "No se pudo abrir " + item->name + ".");
            g_clear_error(&error);
        }
    }

    // Una celda por posición, no por aplicación. Al pasar de página se
    // actualizan el ícono y el texto sin reconstruir el árbol de GTK.
    void layout(int capacity) {
        if (int(slots.size())==capacity && columns==shownColumns) return;
        clear(grid);
        slots.clear();
        shownColumns=columns;
        for (int i=0; i<capacity; ++i) {
            W b = gtk_button_new();
            style(b, "launch");
            auto content = box(true, 7);
            gtk_container_add(GTK_CONTAINER(b), content);
            gtk_widget_set_valign(content, GTK_ALIGN_CENTER);
            auto image = add(content, gtk_image_new());
            gtk_widget_set_size_request(image,iconSize,iconSize);
            auto title = add(content, label(""));
            gtk_label_set_xalign(GTK_LABEL(title), .5);
            gtk_label_set_yalign(GTK_LABEL(title), 0);
            gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
            gtk_label_set_line_wrap(GTK_LABEL(title), true);
            gtk_label_set_line_wrap_mode(GTK_LABEL(title), PANGO_WRAP_WORD_CHAR);
            gtk_label_set_lines(GTK_LABEL(title), 2);
            gtk_label_set_justify(GTK_LABEL(title), GTK_JUSTIFY_CENTER);
            gtk_widget_set_size_request(title, -1, 38);
            gtk_widget_set_valign(title, GTK_ALIGN_START);
            gtk_label_set_max_width_chars(GTK_LABEL(title), 12);
            on(b,"clicked",[this,i] {
                if (slots[i].item) launch(slots[i].item);
            });
            gtk_widget_set_has_tooltip(b,true);
            g_signal_connect(b,"query-tooltip",G_CALLBACK(+[](W,int,int,gboolean,GtkTooltip *tip,gpointer data)->gboolean {
                auto label=GTK_LABEL(data);
                if (!pango_layout_is_ellipsized(gtk_label_get_layout(label))) return false;
                gtk_tooltip_set_text(tip,gtk_label_get_text(label));
                return true;
            }),title);
            slots.push_back({b,image,title});
            auto cell=box();
            add(cell,b,true);
            gtk_grid_attach(GTK_GRID(grid),cell,i%columns,i/columns,1,1);
            gtk_widget_show_all(cell);
            gtk_widget_set_no_show_all(b,true);
        }
    }

    void glide(int direction) {
        if (!fuyi_animate(root) || !direction) {
            if (slide) gtk_widget_remove_tick_callback(grid,slide);
            slide=0;
            displacement=0;
            return;
        }
        slidingSince=g_get_monotonic_time();
        distance=displacement=clamp(displacement+direction*29.,-40.,40.);
        if (!slide) slide=gtk_widget_add_tick_callback(grid,[](W w,GdkFrameClock *clock,gpointer data)->gboolean {
            auto &s=*static_cast<Launcher *>(data);
            double rest=clamp(1.-(gdk_frame_clock_get_frame_time(clock)-s.slidingSince)/165000.,0.,1.);
            s.displacement=s.distance*rest*rest*rest;
            gtk_widget_queue_draw(w);
            if (rest>0) return G_SOURCE_CONTINUE;
            s.slide=0;
            return G_SOURCE_REMOVE;
        },this,nullptr);
    }

    void pagination(int pages) {
        if (pages!=pageCount) {
            clear(dots);
            indicators.clear();
            pageCount=pages;
            if (pages>10) indicators.push_back(add(dots,label("")));
            else if (pages>1) {
                for (int i=0;i<pages;i++) {
                    auto b=add(dots,button("",[this,i] { render(i); }));
                    style(b,"page-dot");
                    auto title="Página "+to_string(i+1)+" de "+to_string(pages);
                    gtk_widget_set_tooltip_text(b,title.c_str());
                    atk_object_set_name(gtk_widget_get_accessible(b),title.c_str());
                    indicators.push_back(b);
                }
            }
            gtk_widget_show_all(dots);
        }
        if (pages>10) text(indicators.front(),to_string(page+1)+" de "+to_string(pages));
        else for (int i=0; i<int(indicators.size()); ++i) {
            auto ctx=gtk_widget_get_style_context(indicators[i]);
            if (i==page) gtk_style_context_add_class(ctx,"current");
            else gtk_style_context_remove_class(ctx,"current");
            atk_object_notify_state_change(gtk_widget_get_accessible(indicators[i]),ATK_STATE_SELECTED,i==page);
        }
    }

    void render(int target, bool refresh = false) {
        if (!columns || !rows) return;
        int capacity=columns*rows;
        int pages=max(1,(int(matches.size())+capacity-1)/capacity);
        target=clamp(target,0,pages-1);
        if (!refresh && target==page && !slots.empty()) return;
        int direction = refresh ? 0 : target-page;
        auto focus=gtk_window_get_focus(GTK_WINDOW(root));
        auto pos=find(tiles.begin(),tiles.end(),focus);
        int selected = pos==tiles.end() ? -1 : int(pos-tiles.begin());
        page=target;
        layout(capacity);
        tiles.clear();
        for (int i=0; i<capacity; ++i) {
            auto &slot=slots[i];
            size_t index=page*capacity+i;
            const Item *item=index<matches.size() ? matches[index] : nullptr;
            if (item) tiles.push_back(slot.button);
            gtk_widget_set_visible(slot.button,item!=nullptr);
            if (slot.item==item) continue;
            slot.item=item;
            if (!item) {
                gtk_image_clear(GTK_IMAGE(slot.image));
                continue;
            }
            if (auto pix=pixbuf(*item)) gtk_image_set_from_pixbuf(GTK_IMAGE(slot.image),pix);
            else gtk_image_set_from_icon_name(GTK_IMAGE(slot.image),"application-x-executable",GTK_ICON_SIZE_DIALOG);
            text(slot.title,item->name);
            atk_object_set_name(gtk_widget_get_accessible(slot.button),item->name.c_str());
        }
        if (selected>=0 && !tiles.empty())
            gtk_widget_grab_focus(tiles[min(selected,int(tiles.size())-1)]);
        else if (selected>=0 || focus==previous || focus==next)
            gtk_widget_grab_focus(search);
        glide(direction);
        // Conservar la altura del pie al filtrar para que la entrada no salte.
        auto pager=gtk_widget_get_parent(previous);
        gtk_widget_set_opacity(pager,pages>1 ? 1. : 0.);
        gtk_widget_set_sensitive(pager,pages>1);
        gtk_widget_set_sensitive(previous, page > 0);
        gtk_widget_set_sensitive(next, page + 1 < pages);
        pagination(pages);
        text(message, matches.empty() ? "No encontramos aplicaciones. Probá con otro nombre." : "");
    }

    void filter() {
        matches.clear();
        auto query = searchTerms(value(search));
        for (const auto &item : items)
            if (containsTerms(item.keywords, query))
                matches.push_back(&item);
        render(0,true);
    }

    bool scrollPage(GdkEventScroll *e) {
        if (closing) return true;
        if (e->direction!=GDK_SCROLL_SMOOTH) {
            render(page+(e->direction==GDK_SCROLL_DOWN || e->direction==GDK_SCROLL_RIGHT ? 1 : -1));
            return true;
        }
        // Medir el intervalo entre eventos del panel táctil. Pintar los íconos
        // de la página nueva puede demorar la entrega del resto del gesto.
        guint32 now = e->time ? e->time : guint32(g_get_monotonic_time() / 1000);
        double d=abs(e->delta_x)>abs(e->delta_y) ? e->delta_x : e->delta_y;
        if (e->is_stop || now-lastScroll>165 || (scrollDelta*d<0 && abs(d)>.08)) {
            scrollDelta=0;
            turned=false;
        }
        lastScroll=now;
        if (e->is_stop || turned) return true;
        scrollDelta+=d;
        if (abs(scrollDelta)>=.75) {
            turned=true;
            render(page+(scrollDelta>0 ? 1 : -1));
        }
        return true;
    }

    void resize(int width, int height) {
        if (width < 320 || height < 240)
            return;
        int cols = clamp(width / 158, 3, 8);
        int lines = clamp((height - 164) / 134, 2, 5);
        int size = clamp(min((height - 156) / lines - 56, width / cols - 50), 42, 112);
        gtk_widget_set_size_request(grid, min(int(width * .89), cols * 228), min(height - 156, lines * 198));
        if (columns == cols && rows == lines && size == iconSize)
            return;
        int first = page*columns*rows;
        columns = cols;
        rows = lines;
        if (iconSize != size) {
            icons.clear();
            iconOrder.clear();
            shownColumns=0;
        }
        iconSize = size;
        render(first/(cols*lines),true);
    }

    bool key(GdkEventKey *e) {
        auto k = e->keyval;
        if (k == GDK_KEY_Escape) {
            if (!value(search).empty()) {
                gtk_entry_set_text(GTK_ENTRY(search), "");
                gtk_widget_grab_focus(search);
            } else transition(true);
            return true;
        }
        if (k == GDK_KEY_Page_Down || k == GDK_KEY_Page_Up) {
            render(page + (k == GDK_KEY_Page_Down ? 1 : -1));
            return true;
        }
        if ((k==GDK_KEY_l || k==GDK_KEY_f) && (e->state & GDK_CONTROL_MASK)) {
            gtk_widget_grab_focus(search);
            gtk_editable_select_region(GTK_EDITABLE(search),0,-1);
            return true;
        }
        if (tiles.empty())
            return false;
        W focused = gtk_window_get_focus(GTK_WINDOW(root));
        auto pos = find(tiles.begin(), tiles.end(), focused);
        if (focused == search && k == GDK_KEY_Down) {
            gtk_widget_grab_focus(tiles.front());
            return true;
        }
        if (pos == tiles.end())
            return false;
        int delta = k == GDK_KEY_Left ? -1 : k == GDK_KEY_Right ? 1 :
                    k == GDK_KEY_Up ? -columns : k == GDK_KEY_Down ? columns : 0;
        if (delta) {
            int index = int(pos - tiles.begin()) + delta;
            if (index < 0 && page > 0) {
                render(page - 1);
                gtk_widget_grab_focus(tiles[columns * rows + index]);
            } else if (index >= int(tiles.size()) && (page + 1) * columns * rows < int(matches.size())) {
                render(page + 1);
                gtk_widget_grab_focus(tiles[min(index - columns * rows, int(tiles.size()) - 1)]);
            } else if (index < 0)
                gtk_widget_grab_focus(search);
            else if (index < int(tiles.size()))
                gtk_widget_grab_focus(tiles[index]);
            return true;
        }
        if ((k==GDK_KEY_BackSpace || g_unichar_isgraph(gdk_keyval_to_unicode(k))) && !(e->state & (GDK_CONTROL_MASK | GDK_MOD1_MASK))) {
            gtk_widget_grab_focus(search);
            gtk_editable_set_position(GTK_EDITABLE(search), -1);
            return gtk_widget_event(search, reinterpret_cast<GdkEvent *>(e));
        }
        return false;
    }

    void show(GtkApplication *app) {
        // Un segundo lanzamiento puede llegar durante el cierre de la última ventana.
        *this=Launcher{};
        root = gtk_application_window_new(app);
        gtk_window_set_title(GTK_WINDOW(root), "Aplicaciones");
        gtk_window_set_decorated(GTK_WINDOW(root), false);
        gtk_window_fullscreen(GTK_WINDOW(root));
        style(root, "launchpad");
        auto wall = trim(readfile(conf + "paisaje"));
        if (wall.empty() || wall.find('/') != string::npos)
            wall = "FitzRoy";
        auto uri = take(g_filename_to_uri((base + "vistas/" + wall + "-apps.jpg").c_str(), nullptr, nullptr));
        auto provider = gtk_css_provider_new();
        string css = "window.launchpad {background:linear-gradient(rgba(9,21,42,.54),rgba(6,14,34,.78)),"
                     "url(\"" + uri + "\") center / cover, #102342;}";
        gtk_css_provider_load_from_data(provider, css.c_str(), -1, nullptr);
        gtk_style_context_add_provider(gtk_widget_get_style_context(root), GTK_STYLE_PROVIDER(provider), 700);
        g_object_unref(provider);
        auto overlay = gtk_overlay_new();
        gtk_container_add(GTK_CONTAINER(root), overlay);
        auto column = box(true, 8);
        gtk_widget_set_valign(column, GTK_ALIGN_CENTER);
        gtk_widget_set_halign(column, GTK_ALIGN_CENTER);
        gtk_container_add(GTK_CONTAINER(overlay), column);
        auto close = button("×", [this] { transition(true); });
        gtk_overlay_add_overlay(GTK_OVERLAY(overlay), close);
        gtk_widget_set_halign(close, GTK_ALIGN_END);
        gtk_widget_set_valign(close, GTK_ALIGN_START);
        gtk_widget_set_margin_top(close, 18);
        gtk_widget_set_margin_end(close, 22);
        gtk_widget_set_tooltip_text(close, "Cerrar (Esc)");
        atk_object_set_name(gtk_widget_get_accessible(close), "Cerrar");
        search = add(column, entry("Buscar aplicaciones", true));
        mostrarPista(search);
        gtk_widget_set_size_request(search, 332, 40);
        gtk_widget_set_halign(search, GTK_ALIGN_CENTER);
        message = add(column, label(""));
        gtk_widget_set_halign(message, GTK_ALIGN_CENTER);
        grid = add(column, gtk_grid_new());
        g_signal_connect(grid, "draw", G_CALLBACK(+[](W widget, cairo_t *cr, gpointer data) -> gboolean {
            auto &self = *static_cast<Launcher *>(data);
            if (self.progress >= 1 && !self.slide) return false;
            cairo_translate(cr,self.displacement,0);
            int i = 0;
            for (W tile : self.tiles) {
                GtkAllocation a;
                auto cell=gtk_widget_get_parent(tile);
                gtk_widget_get_allocation(cell, &a);
                double delay = .065*(i++ / self.columns);
                double p = clamp((self.progress-delay)/(1-delay),0.,1.);
                double scale = .92 + .08*p;
                cairo_save(cr);
                cairo_translate(cr,(a.x+a.width*.5)*(1-scale),(a.y+a.height*.5)*(1-scale)+12*(1-p));
                cairo_scale(cr, scale, scale);
                gtk_container_propagate_draw(GTK_CONTAINER(widget), cell, cr);
                cairo_restore(cr);
            }
            return true;
        }), this);
        gtk_grid_set_column_homogeneous(GTK_GRID(grid), true);
        gtk_grid_set_row_homogeneous(GTK_GRID(grid), true);
        auto pages = add(column, box(false, 14));
        gtk_widget_set_halign(pages, GTK_ALIGN_CENTER);
        gtk_widget_set_size_request(pages,-1,36);
        previous = add(pages, button("‹", [this] { render(page - 1); }));
        dots = add(pages, box(false,0));
        next = add(pages, button("›", [this] { render(page + 1); }));
        atk_object_set_name(gtk_widget_get_accessible(previous), "Página anterior");
        atk_object_set_name(gtk_widget_get_accessible(next), "Página siguiente");
        for (auto control : {previous, dots, next}) gtk_widget_show(control);
        on(search, "changed", [this] { filter(); });
        on(search, "activate", [this] {
            if (!tiles.empty())
                gtk_button_clicked(GTK_BUTTON(tiles.front()));
        });
        g_signal_connect(root, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, gpointer data) -> gboolean {
            return static_cast<Launcher *>(data)->key(e);
        }), this);
        gtk_widget_add_events(root, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
        g_signal_connect(root, "scroll-event", G_CALLBACK(+[](W, GdkEventScroll *e, gpointer data) -> gboolean {
            auto self = static_cast<Launcher *>(data);
            return self->scrollPage(e);
        }), this);
        load();
        filter();
        auto display = gtk_widget_get_display(root);
        auto monitor = ventanas::target(display, nullptr);
        GdkRectangle rect;
        gdk_monitor_get_geometry(monitor ? monitor : gdk_display_get_monitor(display, 0), &rect);
        resize(rect.width, rect.height);
        g_signal_connect(root, "configure-event", G_CALLBACK(+[](W, GdkEventConfigure *e, gpointer data) -> gboolean {
            static_cast<Launcher *>(data)->resize(e->width, e->height);
            return false;
        }), this);
        transition(false);
        gtk_widget_show_all(root);
        gtk_widget_grab_focus(search);
        if (smoke)
            g_timeout_add(500, [](gpointer p) -> gboolean {
                g_application_quit(G_APPLICATION(p));
                return false;
            }, app);
    }
};
inline int run(int argc, char **argv) {
    auto app = gtk_application_new(smoke ? nullptr : "com.arcynox.fuyios.launcher", GApplicationFlags(0));
    Launcher launcher;
    g_signal_connect(app, "activate", G_CALLBACK(+[](GtkApplication *app, gpointer data) {
        if (gtk_application_get_active_window(app))
            static_cast<Launcher *>(data)->transition(!static_cast<Launcher *>(data)->closing);
        else
            static_cast<Launcher *>(data)->show(app);
    }), &launcher);
    int result = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return result;
}
} // namespace lanzador
