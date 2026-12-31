#pragma once
#include "ajustes.hpp"

namespace ayuda {
struct Tema {
    string nombre, icono, titulo;
    string pregunta, respuesta, otraPregunta, otraRespuesta;
    string accion, comando;
};

// Solo se abren herramientas gráficas. Leer la guía nunca requiere conexión.
inline void mostrar(bool instalado) {
    const Tema temas[] = {
        {"Inicio", "fuyios", "Conocé FuyiOS",
         "¿Dónde encuentro mis programas?",
         "Abrí Aplicaciones en la barra inferior, llamada Harbour. También podés pulsar la lupa de arriba y escribir el nombre de una app o una tarea, como «bajar el volumen».",
         "¿Qué es la tecla Super?",
         "Es la tecla que suele llevar el logo de Windows. Probá Super + Espacio para buscar o Super + B para ver los accesos rápidos.",
         "Abrir Buscar", "fuyi-buscar"},
        {"Aplicaciones", "store", "Elegí tus aplicaciones",
         "¿Cómo instalo una app?",
         "En Apps Lib, buscá el programa y abrí su ficha. Revisá de dónde viene antes de elegir Instalar. Para descargarlo necesitás internet.",
         "¿Cómo cambio el navegador?",
         "En Predeterminadas, buscá Navegador principal. Seleccioná una app y pulsá Elegir. Para instalar otra, usá Ver opciones.",
         "Abrir Apps Lib", "fuyi-tienda"},
        {"Archivos", "files", "Cuidá tus archivos",
         "¿Cómo guardo una copia?",
         "Conectá una memoria USB. En Archivos, seleccioná lo que querés guardar y pulsá Ctrl + C. Elegí la memoria en la barra lateral y pulsá Ctrl + V. Esperá a que termine la copia y expulsá la memoria antes de retirarla.",
         "¿Cómo recupero algo que borré?",
         "Abrí la Papelera desde la barra inferior. Si el archivo está ahí, hacé clic derecho sobre él y elegí Restaurar.",
         "Abrir Archivos", "thunar"},
        {"Internet", "network-wired", "Conectate a internet",
         "¿Cómo me conecto al wifi?",
         "Pulsá el ícono de red junto al reloj, elegí tu red y escribí la contraseña. Si usás un cable, la conexión suele ser automática.",
         "¿Por qué no veo redes wifi?",
         "Revisá que el wifi esté encendido. En una máquina virtual es normal ver una conexión por cable aunque tu computadora use wifi.",
         "Editar conexiones", "nm-connection-editor"},
        {"Sonido", "audio-volume-high", "Ajustá el sonido",
         "¿Por qué no se escucha?",
         "Pulsá el parlante de la barra superior. Verificá que el sonido esté activo y subí el volumen. Si tenés varios parlantes o auriculares, revisá la salida en Sonido.",
         "¿Cómo pruebo el micrófono?",
         "En Sonido, abrí la pestaña de dispositivos de entrada. Hablá y fijate si se mueve el indicador de nivel.",
         "Abrir Sonido", "pavucontrol"},
        {"Ventanas", "ventanas", "Organizá tus ventanas",
         "¿Dónde quedó mi ventana?",
         "Pulsá Super + B y abrí Ventanas. Elegí el nombre de la ventana que buscás. También podés usar Alt + Tab para pasar de una a otra.",
         "¿Cómo veo dos apps a la vez?",
         "Con una ventana activa, pulsá Super + ←. Elegí la otra y pulsá Super + →. Repetí el atajo para recuperar el tamaño anterior.",
         "Abrir Pantallas", "fuyi-control pantalla"},
        {"Escritorio", "settings", "Personalizá el escritorio",
         "¿Cómo cambio el fondo?",
         "En el Centro de control, elegí Fondos, seleccioná un paisaje y pulsá Usar fondo. Desde Widgets podés sumar notas, fotos o un calendario.",
         "¿Cómo activo el tema oscuro?",
         "Pulsá Super + B y elegí Usar tema oscuro. En ese menú también podés reducir los efectos de movimiento.",
         "Abrir Centro de control", "fuyi-control"},
        {"Actualizaciones", "actualizaciones", "Mantené el equipo al día",
         "¿Cómo busco actualizaciones?",
         "Conectate a internet y elegí Buscar actualizaciones. Guardá tu trabajo antes de pulsar Actualizar todo y esperá a que termine.",
         "¿Qué se actualiza?",
         instalado ? "La herramienta actualiza los paquetes de Debian instalados en el equipo. No incluye las apps de Flathub."
                   : "En esta sesión, las actualizaciones de Debian duran hasta que apagues el equipo. Para probar otra versión de FuyiOS, arrancá con la imagen nueva.",
         "Abrir Actualizaciones", "fuyi-actualizaciones"}
    };
    window("Primeros pasos", 774, 504);
    style(win, "guide");
    page_header(body, "Primeros pasos");
    auto row = add(body, box(false, 16), true);
    auto list = navigation(row, 176);
    auto page = box(true, 10, 10);
    auto view = add(row, scroll(page), true);
    auto mostrarTema = [=](const Tema &tema) {
        clear(page);
        text(status, "");
        auto top = add(page, box(false, 12));
        if (auto image = ajustes::dibujo(base + "originales/" + tema.icono + ".svg", 52))
            add(top, image);
        style(add(top, label(tema.titulo, true), true), "section");
        auto explicar = [page](const string &titulo, const string &contenido) {
            auto grupo = add(page, box(true, 5));
            gtk_widget_set_margin_top(grupo, 6);
            add(grupo, label(titulo, true));
            add(grupo, label(contenido));
        };
        explicar(tema.pregunta, tema.respuesta);
        explicar(tema.otraPregunta, tema.otraRespuesta);
        if (!instalado && (tema.nombre == "Inicio" || tema.nombre == "Archivos"))
            style(add(page, label("Esta sesión es temporal. Guardá tus archivos en otro dispositivo antes de apagar.")), "live-note");
        auto go = add(page, button(tema.accion, [comando = tema.comando, nombre = tema.nombre] {
            text(status, "");
            if (!g_spawn_command_line_async(comando.c_str(), nullptr))
                text(status, "No se pudo abrir la herramienta de " + nombre + ".");
        }));
        gtk_widget_set_halign(go, GTK_ALIGN_START);
        gtk_widget_set_margin_top(go, 6);
        style(go, "suggested-action");
        gtk_widget_show_all(page);
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(view)), 0);
    };
    W group = nullptr;
    for (const auto &tema : temas) {
        auto item = choice(list, group, tema.nombre, [=] { mostrarTema(tema); });
        if (!group) {
            group = item;
            mostrarTema(tema);
            gtk_widget_grab_focus(item);
        }
    }
    g_signal_connect_after(win, "key-press-event", G_CALLBACK(+[](W w, GdkEventKey *e, gpointer) -> gboolean {
        if (e->keyval != GDK_KEY_Escape) return false;
        gtk_window_close(GTK_WINDOW(w));
        return true;
    }), nullptr);
}
}
