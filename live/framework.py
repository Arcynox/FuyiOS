"""Identidades de la capa Live. Los paquetes de XFCE se versionan en el sistema instalado."""
import json


def install(share):
    registry = share / "applications"
    registry.mkdir(exist_ok=True)
    version = (share / "VERSION").read_text().strip()

    def app(key, name, command, capability, *, package=None, mode="managed", desktop=None,
            permissions=(), dependencies=(), protocols=(), files=(), services=(), executable=None):
        identity = "com.arcynox.fuyios." + key
        manifest = dict(schema=1, id=identity, name=name, version=None if package else version,
                        developer="Xfce" if package else "Arcynox", command=command,
                        lifecycle=mode, capabilities=[capability], permissions=list(permissions),
                        dependencies=([package] if package else []) + list(dependencies),
                        protocols=list(protocols), fileAssociations=list(files),
                        backgroundServices=list(services))
        if package:
            manifest["versionPackage"] = package
        if executable:
            manifest["executable"] = executable
        if desktop:
            entry = share.parent / "applications" / (desktop + ".desktop")
            manifest["desktopEntry"] = entry.name
            with entry.open("a") as out:
                out.write(f"\nX-Fuyi-Application-ID={identity}\n")
        (registry / (identity + ".json")).write_text(
            json.dumps(manifest, indent=2, ensure_ascii=False) + "\n")

    app("desktop", "Escritorio", ["/usr/bin/xfdesktop"], "desktop-icons",
        package="xfdesktop4", mode="session", services=["xfdesktop"])
    app("dock", "Harbour", ["/usr/bin/xfce4-panel"], "dock",
        mode="session", dependencies=["xfce4-panel"], services=["fuyibarra"])
    app("files", "Archivos", ["/usr/bin/thunar"], "file-manager", package="thunar",
        mode="launch", permissions=["filesystem"], files=["inode/directory"], protocols=["file", "trash"])
    app("settings", "Ajustes avanzados", ["/usr/bin/xfce4-settings-manager"], "settings",
        package="xfce4-settings", mode="launch")
    app("terminal", "Terminal", ["/usr/local/bin/xfce4-terminal"], "terminal",
        package="xfce4-terminal", mode="launch", executable="/usr/bin/xfce4-terminal",
        permissions=["execute"])
    app("windowmanager", "Gestor de ventanas", ["/usr/bin/xfwm4"], "window-management",
        package="xfwm4", mode="session", services=["xfwm4"])
    app("notificationcenter", "Notificaciones", ["/usr/lib/x86_64-linux-gnu/xfce4/notifyd/xfce4-notifyd"],
        "notifications", package="xfce4-notifyd", mode="session",
        services=["org.freedesktop.Notifications"])
    app("systemmonitor", "Monitor del sistema", ["/usr/bin/xfce4-taskmanager"], "process-monitor",
        package="xfce4-taskmanager", mode="launch")
    for key, name, binary, capability, permissions in (
        ("music", "Música", "fuyi-musica", "play-audio", ["filesystem"]),
        ("icons", "Íconos", "fuyi-iconos", "customize-icons", ["settings"]),
        ("controlcenter", "Centro de control", "fuyi-control", "control-center", ["settings"]),
        ("appslib", "Apps Lib", "fuyi-tienda", "install-applications", ["network", "polkit"]),
        ("drivers", "Centro de controladores", "fuyi-drivers", "drivers", ["network", "polkit"]),
        ("updater", "Actualizaciones de FuyiOS", "fuyi-actualizaciones", "updates", ["network", "polkit"]),
        ("creator", "Creator", "fuyi", "automation", ["execute"]),
        ("wallpapers", "Fondos", "fuyi-fondos", "wallpaper", ["settings"]),
        ("news", "Novedades", "fuyi-novedades", "release-notes", []),
        ("launcher", "Aplicaciones", "fuyi-aplicaciones", "launch-applications", ["execute"]),
        ("search", "Buscar", "fuyi-buscar", "search-applications", ["execute"]),
        ("widgets", "Widgets", "fuyi-widgets", "desktop-widgets", ["network", "notifications"]),
    ):
        widget = key == "widgets"
        app(key, name, ["/usr/local/bin/" + binary] + (["--editar"] if widget else []),
            capability, permissions=permissions, dependencies=["libgtk-3-0t64", "libjson-c5", "libgstreamer1.0-0"],
            desktop=binary if key not in ("launcher", "search") else None,
            mode="launch" if key in ("creator", "music") else "managed")
    app("widgetservice", "Widgets del escritorio", ["/usr/local/bin/fuyi-widgets"],
        "desktop-widgets", mode="session", services=["fuyi-widgets"],
        permissions=["network", "notifications"], dependencies=["libgtk-3-0t64", "libgstreamer1.0-0"])
