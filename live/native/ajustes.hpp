#pragma once
#include "ui.hpp"
#include "../iconos.h"

namespace ajustes {
// Un catálogo compartido por el Centro de control, Aplicaciones y la búsqueda.
struct Panel {
    string grupo, id, nombre, icono, comando;
    bool integrado = false;
    string desktop;
    string claves;
};
inline const vector<Panel> paneles = {
    {"Escritorio", "aspecto", "Apariencia", "preferences-desktop-theme", "xfce4-appearance-settings", true, "xfce-ui-settings", "tema oscuro iconos fuentes"},
    {"Escritorio", "iconos", "Íconos", "preferences-desktop-icons", "fuyi-iconos", false, "", "personalizar aplicaciones harbour"},
    {"Escritorio", "fondos", "Fondos", "preferences-desktop-wallpaper", "fuyi-fondos", false, "", "paisaje"},
    {"Escritorio", "widgets", "Widgets", "preferences-desktop", "fuyi-widgets --editar", false, "", "tarjetas"},
    {"Escritorio", "personalizar", "Personalizar", "preferences-system", "fuyi-fondo --elegir", false, "", "harbour dock reloj"},
    {"Escritorio", "escritorio", "Escritorio", "user-desktop", "xfdesktop-settings", true, "xfce-backdrop-settings", "iconos"},
    {"Escritorio", "panel", "Barra y Harbour", "preferences-desktop-panel", "fuyi-control panel", false, "panel-preferences", "dock panel tareas abajo izquierda derecha color inicio favoritas"},
    {"Escritorio", "ventanas", "Ventanas", "preferences-system-windows", "xfwm4-settings", true, "xfce-wm-settings", "gestor"},
    {"Escritorio", "efectos", "Efectos de ventanas", "preferences-desktop-effects", "xfwm4-tweaks-settings", true, "xfce-wmtweaks-settings", "compositor ajustes"},
    {"Escritorio", "espacios", "Áreas de trabajo", "preferences-desktop-workspaces", "xfwm4-workspace-settings", true, "xfce-workspaces-settings", "espacios"},
    {"Dispositivos", "drivers", "Controladores", "preferences-system", "fuyi-drivers", false, "", "drivers driver center hardware firmware wifi gráficos"},
    {"Dispositivos", "pantalla", "Pantallas", "video-display", "xfce4-display-settings", true, "xfce-display-settings", "resolución monitor"},
    {"Dispositivos", "teclado", "Teclado", "input-keyboard", "xfce4-keyboard-settings", true, "xfce-keyboard-settings", "atajos idioma"},
    {"Dispositivos", "mouse", "Mouse y panel táctil", "input-mouse", "xfce4-mouse-settings", true, "xfce-mouse-settings", "ratón trackpad"},
    {"Dispositivos", "color", "Perfiles de color", "preferences-color", "xfce4-color-settings", true, "xfce4-color-settings", "calibración"},
    {"Dispositivos", "energia", "Energía", "battery", "xfce4-power-manager-settings", true, "xfce4-power-manager-settings", "batería suspensión"},
    {"Dispositivos", "unidades", "Discos extraíbles", "drive-removable-media", "thunar-volman-settings", true, "thunar-volman-settings", "usb dispositivos soportes"},
    {"Dispositivos", "red", "Red y conexiones", "network-wired", "nm-connection-editor", false, "nm-connection-editor", "wifi internet avanzada"},
    {"Dispositivos", "audio", "Sonido", "audio-volume-high", "pavucontrol", false, "", "volumen micrófono"},
    {"Aplicaciones", "predeterminadas", "Apps predeterminadas", "preferences-desktop-default-applications", "xfce4-mime-settings", true, "xfce4-mime-settings", "aplicaciones asociaciones"},
    {"Aplicaciones", "archivos", "Archivos", "system-file-manager", "thunar-settings", false, "thunar-settings", "preferencias thunar"},
    {"Aplicaciones", "editor", "Editor de texto", "accessories-text-editor", "mousepad --preferences", false, "org.xfce.mousepad-settings", "mousepad"},
    {"Aplicaciones", "terminal", "Terminal", "utilities-terminal", "xfce4-terminal --preferences", false, "xfce4-terminal-settings", "consola"},
    {"Aplicaciones", "portapapeles", "Portapapeles", "edit-paste", "xfce4-clipman-settings", false, "xfce4-clipman-settings", "historial clipman"},
    {"Sistema", "avisos", "Notificaciones", "preferences-system-notifications", "xfce4-notifyd-config", true, "xfce4-notifyd-config", "avisos"},
    {"Sistema", "accesibilidad", "Accesibilidad", "preferences-desktop-accessibility", "xfce4-accessibility-settings", true, "xfce4-accessibility-settings", "lector"},
    {"Sistema", "inicio", "Sesión e inicio", "system-log-out", "xfce4-session-settings", true, "xfce-session-settings", "arranque automático"},
    {"Sistema", "procesos", "Monitor del sistema", "utilities-system-monitor", "xfce4-taskmanager", false, "", "tareas procesos"},
    {"Sistema", "actualizaciones", "Actualizaciones", "system-software-update", "fuyi-actualizaciones", false, "", "actualizar"},
    {"Sistema", "novedades", "Novedades", "help-about", "fuyi-novedades", false, "", "versiones"},
    {"Sistema", "acerca", "Acerca de FuyiOS", "help-about", "", false, "xfce4-about", "versión equipo arquitectura memoria núcleo"},
    {"Avanzado", "configuracion", "Editor de ajustes", "preferences-system", "xfce4-settings-editor", true, "xfce4-settings-editor", "configuración xfconf"},
    {"Avanzado", "xfce", "Ajustes avanzados", "preferences-system", "xfce4-settings-manager", false, "xfce-settings-manager", "gestor configuración"}
};

// Los resultados de Buscar y el Centro de control comparten la misma ilustración.
inline string ilustracion(const Panel &p, bool compacta) {
    static const map<string, string> nombres = {
        {"personalizar","wall"}, {"pantalla","video-display"}, {"red","network-wired"},
        {"audio","audio-volume-high"}, {"archivos","files"}, {"editor","mousepad"},
        {"terminal","xfce4-terminal"}, {"avisos","preferences-system-notifications"},
        {"procesos","utilities-system-monitor"}, {"acerca","fuyios"}, {"xfce","preferences-system"}};
    auto it = nombres.find(p.id);
    return base + (compacta ? "compactos/" : "originales/") +
           (it == nombres.end() ? p.id : it->second) + ".svg";
}

// GtkImage actualiza los símbolos en ventanas abiertas cuando cambia el tema de XFCE.
inline W dibujo(const string &path, int size) {
    auto name = take(fuyi_icon_name(path.c_str()));
    if (!name.empty() && gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), name.c_str())) {
        auto image = gtk_image_new_from_icon_name(name.c_str(), GTK_ICON_SIZE_DIALOG);
        gtk_image_set_pixel_size(GTK_IMAGE(image), size);
        return image;
    }
    auto pix = gdk_pixbuf_new_from_file_at_scale(path.c_str(), size, size, true, nullptr);
    if (!pix) return nullptr;
    auto image = gtk_image_new_from_pixbuf(pix);
    g_object_unref(pix);
    return image;
}

inline bool agrupado(const string &archivo) {
    if (archivo == "xfce4-session-logout.desktop" || archivo == "thunar-bulk-rename.desktop")
        return true;
    return any_of(paneles.begin(), paneles.end(), [&](const Panel &p) {
        return !p.desktop.empty() && archivo == p.desktop + ".desktop";
    });
}

// Mismo nombre en Aplicaciones, Spotlight, Creator y el selector de apps predeterminadas.
inline string nombreApp(GAppInfo *app) {
    static const map<string, string> nombres = {
        {"thunar.desktop","Archivos"}, {"xfce4-terminal.desktop","Terminal"},
        {"xfce4-taskmanager.desktop","Monitor del sistema"}, {"xfce4-notes.desktop","Notas"},
        {"xfce4-screenshooter.desktop","Captura de pantalla"}, {"xfce4-clipman.desktop","Portapapeles"},
        {"xfce4-about.desktop","Información del escritorio"}, {"xfce-settings-manager.desktop","Ajustes avanzados"},
        {"org.pulseaudio.pavucontrol.desktop","Sonido"}, {"org.xfce.mousepad.desktop","Editor de texto"},
        {"org.xfce.ristretto.desktop","Imágenes"}, {"org.xfce.Parole.desktop","Reproductor"},
        {"atril.desktop","Documentos"}, {"xarchiver.desktop","Compresor"}};
    if (auto id = g_app_info_get_id(app)) {
        auto it = nombres.find(id);
        if (it != nombres.end()) return it->second;
    }
    return g_app_info_get_display_name(app);
}

// Expresiones de uso cotidiano. El destino es siempre un panel del catálogo,
// nunca un comando construido con el texto de la persona.
inline string tarea(const string &consulta) {
    static const map<string, string> destinos = {
        {"fondo", "fondos"}, {"fondo de pantalla", "fondos"}, {"foto de fondo", "fondos"},
        {"modo oscuro", "aspecto"}, {"modo claro", "aspecto"}, {"tema oscuro", "aspecto"},
        {"tamano de letra", "aspecto"}, {"letra", "aspecto"}, {"letras", "aspecto"},
        {"wifi", "red"}, {"wi-fi", "red"}, {"red wifi", "red"}, {"internet", "red"},
        {"sonido", "audio"}, {"volumen", "audio"}, {"microfono", "audio"},
        {"auriculares", "audio"}, {"parlantes", "audio"}, {"no se escucha", "audio"},
        {"resolucion", "pantalla"}, {"resolucion de pantalla", "pantalla"}, {"monitor", "pantalla"},
        {"segundo monitor", "pantalla"}, {"dos pantallas", "pantalla"},
        {"idioma del teclado", "teclado"}, {"atajos", "teclado"}, {"atajos de teclado", "teclado"},
        {"mouse", "mouse"}, {"touchpad", "mouse"}, {"velocidad del mouse", "mouse"},
        {"notificaciones", "avisos"}, {"bateria", "energia"}, {"ahorrar bateria", "energia"},
        {"aplicaciones al inicio", "inicio"}, {"programas de inicio", "inicio"},
        {"actualizar", "actualizaciones"}, {"actualizar sistema", "actualizaciones"},
        {"actualizar el sistema", "actualizaciones"}, {"actualizar fuyios", "actualizaciones"},
        {"actualizar drivers", "drivers"}, {"actualizar controladores", "drivers"},
        {"version del sistema", "acerca"}, {"memoria ram", "acerca"},
        {"navegador predeterminado", "predeterminadas"}, {"aplicaciones predeterminadas", "predeterminadas"}
    };
    auto s = norm(trim(consulta));
    if (s.rfind("¿",0)==0) s.erase(0,strlen("¿"));
    if (!s.empty() && s.back()=='?') s.pop_back();
    auto longitud = s.size();
    for (auto prefijo : {"como ", "quiero ", "puedo ", "hago para ", "hacer para ", "configurar ", "cambiar ",
                         "ajustar ", "activar ", "desactivar ", "poner ", "subir ", "bajar ",
                         "conectarme a ", "conectarme ", "conectar ", "al ", "el ", "la ", "los ", "las "})
        if (s.rfind(prefijo,0)==0) s.erase(0,strlen(prefijo));
    auto it = destinos.find(s);
    if (it!=destinos.end()) return it->second;
    // Mientras se escribe una frase, anticipar sólo destinos inequívocos.
    // Una búsqueda sin verbo conserva el orden habitual de las aplicaciones.
    if (longitud==s.size() || s.size()<2) return "";
    string destino;
    for (auto i=destinos.lower_bound(s); i!=destinos.end() && i->first.rfind(s,0)==0; ++i) {
        if (!destino.empty() && i->second!=destino) return "";
        destino=i->second;
    }
    return destino;
}

inline string terminos(const Panel &p) {
    return norm(p.nombre + " " + p.grupo + " " + p.claves + " ajustes configuración");
}

// En el Centro, «Íconos» debe abrir su propio panel antes que Apariencia
// y «tema» debe encontrar la palabra completa antes que la terminación de «Sistema».
inline vector<const Panel *> coincidencias(const string &consulta) {
    auto frase = norm(trim(consulta));
    if (frase.rfind("ajustes · ", 0) == 0) frase = trim(frase.substr(strlen("ajustes · ")));
    auto palabras = searchTerms(frase);
    if (palabras.empty()) return {};
    frase = appPhrase(palabras);
    auto destino = tarea(frase);
    vector<const Panel *> grupos[5], resultado;
    for (const auto &p : paneles) {
        if (!destino.empty()) {
            if (destino == p.id) return {&p};
            continue;
        }
        auto indice = terminos(p);
        if (!containsTerms(indice, palabras)) continue;
        auto texto = " " + indice + " ";
        bool completas = all_of(palabras.begin(), palabras.end(), [&](const auto &palabra) {
            return texto.find(" " + palabra + " ") != string::npos;
        });
        int orden = appRank(norm(p.nombre), frase, palabras);
        if (completas) orden = min(orden, 2);
        grupos[orden].push_back(&p);
    }
    for (auto &grupo : grupos) resultado.insert(resultado.end(), grupo.begin(), grupo.end());
    return resultado;
}
}
