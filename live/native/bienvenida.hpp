#pragma once
#include "ui.hpp"

namespace bienvenida {
// Trazo propio. Su longitud se mide con la curva aplanada para mantener
// la velocidad de la pluma también en los bucles.
inline void firma(cairo_t *cr, double progress) {
    cairo_move_to(cr, 12, 57);
    cairo_curve_to(cr, 45, 62, 81, 4, 58, 9);
    cairo_curve_to(cr, 42, 12, 38, 68, 27, 95);
    cairo_move_to(cr, 18, 77);
    cairo_curve_to(cr, 45, 51, 85, 59, 93, 27);
    cairo_curve_to(cr, 103, -8, 83, 10, 76, 42);
    cairo_curve_to(cr, 66, 88, 62, 117, 104, 70);
    cairo_curve_to(cr, 133, 32, 146, 73, 119, 90);
    cairo_curve_to(cr, 95, 105, 97, 68, 120, 58);
    cairo_curve_to(cr, 129, 85, 191, 24, 173, 9);
    cairo_curve_to(cr, 160, 1, 128, 134, 179, 82);
    cairo_curve_to(cr, 185, 77, 193, 48, 211, 62);
    cairo_curve_to(cr, 198, 44, 160, 101, 188, 93);
    cairo_curve_to(cr, 201, 89, 210, 68, 215, 59);
    cairo_curve_to(cr, 196, 110, 224, 96, 246, 71);
    auto path = cairo_copy_path_flat(cr);
    double length = 0, x = 0, y = 0;
    for (int i = 0; i < path->num_data; i += path->data[i].header.length) {
        auto pt = path->data[i+1].point;
        if (path->data[i].header.type == CAIRO_PATH_LINE_TO)
            length += hypot(pt.x-x, pt.y-y);
        x = pt.x;
        y = pt.y;
    }
    cairo_new_path(cr);
    double left = progress*length;
    for (int i = 0; i < path->num_data && left > 0; i += path->data[i].header.length) {
        auto pt = path->data[i+1].point;
        if (path->data[i].header.type == CAIRO_PATH_MOVE_TO)
            cairo_move_to(cr, pt.x, pt.y);
        else {
            double d = hypot(pt.x-x, pt.y-y);
            double k = d > left ? left/d : 1;
            cairo_line_to(cr, x+k*(pt.x-x), y+k*(pt.y-y));
            left -= d;
        }
        x = pt.x;
        y = pt.y;
    }
    cairo_path_destroy(path);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    for (int width : {15, 10, 7}) {
        cairo_set_line_width(cr, width);
        cairo_set_source_rgba(cr, .38, .8, 1, width == 15 ? .11 : width == 10 ? .32 : .68);
        cairo_stroke_preserve(cr);
    }
    auto light = cairo_pattern_create_linear(0, 10, 0, 95);
    cairo_pattern_add_color_stop_rgba(light, 0, 1, 1, 1, 1);
    cairo_pattern_add_color_stop_rgba(light, .65, .81, .95, 1, .85);
    cairo_pattern_add_color_stop_rgba(light, 1, .97, 1, 1, 1);
    cairo_set_source(cr, light);
    cairo_pattern_destroy(light);
    cairo_set_line_width(cr, 5);
    cairo_stroke(cr);
}

struct Welcome {
    struct App {
        string key, title, source, desktop;
        string origin() const { return source == "base" ? "Incluida" : source == "apt" ? "Debian" : "Flathub"; }
    };
    struct Role {
        string id, title, mime;
        W picker = nullptr;
    };
    vector<Role> roles{{"web","Navegador","x-scheme-handler/https"}, {"audio","Música","audio/mpeg"},
                       {"video","Video","video/mp4"}, {"texto","Texto","text/plain"}, {"pdf","PDF","application/pdf"}};
    map<string,vector<App>> catalog;
    vector<pair<string,W>> options;
    W stack, intro, desktop, customize, setup = nullptr;
    W footer, spinner, forward, heading, hint, review, badge, note, included, count;
    W lastPicker = nullptr, lastOption = nullptr;
    vector<W> pages;
    int step = 0;
    bool system = false;
    // Cerrar una recuperación pendiente no confirma la selección.
    bool pending = false;
    gint64 startTime = 0;
    double progress = 1;

    void icon(W image, const string &key) {
        string name = key=="fuyi-musica" ? "musica" : key;
        for (auto dir : {"originales/"}) {
            auto p = gdk_pixbuf_new_from_file_at_scale((base+dir+name+".svg").c_str(),32,32,true,nullptr);
            if (!p) continue;
            gtk_image_set_from_pixbuf(GTK_IMAGE(image),p);
            g_object_unref(p);
            return;
        }
        gtk_image_set_from_icon_name(GTK_IMAGE(image),
            gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), name.c_str()) ? name.c_str() : "application-x-executable",
            GTK_ICON_SIZE_DND);
    }

    void explain() {
        auto list = plan();
        if (list.empty()) return;
        bool debian = false, flathub = false;
        for (size_t i=0; i<roles.size(); ++i) {
            if (list[i].source=="apt") debian=true;
            if (list[i].source=="flatpak") flathub=true;
        }
        text(note, flathub ? "Para descargar apps de Flathub necesitás internet. Se instalará Flatpak si hace falta." :
             debian ? "Para descargar apps de Debian necesitás internet." :
                      "Estas apps vienen con FuyiOS. Podés usarlas sin internet.");
    }

    void countOptions() {
        auto n = count_if(options.begin(),options.end(),[](const auto &item) { return active(item.second); });
        text(count,n == 0 ? "" : n == 1 ? "1 seleccionada" : to_string(n)+" seleccionadas");
    }

    // Mantener las preferencias entre apps incluidas (p. ej. Parole para música).
    void useIncluded() {
        for (auto &role : roles) {
            auto picker = GTK_COMBO_BOX(role.picker);
            const auto &list = catalog.at(role.id);
            int i = gtk_combo_box_get_active(picker);
            if (i >= 0 && list.at(i).source == "base") continue;
            auto first = find_if(list.begin(),list.end(),[](const App &app) { return app.source=="base"; });
            if (first!=list.end()) gtk_combo_box_set_active_id(picker, first->key.c_str());
        }
        for (auto &item : options) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(item.second), false);
        page(3);
    }

    vector<App> plan() {
        vector<App> apps;
        for (auto &role : roles) {
            int i = gtk_combo_box_get_active(GTK_COMBO_BOX(role.picker));
            if (i < 0) return {};
            apps.push_back(catalog.at(role.id).at(i));
        }
        for (size_t i=0; i<options.size(); ++i)
            if (active(options[i].second)) apps.push_back(catalog.at("extra")[i]);
        return apps;
    }

    void notice(const char *symbol, const string &title, const string &detail, const string &action, Fn go) {
        gtk_window_set_default(GTK_WINDOW(win),nullptr);
        for (auto item : {badge,heading,hint,footer}) gtk_widget_hide(item);
        text(status,"");
        clear(review);
        auto content = add(review,box(true,14),true);
        gtk_widget_set_valign(content,GTK_ALIGN_CENTER);
        auto image = add(content,gtk_image_new_from_icon_name(symbol,GTK_ICON_SIZE_DIALOG));
        gtk_widget_set_halign(image,GTK_ALIGN_CENTER);
        style(image,"welcome-symbol");
        auto name = add(content,label(title));
        style(name,"welcome-title");
        auto info = add(content,label(detail));
        for (auto item : {name,info}) {
            gtk_label_set_xalign(GTK_LABEL(item),.5);
            gtk_label_set_justify(GTK_LABEL(item),GTK_JUSTIFY_CENTER);
        }
        auto done = add(content,button(action,go));
        style(done,"suggested-action");
        gtk_widget_set_halign(done,GTK_ALIGN_CENTER);
        gtk_widget_show_all(review);
        gtk_stack_set_visible_child(GTK_STACK(stack),pages.back());
        gtk_widget_grab_focus(done);
    }

    void finish(int code) {
        gtk_spinner_stop(GTK_SPINNER(spinner));
        gtk_widget_hide(spinner);
        gtk_widget_set_sensitive(body,true);
        busy = false;
        if (code==0 || (system && code==12)) {
            pending = false;
            step = 0;
            string detail = system ? "Al reiniciar, quitá el medio de instalación cuando se indique. " :
                "Buscá tus apps con Super + Espacio. Podés cambiar tus elecciones en Apps Lib.";
            if (system) detail += code==12 ?
                "Al ingresar, conectate a internet para retomar las descargas pendientes." :
                "Tus preferencias se aplican cuando ingresás con tu cuenta.";
            notice("emblem-ok-symbolic",system ? "FuyiOS quedó instalado" : "Todo listo",detail,
                   system ? "Cerrar" : "Ir al escritorio",[] { gtk_window_close(GTK_WINDOW(win)); });
            return;
        }
        text(status, code==126 || code==127 ? "No se autorizó la operación. Podés volver a intentarlo." :
             code==67 ? "Hay otra instalación en curso. Esperá a que termine." :
             code==10 ? "Se cerró el instalador. Conservamos tu selección." :
             system ? "El instalador no confirmó que haya terminado. Revisá el registro antes de reiniciar." :
             code==13 ? "No se pudieron guardar las preferencias. Revisá los permisos de tu cuenta." :
             "Faltan aplicaciones. Revisá la conexión y el espacio disponible o elegí las incluidas.");
        gtk_widget_grab_focus(forward);
    }

    void apply() {
        if (busy || step!=3 || plan().empty()) return;
        if (!usable() || (system && !live())) {
            text(status,"Vista previa. Para aplicar la selección, iniciá FuyiOS.");
            return;
        }
        Strings prefs{"/usr/local/libexec/fuyi-equipo","preferencias"};
        Strings args{"pkexec",prefs[0],system ? "instalar" : "descargar"};
        for (auto &app : plan()) {
            args.push_back(app.key);
            prefs.push_back(app.key);
        }
        busy = true;
        gtk_widget_set_sensitive(body,false);
        gtk_widget_show(spinner);
        gtk_spinner_start(GTK_SPINNER(spinner));
        text(status,system ? "Seguí en el instalador de FuyiOS…" : "Comprobando tus aplicaciones…");
        auto done = [this](int code,string) { finish(code); };
        if (system) {
            // Solo en Live y mientras Calamares está abierto. No cambiar los
            // tiempos del usuario ni desactivar el bloqueo de la sesión instalada.
            auto reset = +[](gpointer) -> gboolean {
                g_spawn_command_line_async("/usr/bin/xset s reset", nullptr);
                return G_SOURCE_CONTINUE;
            };
            reset(nullptr);
            guint timer = g_timeout_add_seconds(40,reset,nullptr);
            return run(args,[done,timer](int code,string out) {
                g_source_remove(timer);
                done(code,out);
            });
        }
        // Si ya están instaladas, se aplican sin red ni elevación de permisos.
        run(prefs,[args,prefs,done](int code,string) {
            if (code!=12) return done(code,"");
            text(status,"Descargando e instalando las aplicaciones seleccionadas…");
            run(args,[prefs,done](int result,string) {
                if (result) return done(result,"");
                run(prefs,done);
            });
        });
    }

    void summary() {
        clear(review);
        auto apps = plan();
        if (apps.empty()) return;
        set<string> downloads;
        string extra;
        for (size_t i=0; i<apps.size(); ++i) {
            auto &app = apps[i];
            if (app.source!="base") downloads.insert(app.key);
            if (i>=roles.size()) {
                if (!extra.empty()) extra+=", ";
                extra+=app.title;
                continue;
            }
            auto row = add(review,box(false,12));
            icon(add(row,gtk_image_new()),app.key);
            auto title = add(row,label(roles[i].title));
            gtk_widget_set_size_request(title,110,-1);
            add(row,label(app.title,true),true);
            style(add(row,label(app.origin())),"category");
        }
        if (!extra.empty()) add(review,label("Adicionales de Debian · "+extra));
        auto n = downloads.size();
        auto message = n == 0 ? "Todas las apps vienen incluidas. Podés continuar sin internet." :
            (n == 1 ? "1 app adicional." : to_string(n)+" apps adicionales.") +
            string(" Para descargar las que falten necesitás internet.");
        style(add(review,label(message)),"download-note");
        gtk_widget_set_visible(included,n>0);
        gtk_widget_show_all(review);
        auto sw = gtk_widget_get_ancestor(review,GTK_TYPE_SCROLLED_WINDOW);
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(sw)),0);
    }

    void page(int index) {
        if (busy) return;
        bool ready = !plan().empty();
        gtk_widget_set_sensitive(forward,ready);
        if (index && !ready) {
            step = 1;
            notice("dialog-warning-symbolic","No pudimos cargar las aplicaciones",
                   "Falta el catálogo de FuyiOS. Podés volver al inicio y usar el escritorio sin elegir aplicaciones.",
                   "Volver al inicio",[this] { page(0); });
            return;
        }
        // GTK puede enfocar otra fila al mostrar la página. Recordar el destino antes.
        W target = forward;
        if (index==0) target = step==0 ? desktop : (system && setup ? setup : customize);
        if (index==1) target = lastPicker ? lastPicker : roles.front().picker;
        if (index==2 && !options.empty()) target = lastOption ? lastOption : options.front().second;
        step = index;
        text(status,"");
        gtk_widget_show(badge);
        gtk_widget_set_visible(footer,index!=0);
        gtk_widget_hide(included);
        gtk_widget_set_visible(count,index==2);
        gtk_window_set_default(GTK_WINDOW(win),index ? forward : nullptr);
        gtk_widget_set_visible(heading,index!=0);
        gtk_widget_set_visible(hint,index!=0);
        text(badge, index ? (system ? "Instalación" : installedSystem() ? "Preferencias" : "Sesión Live") +
             string("  ·  ")+to_string(index)+" de 3" : installedSystem() ? "Arcynox" : "Sesión Live");
        if (index==1) {
            text(heading,"Tus aplicaciones predeterminadas");
            text(hint,"Elegí qué app abre cada enlace o archivo. Podés cambiarla después en Apps Lib.");
            explain();
        } else if (index==2) {
            text(heading,"¿Querés agregar algo más?");
            text(hint,"Estas apps de Debian son opcionales. También podés buscarlas después en Apps Lib.");
            countOptions();
        } else if (index==3) {
            text(heading,"Revisá tu selección");
            text(hint, system ? "Instalador experimental. Elegí idioma, región, teclado y cuenta. Usá un disco de prueba vacío. Confirmar el particionado puede borrar datos." :
                 installedSystem() ? "Los cambios se guardan en tu cuenta." : "Estos cambios duran hasta que apagues el equipo.");
            summary();
        }
        gtk_button_set_label(GTK_BUTTON(forward),index==3 ? (system ? "Abrir instalador" : "Aplicar selección") :
                             index==2 ? "Revisar" : "Continuar");
        gtk_stack_set_transition_type(GTK_STACK(stack),fuyi_animate(win)
            ? GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT : GTK_STACK_TRANSITION_TYPE_NONE);
        gtk_stack_set_visible_child(GTK_STACK(stack),pages.at(index));
        gtk_widget_grab_focus(target);
    }

    void show(bool install = false, bool resume = false) {
        pending = resume;
        window("Te damos la bienvenida a FuyiOS", 710, 550);
        style(win, "welcome");
        auto header = add(body, box(false, 8));
        gtk_widget_set_size_request(header, -1, 36);
        reserve_controls(header);
        auto logo = gdk_pixbuf_new_from_file_at_scale((base+"originales/fuyios.svg").c_str(), 28, 28, true, nullptr);
        if (logo) {
            add(header, gtk_image_new_from_pixbuf(logo));
            g_object_unref(logo);
        }
        add(header, label("FuyiOS", true));
        badge = add(header,label(""));
        style(badge,"live-tag");
        gtk_widget_set_valign(badge,GTK_ALIGN_CENTER);
        add(header, box(), true);
        auto help = add(header, button("Primeros pasos", [] { start("fuyi-bienvenida --ayuda"); }));
        style(help, "browse");
        gtk_widget_set_tooltip_text(help, "Abrir la ayuda de FuyiOS (F1)");
        heading = add(body,label(""));
        style(heading,"welcome-title");
        hint = add(body,label(""));
        stack = add(body, gtk_stack_new(), true);
        // El alto mínimo del saludo no debe empujar los botones fuera de pantalla.
        gtk_stack_set_vhomogeneous(GTK_STACK(stack),false);
        gtk_stack_set_transition_duration(GTK_STACK(stack), 190);
        intro = box(true, 12, 12);

        gtk_stack_add_named(GTK_STACK(stack), intro, "inicio");

        auto hero = add(intro, gtk_drawing_area_new(), true);
        gtk_widget_set_size_request(hero, -1, 98);
        atk_object_set_name(gtk_widget_get_accessible(hero), "Hola");
        auto provider = gtk_css_provider_new();
        string path = base+"vistas/inicio/FitzRoy.jpg";
        if (!g_file_test(path.c_str(), G_FILE_TEST_IS_REGULAR)) path = base+"vistas/FitzRoy-apps.jpg";
        string url = take(g_filename_to_uri(path.c_str(), nullptr, nullptr));
        string css = "* {border-radius:18px; background:linear-gradient(rgba(9,37,76,.18),rgba(5,23,53,.61)),url(\"" + url + "\") center 18% / cover,#123059;}";
        gtk_css_provider_load_from_data(provider,css.c_str(),-1,nullptr);
        gtk_style_context_add_provider(gtk_widget_get_style_context(hero),GTK_STYLE_PROVIDER(provider),700);
        g_object_unref(provider);
        g_signal_connect(hero, "draw", G_CALLBACK(+[](W w,cairo_t *cr,gpointer data)->gboolean {
            double width = gtk_widget_get_allocated_width(w);
            double height = gtk_widget_get_allocated_height(w);
            gtk_render_background(gtk_widget_get_style_context(w), cr, 0, 0, width, height);
            double scale = min({1.45, width/310., height/140.});
            cairo_translate(cr, width/2-129*scale, height/2-52*scale);
            cairo_scale(cr, scale, scale);
            firma(cr, static_cast<Welcome *>(data)->progress);
            return true;
        }), this);
        on(hero, "map", [this, hero] {
            if (startTime || !fuyi_animate(hero)) return;
            startTime = g_get_monotonic_time();
            progress = 0;
            gtk_widget_add_tick_callback(hero, [](W w,GdkFrameClock *clock,gpointer data)->gboolean {
                auto &self = *static_cast<Welcome *>(data);
                double t = clamp((gdk_frame_clock_get_frame_time(clock)-self.startTime)/1150000., 0., 1.);
                self.progress = fuyi_animate(w) ? t*t*(3-2*t) : 1;
                gtk_widget_queue_draw(w);
                return self.progress < 1;
            }, this, nullptr);
        });
        auto title = add(intro, label(installedSystem() ? "Tu escritorio, a tu manera" : "Te damos la bienvenida a FuyiOS"));
        style(title, "welcome-title");
        auto info = add(intro, label(installedSystem() ? "Elegí tus aplicaciones o usá Super + Espacio para buscarlas." :
            "Probá el escritorio sin instalar nada. Esta sesión se borra al apagar."));
        gtk_label_set_justify(GTK_LABEL(info), GTK_JUSTIFY_CENTER);
        for (auto item : {title, info}) gtk_label_set_xalign(GTK_LABEL(item), .5);
        auto actions = add(intro, box(false, 10));
        gtk_widget_set_halign(actions, GTK_ALIGN_CENTER);
        gtk_box_set_homogeneous(GTK_BOX(actions),true);
        customize = add(actions, button("Elegir aplicaciones", [this] { system=false; page(1); }),true);
        desktop = add(actions, button(installedSystem() ? "Ir al escritorio" : "Probar FuyiOS", [this] { pending=false; gtk_window_close(GTK_WINDOW(win)); }),true);
        style(desktop,"suggested-action");
        if (!installedSystem()) {
            auto advanced = add(intro,box(false,6));
            gtk_widget_set_halign(advanced,GTK_ALIGN_CENTER);
            setup = add(advanced,button("Instalar FuyiOS", [this] { system=true; page(1); }));
            gtk_button_set_relief(GTK_BUTTON(setup),GTK_RELIEF_NONE);
            style(setup,"installer");
            const char *warning = "Experimental · Solo en una máquina virtual con un disco vacío.";
            style(add(advanced,label(warning)),"category");
            atk_object_set_description(gtk_widget_get_accessible(setup),warning);
        }

        for (auto &line : split(readfile(base+"elecciones.tsv"))) {
            auto a = split(line,'\t');
            if (a.size()==7) catalog[a[0]].push_back({a[1],a[2],a[3],a[5]});
        }
        Strings saved;
        if (resume) saved = split(readfile("/etc/fuyios/"+to_string(getuid())));
        auto form = box(true,9,4);
        auto apps = scroll(form);
        for (size_t i=0; i<roles.size(); ++i) {
            auto &role = roles[i];
            auto row = add(form,box(false,12));
            style(row,"preference");
            auto image = add(row,gtk_image_new());
            auto name = add(row,label(role.title,true));
            gtk_widget_set_size_request(name,110,-1);
            auto picker = role.picker = add(row,gtk_combo_box_text_new(),true);
            gtk_widget_set_valign(picker,GTK_ALIGN_CENTER);
            atk_object_set_name(gtk_widget_get_accessible(picker),role.title.c_str());
            auto current = installedSystem() && !resume ? g_app_info_get_default_for_type(role.mime.c_str(),false) : nullptr;
            int index = 0;
            auto &list = catalog[role.id];
            for (size_t j=0; j<list.size(); ++j) {
                auto &item = list[j];
                gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(picker),item.key.c_str(),(item.title+"   ·   "+item.origin()).c_str());
                if ((i<saved.size() && item.key==saved[i]) ||
                    (current && !g_strcmp0(g_app_info_get_id(current),item.desktop.c_str()))) index=j;
            }
            g_clear_object(&current);
            on(picker,"changed",[this,picker,image] {
                auto key = gtk_combo_box_get_active_id(GTK_COMBO_BOX(picker));
                if (key) icon(image,key);
                if (step==1) explain();
            });
            if (!list.empty()) gtk_combo_box_set_active(GTK_COMBO_BOX(picker),index);
        }
        note = add(form,label(""));
        style(note,"download-note");
        auto grid = gtk_grid_new();
        gtk_grid_set_column_homogeneous(GTK_GRID(grid),true);
        gtk_grid_set_row_spacing(GTK_GRID(grid),8);
        gtk_grid_set_column_spacing(GTK_GRID(grid),8);
        map<string, pair<string,string>> details;
        for (auto &line : split(readfile(base+"catalogo.tsv"))) {
            auto a = split(line,'\t');
            if (a.size()>=4) details[a[0]]={a[2],a[3]};
        }
        for (auto &app : catalog["extra"]) {
            auto tile = gtk_check_button_new();
            style(tile,"option");
            auto row = box(false,10);
            gtk_container_add(GTK_CONTAINER(tile),row);
            icon(add(row,gtk_image_new()),app.key);
            auto titles = add(row,box(true,0),true);
            add(titles,label(app.title,true));
            atk_object_set_name(gtk_widget_get_accessible(tile),app.title.c_str());
            auto detail = details.find(app.key);
            if (detail != details.end()) {
                auto &[category,description] = detail->second;
                style(add(titles,label(category)),"category");
                gtk_widget_set_tooltip_text(tile,description.c_str());
                atk_object_set_description(gtk_widget_get_accessible(tile),description.c_str());
            }
            if (find(saved.begin(),saved.end(),app.key)!=saved.end())
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(tile),true);
            int i = options.size();
            gtk_grid_attach(GTK_GRID(grid),tile,i%2,i/2,1,1);
            options.emplace_back(app.key,tile);
            on(tile,"toggled",[this] { if (step==2) countOptions(); });
        }
        if (options.empty()) gtk_grid_attach(GTK_GRID(grid),label("No hay sugerencias disponibles."),0,0,2,1);
        review = box(true,8,6);
        pages = {intro,apps,scroll(grid),scroll(review)};
        for (size_t i=1; i<pages.size(); ++i)
            gtk_stack_add_named(GTK_STACK(stack),pages[i],to_string(i).c_str());
        footer = add(body,box(false,10));
        add(footer,button("Volver",[this] { page(step-1); }));
        included = add(footer,button("Usar solo las incluidas",[this] { useIncluded(); }));
        add(footer,box(),true);
        count = add(footer,label(""));
        style(count,"category");
        atk_object_set_role(gtk_widget_get_accessible(count),ATK_ROLE_STATUSBAR);
        spinner = add(footer,gtk_spinner_new());
        gtk_widget_set_no_show_all(spinner,true);
        forward = add(footer,button("Continuar",[this] {
            if (step==3) apply(); else page(step+1);
        }));
        style(forward,"suggested-action");
        gtk_widget_set_can_default(forward,true);
        gtk_widget_show_all(body);
        for (auto item : {badge,footer,heading,hint,included,count}) gtk_widget_set_no_show_all(item,true);
        // Volver a la fila recorrida aunque no se haya modificado su valor.
        g_signal_connect(win,"set-focus",G_CALLBACK(+[](GtkWindow *,W focus,gpointer p) {
            if (!focus) return;
            auto self = static_cast<Welcome *>(p);
            for (auto &role : self->roles)
                if (focus==role.picker || gtk_widget_is_ancestor(focus,role.picker))
                    self->lastPicker=role.picker;
            for (auto &item : self->options)
                if (focus==item.second) self->lastOption=item.second;
        }),this);
        system = install && !installedSystem();
        page(resume ? 3 : system ? 1 : 0);
        if (resume && step==3) text(status,"Hay aplicaciones pendientes. Conectate a internet para reintentar o volvé para cambiar la selección.");
        g_signal_connect_after(win,"key-press-event",G_CALLBACK(+[](W w,GdkEventKey *e,gpointer p)->gboolean {
            auto self = static_cast<Welcome *>(p);
            if (e->keyval == GDK_KEY_F1 && !(e->state & gtk_accelerator_get_default_mod_mask())) {
                start("fuyi-bienvenida --ayuda");
                return true;
            }
            if (busy) return false;
            if (self->step && (e->state & GDK_MOD1_MASK) && e->keyval==GDK_KEY_Right &&
                self->step<3 && gtk_widget_get_sensitive(self->forward)) {
                self->page(self->step+1);
                return true;
            }
            if (e->keyval!=GDK_KEY_Escape &&
                !(self->step && (e->state & GDK_MOD1_MASK) && e->keyval==GDK_KEY_Left)) return false;
            if (self->step) self->page(self->step-1);
            else gtk_window_close(GTK_WINDOW(w));
            return true;
        }),this);
    }
};
}
