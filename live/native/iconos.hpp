#pragma once
#include "lanzador.hpp"
#include <glib/gstdio.h>

namespace iconos {
using Imagen = shared_ptr<GdkPixbuf>;
inline Imagen imagen(GdkPixbuf *p) {
    return p ? Imagen(p, g_object_unref) : Imagen{};
}

struct Ficha {
    string id, nombre, claves, recurso;
    lanzador::Item *app = nullptr;
    string ruta() const { return take(fuyi_icon_path(id.c_str())); }
    string anterior() const { return ruta() + ".anterior"; }
    bool cambiado() const { return g_file_test(ruta().c_str(), G_FILE_TEST_IS_REGULAR); }
    Imagen original(int lado) const {
        auto p = app ? lanzador::Launcher::original(*app, lado) : fuyi_icon_themed(recurso.c_str(), lado);
        if (!p && !app) p = gdk_pixbuf_new_from_file_at_scale(recurso.c_str(), lado, lado, true, nullptr);
        if (!p)
            p = gtk_icon_theme_load_icon(gtk_icon_theme_get_default(), "application-x-executable",
                                         lado, GTK_ICON_LOOKUP_FORCE_SIZE, nullptr);
        return imagen(p);
    }
    Imagen actual(int lado) const {
        auto p = imagen(fuyi_icon_custom(id.c_str(), lado));
        return p ? p : original(lado);
    }
};

// Guardar una copia cuadrada en PNG conserva la transparencia y evita deformar el arte.
inline Imagen importar(const string &archivo, string &detalle) {
    int ancho = 0, alto = 0;
    error_code error;
    detalle = "Elegí una imagen de hasta 16 MB y 8192 × 8192 px.";
    if (!fs::is_regular_file(archivo, error) || fs::file_size(archivo, error) > 16 * 1024 * 1024)
        return {};
    auto formato = gdk_pixbuf_get_file_info(archivo.c_str(), &ancho, &alto);
    if (!formato || ancho < 1 || alto < 1 || ancho > 8192 || alto > 8192)
        return {};
    auto nombre = take(gdk_pixbuf_format_get_name(formato));
    int lado = min(1024, max(ancho, alto));
    if (nombre == "svg")
        lado = 1024;
    auto fuente = imagen(gdk_pixbuf_new_from_file_at_scale(archivo.c_str(), lado, lado, true, nullptr));
    if (!fuente)
        return {};
    auto orientada = imagen(gdk_pixbuf_apply_embedded_orientation(fuente.get()));
    auto copia = imagen(gdk_pixbuf_new(GDK_COLORSPACE_RGB, true, 8, lado, lado));
    if (!orientada || !copia)
        return {};
    gdk_pixbuf_fill(copia.get(), 0);
    int w = gdk_pixbuf_get_width(orientada.get()), h = gdk_pixbuf_get_height(orientada.get());
    gdk_pixbuf_copy_area(orientada.get(), 0, 0, w, h, copia.get(), (lado-w)/2, (lado-h)/2);
    detalle = take(g_ascii_strup(nombre.c_str(), -1)) + "  ·  " + to_string(ancho) + " × " +
              to_string(alto) + " px";
    return copia;
}

inline bool aplicar(const Ficha &f, Imagen nueva) {
    auto ruta = f.ruta();
    if (ruta.empty() || g_mkdir_with_parents(fs::path(ruta).parent_path().c_str(), 0700))
        return false;
    if (f.cambiado()) {
        auto datos = readfile(ruta);
        if (datos.empty() || !g_file_set_contents(f.anterior().c_str(), datos.data(), datos.size(), nullptr))
            return false;
    }
    if (!nueva)
        return g_unlink(ruta.c_str()) == 0;
    gchar *datos = nullptr;
    gsize n = 0;
    if (!gdk_pixbuf_save_to_buffer(nueva.get(), &datos, &n, "png", nullptr, nullptr))
        return false;
    bool ok = g_file_set_contents(ruta.c_str(), datos, n, nullptr);
    g_free(datos);
    return ok;
}

inline void mostrar(W destino, const Imagen &pix, int lado) {
    if (!pix) {
        gtk_image_set_from_icon_name(GTK_IMAGE(destino), "image-missing", GTK_ICON_SIZE_DIALOG);
        return;
    }
    int w = gdk_pixbuf_get_width(pix.get()), h = gdk_pixbuf_get_height(pix.get());
    double escala = double(lado) / max(w, h);
    auto vista = imagen(gdk_pixbuf_scale_simple(pix.get(), max(1, int(round(w*escala))),
                                                max(1, int(round(h*escala))), GDK_INTERP_BILINEAR));
    gtk_image_set_from_pixbuf(GTK_IMAGE(destino), vista.get());
}

inline W centrado(W caja, string titulo) {
    auto l = add(caja, label(titulo));
    gtk_label_set_xalign(GTK_LABEL(l), .5);
    gtk_label_set_line_wrap(GTK_LABEL(l), false);
    gtk_label_set_ellipsize(GTK_LABEL(l), PANGO_ELLIPSIZE_END);
    return l;
}

inline bool editar(const Ficha &f) {
    auto d = dialog(f.nombre, "Aplicar", "Compará los íconos antes de guardar.");
    gtk_window_set_default_size(GTK_WINDOW(d), 470, 440);
    auto contenido = modal_body(d);
    auto panel = add(contenido, box(false, 14, 16));
    style(panel, "comparacion");
    gtk_box_set_homogeneous(GTK_BOX(panel), true);
    auto columna = [&](string nombre) {
        auto col = add(panel, box(true, 10), true);
        auto img = add(col, gtk_image_new());
        gtk_widget_set_size_request(img, 144, 144);
        centrado(col, nombre);
        return img;
    };
    auto antes = columna("Actual"), despues = columna("Nuevo");
    auto actual = f.actual(144);
    mostrar(antes, actual, 144);
    mostrar(despues, actual, 144);
    auto detalle = centrado(contenido, "Elegí una imagen para ver el cambio.");
    auto id = centrado(contenido, f.id);
    style(id, "dim-label");
    gtk_widget_set_tooltip_text(id, f.id.c_str());
    gtk_label_set_selectable(GTK_LABEL(id), true);
    auto fila = add(contenido, box(false, 8));
    Imagen propuesta;
    bool restaurar = false;
    auto seleccionar = [&](Imagen candidata, string descripcion, bool original) {
        propuesta = candidata;
        restaurar = original;
        mostrar(despues, propuesta ? propuesta : actual, 144);
        text(detalle, descripcion);
        modal_sensitive(d, original || bool(propuesta));
    };
    modal_sensitive(d, false);
    add(fila, button("Elegir imagen…", [&] {
        auto selector = gtk_file_chooser_native_new("Elegí el nuevo ícono", GTK_WINDOW(d),
            GTK_FILE_CHOOSER_ACTION_OPEN, "Elegir", "Cancelar");
        auto filtro = gtk_file_filter_new();
        gtk_file_filter_set_name(filtro, "Imágenes compatibles");
        gtk_file_filter_add_pixbuf_formats(filtro);
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(selector), filtro);
        if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(selector)) == GTK_RESPONSE_ACCEPT) {
            auto archivo = take(gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(selector)));
            string info;
            auto pix = importar(archivo, info);
            seleccionar(pix, info, false);
        }
        g_object_unref(selector);
    }), true);
    if (g_file_test(f.anterior().c_str(), G_FILE_TEST_IS_REGULAR))
        add(fila, button("Anterior", [&] {
            string info;
            auto pix = importar(f.anterior(), info);
            seleccionar(pix, pix ? "Último ícono personalizado" : info, false);
        }));
    auto recuperar = add(fila, button("Restaurar original", [&] {
        seleccionar(f.original(144), "Se volverá a usar el ícono del sistema.", true);
    }));
    gtk_widget_set_sensitive(recuperar, f.cambiado());
    bool guardado = false;
    while (accept(d)) {
        if (!restaurar && !propuesta)
            continue;
        if (aplicar(f, restaurar ? Imagen{} : propuesta)) {
            guardado = true;
            break;
        }
        text(detalle, "No se pudo guardar. Revisá los permisos de tu carpeta.");
    }
    gtk_widget_destroy(d);
    return guardado;
}

struct Galeria {
    lanzador::Launcher catalogo;
    vector<Ficha> fichas;
    W buscar, filtro, grilla, contador, vacio;
    int lado = 80;
    struct Celda { W boton, img, marca; };
    vector<Celda> celdas;

    struct Estilo { string tema; W boton, muestra; };
    vector<Estilo> estilos;
    W selector;
    bool sincronizando = false;

    string fondo() const {
        auto nombre = trim(readfile(conf + "paisaje"));
        if (nombre.empty() || nombre.find('/') != string::npos ||
            !fs::is_regular_file(base + "vistas/" + nombre + ".jpg")) nombre = "FitzRoy";
        return "FuyiOS-Fondo-" + nombre;
    }

    void refrescar() {
        for (size_t n = 0; n < celdas.size(); ++n) {
            auto img = celdas[n].img;
            gtk_widget_set_size_request(img, lado + 20, lado + 12);
            mostrar(img, fichas[n].actual(lado), lado);
        }
    }

    void muestra(Estilo &estilo) {
        auto tema = gtk_icon_theme_new();
        gtk_icon_theme_set_custom_theme(tema, estilo.tema.c_str());
        auto pix = imagen(gtk_icon_theme_load_icon(tema, "fuyi-iconos",
                                                   40, GTK_ICON_LOOKUP_FORCE_SIZE, nullptr));
        if (pix) mostrar(estilo.muestra, pix, 40);
        else gtk_image_set_from_icon_name(GTK_IMAGE(estilo.muestra), "preferences-desktop-theme", GTK_ICON_SIZE_DIALOG);
        g_object_unref(tema);
    }

    struct Tono { string clave, nombre; W boton; };
    vector<Tono> tonos;
    W nombreTono, opciones;
    size_t color = 0;

    void actualizarMuestras() {
        const string &clave = tonos[color].clave;
        const Strings temas = {fondo(), "FuyiOS-Color-" + clave, "FuyiOS-Blanco-" + clave,
                               "FuyiOS-Oscuro-" + clave, "FuyiOS-Invertido-" + clave, "FuyiOS-Grafito", "FuyiOS"};
        for (size_t i = 0; i < estilos.size(); ++i) {
            if (estilos[i].tema == temas[i]) continue;
            estilos[i].tema = temas[i];
            muestra(estilos[i]);
        }
    }

    void sincronizar() {
        if (tonos.empty()) return;
        sincronizando = true;
        char *nombre = nullptr;
        g_object_get(gtk_settings_get_default(), "gtk-icon-theme-name", &nombre, nullptr);
        string actual = take(nombre);
        for (size_t i = 0; i < tonos.size(); ++i)
            if (g_str_has_suffix(actual.c_str(), ("-" + tonos[i].clave).c_str())) color = i;
        actualizarMuestras();
        bool fijo = false;
        for (size_t i = 0; i < estilos.size(); ++i) {
            if (estilos[i].tema != actual) continue;
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(estilos[i].boton), true);
            fijo = i >= 1 && i <= 4;
        }
        for (size_t i = 0; i < tonos.size(); ++i)
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(tonos[i].boton), fijo && color == i);
        text(nombreTono, fijo ? tonos[color].nombre : actual == "FuyiOS-Grafito" ? "Blanco" :
                         actual == "FuyiOS" ? "Multicolor" : "Automático");
        sincronizando = false;
    }

    void elegir(size_t i) {
        if (sincronizando) return;
        actualizarMuestras();
        auto &e = estilos[i];
        text(status, "");
        if (smoke || getenv("FUYI_DEMO")) {
            g_object_set(gtk_settings_get_default(), "gtk-icon-theme-name", e.tema.c_str(), nullptr);
            sincronizar();
            return;
        }
        gtk_widget_set_sensitive(opciones, false);
        run({"xfconf-query", "-c", "xsettings", "-p", "/Net/IconThemeName", "-s", e.tema},
            [this](int code, string) {
                gtk_widget_set_sensitive(opciones, true);
                sincronizar();
                if (code) text(status, "No se pudo aplicar el estilo. Probá de nuevo.");
            });
    }

    void colores(W grupo) {
        auto fila = add(grupo, box(false, 7));
        gtk_widget_set_margin_top(fila, 4);
        for (const auto &linea : split(readfile(base + "tonos.tsv"))) {
            auto campos = split(linea, '\t');
            if (campos.size() != 3) continue;
            auto b = add(fila, gtk_toggle_button_new_with_label("✓"));
            style(b, "tono");
            gtk_widget_set_tooltip_text(b, campos[1].c_str());
            atk_object_set_name(gtk_widget_get_accessible(b), campos[1].c_str());
            string css = "button.tono {background:" + campos[2] + ";}";
            auto provider = gtk_css_provider_new();
            gtk_css_provider_load_from_data(provider, css.c_str(), -1, nullptr);
            gtk_style_context_add_provider(gtk_widget_get_style_context(b), GTK_STYLE_PROVIDER(provider), 700);
            g_object_unref(provider);
            on(b, "clicked", [this, n=tonos.size()] {
                if (sincronizando) return;
                color = n;
                size_t estilo = 1;
                for (size_t i = 2; i <= 4; ++i)
                    if (active(estilos[i].boton)) estilo = i;
                if (active(estilos[5].boton)) estilo = 3;
                elegir(estilo);
            });
            tonos.push_back({campos[0],campos[1],b});
        }
        nombreTono = add(fila, label(""), true);
        style(nombreTono, "caption");
        gtk_widget_set_margin_start(nombreTono, 6);
        gtk_label_set_ellipsize(GTK_LABEL(nombreTono), PANGO_ELLIPSIZE_END);
    }

    void paletas() {
        auto grupo = opciones = add(body, box(true, 6));
        style(add(grupo, label("Color de los íconos")), "settings-title");
        selector = add(grupo, gtk_flow_box_new());
        style(selector, "paletas");
        auto flow = GTK_FLOW_BOX(selector);
        gtk_flow_box_set_selection_mode(flow, GTK_SELECTION_NONE);
        gtk_flow_box_set_homogeneous(flow, true);
        gtk_flow_box_set_min_children_per_line(flow, 2);
        gtk_flow_box_set_max_children_per_line(flow, 7);
        g_signal_connect(selector, "size-allocate", G_CALLBACK(+[](W w, GtkAllocation *a, gpointer) {
            auto flow = GTK_FLOW_BOX(w);
            guint columnas = a->width < 740 ? 4 : 7;
            if (gtk_flow_box_get_max_children_per_line(flow) != columnas)
                gtk_flow_box_set_max_children_per_line(flow, columnas);
        }), nullptr);
        gtk_flow_box_set_column_spacing(flow, 7);
        gtk_flow_box_set_row_spacing(flow, 6);
        GtkRadioButton *primero = nullptr;
        for (auto &nombre : Strings{"Del fondo", "Color", "Blanco", "Oscuro", "Invertido", "Grafito", "Originales"}) {
            auto b = gtk_radio_button_new_from_widget(primero);
            if (!primero) primero = GTK_RADIO_BUTTON(b);
            gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(b), false);
            style(b, "estilo");
            auto col = box(true, 5);
            gtk_container_add(GTK_CONTAINER(b), col);
            auto img = add(col, gtk_image_new());
            gtk_widget_set_size_request(img, 40, 40);
            auto titulo = add(col, label(nombre));
            gtk_label_set_line_wrap(GTK_LABEL(titulo), false);
            gtk_label_set_xalign(GTK_LABEL(titulo), .5);
            gtk_container_add(GTK_CONTAINER(selector), b);
            atk_object_set_name(gtk_widget_get_accessible(b), nombre.c_str());
            gtk_widget_set_tooltip_text(b, estilos.empty() ? "El color sigue al fondo de pantalla" : nombre.c_str());
            on(b, "toggled", [this,b,i=estilos.size()] { if (active(b)) elegir(i); });
            estilos.push_back({"", b, img});
        }
        colores(grupo);
        if (tonos.empty()) {
            gtk_widget_set_sensitive(grupo, false);
            text(status, "No se pudieron cargar las paletas de íconos.");
            return;
        }
        auto nota = add(grupo, label("Las marcas, el logo de FuyiOS y tus íconos personalizados conservan sus colores."));
        style(nota, "caption");
        sincronizar();
        g_signal_connect_object(gtk_icon_theme_get_default(), "changed", G_CALLBACK(+[](GtkIconTheme *, W w) {
            auto g = static_cast<Galeria *>(g_object_get_data(G_OBJECT(w), "galeria"));
            g->sincronizar();
            g->refrescar();
        }), win, G_CONNECT_DEFAULT);
        g_object_set_data(G_OBJECT(win), "galeria", this);
    }

    void filtrar() {
        int cantidad = 0, cambios = 0;
        auto palabras = searchTerms(value(buscar));
        for (size_t i = 0; i < fichas.size(); ++i) {
            auto &f = fichas[i];
            bool modificado = f.cambiado();
            bool visible = (!active(filtro) || modificado) && containsTerms(f.claves, palabras);
            gtk_widget_set_visible(gtk_widget_get_parent(celdas[i].boton), visible);
            gtk_widget_set_visible(celdas[i].marca, modificado);
            cambios += modificado;
            cantidad += visible;
        }
        text(contador, to_string(cantidad) + (cantidad == 1 ? " resultado" : " resultados") +
                       "   ·   " + to_string(cambios) + (cambios == 1 ? " cambio" : " cambios"));
        gtk_widget_set_visible(vacio, !cantidad);
        text(vacio, active(filtro) && !cambios ? "Todavía no cambiaste ningún ícono."
                                              : "No encontramos íconos para esa búsqueda.");
    }

    void abrir() {
        window("Íconos", 960, 700);
        style(win, "iconoteca");
        auto encabezado = add(body, box(false, 14, 8));
        reserve_controls(encabezado);
        if (auto logo = ajustes::dibujo(base + "iconos.svg", 56)) add(encabezado, logo);
        auto titulo = add(encabezado, box(true, 2), true);
        style(add(titulo, label("Íconos", true)), "titulo-iconos");
        contador = add(titulo, label("Cargando aplicaciones…"));
        style(contador, "dim-label");
        paletas();
        auto opciones = add(body, box(false, 12));
        buscar = add(opciones, entry("Buscar por aplicación o identificador", true), true);
        auto escala = add(opciones, combo({"Compactos", "Normales", "Grandes"}, 1));
        gtk_widget_set_tooltip_text(escala, "Tamaño de los íconos");
        on(escala, "changed", [this, escala] {
            int i = gtk_combo_box_get_active(GTK_COMBO_BOX(escala));
            lado = i == 0 ? 40 : i == 1 ? 80 : 160;
            refrescar();
        });
        filtro = add(opciones, gtk_toggle_button_new_with_label("Personalizados"));
        grilla = gtk_flow_box_new();
        style(grilla, "grilla-iconos");
        gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(grilla), GTK_SELECTION_NONE);
        gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(grilla), 7);
        gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(grilla), 7);
        gtk_widget_set_valign(grilla, GTK_ALIGN_START);
        gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(grilla), true);
        gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(grilla), 1);
        gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(grilla), 10);
        vacio = add(body, label(""));
        gtk_widget_set_no_show_all(vacio, true);
        add(body, scroll(grilla), true);
        findkey(buscar);
        gtk_widget_grab_focus(buscar);
        on(buscar, "changed", [this] { filtrar(); });
        on(filtro, "toggled", [this] { filtrar(); });
        on(buscar, "activate", [this] {
            for (auto &c : celdas)
                if (gtk_widget_get_visible(gtk_widget_get_parent(c.boton))) {
                    gtk_button_clicked(GTK_BUTTON(c.boton));
                    break;
                }
        });
        g_idle_add([](gpointer p) -> gboolean {
            static_cast<Galeria *>(p)->cargar();
            return G_SOURCE_REMOVE;
        }, this);
    }

    void cargar() {
        catalogo.load();
        for (auto &app : catalogo.items) {
            auto id = g_app_info_get_id(app.app.get());
            if (id && *id && !strchr(id, '/'))
                fichas.push_back({id, app.name, app.keywords, "", &app});
        }
        for (auto item : vector<Strings>{{"apps","Aplicaciones"},{"wall","Personalizar"},{"trash","Papelera"}})
            fichas.push_back({"harbour." + item[0], item[1], norm(item[1] + " harbour dock " + item[0]),
                              base + "icons/" + item[0] + ".svg"});
        for (size_t i = 0; i < fichas.size(); ++i) {
            auto &f = fichas[i];
            auto boton = gtk_button_new();
            style(boton, "celda-icono");
            gtk_widget_set_tooltip_text(boton, (f.nombre + " · " + f.id).c_str());
            atk_object_set_name(gtk_widget_get_accessible(boton), f.nombre.c_str());
            auto overlay = gtk_overlay_new();
            gtk_container_add(GTK_CONTAINER(boton), overlay);
            auto col = box(true, 10);
            gtk_container_add(GTK_CONTAINER(overlay), col);
            auto img = add(col, gtk_image_new());
            gtk_widget_set_size_request(img, lado + 20, lado + 12);
            mostrar(img, f.actual(lado), lado);
            auto titulo = centrado(col, f.nombre);
            gtk_label_set_line_wrap(GTK_LABEL(titulo), true);
            gtk_label_set_justify(GTK_LABEL(titulo), GTK_JUSTIFY_CENTER);
            gtk_label_set_lines(GTK_LABEL(titulo), 2);
            gtk_label_set_max_width_chars(GTK_LABEL(titulo), 14);
            auto marca = gtk_label_new("Personalizado");
            style(marca, "marca-icono");
            gtk_widget_set_halign(marca, GTK_ALIGN_END);
            gtk_widget_set_valign(marca, GTK_ALIGN_START);
            gtk_widget_set_no_show_all(marca, true);
            gtk_overlay_add_overlay(GTK_OVERLAY(overlay), marca);
            gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(overlay), marca, true);
            celdas.push_back({boton, img, marca});
            on(boton, "clicked", [this, i] {
                auto &f = fichas[i];
                if (editar(f)) {
                    mostrar(celdas[i].img, f.actual(lado), lado);
                    text(status, f.nombre + (f.cambiado() ? " · Ícono actualizado" : " · Ícono restaurado"));
                    filtrar();
                }
                if (gtk_widget_get_visible(gtk_widget_get_parent(celdas[i].boton)))
                    gtk_widget_grab_focus(celdas[i].boton);
                else
                    gtk_widget_grab_focus(buscar);
            });
            gtk_container_add(GTK_CONTAINER(grilla), boton);
        }
        gtk_widget_show_all(grilla);
        filtrar();
    }
};
}
