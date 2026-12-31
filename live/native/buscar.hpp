#pragma once
#include "lanzador.hpp"
#include "../pantalla.h"

namespace buscar {
struct Search {
    lanzador::Launcher catalog;
    W root, query, list, hint, viewport, section, count, empty, keys;
    int selection = 0, visible = 0;
    vector<const lanzador::Item *> hits;
    vector<W> rows, artwork;
    bool compact = false;
    struct Row {
        W button, image, title, kind;
        const lanzador::Item *shown = nullptr;
    };
    vector<Row> pool;
    W enterText, retry;

    // Mantener el campo real enfocado. La silueta revela la lupa, la línea
    // de entrada y por último la lista, sin redimensionar ni mover la ventana.
    gint64 start = 0;
    static double ease(double t) {
        t = clamp(t, 0., 1.);
        return 1 - (1-t)*(1-t)*(1-t);
    }

    void revealSearch(double t) {
        if (t >= 1) {
            gtk_widget_shape_combine_region(root, nullptr);
            return;
        }
        int full = gtk_widget_get_allocated_width(root);
        int height = gtk_widget_get_allocated_height(root);
        int line = gtk_widget_get_allocated_height(query) + 2;
        if (full < line || line < 10) return;
        int width = lround(line + (full-line)*ease(t/.74));
        int bottom = lround(line + (height-line)*ease((t-.32)/.68));
        int r = min(21,line/2);
        auto region = cairo_region_create();
        cairo_rectangle_int_t band{0,r,width,bottom-2*r};
        cairo_region_union_rectangle(region,&band);
        for (int y=0; y<r; ++y) {
            double dy = r-y-.5;
            int x = lround(r-sqrt(r*r-dy*dy));
            band = {x,y,width-2*x,1};
            cairo_region_union_rectangle(region,&band);
            band.y = bottom-y-1;
            cairo_region_union_rectangle(region,&band);
        }
        gtk_widget_shape_combine_region(root,region);
        cairo_region_destroy(region);
    }

    static gboolean frame(W w, GdkFrameClock *clock, gpointer data) {
        auto self = static_cast<Search *>(data);
        double t = (gdk_frame_clock_get_frame_time(clock)-self->start)/185000.;
        if (!fuyi_animate(w) || *gtk_entry_get_text(GTK_ENTRY(self->query))) t = 1;
        self->revealSearch(t);
        return t < 1;
    }

    // No decodificar todos los SVG de la sesión al escribir una letra.
    void loadIcons() {
        auto adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(viewport));
        double offset = gtk_adjustment_get_value(adj);
        for (int i = 0; i < int(artwork.size()); ++i) {
            if (!artwork[i]) continue;
            GtkAllocation area;
            gtk_widget_get_allocation(rows[i], &area);
            if (area.height < 2 || area.y + 2*area.height < offset ||
                area.y > offset + gtk_adjustment_get_page_size(adj) + area.height) continue;
            gtk_image_set_from_pixbuf(GTK_IMAGE(artwork[i]), catalog.pixbuf(*hits[i]));
            artwork[i] = nullptr;
        }
    }

    void reveal() {
        if (rows.empty()) return;
        auto adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(viewport));
        GtkAllocation area;
        gtk_widget_get_allocation(rows[selection], &area);
        double offset = gtk_adjustment_get_value(adj);
        double page = gtk_adjustment_get_page_size(adj);
        if (selection == 0 || area.y < offset) gtk_adjustment_set_value(adj, max(0, area.y));
        else if (area.y + area.height > offset + page)
            gtk_adjustment_set_value(adj, area.y + area.height - page);
    }

    void mark(int i, bool selected) {
        auto row = rows[i];
        auto ctx = gtk_widget_get_style_context(row);
        if (selected) gtk_style_context_add_class(ctx, "chosen");
        else gtk_style_context_remove_class(ctx, "chosen");
        atk_object_notify_state_change(gtk_widget_get_accessible(row), ATK_STATE_SELECTED, selected);
    }

    void choose(int index) {
        if (hits.empty()) return;
        gtk_widget_hide(hint);
        gtk_widget_show(keys);
        mark(selection, false);
        selection = clamp(index, 0, int(hits.size()) - 1);
        mark(selection, true);
        text(enterText,hits[selection]->product.empty() ? "Abrir" : "Ver ficha");
        auto row = rows[selection];
        auto accessible = gtk_widget_get_accessible(row);
        g_signal_emit_by_name(gtk_widget_get_accessible(query), "active-descendant-changed", accessible);
        reveal();
    }

    void open(int index) {
        if (index < 0 || index >= int(hits.size())) return;
        auto ctx = gdk_display_get_app_launch_context(gtk_widget_get_display(root));
        gdk_app_launch_context_set_timestamp(ctx,gtk_get_current_event_time());
        auto item=hits[index];
        bool ok;
        if (!item->uri.empty()) {
            ok=g_app_info_launch_default_for_uri(item->uri.c_str(),G_APP_LAUNCH_CONTEXT(ctx),nullptr);
        } else if (item->product.empty()) {
            ok=g_app_info_launch(item->app.get(),nullptr,G_APP_LAUNCH_CONTEXT(ctx),nullptr);
        } else {
            // Pasar sólo la clave del catálogo, nunca la consulta como comando.
            auto proc=g_subprocess_new(G_SUBPROCESS_FLAGS_NONE,nullptr,"fuyi-tienda","--ficha",
                                       item->product.c_str(),nullptr);
            ok=proc!=nullptr;
            g_clear_object(&proc);
        }
        g_object_unref(ctx);
        if (ok) gtk_widget_destroy(root);
        else {
            if (!item->product.empty())
                text(hint,"No se pudo abrir Apps Lib. Probá de nuevo desde Aplicaciones.");
            else if (!item->uri.empty())
                text(hint,"No se pudo abrir "+item->name+". Revisá la ubicación en Archivos.");
            else
                text(hint,"No se pudo abrir "+item->name+". Revisá la instalación.");
            gtk_widget_show(hint);
            gtk_widget_hide(keys);
        }
    }

    void appendRow(int index) {
        auto row=add(list,gtk_button_new());
        auto line=box(false,12);
        gtk_container_add(GTK_CONTAINER(row),line);
        auto image=add(line,gtk_image_new());
        gtk_widget_set_size_request(image,catalog.iconSize,catalog.iconSize);
        auto title=add(line,label(""),true);
        gtk_label_set_single_line_mode(GTK_LABEL(title),true);
        gtk_label_set_ellipsize(GTK_LABEL(title),PANGO_ELLIPSIZE_END);
        gtk_label_set_max_width_chars(GTK_LABEL(title),20);
        auto kind=add(line,label(""));
        style(kind,"kind");
        auto enter=add(line,gtk_image_new_from_icon_name("go-next-symbolic",GTK_ICON_SIZE_MENU));
        style(enter,"go");
        gtk_widget_set_can_focus(row,false);
        on(row,"clicked",[this,index] { open(index); });
        pool.push_back({row,image,title,kind});
        gtk_widget_show_all(row);
    }

    void update() {
        auto phrase=norm(trim(value(query)));
        auto terms=searchTerms(phrase);
        auto previous=std::move(hits);
        hits.clear();
        if (terms.empty()) {
            for (auto id : {"thunar.desktop","fuyi-musica.desktop","fuyi-control.desktop","fuyi-tienda.desktop"})
                for (auto &item : catalog.items)
                    if (item.app && g_strcmp0(g_app_info_get_id(item.app.get()),id)==0) {
                        hits.push_back(&item);
                        break;
                    }
        } else {
            auto destination=ajustes::tarea(phrase);
            vector<const lanzador::Item *> ranked[7];
            for (auto &item : catalog.items) {
                if (!destination.empty() && item.setting==destination) {
                    ranked[0].push_back(&item);
                    continue;
                }
                if (!containsTerms(item.keywords,terms)) continue;
                auto &name=item.titleKey;
                auto shortName=item.group.empty() ? name : norm(item.panel);
                auto words=" "+item.keywords+" ";
                bool whole=all_of(terms.begin(),terms.end(),[&](const string &term) {
                    return words.find(" "+term+" ")!=string::npos;
                });
                int rank=name==phrase || shortName==phrase ? 1 :
                         shortName.rfind(terms.front(),0)==0 ? 2 :
                         shortName.find(" "+terms.front())!=string::npos ? 3 :
                         whole ? 4 : containsTerms(name,terms) ? 5 : 6;
                ranked[rank].push_back(&item);
            }
            for (auto &group : ranked) hits.insert(hits.end(),group.begin(),group.end());
            bool store=terms.front()=="instalar" || terms.front()=="descargar";
            if (store) terms.erase(terms.begin());
            if (!terms.empty() && (store || phrase.size()>=3)) {
                auto productName = appPhrase(terms);
                vector<const lanzador::Item *> byName[5], suggestions;
                for (auto &product : catalog.offers) {
                    if ((!store && product.installed) || !containsTerms(product.keywords,terms)) continue;
                    auto &bucket = byName[appRank(product.titleKey, productName, terms)];
                    if (bucket.size() < 5) bucket.push_back(&product);
                }
                for (const auto &bucket : byName) {
                    for (auto item : bucket)
                        if (suggestions.size() < 5) suggestions.push_back(item);
                }
                if (store) hits.insert(hits.begin(),suggestions.begin(),suggestions.end());
                else hits.insert(hits.end(),suggestions.begin(),suggestions.end());
            }
        }
        if (previous!=hits) artwork.clear();
        gtk_widget_hide(hint);
        gtk_widget_set_visible(keys,!hits.empty());
        gtk_widget_set_visible(empty,hits.empty());
        gtk_widget_set_visible(retry,hits.empty() && !phrase.empty());
        gtk_widget_set_visible(viewport,!hits.empty());
        gtk_widget_set_visible(gtk_widget_get_parent(section),!hits.empty());
        bool offersOnly=!hits.empty() && all_of(hits.begin(),hits.end(),[](auto item){return !item->product.empty();});
        text(section,phrase.empty() ? "Accesos rápidos" : offersOnly ? "En Apps Lib" : "Resultados");
        text(count,phrase.empty() ? "" : to_string(hits.size()));
        text(empty,phrase.empty() ? "Escribí para buscar en este equipo" :
             "No encontramos coincidencias. Probá con «volumen» o «instalar VLC».");
        if (previous==hits && !rows.empty()) {
            if (selection) choose(0);
            else reveal();
            return;
        }
        if (!rows.empty()) mark(selection,false);
        // Las señales del ajuste de desplazamiento pueden llegar durante el cambio.
        artwork.clear();
        for (size_t i=hits.size(); i<rows.size(); ++i) gtk_widget_hide(rows[i]);
        rows.clear();
        selection=0;
        for (size_t i=0; i<hits.size(); ++i) {
            if (i==pool.size()) appendRow(int(i));
            auto &slot=pool[i];
            auto item=hits[i];
            if (slot.shown!=item) {
                slot.shown=item;
                bool store=!item->product.empty();
                text(slot.title,item->group.empty() ? item->name : item->panel);
                text(slot.kind,store ? "Apps Lib" : !item->uri.empty() ? "Carpeta" : item->group.empty() ? "Aplicación" : "Ajustes · "+item->group);
                gtk_widget_set_visible(slot.kind,!compact || store);
                auto context=gtk_widget_get_style_context(slot.kind);
                if (store) gtk_style_context_add_class(context,"source");
                else gtk_style_context_remove_class(context,"source");
                atk_object_set_name(gtk_widget_get_accessible(slot.button),
                    (store ? "Ver "+item->name+" en Apps Lib" : item->name).c_str());
                gtk_image_clear(GTK_IMAGE(slot.image));
            }
            bool pending=gtk_image_get_storage_type(GTK_IMAGE(slot.image))==GTK_IMAGE_EMPTY;
            if (pending && int(i)<=visible) {
                gtk_image_set_from_pixbuf(GTK_IMAGE(slot.image),catalog.pixbuf(*item));
                pending=false;
            }
            rows.push_back(slot.button);
            artwork.push_back(pending ? slot.image : nullptr);
            gtk_widget_show(slot.button);
        }
        choose(0);
    }

    void show(GtkApplication *app) {
        *this=Search{};
        root = gtk_application_window_new(app);
        gtk_window_set_title(GTK_WINDOW(root),"Buscar aplicaciones");
        gtk_window_set_skip_taskbar_hint(GTK_WINDOW(root),true);
        gtk_window_set_skip_pager_hint(GTK_WINDOW(root),true);
        gtk_window_set_keep_above(GTK_WINDOW(root),true);
        gtk_window_set_resizable(GTK_WINDOW(root),false);
        gtk_window_set_decorated(GTK_WINDOW(root),false);
        auto screen = gtk_widget_get_screen(root);
        if (auto visual = gdk_screen_get_rgba_visual(screen); visual && gdk_screen_is_composited(screen)) {
            gtk_widget_set_visual(root,visual);
            style(root,"floating");
        }
        style(root,"spot");
        auto display = gtk_widget_get_display(root);
        auto monitor = ventanas::target(display, nullptr);
        GdkRectangle rect;
        gdk_monitor_get_workarea(monitor ? monitor : gdk_display_get_monitor(display,0),&rect);
        int width = clamp(rect.width-48,280,620);
        compact = width < 475;
        int y = min(search_top(rect.width,rect.height)-10, max(4, rect.height-410));
        int x = rect.x+(rect.width-width)/2;
        gtk_window_move(GTK_WINDOW(root),x,rect.y+y);
        auto col = box(true,0);
        gtk_widget_set_size_request(col,width,-1);
        gtk_container_add(GTK_CONTAINER(root),col);
        query = add(col, entry("", true));
        atk_object_set_name(gtk_widget_get_accessible(query), "Buscar apps, carpetas y ajustes");
        gtk_entry_set_placeholder_text(GTK_ENTRY(query),compact ? "Buscar" : "Buscar apps, carpetas y ajustes");
        lanzador::mostrarPista(query);
        gtk_entry_set_width_chars(GTK_ENTRY(query), 8);
        auto head = add(col, box(false,8));
        style(head,"results");
        section = add(head,label(""),true);
        count = add(head,label(""));
        list = box(true,2);
        viewport = add(col, scroll(list));
        gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(viewport),true);
        visible = clamp((rect.height-y-154)/54,1,7);
        gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(viewport),visible*54-2);
        gtk_widget_set_can_focus(viewport,false);
        auto adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(viewport));
        g_signal_connect(adj, "value-changed", G_CALLBACK(+[](GtkAdjustment *, gpointer data) {
            static_cast<Search *>(data)->loadIcons();
        }), this);
        g_signal_connect_after(adj, "changed", G_CALLBACK(+[](GtkAdjustment *, gpointer data) {
            static_cast<Search *>(data)->reveal();
        }), this);
        empty = add(col,label(""));
        style(empty,"empty");
        gtk_label_set_xalign(GTK_LABEL(empty),.5);
        gtk_label_set_line_wrap(GTK_LABEL(empty),true);
        gtk_label_set_max_width_chars(GTK_LABEL(empty),compact ? 26 : 68);
        gtk_label_set_justify(GTK_LABEL(empty),GTK_JUSTIFY_CENTER);
        retry=add(col,button("Borrar búsqueda",[this] {
            gtk_entry_set_text(GTK_ENTRY(query),"");
            gtk_widget_grab_focus(query);
        }));
        gtk_widget_set_halign(retry,GTK_ALIGN_CENTER);
        style(retry,"clear-query");
        hint = add(col,label(""));
        style(hint,"failure");
        keys = add(col,box(false,7));
        style(keys,"shortcuts");
        auto key = [this](string name, string action) {
            style(add(keys,label(name)), "key");
            return add(keys,label(action));
        };
        if (!compact) key("↑ ↓", "Elegir");
        enterText=key("Enter", "Abrir");
        add(keys, box(), true);
        key("Esc", "Cerrar");
        catalog.iconSize = 36;
        catalog.load(true);
        on(query,"changed",[this]{ update(); });
        on(query,"activate",[this]{ open(selection); });
        g_signal_connect(root,"key-press-event",G_CALLBACK(+[](W w,GdkEventKey *e,gpointer data)->gboolean {
            auto s = static_cast<Search *>(data);
            if (e->keyval == GDK_KEY_Escape) gtk_widget_destroy(w);
            else if (e->keyval == GDK_KEY_l && (e->state & GDK_CONTROL_MASK)) {
                gtk_widget_grab_focus(s->query);
                gtk_editable_select_region(GTK_EDITABLE(s->query),0,-1);
            }
            else if (e->keyval == GDK_KEY_Home && (e->state & GDK_CONTROL_MASK)) s->choose(0);
            else if (e->keyval == GDK_KEY_End && (e->state & GDK_CONTROL_MASK)) s->choose(int(s->hits.size())-1);
            else if (e->keyval == GDK_KEY_Up) s->choose(s->selection-1);
            else if (e->keyval == GDK_KEY_Down) s->choose(s->selection+1);
            else if (e->keyval == GDK_KEY_Page_Up) s->choose(s->selection-s->visible);
            else if (e->keyval == GDK_KEY_Page_Down) s->choose(s->selection+s->visible);
            else return false;
            return true;
        }),this);
        g_signal_connect(root,"focus-out-event",G_CALLBACK(+[](W w,GdkEvent *,gpointer)->gboolean {
            gtk_widget_destroy(w);
            return false;
        }),nullptr);
        gtk_widget_show_all(col);
        update();
        gtk_widget_grab_focus(query);
        on(root,"map",[this] {
            if (!fuyi_animate(root) || !gdk_display_supports_shapes(gtk_widget_get_display(root))) return;
            start = gdk_frame_clock_get_frame_time(gtk_widget_get_frame_clock(root));
            revealSearch(0);
            gtk_widget_add_tick_callback(root,frame,this,nullptr);
        });
        gtk_window_present(GTK_WINDOW(root));
        gtk_window_move(GTK_WINDOW(root),x,rect.y+y);
    }
};
inline int run(int argc,char **argv) {
    auto app = gtk_application_new(smoke ? nullptr : "com.arcynox.fuyios.search",GApplicationFlags(0));
    Search search;
    g_signal_connect(app,"activate",G_CALLBACK(+[](GtkApplication *app,gpointer data) {
        if (auto current = gtk_application_get_active_window(app))
            gtk_widget_destroy(GTK_WIDGET(current));
        else static_cast<Search *>(data)->show(app);
    }),&search);
    if (smoke) g_timeout_add(550,[](gpointer p)->gboolean {
        g_application_quit(G_APPLICATION(p)); return false;
    },app);
    int result = g_application_run(G_APPLICATION(app),argc,argv);
    g_object_unref(app);
    return result;
}
}
