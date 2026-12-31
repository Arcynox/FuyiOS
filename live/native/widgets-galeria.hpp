// La galería y las tarjetas son procesos distintos. Cada acción se aplica al
// último archivo del usuario, sin mantener una copia editable del escritorio.
struct Category {
    string name, icon;
    set<string> keys;
};
const vector<Category> categories = {
    {"Todos", "view-grid-symbolic", {}},
    {"En el escritorio", "user-desktop-symbolic", {}},
    {"Fecha y hora", "alarm-symbolic", {"month", "dial", "world", "timer", "clock", "weather"}},
    {"Organización", "x-office-calendar-symbolic", {"agenda", "note", "contacts", "subscriptions"}},
    {"Fotos y música", "applications-multimedia-symbolic", {"photo", "gif", "music"}},
    {"Herramientas", "applications-utilities-symbolic", {"stats", "search", "calc", "convert"}},
    {"Internet", "web-browser-symbolic", {"google", "web", "stock", "translate", "flight", "dict"}},
    {"Juegos", "applications-games-symbolic", {"tiles", "mines"}},
};
struct Gallery {
    struct Item {
        W cell, preview, action, area;
        W popover = nullptr;
    };
    map<string, Item> items;
    vector<W> navigation;
    W search, stack, heading, grid, viewport, empty, installed, undo, hint;
    W modern, classicBtn, follow, mode, compact, left, location, photoPick;
    int category = 0;
    bool updating = false;
    string previous, written;
    static constexpr int settings = -1;
    struct Gesture {
        Card *card = nullptr;
        W ghost = nullptr;
        double x, y, fx, fy;
        GdkRectangle monitor, rect;
        Layout neighbors;
    } gesture{};

    void feedback(string message = "") {
        text(hint, message.empty() ? category == settings ? "Los cambios se guardan automáticamente."
                                                       : "Usá + o arrastrá un widget al escritorio."
                                   : message);
        gtk_widget_set_visible(undo, !previous.empty());
    }
    void filter(bool resetScroll) {
        auto terms = searchTerms(value(search));
        int count = 0, visible = 0;
        for (auto &c : cards) {
            count += flag(c.key);
            bool match = category >= 0 &&
                         (category == 0 || (category == 1 && flag(c.key)) ||
                          categories[category].keys.count(c.key)) &&
                         containsTerms(norm(c.name), terms);
            gtk_widget_set_visible(items.at(c.key).cell, match);
            visible += match;
        }
        text(installed, to_string(count));
        if (category == settings)
            return;
        text(empty, category == 1 && !count ? "Todavía no hay widgets en el escritorio.\nElegí uno en Todos."
                                            : "No encontramos ese widget.\nProbá con otro nombre.");
        gtk_stack_set_visible_child_name(GTK_STACK(stack), visible ? "cards" : "empty");
        if (resetScroll)
            gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(viewport)), 0);
    }
    void navigate(int index, bool clearSearch = true) {
        category = index;
        updating = true;
        for (int i = 0; i < int(navigation.size()); ++i)
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(navigation[i]),
                                         index == (i == int(categories.size()) ? settings : i));
        if (clearSearch)
            gtk_entry_set_text(GTK_ENTRY(search), "");
        updating = false;
        text(heading, index == settings ? "Ajustes" : index == 0 ? "Widgets" : categories[index].name);
        if (index == settings)
            gtk_stack_set_visible_child_name(GTK_STACK(stack), "settings");
        filter(true);
        feedback();
    }
    static void badge(W button) {
        auto state = gtk_widget_get_state_flags(button);
        bool selected = gtk_style_context_has_class(gtk_widget_get_style_context(button), "installed");
        auto name = !selected ? "list-add-symbolic"
                    : state & (GTK_STATE_FLAG_PRELIGHT | GTK_STATE_FLAG_FOCUSED) ? "list-remove-symbolic"
                                                                                : "object-select-symbolic";
        gtk_image_set_from_icon_name(GTK_IMAGE(gtk_button_get_image(GTK_BUTTON(button))), name, GTK_ICON_SIZE_MENU);
    }
    void sync() {
        updating = true;
        for (auto &c : cards) {
            auto &i = items.at(c.key);
            bool enabled = flag(c.key);
            auto ctx = gtk_widget_get_style_context(i.action);
            if (enabled)
                gtk_style_context_add_class(ctx, "installed");
            else
                gtk_style_context_remove_class(ctx, "installed");
            badge(i.action);
            string name = (enabled ? "Quitar " : "Agregar ") + c.name;
            atk_object_set_name(gtk_widget_get_accessible(i.action), name.c_str());
            gtk_widget_set_tooltip_text(i.action, name.c_str());
            name = (enabled ? "Ajustar " : "Agregar ") + c.name;
            atk_object_set_name(gtk_widget_get_accessible(i.preview), name.c_str());
            atk_object_set_description(gtk_widget_get_accessible(i.preview), ayuda(c).c_str());
            gtk_widget_queue_draw(i.area);
        }
        for (auto [control, state] : vector<pair<W, bool>>{{modern, !classic()}, {classicBtn, classic()},
                 {compact, flag("small")}, {left, flag("left")}, {follow, flag("follow")}, {mode, flag("dark")}})
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(control), state);
        gtk_widget_set_sensitive(mode, !flag("follow"));
        gtk_combo_box_set_active(GTK_COMBO_BOX(location), distance(cities.begin(), cities.find(city)));
        string image = pref("image");
        gtk_button_set_label(GTK_BUTTON(photoPick), image.empty() ? "Elegir imagen…" : fs::path(image).filename().c_str());
        gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(photoPick))), PANGO_ELLIPSIZE_MIDDLE);
        gtk_widget_set_tooltip_text(photoPick, image.empty() ? "Elegir una imagen local" : image.c_str());
        updating = false;
        filter(false);
    }
    void refresh() {
        load();
        gif.cargar(pref("gif-file"), false);
        sync();
    }
    void change(string message, function<void(J)> edit) {
        J next = obj(path);
        string before = json_object_to_json_string(next);
        edit(next);
        bool ok = save(next, path);
        if (ok) {
            previous = before;
            written = json_object_to_json_string(next);
        }
        json_object_put(next);
        refresh();
        feedback(ok ? message : "No se pudo guardar. Revisá los permisos.");
    }
    void revert() {
        if (previous.empty())
            return;
        J current = obj(path);
        bool same = written == json_object_to_json_string(current);
        json_object_put(current);
        J old = json_tokener_parse(previous.c_str());
        bool ok = same && old && save(old, path);
        json_object_put(old);
        if (ok || !same)
            previous.clear();
        refresh();
        feedback(ok ? "Cambio deshecho." : same ? "No se pudo deshacer. Revisá los permisos."
                                                  : "El escritorio cambió. Conservamos tus cambios.");
    }
    void toggle(Card &c) {
        bool add = !flag(c.key);
        change((add ? "Agregaste " : "Quitaste ") + c.name + ".", [&](J j) {
            put(j, c.key, json_object_new_boolean(add));
        });
    }
    void options(Card &c) {
        // El botón conserva su popover hasta que se destruya la galería.
        // GTK todavía lo usa durante la animación de cierre.
        auto &item = items.at(c.key);
        if (!item.popover) {
            item.popover = gtk_popover_new(item.preview);
            style(item.popover, "fuyi");
        }
        auto pop = item.popover;
        clear(pop);
        // En 800 × 600 el panel no cabe entre el borde de una tarjeta ancha
        // y el borde de la ventana. Anclarlo al centro deja lugar a ambos lados.
        GdkRectangle anchor{gtk_widget_get_allocated_width(item.preview)/2,
                            gtk_widget_get_allocated_height(item.preview)/2, 1, 1};
        gtk_popover_set_pointing_to(GTK_POPOVER(pop), &anchor);
        auto col = box(true, 9, 14);
        gtk_container_add(GTK_CONTAINER(pop), col);
        style(add(col, label(c.name, true)), "heading");
        auto info = add(col, label(pista(c)));
        gtk_label_set_max_width_chars(GTK_LABEL(info), 32);
        style(info, "caption");
        auto sample = add(col, gtk_drawing_area_new());
        gtk_widget_set_size_request(sample, 280, 142);
        g_signal_connect(sample, "draw", G_CALLBACK(+[](W area, cairo_t *cr, gpointer ptr) -> gboolean {
            auto &card = *static_cast<Card *>(ptr);
            auto &sizes = sizesFor(card.key);
            auto current = size_name(card.key);
            double zoom = current == sizes[0].second ? .64 : current == sizes[1].second ? .82 : 1.;
            drawPreview(area, cr, card, zoom);
            return true;
        }), &c);
        auto row = add(col, box(false, 2));
        style(row, "segmented");
        gtk_box_set_homogeneous(GTK_BOX(row), true);
        W first = nullptr;
        for (auto &[name, size] : sizesFor(c.key)) {
            W b = add(row, gtk_radio_button_new_with_label_from_widget(first ? GTK_RADIO_BUTTON(first) : nullptr,
                                                                       name.c_str()), true);
            if (!first)
                first = b;
            gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(b), false);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b), size_name(c.key) == size);
            on(b, "toggled", [this, &c, b, sample, size] {
                if (!active(b) || size_name(c.key) == size)
                    return;
                change("Tamaño de " + c.name + " actualizado.", [&](J j) {
                    option(j, "sizes", c.key, json_object_new_string(size.c_str()));
                });
                gtk_widget_queue_draw(sample);
            });
        }
        auto action = add(col, button(flag(c.key) ? "Quitar del escritorio" : "Agregar al escritorio",
                                     [this, &c, pop] {
            gtk_popover_popdown(GTK_POPOVER(pop));
            toggle(c);
        }));
        style(action, flag(c.key) ? "modal-secondary" : "modal-primary");
        gtk_widget_show_all(pop);
        gtk_popover_popup(GTK_POPOVER(pop));
    }

    void begin(Card &c, GdkEventButton *e) {
        auto area = items.at(c.key).area;
        int x, y, ox, oy;
        gtk_widget_translate_coordinates(area, win, 0, 0, &x, &y);
        gdk_window_get_origin(gtk_widget_get_window(win), &ox, &oy);
        int w = gtk_widget_get_allocated_width(area), h = gtk_widget_get_allocated_height(area);
        double s = previewScale(c, w, h);
        gesture.card = &c;
        gesture.x = e->x_root;
        gesture.y = e->y_root;
        gesture.fx = clamp(.5 + (e->x_root - ox - x - w/2.) / (s*c.w), 0., 1.);
        gesture.fy = clamp(.5 + (e->y_root - oy - y - h/2.) / (s*c.h), 0., 1.);
    }
    void move(double x, double y) {
        auto &g = gesture;
        if (!g.card)
            return;
        auto &c = *g.card;
        if (!g.ghost) {
            if (!gtk_drag_check_threshold(win, g.x, g.y, x, y))
                return;
            auto display = gtk_widget_get_display(win);
            auto monitor = gdk_display_get_primary_monitor(display);
            if (!monitor)
                monitor = gdk_display_get_monitor(display, 0);
            if (!monitor)
                return;
            gdk_monitor_get_geometry(monitor, &g.monitor);
            auto current = json_object_get(get(prefs, c.key));
            put(prefs, c.key, json_object_new_boolean(true));
            g.neighbors = layout(g.monitor.width, g.monitor.height);
            if (current)
                put(prefs, c.key, current);
            else
                json_object_object_del(prefs, c.key.c_str());
            g.rect = g.neighbors.at(c.key);
            g.neighbors.erase(c.key);
            g.ghost = gtk_window_new(GTK_WINDOW_POPUP);
            gtk_window_set_accept_focus(GTK_WINDOW(g.ghost), false);
            gtk_window_set_default_size(GTK_WINDOW(g.ghost), g.rect.width, g.rect.height);
            if (auto visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(win)))
                gtk_widget_set_visual(g.ghost, visual);
            gtk_widget_set_app_paintable(g.ghost, true);
            g_signal_connect(g.ghost, "draw", G_CALLBACK(+[](W w, cairo_t *cr, gpointer ptr) -> gboolean {
                auto &card = *static_cast<Card *>(ptr);
                cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
                cairo_paint(cr);
                cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
                cairo_scale(cr, double(gtk_widget_get_allocated_width(w))/card.w,
                            double(gtk_widget_get_allocated_height(w))/card.h);
                paint(cr, card, false, true);
                rrect(cr, 2, 2, card.w-4, card.h-4, 21);
                cairo_set_source_rgb(cr, .1, .5, 1);
                cairo_set_line_width(cr, 3);
                cairo_stroke(cr);
                return true;
            }), &c);
            gtk_widget_realize(g.ghost);
            gdk_window_set_pass_through(gtk_widget_get_window(g.ghost), true);
            fuyi_stop_fade(win);
            gtk_widget_set_opacity(win, .08);
            gtk_widget_set_opacity(g.ghost, .94);
        }
        auto target = g.rect;
        target.x = round(x - g.monitor.x - g.fx * target.width);
        target.y = round(y - g.monitor.y - g.fy * target.height);
        if (nearby(target, g.neighbors, g.monitor.width, g.monitor.height))
            g.rect = target;
        gtk_window_move(GTK_WINDOW(g.ghost), g.monitor.x + g.rect.x, g.monitor.y + g.rect.y);
        gtk_widget_show(g.ghost);
    }
    void cancel() {
        if (gesture.ghost) {
            gtk_widget_destroy(gesture.ghost);
            gtk_widget_set_opacity(win, 1);
        }
        gesture = {};
    }
    void release() {
        if (!gesture.card)
            return;
        auto &c = *gesture.card;
        auto rect = gesture.rect, monitor = gesture.monitor;
        bool moved = gesture.ghost;
        cancel();
        if (moved)
            change((flag(c.key) ? "Moviste " : "Agregaste ") + c.name + ".", [&](J j) {
                put(j, c.key, json_object_new_boolean(true));
                position(j, c.key, rect, monitor);
            });
        else if (flag(c.key))
            options(c);
        else
            toggle(c);
    }
    static constexpr int previewHeight = 136;
    static double previewScale(Card &c, int w, int h) {
        return min({(w-12.) / c.w, (h-12.) / c.h, 1.06});
    }
    static void drawPreview(W w, cairo_t *cr, Card &card, double zoom = 1.) {
        int width = gtk_widget_get_allocated_width(w), height = gtk_widget_get_allocated_height(w);
        double s = zoom * previewScale(card, width, height);
        cairo_translate(cr, (width - s*card.w)/2, (height - s*card.h)/2);
        cairo_scale(cr, s, s);
        soft_shadow(cr, 1, 1, card.w-2, card.h-2, 22, .48, 6, 3);
        paint(cr, card, false, true);
    }
    void buildItem(Card &c) {
        auto overlay = gtk_overlay_new();
        auto b = gtk_button_new();
        style(b, "widget-card");
        gtk_container_add(GTK_CONTAINER(overlay), b);
        auto col = box(true, 5);
        gtk_container_add(GTK_CONTAINER(b), col);
        auto area = add(col, gtk_drawing_area_new());
        gtk_widget_set_size_request(area, 196, previewHeight);
        g_signal_connect(area, "draw", G_CALLBACK(+[](W w, cairo_t *cr, gpointer ptr) -> gboolean {
            drawPreview(w, cr, *static_cast<Card *>(ptr));
            return true;
        }), &c);
        auto title = add(col, gtk_label_new(c.name.c_str()));
        style(title, "widget-name");
        gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
        auto action = gtk_button_new_from_icon_name("list-add-symbolic", GTK_ICON_SIZE_MENU);
        style(action, "widget-action");
        gtk_overlay_add_overlay(GTK_OVERLAY(overlay), action);
        // El botón se apoya sobre la esquina de la imagen incluso en vistas
        // cuadradas y verticales que no llenan todo el ancho de su celda.
        g_signal_connect(overlay, "get-child-position",
                         G_CALLBACK(+[](W w, W child, GdkRectangle *a, gpointer p) -> gboolean {
            auto &card = *static_cast<Card *>(p);
            GtkRequisition size;
            gtk_widget_get_preferred_size(child, &size, nullptr);
            int width = gtk_widget_get_allocated_width(w);
            double scale = previewScale(card, width - 16, previewHeight);
            a->width = size.width;
            a->height = size.height;
            a->x = int((width + card.w*scale - a->width)/2) - 3;
            a->y = 10 + int((previewHeight - card.h*scale - a->height)/2);
            return true;
        }), &c);
        g_signal_connect(action, "state-flags-changed", G_CALLBACK(+[](W w, GtkStateFlags, gpointer) {
            badge(w);
        }), nullptr);
        gtk_container_add(GTK_CONTAINER(grid), overlay);
        gtk_widget_set_can_focus(gtk_widget_get_parent(overlay), false);
        items[c.key] = {gtk_widget_get_parent(overlay), b, action, area};
        on(action, "clicked", [this, &c] { toggle(c); });
        on(b, "clicked", [this, &c] { flag(c.key) ? options(c) : toggle(c); });
        g_signal_connect(b, "popup-menu", G_CALLBACK(+[](W w, gpointer p) -> gboolean {
            static_cast<Gallery *>(p)->options(*static_cast<Card *>(g_object_get_data(G_OBJECT(w), "card")));
            return true;
        }), this);
        g_object_set_data(G_OBJECT(b), "card", &c);
        gtk_widget_add_events(b, GDK_BUTTON1_MOTION_MASK | GDK_BUTTON_RELEASE_MASK);
        g_signal_connect(b, "button-press-event", G_CALLBACK(+[](W w, GdkEventButton *e, gpointer p) -> gboolean {
            auto &g = *static_cast<Gallery *>(p);
            auto &c = *static_cast<Card *>(g_object_get_data(G_OBJECT(w), "card"));
            if (e->type != GDK_BUTTON_PRESS)
                return true;
            gtk_widget_grab_focus(w);
            if (e->button == 3)
                g.options(c);
            else if (e->button == 1)
                g.begin(c, e);
            return true;
        }), this);
        g_signal_connect(b, "motion-notify-event", G_CALLBACK(+[](W, GdkEventMotion *e, gpointer p) -> gboolean {
            static_cast<Gallery *>(p)->move(e->x_root, e->y_root);
            return true;
        }), this);
        g_signal_connect(b, "button-release-event", G_CALLBACK(+[](W, GdkEventButton *e, gpointer p) -> gboolean {
            if (e->button == 1)
                static_cast<Gallery *>(p)->release();
            return true;
        }), this);
        g_signal_connect(b, "grab-broken-event", G_CALLBACK(+[](W, GdkEventGrabBroken *, gpointer p) -> gboolean {
            static_cast<Gallery *>(p)->cancel();
            return false;
        }), this);
    }

    void buildSettings() {
        auto opts = box(true, 12, 16);
        gtk_stack_add_named(GTK_STACK(stack), scroll(opts), "settings");
        auto group = [&](string title) {
            auto card = add(opts, box(true, 7));
            style(card, "settings-card");
            style(add(card, label(title)), "settings-title");
            return card;
        };
        auto appearance = group("Apariencia");
        auto toggleSetting = [&](W row, string name, string key) {
            auto b = add(row, check(name), true);
            on(b, "toggled", [this, key, b] {
                if (!updating)
                    change("Apariencia actualizada.", [=](J j) {
                        put(j, key, json_object_new_boolean(active(b)));
                    });
            });
            return b;
        };
        auto row = add(appearance, box(false, 10));
        follow = toggleSetting(row, "Usar tema del sistema", "follow");
        mode = toggleSetting(row, "Oscuros", "dark");
        row = add(appearance, box(false, 10));
        compact = toggleSetting(row, "Compactos", "small");
        left = toggleSetting(row, "Invertir lados", "left");
        auto content = group("Contenido");
        row = add(content, box(false, 10));
        for (string key : {"note", "agenda"}) {
            auto edit = button(key == "note" ? "Editar nota…" : "Editar agenda…", [this, key] {
                auto before = pref(key == "note" ? "text" : "events");
                click(key, .5, .5);
                if (before != pref(key == "note" ? "text" : "events") && !flag(key))
                    change("Widget agregado.", [&](J j) { put(j, key, json_object_new_boolean(true)); });
                else
                    refresh();
            });
            add(row, edit, true);
        }
        style(add(content, label("Imagen de Foto, Hora con foto y Mosaico")), "field-label");
        photoPick = add(content, button("Elegir imagen…", [this] {
            auto file = elegir_archivo("Elegir foto", "Para Foto, Hora con foto y Mosaico.", "Usar foto",
                                      [](W chooser) {
                auto filter = gtk_file_filter_new();
                gtk_file_filter_set_name(filter, "Imágenes");
                gtk_file_filter_add_pixbuf_formats(filter);
                gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(chooser), filter);
            });
            if (file.empty())
                return;
            auto image = gdk_pixbuf_new_from_file_at_scale(file.c_str(), 480, 480, true, nullptr);
            if (!image) {
                feedback("No se pudo abrir la imagen. Probá con otra foto.");
                return;
            }
            g_object_unref(image);
            change("Imagen actualizada.", [&](J j) {
                put(j, "image", json_object_new_string(file.c_str()));
                if (!flag("photo") && !flag("clock") && !flag("tiles"))
                    put(j, "photo", json_object_new_boolean(true));
            });
        }));
        style(add(content, label("Ciudad del clima · Datos de Open-Meteo")), "field-label");
        Strings names;
        for (auto &item : cities)
            names.push_back(item.first);
        location = add(content, combo(names));
        on(location, "changed", [this] {
            if (!updating)
                change("Ciudad actualizada.", [&](J j) {
                    put(j, "city", json_object_new_string(selected(location).c_str()));
                    put(j, "weather", json_object_new_boolean(true));
                });
        });
        auto reset = group("Distribución");
        row = add(reset, box(false, 10));
        for (string key : {"positions", "sizes"})
            add(row, button(key == "positions" ? "Restablecer posiciones" : "Restablecer tamaños", [this, key] {
                change(key == "positions" ? "Posiciones restablecidas." : "Tamaños restablecidos.",
                       [=](J j) { put(j, key, json_object_new_object()); });
            }), true);
    }
    void build(string section, string target) {
        window("Editar widgets", 996, 678, true);
        gtk_style_context_remove_class(gtk_widget_get_style_context(win), "store");
        style(win, "gallery");
        setup_glass(win);
        gtk_widget_set_no_show_all(status, true);
        gtk_widget_hide(status);
        gtk_box_set_spacing(GTK_BOX(gtk_widget_get_parent(body)), 0);
        auto row = add(body, box(false, 0), true);
        auto sidebar = add(row, box(true, 10));
        style(sidebar, "widget-sidebar");
        gtk_widget_set_size_request(sidebar, 193, -1);
        search = add(sidebar, entry("Buscar widgets", true));
        gtk_entry_set_width_chars(GTK_ENTRY(search), 12);
        style(search, "widget-search");
        auto nav = box(true, 3);
        auto navScroll = add(sidebar, scroll(nav), true);
        gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(navScroll), 140);
        auto link = [&](W group, string name, string icon, int index) {
            auto b = add(group, gtk_toggle_button_new());
            style(b, "widget-link");
            auto line = box(false, 9);
            gtk_container_add(GTK_CONTAINER(b), line);
            add(line, gtk_image_new_from_icon_name(icon.c_str(), GTK_ICON_SIZE_MENU));
            auto title = add(line, gtk_label_new(name.c_str()), true);
            gtk_label_set_xalign(GTK_LABEL(title), 0.);
            if (index == 1)
                installed = add(line, gtk_label_new(""));
            atk_object_set_name(gtk_widget_get_accessible(b), name.c_str());
            navigation.push_back(b);
            on(b, "clicked", [this, index] {
                if (!updating)
                    navigate(index);
            });
        };
        for (int i = 0; i < int(categories.size()); ++i) {
            if (i == 2)
                style(add(nav, label("Categorías")), "groupname");
            link(nav, categories[i].name, categories[i].icon, i);
        }
        link(sidebar, "Ajustes", "preferences-system-symbolic", settings);

        auto main = add(row, box(true, 0), true);
        style(main, "widget-main");
        auto header = add(main, box(false, 8));
        style(header, "widget-header");
        heading = add(header, gtk_label_new("Widgets"), true);
        gtk_label_set_xalign(GTK_LABEL(heading), 0);
        gtk_label_set_ellipsize(GTK_LABEL(heading), PANGO_ELLIPSIZE_END);
        style(heading, "widget-title");
        auto segment = add(header, box(false, 0));
        style(segment, "segmented");
        for (string id : {"modern", "classic"}) {
            auto name = id == "modern" ? "Moderno" : "Clásico";
            auto b = add(segment, gtk_toggle_button_new_with_label(name));
            (id == "modern" ? modern : classicBtn) = b;
            gtk_widget_set_tooltip_text(b, id == "modern" ? "Vidrio suave en todos los widgets"
                                                          : "Materiales y relieve en todos los widgets");
            on(b, "clicked", [this, id, name] {
                if (updating)
                    return;
                if (profile() == id)
                    sync();
                else
                    change(string("Estilo ") + name + " aplicado.", [&](J j) {
                        put(j, "profile", json_object_new_string(id.c_str()));
                    });
            });
        }
        stack = add(main, gtk_stack_new(), true);
        gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
        gtk_stack_set_transition_duration(GTK_STACK(stack), 140);
        grid = gtk_flow_box_new();
        style(grid, "widget-grid");
        gtk_widget_set_valign(grid, GTK_ALIGN_START);
        gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(grid), GTK_SELECTION_NONE);
        gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(grid), 1);
        gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(grid), 5);
        gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(grid), true);
        gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(grid), 6);
        gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(grid), 4);
        for (auto &c : cards)
            buildItem(c);
        viewport = scroll(grid);
        gtk_stack_add_named(GTK_STACK(stack), viewport, "cards");
        empty = gtk_label_new("");
        gtk_label_set_justify(GTK_LABEL(empty), GTK_JUSTIFY_CENTER);
        style(empty, "empty-state");
        gtk_stack_add_named(GTK_STACK(stack), empty, "empty");
        buildSettings();
        auto footer = add(main, box(false, 8));
        style(footer, "widget-footer");
        hint = add(footer, gtk_label_new(""), true);
        gtk_label_set_xalign(GTK_LABEL(hint), 0);
        gtk_label_set_ellipsize(GTK_LABEL(hint), PANGO_ELLIPSIZE_END);
        style(hint, "caption");
        undo = add(footer, button("Deshacer", [this] { revert(); }));
        style(undo, "browse");
        gtk_widget_set_tooltip_text(undo, "Deshacer el último cambio (Ctrl + Z)");
        auto done = add(footer, button("Listo", [] { gtk_window_close(GTK_WINDOW(win)); }));
        style(done, "modal-primary");

        on(search, "changed", [this] {
            if (updating)
                return;
            if (!value(search).empty())
                navigate(0, false);
            else
                filter(true);
        });
        on(search, "activate", [this] {
            for (auto &c : cards) {
                auto b = items.at(c.key).preview;
                if (gtk_widget_is_visible(b)) {
                    gtk_widget_grab_focus(b);
                    break;
                }
            }
        });
        g_signal_connect(win, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, gpointer p) -> gboolean {
            auto &g = *static_cast<Gallery *>(p);
            if (e->keyval == GDK_KEY_Escape) {
                for (auto &[key, item] : g.items)
                    if (item.popover && gtk_widget_get_visible(item.popover)) {
                        gtk_popover_popdown(GTK_POPOVER(item.popover));
                        return true;
                    }
                if (g.gesture.card)
                    g.cancel();
                else if (!value(g.search).empty())
                    gtk_entry_set_text(GTK_ENTRY(g.search), "");
                else if (g.category != 0)
                    g.navigate(0);
                else
                    gtk_window_close(GTK_WINDOW(win));
                return true;
            }
            if ((e->state & GDK_CONTROL_MASK) && e->keyval == GDK_KEY_f) {
                g.navigate(0, false);
                gtk_widget_grab_focus(g.search);
                gtk_editable_select_region(GTK_EDITABLE(g.search), 0, -1);
                return true;
            }
            if ((e->state & GDK_CONTROL_MASK) && e->keyval == GDK_KEY_z && !gtk_widget_has_focus(g.search)) {
                g.revert();
                return true;
            }
            return false;
        }), this);
        gtk_widget_show_all(win);
        sync();
        navigate(section == "settings" ? settings : 0);
        gtk_widget_grab_focus(section != "settings" ? navigation.front() :
                              target == "weather" ? location :
                              target == "photo" || target == "clock" ? photoPick : follow);
        g_object_set_data(G_OBJECT(win), "gallery", this);
        g_signal_connect_object(gtk_settings_get_default(), "notify::gtk-theme-name",
                                G_CALLBACK(+[](GObject *, GParamSpec *, W w) {
            static_cast<Gallery *>(g_object_get_data(G_OBJECT(w), "gallery"))->refresh();
        }), win, GConnectFlags(0));
        on(win, "destroy", [this] { cancel(); });
    }
};
void editor(string section, string target) {
    Gallery gallery;
    gallery.build(section, target);
    if (!smoke && section == "settings" && (target == "note" || target == "agenda")) {
        click(target, .5, .5);
        gallery.refresh();
    }
    auto dir = g_file_new_for_path(conf.c_str());
    auto monitor = g_file_monitor_directory(dir, G_FILE_MONITOR_WATCH_MOVES, nullptr, nullptr);
    g_object_unref(dir);
    if (monitor)
        g_signal_connect(monitor, "changed", G_CALLBACK(+[](GFileMonitor *, GFile *file, GFile *other,
                                                             GFileMonitorEvent, gpointer p) {
            auto &g = *static_cast<Gallery *>(p);
            auto name = take(g_file_get_basename(other ? other : file));
            if (name != "widgets.json" && name != "paisaje")
                return;
            auto next = obj(path);
            if (name == "paisaje" || !json_object_equal(next, prefs)) {
                g.cancel();
                g.refresh();
                g.previous.clear();
                g.feedback();
            }
            json_object_put(next);
        }), &gallery);
    if (smoke)
        g_timeout_add(200, [](gpointer) -> gboolean {
            gtk_window_close(GTK_WINDOW(win));
            return G_SOURCE_REMOVE;
        }, nullptr);
    gtk_main();
    g_clear_object(&monitor);
    gallery.cancel();
}
