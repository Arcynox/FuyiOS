#pragma once
#include "ajustes.hpp"
#include "../colores.h"
#include <gtk/gtkx.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>

namespace ajustes {
struct Centro {
    W stack, inicio, detalle, buscar, atras, origen = nullptr;
    W vistas, grilla, resultados, vacio, lista, cuenta, primero = nullptr;
    vector<const Panel *> encontrados;
    map<const Panel *, W> filas;
    int seleccionado = -1;
    guint espera = 0;

    void cancelarEspera() {
        if (espera) {
            g_source_remove(espera);
            espera = 0;
        }
    }

    void volver() {
        cancelarEspera();
        gtk_stack_set_visible_child(GTK_STACK(stack), inicio);
        clear(detalle);
        text(status, "");
        gtk_widget_grab_focus(origen ? origen : buscar);
    }

    void acercaEn(W interior) {
        auto info = add(interior, box(true, 10, 12), true);
        gtk_widget_set_valign(info, GTK_ALIGN_CENTER);
        gtk_widget_set_halign(info, GTK_ALIGN_CENTER);
        auto logo = gdk_pixbuf_new_from_file_at_scale((base + "originales/fuyios.svg").c_str(), 92, 92, true, nullptr);
        if (logo) {
            add(info, gtk_image_new_from_pixbuf(logo));
            g_object_unref(logo);
        } else
            add(info, gtk_image_new_from_icon_name("computer", GTK_ICON_SIZE_DIALOG));
        auto titulo = add(info, label("FuyiOS", true));
        style(titulo, "section");
        gtk_label_set_xalign(GTK_LABEL(titulo), .5);
        auto version = trim(readfile(base + "VERSION"));
        auto edicion = add(info, label(version.empty() ? "Arcynox" : "Versión " + version + " · Arcynox"));
        gtk_label_set_xalign(GTK_LABEL(edicion), .5);
        gtk_label_set_selectable(GTK_LABEL(edicion), true);
        vector<pair<string, string>> datos = {{"Base", "Debian GNU/Linux 13 · Xfce 4.20"}};
        utsname sistema{};
        if (uname(&sistema) == 0) {
            datos.emplace_back("Arquitectura", sistema.machine);
            datos.emplace_back("Núcleo", string(sistema.sysname) + " " + sistema.release);
        }
        struct sysinfo recursos{};
        if (sysinfo(&recursos) == 0 && recursos.totalram)
            datos.emplace_back("Memoria", take(g_format_size_full(guint64(recursos.totalram) * recursos.mem_unit,
                                                               G_FORMAT_SIZE_IEC_UNITS)));
        auto tabla = add(info, gtk_grid_new());
        gtk_grid_set_row_spacing(GTK_GRID(tabla), 6);
        gtk_grid_set_column_spacing(GTK_GRID(tabla), 14);
        gtk_widget_set_halign(tabla, GTK_ALIGN_CENTER);
        string resumen = trim("FuyiOS " + version);
        int fila = 0;
        for (const auto &[nombre, valor] : datos) {
            auto clave = label(nombre), dato = label(valor);
            gtk_label_set_xalign(GTK_LABEL(clave), 1);
            gtk_label_set_selectable(GTK_LABEL(dato), true);
            style(clave, "categoria");
            gtk_grid_attach(GTK_GRID(tabla), clave, 0, fila, 1, 1);
            gtk_grid_attach(GTK_GRID(tabla), dato, 1, fila++, 1, 1);
            resumen += "\n" + nombre + " · " + valor;
        }
        auto acciones = add(info, box(false, 8));
        gtk_widget_set_halign(acciones, GTK_ALIGN_CENTER);
        add(acciones, button("Copiar datos", [resumen] {
            auto portapapeles = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
            gtk_clipboard_set_text(portapapeles, resumen.c_str(), -1);
            gtk_clipboard_set_can_store(portapapeles, nullptr, 0);
            text(status, "Copiaste los datos del sistema al portapapeles.");
        }));
        add(acciones, button("Ver novedades", [] { start("fuyi-novedades"); }));
        auto licencia = add(info, label("Código propio de FuyiOS · Licencia MIT"));
        style(licencia, "categoria");
        gtk_label_set_xalign(GTK_LABEL(licencia), .5);
    }

    void lanzar(const Panel &p) {
        if (!g_spawn_command_line_async(p.comando.c_str(), nullptr))
            text(status, "No se pudo abrir " + p.nombre + ". Revisá si está instalado.");
    }

    void personalizarBarra() {
        auto content = box(true,12,12);
        add(detalle,scroll(content),true);
        add(content,label("Distribución del escritorio",true));
        add(content,label("Elegí una barra de tareas con Inicio o ubicá Harbour abajo o a los costados."));
        auto change = add(content,button("Elegir distribución…",[] { start("fuyi-fondo --harbour"); }));
        gtk_widget_set_halign(change,GTK_ALIGN_START);
        add(content,gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
        add(content,label("Color de Inicio y de la barra de tareas",true));
        auto current=inicio_index();
        W group=nullptr;
        for (unsigned i=0;i<G_N_ELEMENTS(inicio_colors);++i) {
            auto line=add(content,box(false,12));
            auto sample=add(line,gtk_drawing_area_new());
            gtk_widget_set_size_request(sample,76,32);
            g_signal_connect(sample,"draw",G_CALLBACK(+[](W w,cairo_t *cr,gpointer data)->gboolean {
                auto &color=inicio_colors[GPOINTER_TO_UINT(data)];
                GdkRGBA ink;
                gdk_rgba_parse(&ink,color.bar);
                gdk_cairo_set_source_rgba(cr,&ink);
                cairo_rectangle(cr,0,0,76,gtk_widget_get_allocated_height(w));
                cairo_fill(cr);
                gdk_rgba_parse(&ink,color.light);
                gdk_cairo_set_source_rgba(cr,&ink);
                cairo_arc(cr,38,gtk_widget_get_allocated_height(w)/2.,9,0,2*G_PI);
                cairo_fill(cr);
                return true;
            }),GUINT_TO_POINTER(i));
            auto radio=add(line,gtk_radio_button_new_with_label_from_widget(
                group ? GTK_RADIO_BUTTON(group) : nullptr,inicio_colors[i].name),true);
            if (!group) group=radio;
            if (i==current) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio),true);
            on(radio,"toggled",[radio,i] {
                if (!active(radio)) return;
                auto path=take(inicio_path());
                text(status,g_file_set_contents(path.c_str(),inicio_colors[i].name,-1,nullptr)
                    ? "" : "No se pudo guardar el color.");
            });
        }
    }

    void abrir(Panel p, W desde = nullptr) {
        text(status, "");
        bool incrustar = p.integrado && GDK_IS_X11_DISPLAY(gtk_widget_get_display(win));
        if (!incrustar && p.id != "acerca" && p.id != "panel") {
            lanzar(p);
            return;
        }
        origen = desde;
        auto cabecera = add(detalle, box(false, 12));
        reserve_controls(cabecera);
        atras = add(cabecera, button("‹  Volver", [this] { volver(); }));
        if (auto image = dibujo(ilustracion(p, true), 32)) add(cabecera, image);
        auto titulo = add(cabecera, label(p.nombre, true), true);
        gtk_label_set_line_wrap(GTK_LABEL(titulo), false);
        gtk_label_set_ellipsize(GTK_LABEL(titulo), PANGO_ELLIPSIZE_END);
        gtk_widget_set_tooltip_text(titulo, p.nombre.c_str());
        gtk_stack_set_visible_child(GTK_STACK(stack), detalle);
        if (p.id=="panel") {
            personalizarBarra();
        } else if (p.id == "acerca") {
            auto contenedor = gtk_scrolled_window_new(nullptr, nullptr);
            add(detalle, contenedor, true);
            auto interior = box();
            gtk_container_add(GTK_CONTAINER(contenedor), interior);
            acercaEn(interior);
        } else {
            auto externo = add(cabecera, gtk_button_new_from_icon_name("window-new-symbolic", GTK_ICON_SIZE_BUTTON));
            atk_object_set_name(gtk_widget_get_accessible(externo), "Abrir por separado");
            gtk_widget_set_tooltip_text(externo, "Abrir por separado");
            on(externo, "clicked", [this, p] {
                volver();
                lanzar(p);
            });
            // El GtkSocket tiene su propia ventana X11. Si se muestra antes
            // de que llegue el panel conserva píxeles de la vista anterior.
            auto area = add(detalle, gtk_stack_new(), true);
            auto carga = box(false, 10);
            gtk_stack_add_named(GTK_STACK(area), carga, "cargando");
            gtk_widget_set_halign(carga, GTK_ALIGN_CENTER);
            gtk_widget_set_valign(carga, GTK_ALIGN_CENTER);
            auto progreso = add(carga, gtk_spinner_new());
            gtk_spinner_start(GTK_SPINNER(progreso));
            auto aviso = add(carga, label("Abriendo " + p.nombre + "…"));
            gtk_label_set_justify(GTK_LABEL(aviso), GTK_JUSTIFY_CENTER);
            auto socket = gtk_socket_new();
            auto vista = gtk_scrolled_window_new(nullptr, nullptr);
            gtk_container_add(GTK_CONTAINER(vista), socket);
            gtk_stack_add_named(GTK_STACK(area), vista, "ajuste");
            gtk_widget_show_all(detalle);
            gtk_widget_realize(socket);
            on(socket, "plug-added", [this, area, vista] {
                cancelarEspera();
                text(status, "");
                gtk_stack_set_visible_child(GTK_STACK(area), vista);
            });
            g_signal_connect(socket, "plug-removed", G_CALLBACK(+[](W, gpointer data) -> gboolean {
                auto centro = static_cast<Centro *>(data);
                if (gtk_stack_get_visible_child(GTK_STACK(centro->stack)) == centro->detalle)
                    centro->volver();
                return true;
            }), this);
            string comando = p.comando + " --socket-id=" + to_string(gtk_socket_get_id(GTK_SOCKET(socket)));
            if (!g_spawn_command_line_async(comando.c_str(), nullptr)) {
                gtk_widget_destroy(progreso);
                gtk_widget_set_sensitive(externo, false);
                text(aviso, "No se pudo abrir " + p.nombre + ".\nRevisá si está instalado.");
            } else
                espera = g_timeout_add_seconds(6, [](gpointer data) -> gboolean {
                    auto centro = static_cast<Centro *>(data);
                    centro->espera = 0;
                    text(status, "Este ajuste tarda en responder. Podés abrirlo por separado.");
                    return G_SOURCE_REMOVE;
                }, this);
        }
        gtk_widget_show_all(detalle);
        gtk_widget_grab_focus(atras);
    }

    W icono(const Panel &p, int tamano) {
        if (auto imagen = dibujo(ilustracion(p, true), tamano)) return imagen;
        auto nombre = gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), p.icono.c_str())
                          ? p.icono.c_str() : "preferences-system";
        auto imagen = gtk_image_new_from_icon_name(nombre, GTK_ICON_SIZE_DIALOG);
        gtk_image_set_pixel_size(GTK_IMAGE(imagen), tamano);
        return imagen;
    }

    void desmarcar() {
        if (seleccionado < 0) return;
        auto fila = filas.at(encontrados[seleccionado]);
        gtk_style_context_remove_class(gtk_widget_get_style_context(fila), "elegido");
        atk_object_notify_state_change(gtk_widget_get_accessible(fila), ATK_STATE_SELECTED, false);
        seleccionado = -1;
    }

    // El foco sigue en el campo al usar las flechas. La fila resaltada se
    // mantiene visible incluso cuando la búsqueda ocupa más de una pantalla.
    void elegir(int indice) {
        if (encontrados.empty()) return;
        indice = clamp(indice, 0, int(encontrados.size()) - 1);
        auto fila = filas.at(encontrados[indice]);
        if (indice != seleccionado) {
            desmarcar();
            seleccionado = indice;
            style(fila, "elegido");
            auto accesible = gtk_widget_get_accessible(fila);
            atk_object_notify_state_change(accesible, ATK_STATE_SELECTED, true);
            g_signal_emit_by_name(gtk_widget_get_accessible(buscar), "active-descendant-changed", accesible);
        }
        auto ajuste = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(resultados));
        GtkAllocation area;
        gtk_widget_get_allocation(fila, &area);
        if (!seleccionado) gtk_adjustment_set_value(ajuste, 0);
        else gtk_adjustment_clamp_page(ajuste, area.y, area.y + area.height);
    }

    W resultado(const Panel *p) {
        auto b = add(lista, gtk_button_new());
        style(b, "resultado");
        atk_object_set_name(gtk_widget_get_accessible(b), (p->nombre + " · " + p->grupo).c_str());
        auto linea = box(false, 12);
        gtk_container_add(GTK_CONTAINER(b), linea);
        add(linea, icono(*p, 32));
        auto titulo = add(linea, label(p->nombre), true);
        gtk_label_set_width_chars(GTK_LABEL(titulo), 10);
        style(add(linea, label(p->grupo)), "categoria");
        add(linea, gtk_image_new_from_icon_name("go-next-symbolic", GTK_ICON_SIZE_MENU));
        on(b, "clicked", [this, b, p] { abrir(*p, b); });
        g_signal_connect(b, "focus-in-event", G_CALLBACK(+[](W boton, GdkEventFocus *, gpointer data) -> gboolean {
            auto c = static_cast<Centro *>(data);
            for (size_t i = 0; i < c->encontrados.size(); ++i)
                if (c->filas.at(c->encontrados[i]) == boton) c->elegir(int(i));
            return false;
        }), this);
        gtk_widget_show_all(b);
        gtk_widget_set_no_show_all(b, true);
        return b;
    }

    void filtrar() {
        auto consulta = trim(value(buscar));
        auto nuevos = coincidencias(consulta);
        text(status, "");
        gtk_stack_set_visible_child_name(GTK_STACK(vistas), consulta.empty() ? "grilla" :
                                         nuevos.empty() ? "vacio" : "resultados");
        if (nuevos != encontrados) {
            desmarcar();
            for (auto p : encontrados) gtk_widget_hide(filas.at(p));
            encontrados = std::move(nuevos);
            for (size_t i = 0; i < encontrados.size(); ++i) {
                auto p = encontrados[i];
                auto &fila = filas[p];
                if (!fila) fila = resultado(p);
                gtk_box_reorder_child(GTK_BOX(lista), fila, int(i));
                gtk_widget_show(fila);
            }
            text(cuenta, encontrados.size() == 1 ? "1 resultado" : to_string(encontrados.size()) + " resultados");
        }
        elegir(0);
    }

    void limpiar() {
        gtk_entry_set_text(GTK_ENTRY(buscar), "");
        gtk_widget_grab_focus(buscar);
    }

    W crear() {
        window("Centro de control", 840, 680);
        on(win, "destroy", [this] { cancelarEspera(); });
        style(win, "centro");
        stack = add(body, gtk_stack_new(), true);
        gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
        gtk_stack_set_transition_duration(GTK_STACK(stack), 150);
        inicio = box(true, 12);
        detalle = box(true, 12, 8);
        gtk_stack_add_named(GTK_STACK(stack), inicio, "inicio");
        gtk_stack_add_named(GTK_STACK(stack), detalle, "panel");
        auto fila = page_header(inicio, "Centro de control");
        g_signal_connect(inicio, "size-allocate", G_CALLBACK(+[](W, GtkAllocation *area, gpointer data) {
            auto header = GTK_WIDGET(data);
            bool narrow = area->width < 580;
            auto orientation = narrow ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL;
            if (gtk_orientable_get_orientation(GTK_ORIENTABLE(header)) == orientation) return;
            gtk_orientable_set_orientation(GTK_ORIENTABLE(header), orientation);
            gtk_box_set_spacing(GTK_BOX(header), narrow ? 10 : 14);
            auto ctx = gtk_widget_get_style_context(header);
            if (narrow) gtk_style_context_add_class(ctx, "compact");
            else gtk_style_context_remove_class(ctx, "compact");
        }), fila);
        buscar = add(fila, entry("Buscar ajustes", true));
        gtk_entry_set_width_chars(GTK_ENTRY(buscar), 22);
        vistas = add(inicio, gtk_stack_new(), true);
        auto contenido = box(true, 12, 6);
        grilla = scroll(contenido);
        gtk_stack_add_named(GTK_STACK(vistas), grilla, "grilla");
        auto rapidos = add(contenido, box(true, 8));
        string actual;
        W flow = nullptr;
        for (auto p : paneles) {
            if (actual != p.grupo) {
                actual = p.grupo;
                auto bloque = add(contenido, box(true, 4));
                style(add(bloque, label(actual)), "grupo-ajustes");
                flow = add(bloque, gtk_flow_box_new());
                gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE);
                gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(flow), 1);
                gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), 10);
                gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(flow), true);
            }
            auto b = gtk_button_new();
            style(b, "ajuste");
            atk_object_set_name(gtk_widget_get_accessible(b), p.nombre.c_str());
            auto interior = box(true, 6);
            gtk_widget_set_valign(interior, GTK_ALIGN_START);
            gtk_container_add(GTK_CONTAINER(b), interior);
            add(interior, icono(p, 48));
            auto titulo = add(interior, label(p.nombre));
            gtk_label_set_width_chars(GTK_LABEL(titulo), 13);
            gtk_label_set_max_width_chars(GTK_LABEL(titulo), 13);
            gtk_label_set_xalign(GTK_LABEL(titulo), .5);
            gtk_label_set_justify(GTK_LABEL(titulo), GTK_JUSTIFY_CENTER);
            on(b, "clicked", [this, p, b] { abrir(p, b); });
            gtk_container_add(GTK_CONTAINER(flow), b);
            gtk_widget_set_can_focus(gtk_widget_get_parent(b), false);
            if (!primero) primero = b;
        }

        // Cada vista conserva su desplazamiento al entrar y salir de un ajuste.
        auto panel = box(true, 8, 6);
        gtk_stack_add_named(GTK_STACK(vistas), panel, "resultados");
        auto encabezado = add(panel, box(false, 12));
        cuenta = add(encabezado, label(""), true);
        style(cuenta, "grupo-ajustes");
        style(add(encabezado, label("↑ ↓  Elegir    ↵  Abrir")), "categoria");
        lista = box(true, 4);
        resultados = add(panel, scroll(lista), true);
        auto mensaje = box(true, 10, 16);
        gtk_widget_set_halign(mensaje, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(mensaje, GTK_ALIGN_CENTER);
        add(mensaje, gtk_image_new_from_icon_name("edit-find-symbolic", GTK_ICON_SIZE_DIALOG));
        auto titulo = add(mensaje, label("No encontramos ese ajuste", true));
        gtk_label_set_xalign(GTK_LABEL(titulo), .5);
        auto ayuda = add(mensaje, label("Probá con «volumen» o «modo oscuro»."));
        gtk_label_set_xalign(GTK_LABEL(ayuda), .5);
        auto borrar = add(mensaje, button("Ver todos los ajustes", [this] { limpiar(); }));
        gtk_widget_set_halign(borrar, GTK_ALIGN_CENTER);
        vacio = scroll(mensaje);
        gtk_stack_add_named(GTK_STACK(vistas), vacio, "vacio");

        on(buscar, "changed", [this] { filtrar(); });
        on(buscar, "activate", [this] {
            if (seleccionado >= 0) abrir(*encontrados[seleccionado], buscar);
        });
        findkey(buscar, [this] {
            if (gtk_stack_get_visible_child(GTK_STACK(stack)) == detalle) volver();
        });
        g_signal_connect(win, "key-press-event", G_CALLBACK(+[](W, GdkEventKey *e, gpointer data) -> gboolean {
            auto c = static_cast<Centro *>(data);
            if (gtk_stack_get_visible_child(GTK_STACK(c->stack)) == c->detalle &&
                (e->keyval == GDK_KEY_Escape || (e->keyval == GDK_KEY_Left && (e->state & GDK_MOD1_MASK)))) {
                c->volver();
                return true;
            }
            if (gtk_stack_get_visible_child(GTK_STACK(c->stack)) != c->inicio) return false;
            auto mods = e->state & gtk_accelerator_get_default_mod_mask();
            if (gtk_widget_has_focus(c->buscar)) {
                if (!mods && e->keyval == GDK_KEY_Down && trim(value(c->buscar)).empty()) {
                    gtk_widget_grab_focus(c->primero);
                    return true;
                }
                if (!c->encontrados.empty()) {
                    if (!mods && e->keyval == GDK_KEY_Down) c->elegir(c->seleccionado + 1);
                    else if (!mods && e->keyval == GDK_KEY_Up) c->elegir(c->seleccionado - 1);
                    else if (mods == GDK_CONTROL_MASK && e->keyval == GDK_KEY_Home) c->elegir(0);
                    else if (mods == GDK_CONTROL_MASK && e->keyval == GDK_KEY_End)
                        c->elegir(int(c->encontrados.size()) - 1);
                    else return false;
                    return true;
                }
            }
            if (e->keyval == GDK_KEY_Escape && !value(c->buscar).empty()) {
                c->limpiar();
                return true;
            }
            return false;
        }), this);
        gtk_widget_grab_focus(buscar);
        return rapidos;
    }
};
}
