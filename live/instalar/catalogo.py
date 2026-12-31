"""Selección de programas aptos para abrir archivos, generada desde Apps Lib."""
from pathlib import Path
import re

# Cada lista empieza con la opción incluida en el medio, incluso sin red.
# Las páginas de descarga y los clientes de streaming no son manejadores de archivos.
ROLES = {
    "web": ("firefox-esr", "google-chrome", "chromium", "brave", "vivaldi", "microsoft-edge",
            "opera", "librewolf", "ungoogled-chromium", "zen-browser", "floorp", "waterfox",
            "epiphany-browser", "falkon", "konqueror", "angelfish", "qutebrowser", "luakit",
            "dillo", "netsurf-gtk"),
    "audio": ("fuyi-musica", "vlc", "parole", "audacious", "strawberry", "mpv"),
    "video": ("parole", "vlc", "mpv"),
    "texto": ("mousepad", "geany"),
    "pdf": ("atril", "okular"),
    "extra": ("libreoffice-writer", "gimp", "inkscape", "audacity", "thunderbird",
              "kdenlive", "blender", "krita", "gnome-builder", "gnome-calculator")
}
INCLUIDAS = {"firefox-esr", "fuyi-musica", "parole", "mousepad", "atril"}
LANZADORES = {"parole": "org.xfce.Parole", "mousepad": "org.xfce.mousepad",
              "epiphany-browser": "org.gnome.Epiphany", "falkon": "org.kde.falkon",
              "konqueror": "org.kde.konqueror", "angelfish": "org.kde.angelfish",
              "qutebrowser": "org.qutebrowser.qutebrowser", "netsurf-gtk": "netsurf-gtk"}


def generar(share: Path):
    rows = [line.split("\t") for line in (share / "catalogo.tsv").read_text().splitlines()]
    apps = {row[0]: row for row in rows}
    allowed = set((share / "paquetes.txt").read_text().splitlines())
    with (share / "elecciones.tsv").open("w", encoding="utf-8") as stream:
        for role, keys in ROLES.items():
            for key in keys:
                if key in ("fuyi-musica", "atril"):
                    title = "Música de FuyiOS" if key == "fuyi-musica" else "Atril"
                    source, ref, exe = "base", key, key
                else:
                    row = apps[key]
                    title, source, ref, exe = row[1], row[10], row[11], row[4].split()[0]
                    if source == "apt" and key in allowed:
                        ref = key
                        if key in INCLUIDAS:
                            source = "base"
                    elif source == "flatpak" and row[12] == "-" and re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]+", ref):
                        exe = "-"
                    else:
                        raise ValueError(f"Origen sin validar para {key}")
                desktop = (ref if source == "flatpak" else LANZADORES.get(key, key)) + ".desktop"
                print(role, key, title, source, ref, desktop, exe, sep="\t", file=stream)
