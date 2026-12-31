"""Rótulos de la sesión en español de Argentina, sobre los componentes de la imagen."""

import json
from pathlib import Path
import subprocess
import tempfile

from gi.repository import GLib


# Se conservan los identificadores, Exec, las acciones secundarias y la integración
# MIME de cada programa. Acerca de FuyiOS ya está en el Centro de control.
APLICACIONES = {
    "xfce4-terminal": {"Name": "Terminal"},
    "xfce4-terminal-settings": {"Name": "Preferencias de Terminal",
                                "Comment": "Elegí la fuente, los colores y los atajos de Terminal"},
    "xfce-settings-manager": {"Name": "Ajustes avanzados", "Comment": "Configurá el escritorio y los dispositivos"},
    "xfce4-about": {"Name": "Créditos del escritorio", "Comment": "Consultá los componentes, autores y licencias",
                    "NoDisplay": "true"},
    "xfce4-power-manager-settings": {"Name": "Energía", "Comment": "Ajustá el brillo, la batería y la suspensión"},
    "xfce4-session-logout": {"Comment": "Cerrá la sesión, reiniciá o apagá el equipo"},
    "xfce-backdrop-settings": {"Keywords": "escritorio;fondo;imagen;preferencias;"},
    "org.xfce.mousepad": {"Keywords": "editar;texto;simple;ligero;rápido;"},
}
INICIO = {
    "xfsettingsd": {"Name": "Preferencias del escritorio", "Comment": "Aplicá la configuración de la sesión",
                    "Keywords": "preferencias;escritorio;configuración;sistema;"},
    "xfce4-notifyd": {"Name": "Servicio de notificaciones"},
    "xfce4-power-manager": {"Comment": "Administrá el consumo de energía del equipo"},
}
ASISTENTES = {
    "debian-sensible-browser": {"Name": "Navegador del sistema", "Icon": "web-browser"},
    "debian-x-terminal-emulator": {"Name": "Terminal del sistema", "Icon": "utilities-terminal"},
    "xfce4-terminal": {"Name": "Terminal"},
}


def lanzadores(root, imagen):
    perfil = root / "etc/skel"
    grupos = [
        ("usr/share/applications", perfil / ".local/share/applications", APLICACIONES),
        ("etc/xdg/autostart", perfil / ".config/autostart", INICIO),
        ("usr/share/xfce4/helpers", root / "usr/share/xfce4/helpers", ASISTENTES),
        ("usr/share/xfce4/panel/plugins", root / "usr/share/xfce4/panel/plugins",
         {"notification-plugin": {"Comment": "Consultá los avisos desde la barra superior"}}),
    ]
    with tempfile.TemporaryDirectory() as temp:
        entradas = [f"{origen}/{nombre}.desktop" for origen, _, grupo in grupos for nombre in grupo]
        subprocess.run(["unsquashfs", "-no-progress", "-quiet", "-d", temp, str(imagen), *entradas], check=True)
        for origen, destino, grupo in grupos:
            destino.mkdir(parents=True, exist_ok=True)
            for nombre, cambios in grupo.items():
                archivo = nombre + ".desktop"
                datos = GLib.KeyFile()
                datos.load_from_file(str(Path(temp) / origen / archivo),
                                     GLib.KeyFileFlags.KEEP_COMMENTS | GLib.KeyFileFlags.KEEP_TRANSLATIONS)
                seccion = datos.get_start_group()
                for clave, valor in cambios.items():
                    datos.set_string(seccion, clave, valor)
                    if clave in ("Name", "Comment", "Keywords"):
                        datos.set_locale_string(seccion, clave, "es", valor)
                        datos.set_locale_string(seccion, clave, "es_AR", valor)
                datos.save_to_file(str(destino / archivo))


# Sólo las cadenas de interfaz. Gettext busca el resto, incluidos créditos y
# licencias, en los catálogos es instalados por cada paquete.
MENSAJES = {
    "xfce4-terminal": {
        "Xfce Terminal": "Terminal",
        "Xfce Terminal Emulator": "Terminal",
        "Xfce Terminal Settings": "Preferencias de Terminal",
        "Configure Xfce Terminal": "Configurá Terminal",
        "Visit Xfce Terminal website": "Visitá el sitio web de Terminal",
    },
    "xfce4-settings": {
        'Set matching <a href="xfwm4-settings:">Xfwm4 theme</a> if there is one':
            'Usar el <a href="xfwm4-settings:">tema de ventanas</a> a juego si está disponible',
        "Graphical Settings Manager for Xfce": "Ajustes avanzados",
        "Xfce Panel": "Barra",
        "Xfce Terminal": "Terminal",
        "Xfce Settings Daemon": "Preferencias del escritorio",
        "The Xfce Settings Daemon": "Servicio de preferencias del escritorio",
        "Unable to start the Xfce Display Settings": "No se pudo abrir Pantallas",
        "Failed to connect to xfconf daemon. Reason: %s": "No se pudo contactar al servicio de configuración. %s",
        "Debian Sensible Browser": "Navegador del sistema",
        "Debian X Terminal Emulator": "Terminal del sistema",
        "Specify the application you want to use\nas default File Manager for Xfce:": "Elegí la app para abrir carpetas",
        "Specify the application you want to use\nas default Mail Reader for Xfce:": "Elegí la app de correo",
        "Specify the application you want to use\nas default Terminal Emulator for Xfce:": "Elegí la terminal",
        "Specify the application you want to use\nas default Web Browser for Xfce:": "Elegí el navegador",
    },
    "xfce4-panel": {"The panel of the Xfce Desktop Environment": "Barra del escritorio"},
    "xfce4-session": {
        "Xfce Session": "Sesión de FuyiOS",
        "Xfce Session (Wayland)": "Sesión de FuyiOS (Wayland)",
        "Use this session to run Xfce as your desktop environment": "Iniciá el escritorio de FuyiOS",
        "Log out of the Xfce Desktop": "Cerrá la sesión de FuyiOS",
        "Display the session chooser every time Xfce starts": "Elegí la sesión al iniciar FuyiOS",
        "All Xfce cache files could not be cleared": "No se pudo vaciar toda la caché de la sesión",
    },
    "xfce4-power-manager": {
        "Xfce Power Manager": "Energía",
        "Xfce power manager": "Energía",
        "Settings for the Xfce Power Manager": "Preferencias de energía",
        "Power management for the Xfce desktop": "Administración de energía",
        "Xfce power manager is already running": "El gestor de energía ya está activo",
        "Xfce power manager is not running": "El gestor de energía está inactivo",
        "Xfce4 Power Manager is not running, do you want to launch it now?":
            "El gestor de energía está inactivo. ¿Querés iniciarlo ahora?",
    },
    "xfce4-clipman-plugin": {
        "Clipboard Manager for Xfce": "Portapapeles",
        "The Xfce Clipboard Manager is already running.": "El portapapeles ya está activo.",
    },
    "xfce4-notifyd": {
        "Notification plugin for the Xfce panel": "Notificaciones de la barra superior",
        "Xfce Notification Daemon": "Servicio de notificaciones",
        "Xfce Notify Daemon": "Servicio de notificaciones",
    },
    "xfce4-taskmanager": {"Xfce Notify Daemon": "Servicio de notificaciones"},
    "xfce4-screenshooter": {"xfce4-screenshooter": "Captura de pantalla"},
    "libxfce4ui": {
        "About Xfce": "Créditos del escritorio",
        "About the Xfce Desktop Environment": "Acerca del escritorio",
        "Information about the Xfce Desktop Environment": "Información del escritorio",
        "Xfce Version": "Versión del escritorio",
    },
}


def instalar(root, imagen):
    lanzadores(root, imagen)
    destino = root / "usr/share/locale/es_AR/LC_MESSAGES"
    destino.mkdir(parents=True, exist_ok=True)
    cabecera = ('msgid ""\nmsgstr "Content-Type: text/plain; charset=UTF-8\\nLanguage: es_AR\\n'
                'Plural-Forms: nplurals=2; plural=(n != 1);\\n"\n')
    for dominio, mensajes in MENSAJES.items():
        po = cabecera
        for origen, traduccion in mensajes.items():
            po += f'\nmsgid {json.dumps(origen)}\nmsgstr {json.dumps(traduccion, ensure_ascii=False)}\n'
        if dominio == "xfce4-settings":
            po += ('\nmsgid "%d Xfce Panel"\nmsgid_plural "%d Xfce Panels"\n'
                   'msgstr[0] "%d barra"\nmsgstr[1] "%d barras"\n')
        subprocess.run(["msgfmt", "-o", str(destino / (dominio + ".mo")), "-"],
                       check=True, input=po.encode("utf-8"))
