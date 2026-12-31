// Prueba de la tienda GTK real, sin instalar paquetes ni iniciar otras aplicaciones.
#define main fuyi_main
#include "../live/native/apps.cpp"
#undef main
#include <cassert>
#include <sys/stat.h>

void widgets(Strings) { abort(); }

static W findButton(W root, const string &name) {
    if (GTK_IS_BUTTON(root) && g_strcmp0(name.c_str(), atk_object_get_name(gtk_widget_get_accessible(root))) == 0)
        return root;
    if (!GTK_IS_CONTAINER(root))
        return nullptr;
    auto children = gtk_container_get_children(GTK_CONTAINER(root));
    W result = nullptr;
    for (auto item = children; item && !result; item = item->next)
        result = findButton(GTK_WIDGET(item->data), name);
    g_list_free(children);
    return result;
}

static bool hasColor(W widget, double r, double g, double b, bool background) {
    auto ctx = gtk_widget_get_style_context(widget);
    auto state = gtk_style_context_get_state(ctx);
    GdkRGBA color{};
    if (background)
        gtk_style_context_get_background_color(ctx, state, &color);
    else
        gtk_style_context_get_color(ctx, state, &color);
    return fabs(color.red - r) < 0.01 && fabs(color.green - g) < 0.01 &&
           fabs(color.blue - b) < 0.01 && color.alpha > 0.99;
}

static W findLabel(W root) {
    if (GTK_IS_LABEL(root))
        return root;
    if (!GTK_IS_CONTAINER(root))
        return nullptr;
    auto children = gtk_container_get_children(GTK_CONTAINER(root));
    W result = nullptr;
    for (auto item = children; item && !result; item = item->next)
        result = findLabel(GTK_WIDGET(item->data));
    g_list_free(children);
    return result;
}

static void checkSelection(W current) {
    auto child = findLabel(gtk_bin_get_child(GTK_BIN(current)));
    assert(active(current) && child);
    // Una hoja de estilo del usuario puede imponer transiciones por encima
    // del tema. Evaluar el color final sin depender de la demora de dpkg.
    const auto end = g_get_monotonic_time() + 2 * G_TIME_SPAN_SECOND;
    auto contrast = [&] {
        return hasColor(current, 9 / 255., 105 / 255., 237 / 255., true) &&
               hasColor(child, 1, 1, 1, false);
    };
    while (!contrast() && g_get_monotonic_time() < end) {
        if (!g_main_context_iteration(nullptr, FALSE)) g_usleep(1000);
    }
    assert(contrast());
}

static bool hasLabel(W root, const string &name) {
    if (GTK_IS_LABEL(root) && g_strcmp0(name.c_str(), gtk_label_get_text(GTK_LABEL(root))) == 0)
        return true;
    if (!GTK_IS_CONTAINER(root))
        return false;
    auto children = gtk_container_get_children(GTK_CONTAINER(root));
    bool result = false;
    for (auto item = children; item && !result; item = item->next)
        result = hasLabel(GTK_WIDGET(item->data), name);
    g_list_free(children);
    return result;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    install_css();
    smoke = true;
    base = g_getenv("FUYI_DATA");
    conf = string(g_get_user_config_dir()) + "/fuyi/";
    Store shop;
    shop.show();
    // La apertura directa llega antes de que GTK muestre la ventana.
    assert(shop.productPage("google-chrome"));
    gtk_widget_show_all(win);
    assert(shop.browsingDetail && hasLabel(shop.detail,"Google Chrome"));
    assert(!gtk_widget_get_sensitive(shop.detailAction) && hasLabel(shop.detailAction,"Consultando…"));
    assert(!strcmp(gtk_stack_get_visible_child_name(GTK_STACK(shop.stack)), "detail"));
    assert(gtk_window_get_focus(GTK_WINDOW(win))==shop.backButton);
    shop.back();
    assert(value(shop.search)=="Google Chrome" && !shop.browsingDetail);
    assert(gtk_window_get_focus(GTK_WINDOW(win))==shop.detailOrigin);
    assert(shop.matches.size() >= 2 && shop.matches.front() == shop.detailOrigin);
    assert(shop.firstResult == shop.detailOrigin);
    auto firstRows = gtk_container_get_children(GTK_CONTAINER(shop.catalogList));
    assert(firstRows && hasLabel(GTK_WIDGET(firstRows->data), "Google Chrome"));
    g_list_free(firstRows);
    assert(!shop.productPage("app-inexistente-1234") && !shop.browsingDetail);
    gtk_entry_set_text(GTK_ENTRY(shop.search),"");
    shop.navigate("Descubrir");
    gtk_widget_grab_focus(shop.search);
    assert(gtk_widget_get_sensitive(shop.catalogList));
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == shop.search);
    while (shop.checking)
        g_main_context_iteration(nullptr, TRUE);
    assert(gtk_widget_get_visible(shop.showcase) && !gtk_widget_get_visible(shop.directory));
    auto selectedNav = shop.nav.at("Descubrir");
    assert(active(selectedNav) && gtk_widget_get_can_focus(selectedNav));
    checkSelection(selectedNav);
    auto otherNav = shop.nav.at("Categorías");
    assert(!active(otherNav));
    assert(!hasColor(otherNav, 9 / 255., 105 / 255., 237 / 255., true));
    // También comprobar la selección al navegar desde una ficha.
    for (auto name : {"Categorías", "Todas", "Descubrir"}) {
        shop.navigate(name);
        checkSelection(shop.nav.at(name));
    }
    bool creative = false;
    for (auto &section : shop.sections)
        if (section.first == "Creatividad")
            for (auto &name : section.second)
                creative = creative || name == "ArtCraft";
    assert(creative);
    assert(hasLabel(shop.showcase, "ArtCraft"));
    assert(findButton(shop.showcase, "Ver ficha de PhotoCraft"));
    Strings artcraft;
    Strings custom;
    for (auto &product : shop.products) {
        if (product.fields[2] == "ArtCraft")
            artcraft.push_back(product.fields[0]);
        if (product.fields[0] == "photocraft")
            custom = product.fields;
    }
    assert(artcraft.size() == 16);
    assert(custom.size() == 13 && custom[10] == "flatpak" &&
           custom[11] == "ai.storyteller.photocraft" &&
           custom[12] == "https://getartcraft.com/apps/photocraft/photocraft-oci.flatpakref");
    assert(store_detail::flatpakSource(custom) == "ArtCraft");
    assert(store_detail::permitida("https://dl.flathub.org/media/test.png"));
    assert(!store_detail::permitida("https://dl.flathub.org.example.org/test.png"));
    assert(!store_detail::permitida("file:///tmp/test.png"));
    assert(store_detail::captureSource("captura.png") == "Captura local");
    Strings recipeProduct;
    for (auto &product : shop.products)
        if (product.fields[0] == "btop")
            recipeProduct = product.fields;
    assert(recipeProduct.size() == 13 && recipeProduct[10] == "receta" &&
           recipeProduct[4] == "fuyi-receta abrir btop" && recipeProduct[11] == "-" &&
           recipeProduct[12] == "-");
    assert(store_detail::recipeHost("btop") == "github.com");
    auto btopSource = store_detail::recipeSource("btop");
    assert(btopSource.find("Código fuente") != string::npos &&
           btopSource.find("github.com") != string::npos && btopSource.find("a1099d0") != string::npos);
    assert(shop.spinner != nullptr);
    assert(!shop.recipeInstalled(recipeProduct));
    string recipeState = string(g_get_user_data_dir()) + "/fuyi/recetas/btop";
    assert(g_mkdir_with_parents((recipeState + "/prefijo/bin").c_str(), 0700) == 0);
    assert(g_file_set_contents((recipeState + "/prefijo/bin/btop").c_str(), "#!/bin/sh\n", -1, nullptr));
    assert(chmod((recipeState + "/prefijo/bin/btop").c_str(), 0755) == 0);
    assert(g_file_set_contents((recipeState + "/estado").c_str(),
                               "a1099d075fa914452366b28c67ff171e21a1f02e\n", -1, nullptr));
    assert(shop.recipeInstalled(recipeProduct));
    assert(g_file_set_contents((recipeState + "/estado").c_str(),
                               "0000000000000000000000000000000000000000\n", -1, nullptr));
    assert(!shop.recipeInstalled(recipeProduct));
    auto click = [](W item) {
        assert(item && gtk_widget_is_visible(item));
        gtk_button_clicked(GTK_BUTTON(item));
    };
    assert(shop.pageCount() > 1 && active(shop.dots.front()));
    click(shop.dots.at(1));
    assert(shop.page == 1 && active(shop.dots[1]) && !active(shop.dots[0]));
    click(shop.dots.at(1));
    assert(shop.page == 1 && active(shop.dots[1]));
    click(shop.dots.front());
    // La vista de instaladas solo ofrece abrir aplicaciones del catálogo.
    auto inventory = shop.installed;
    shop.installed = {"vlc"};
    shop.syncActions();
    shop.navigate("Instaladas");
    assert(shop.matches.size() == 1 && hasLabel(shop.firstResult, "VLC"));
    assert(gtk_widget_get_visible(shop.refresh));
    gtk_entry_set_text(GTK_ENTRY(shop.search), "  google   CHROME  ");
    assert(shop.matches.empty() && gtk_widget_is_visible(shop.searchAll));
    click(shop.searchAll);
    assert(shop.category == "Todas" && hasLabel(shop.firstResult, "Google Chrome"));
    g_signal_emit_by_name(shop.search, "activate");
    assert(shop.browsingDetail && hasLabel(shop.detail, "Google Chrome"));
    assert(hasLabel(shop.detail, "Flathub   ·   com.google.Chrome"));
    shop.back();
    shop.installed = inventory;
    shop.syncActions();
    shop.navigate("Predeterminadas");
    assert(!shop.preferenceLinks.empty());
    click(shop.preferenceLinks.back());
    assert(shop.category == "Documentos" && gtk_widget_get_visible(shop.categoryBack));
    click(shop.categoryBack);
    assert(shop.category == "Predeterminadas" &&
           gtk_window_get_focus(GTK_WINDOW(win)) == shop.preferenceLinks.back());
    shop.navigate("Descubrir");
    auto more = findButton(shop.showcase, "Ver todo   ›");
    click(more);
    assert(shop.category == "Todas" && gtk_window_get_focus(GTK_WINDOW(win)) == shop.categoryBack);
    click(shop.categoryBack);
    assert(shop.category == "Descubrir" && gtk_window_get_focus(GTK_WINDOW(win)) == more);
    click(findButton(shop.showcase, "Ver todas   ›"));
    assert(shop.category == "Categorías" && gtk_widget_get_visible(shop.directory));
    map<string, size_t> counts;
    for (auto &product : shop.products)
        counts[product.fields[2]]++;
    assert(!counts.empty());
    for (auto &[name, count] : counts) {
        auto tile = findButton(shop.directory, name + ", " + to_string(count) + (count == 1 ? " app" : " apps"));
        click(tile);
        assert(shop.category == name && active(shop.nav.at(name)));
        for (auto &product : shop.products)
            assert(bool(gtk_widget_get_visible(product.row)) == (product.fields[2] == name));
        click(shop.categoryBack);
        assert(shop.category == "Categorías");
    }
    click(shop.categoryBack);
    assert(shop.category == "Descubrir" && !gtk_widget_get_visible(shop.categoryBack));
    size_t photo = 0;
    while (photo < shop.products.size() && shop.products[photo].fields[0] != "photocraft")
        ++photo;
    assert(photo < shop.products.size());
    for (auto query : {"  CAPAS  artcraft  ", "ai.storyteller.photocraft flatpak", "mascaras PhotoCraft"}) {
        gtk_entry_set_text(GTK_ENTRY(shop.search), query);
        assert(gtk_widget_get_visible(shop.products[photo].row));
    }
    gtk_widget_grab_focus(shop.search);
    g_signal_emit_by_name(shop.search, "activate");
    assert(shop.browsingDetail && shop.detailSource == shop.products[photo].action);
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == shop.backButton);
    click(shop.backButton);
    assert(!shop.browsingDetail && value(shop.search) == "mascaras PhotoCraft");
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == shop.products[photo].link);
    gtk_entry_set_text(GTK_ENTRY(shop.search), "flathub photocraft");
    assert(!gtk_widget_get_visible(shop.products[photo].row));
    assert(gtk_widget_is_visible(shop.empty));
    g_signal_emit_by_name(shop.search, "activate");
    assert(!shop.browsingDetail);
    click(shop.clearSearch);
    assert(value(shop.search).empty() && !gtk_widget_get_visible(shop.empty));
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == shop.search);
    gtk_entry_set_text(GTK_ENTRY(shop.search), "   ");
    assert(gtk_widget_get_visible(shop.showcase));
    gtk_entry_set_text(GTK_ENTRY(shop.search), "");
    auto featured = findButton(shop.showcase, "Ver ficha de PhotoCraft");
    click(featured);
    assert(shop.browsingDetail && hasLabel(shop.detail, "ArtCraft   ·   ai.storyteller.photocraft"));
    click(shop.backButton);
    assert(shop.category == "Descubrir" && !shop.browsingDetail && gtk_widget_get_visible(shop.showcase));
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == featured);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(shop.nav.at("Categorías")), true);
    gtk_entry_set_text(GTK_ENTRY(shop.search), "inexistente");
    assert(!gtk_widget_get_visible(shop.directory) && gtk_widget_get_visible(shop.catalogList));
    gtk_entry_set_text(GTK_ENTRY(shop.search), "");
    assert(gtk_widget_get_visible(shop.directory));
    auto app = gtk_application_new(nullptr, GApplicationFlags(0));
    assert(g_application_register(G_APPLICATION(app), nullptr, nullptr));
    lanzador::Launcher launcher;
    launcher.show(app);
    launcher.resize(850, 540);
    assert(launcher.columns == 5 && launcher.rows == 2);
    if (launcher.matches.size() > 10) {
        auto firstButton=launcher.tiles.front();
        GdkEventScroll gesture{};
        gesture.direction=GDK_SCROLL_SMOOTH;
        gesture.time=1000;
        gesture.delta_y=.25;
        launcher.scrollPage(&gesture);
        gesture.time+=15;
        launcher.scrollPage(&gesture);
        assert(launcher.page==0);
        gesture.time+=15;
        launcher.scrollPage(&gesture);
        assert(launcher.page==1 && launcher.tiles.front()==firstButton);
        assert(launcher.slots.front().item==launcher.matches[10]);
        gesture.delta_y=1;
        gesture.time+=15;
        launcher.scrollPage(&gesture);
        assert(launcher.page==1);
        gesture.delta_y=-1;
        launcher.scrollPage(&gesture);
        assert(launcher.page==0 && launcher.slots.front().item==launcher.matches.front());
        gesture.is_stop=true;
        launcher.scrollPage(&gesture);
        assert(!launcher.turned && !launcher.scrollDelta);
        gesture.is_stop=false;
        gesture.delta_y=.5;
        launcher.scrollPage(&gesture);
        gesture.time+=200;
        launcher.scrollPage(&gesture);
        assert(launcher.page==0 && launcher.scrollDelta==.5);
        if (launcher.indicators.size()>1) {
            click(launcher.indicators[1]);
            assert(launcher.page==1);
            click(launcher.indicators[0]);
        }
        gtk_widget_grab_focus(launcher.tiles.back());
        launcher.render(-1);
        assert(gtk_window_get_focus(GTK_WINDOW(launcher.root))==launcher.tiles.back());
        GdkEventKey focus{};
        focus.keyval=GDK_KEY_l;
        focus.state=GDK_CONTROL_MASK;
        assert(launcher.key(&focus) && gtk_window_get_focus(GTK_WINDOW(launcher.root))==launcher.search);
        gtk_widget_grab_focus(launcher.tiles.back());
        GdkEventKey e{};
        e.keyval = GDK_KEY_Right;
        assert(launcher.key(&e) && launcher.page == 1);
        assert(gtk_window_get_focus(GTK_WINDOW(launcher.root)) == launcher.tiles.front());
        e.keyval = GDK_KEY_Left;
        assert(launcher.key(&e) && launcher.page == 0);
        assert(gtk_window_get_focus(GTK_WINDOW(launcher.root)) == launcher.tiles.back());
    }
    launcher.resize(2560, 1440);
    assert(launcher.columns == 8 && launcher.rows == 5);
    assert(!launcher.icons.empty());
    auto first = *launcher.icons.begin();
    gtk_entry_set_text(GTK_ENTRY(launcher.search), "sin-resultados-987654321");
    assert(launcher.tiles.empty());
    GdkEventKey escape{};
    escape.keyval = GDK_KEY_Escape;
    assert(launcher.key(&escape) && !launcher.closing && value(launcher.search).empty());
    assert(launcher.matches.size() == launcher.items.size());
    assert(launcher.icons.at(first.first) == first.second);
    g_object_set(gtk_widget_get_settings(launcher.root), "gtk-enable-animations", FALSE, nullptr);
    launcher.transition(true);
    assert(launcher.closing && !gtk_application_get_windows(app));
    buscar::Search spot;
    spot.show(app);
    gtk_entry_set_text(GTK_ENTRY(spot.query), "____ninguna_app_01234");
    assert(spot.hits.empty() && spot.rows.empty());
    assert(gtk_widget_get_visible(spot.empty) && !gtk_widget_get_visible(spot.viewport));
    assert(gtk_widget_get_visible(spot.retry));
    click(spot.retry);
    assert(value(spot.query).empty() && gtk_window_get_focus(GTK_WINDOW(spot.root))==spot.query);
    for (auto [phrase,id] : map<string,string>{{"cambiar el fondo de pantalla","fondos"},
             {"¿Cómo hago para bajar el volumen?","audio"},{"conectarme al wifi","red"},
             {"cambiar el navegador predeterminado","predeterminadas"}}) {
        gtk_entry_set_text(GTK_ENTRY(spot.query),phrase.c_str());
        assert(!spot.hits.empty() && spot.hits.front()->setting==id);
    }
    auto firstRow=spot.rows.front();
    gtk_entry_set_text(GTK_ENTRY(spot.query),"instalar chrome");
    assert(!spot.hits.empty() && spot.hits.front()->product=="google-chrome");
    assert(spot.rows.front()==firstRow && hasLabel(spot.keys,"Ver ficha"));
    gtk_entry_set_text(GTK_ENTRY(spot.query),"descargar  Google  Chrome");
    assert(!spot.hits.empty() && spot.hits.front()->product=="google-chrome");
    gtk_entry_set_text(GTK_ENTRY(spot.query),"papelera");
    assert(!spot.hits.empty() && spot.hits.front()->uri=="trash:///");
    assert(spot.rows.front()==firstRow && hasLabel(spot.keys,"Abrir"));
    gtk_entry_set_text(GTK_ENTRY(spot.query), "ajustes");
    assert(int(spot.hits.size()) > spot.visible);
    assert(!gtk_widget_get_visible(spot.empty) && gtk_widget_get_visible(spot.viewport));
    spot.choose(spot.visible + 1);
    assert(gtk_style_context_has_class(gtk_widget_get_style_context(spot.rows[spot.selection]), "chosen"));
    assert(!gtk_style_context_has_class(gtk_widget_get_style_context(spot.rows.front()), "chosen"));
    gtk_entry_set_text(GTK_ENTRY(spot.query), "PANTALLAS");
    assert(spot.selection == 0 && !spot.hits.empty() && spot.hits.front()->panel == "Pantallas");
    auto same = spot.rows.front();
    gtk_entry_set_text(GTK_ENTRY(spot.query), "pantallas ");
    assert(spot.rows.front() == same);
    gtk_entry_set_text(GTK_ENTRY(spot.query), "Ajustes · Pantallas");
    assert(!spot.hits.empty() && spot.hits.front()->panel == "Pantallas");
    gtk_entry_set_text(GTK_ENTRY(spot.query), "tema");
    auto appearance = find_if(spot.hits.begin(),spot.hits.end(),[](auto item){return item->panel=="Apariencia";});
    // El grupo «Sistema» contiene la subcadena «tema» en todos los equipos.
    auto partial = find_if(spot.hits.begin(),spot.hits.end(),[](auto item){return item->panel=="Accesibilidad";});
    assert(appearance != spot.hits.end() && partial != spot.hits.end() && appearance < partial);
    assert(!spot.catalog.items.empty());
    gtk_entry_set_text(GTK_ENTRY(spot.query), spot.catalog.items.front().name.c_str());
    assert(!spot.hits.empty() && spot.hits.front() == &spot.catalog.items.front());
    spot.choose(100);
    assert(spot.selection == int(spot.rows.size()) - 1);
    gtk_widget_destroy(spot.root);
    {
        inicio::Menu menu;
        menu.show(app);
        assert(gtk_window_get_focus(GTK_WINDOW(menu.root))==menu.query);
        gtk_entry_set_text(GTK_ENTRY(menu.query),"brujula prueba");
        assert(menu.results.size()==1);
        assert(hasLabel(menu.root,"Orientación y mapas"));
        auto star=findButton(menu.root,"Agregar a favoritas · Brújula de prueba");
        assert(star);
        gtk_button_clicked(GTK_BUTTON(star));
        assert(menu.favorites.count("prueba-inicio.desktop"));
        gtk_entry_set_text(GTK_ENTRY(menu.query),"xyzzy-sin-resultados-077");
        assert(menu.results.empty());
        gtk_button_clicked(GTK_BUTTON(menu.selectors[1]));
        assert(menu.section==1 && !menu.results.empty());
        assert(!findButton(menu.root,"Ajustes") && !hasLabel(menu.root,"Color"));
        assert(findButton(menu.root,"Carpeta personal") && findButton(menu.root,"Opciones de sesión"));
        auto first=menu.results.front();
        gtk_entry_set_text(GTK_ENTRY(menu.query),"xyzzy-sin-resultados-077");
        gtk_entry_set_text(GTK_ENTRY(menu.query),"");
        assert(menu.results.front()==first);
        gtk_widget_destroy(menu.root);
    }
    {
        inicio::Menu menu;
        menu.show(app);
        auto star=findButton(menu.root,"Quitar de favoritas · Brújula de prueba");
        assert(star);
        gtk_button_clicked(GTK_BUTTON(star));
        assert(!menu.favorites.count("prueba-inicio.desktop"));
        gtk_widget_destroy(menu.root);
    }
    g_object_unref(app);
    gtk_widget_destroy(win);
    bienvenida::Welcome welcome;
    welcome.show();
    gtk_widget_show_all(win);
    assert(gtk_stack_get_visible_child(GTK_STACK(welcome.stack)) == welcome.intro);
    assert(welcome.progress == 1);
    assert(gtk_window_get_focus(GTK_WINDOW(win)) == welcome.desktop);
    assert(gtk_style_context_has_class(gtk_widget_get_style_context(welcome.desktop),"suggested-action"));
    assert(!gtk_style_context_has_class(gtk_widget_get_style_context(welcome.setup),"suggested-action"));
    gtk_button_clicked(GTK_BUTTON(welcome.customize));
    assert(welcome.step==1 && !welcome.system);
    welcome.page(0);
    assert(gtk_window_get_focus(GTK_WINDOW(win))==welcome.customize);
    gtk_button_clicked(GTK_BUTTON(welcome.setup));
    assert(welcome.system && welcome.step==1 && welcome.plan().size()==5);
    assert(welcome.plan()[0].key=="firefox-esr" && welcome.plan()[1].key=="fuyi-musica");
    assert(gtk_combo_box_set_active_id(GTK_COMBO_BOX(welcome.roles[0].picker),"google-chrome"));
    gtk_widget_grab_focus(welcome.roles[2].picker);
    assert(gtk_combo_box_set_active_id(GTK_COMBO_BOX(welcome.roles[2].picker),"vlc"));
    gtk_button_clicked(GTK_BUTTON(welcome.forward));
    assert(welcome.step==2 && welcome.options.size()==10);
    auto option = welcome.options.front().second;
    assert(gtk_window_get_focus(GTK_WINDOW(win))==option);
    assert(hasLabel(option,"Documentos"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(option),true);
    assert(hasLabel(welcome.count,"1 seleccionada"));
    gtk_widget_grab_focus(welcome.options[1].second);
    gtk_button_clicked(GTK_BUTTON(welcome.forward));
    assert(welcome.step==3 && welcome.plan().size()==6 && welcome.plan()[2].key=="vlc");
    assert(hasLabel(welcome.review,"Google Chrome") && hasLabel(welcome.review,"Flathub"));
    welcome.apply();
    assert(!busy && hasLabel(status,"Vista previa. Para aplicar la selección, iniciá FuyiOS."));
    welcome.page(2);
    assert(active(option) && gtk_window_get_focus(GTK_WINDOW(win))==welcome.options[1].second);
    welcome.page(1);
    assert(welcome.lastPicker==welcome.roles[2].picker);
    assert(welcome.plan()[0].key=="google-chrome");
    welcome.page(0);
    assert(gtk_window_get_focus(GTK_WINDOW(win))==welcome.setup);
    // Una app para audio y video se descarga una sola vez.
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(welcome.roles[0].picker),"firefox-esr");
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(welcome.roles[1].picker),"vlc");
    welcome.page(3);
    assert(hasLabel(welcome.review,"2 apps adicionales. Para descargar las que falten necesitás internet."));
    welcome.finish(67);
    assert(gtk_widget_get_sensitive(body) && gtk_widget_get_visible(welcome.footer));
    assert(gtk_widget_get_visible(welcome.included));
    gtk_button_clicked(GTK_BUTTON(welcome.included));
    auto offline = welcome.plan();
    assert(offline.size()==5 && all_of(offline.begin(),offline.end(),[](auto &item){return item.source=="base";}));
    assert(!active(option) && !gtk_widget_get_visible(welcome.included));
    assert(welcome.step==3 && !busy);
    welcome.finish(12);
    assert(!gtk_widget_get_visible(welcome.footer) && hasLabel(welcome.review,"FuyiOS quedó instalado"));
    assert(!gtk_window_get_default_widget(GTK_WINDOW(win)));
    gtk_widget_destroy(win);
    bienvenida::Welcome retry;
    retry.show(false,true);
    gtk_widget_show_all(win);
    assert(retry.pending && retry.step==3);
    for (int code : {12, 13, 126, 1}) {
        retry.finish(code);
        assert(retry.pending && retry.step==3);
    }
    retry.finish(0);
    assert(!retry.pending);
    gtk_widget_destroy(win);
    bienvenida::Welcome incomplete;
    incomplete.show();
    gtk_widget_show_all(win);
    gtk_combo_box_set_active(GTK_COMBO_BOX(incomplete.roles[0].picker),-1);
    incomplete.page(3);
    assert(!gtk_widget_get_sensitive(incomplete.forward) && !gtk_widget_get_visible(incomplete.footer));
    auto backHome = findButton(incomplete.review,"Volver al inicio");
    assert(backHome && gtk_window_get_focus(GTK_WINDOW(win))==backHome);
    gtk_button_clicked(GTK_BUTTON(backHome));
    assert(gtk_stack_get_visible_child(GTK_STACK(incomplete.stack)) == incomplete.intro);
    assert(gtk_widget_get_visible(incomplete.badge));
    gtk_widget_destroy(win);
    for (bool installed : {false, true}) {
        ayuda::mostrar(installed);
        gtk_widget_show_all(win);
        auto start = findButton(body, "Inicio");
        assert(start && active(start) && gtk_window_get_focus(GTK_WINDOW(win)) == start);
        assert(hasLabel(body, "¿Qué es la tecla Super?"));
        auto arrow = [](guint key) {
            auto focused = gtk_window_get_focus(GTK_WINDOW(win));
            GdkEventKey event{};
            event.type = GDK_KEY_PRESS;
            event.keyval = key;
            gboolean handled = FALSE;
            g_signal_emit_by_name(focused, "key-press-event", &event, &handled);
            assert(handled);
        };
        arrow(GDK_KEY_Down);
        assert(active(findButton(body, "Aplicaciones")) && findButton(body, "Abrir Apps Lib"));
        arrow(GDK_KEY_Down);
        assert(active(findButton(body, "Archivos")));
        assert(hasLabel(body, "¿Cómo guardo una copia?"));
        assert(hasLabel(body, "Esta sesión es temporal. Guardá tus archivos en otro dispositivo antes de apagar.") == !installed);
        arrow(GDK_KEY_Up);
        assert(findButton(body, "Abrir Apps Lib"));
        click(start);
        assert(findButton(body, "Abrir Buscar"));
        gtk_widget_destroy(win);
    }
    cout << "Inicio, búsqueda, favoritas y accesos a carpetas OK\n";
    cout << "Categorías y navegación de Apps Lib OK\n";
}
