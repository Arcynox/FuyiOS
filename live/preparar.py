"""Prepara la capa de FuyiOS sin ejecutar código en el sistema invitado."""
from pathlib import Path
from xml.etree import ElementTree as ET
import runpy
import subprocess
import shutil
import sys
import csv
import json
import gi
gi.require_version("GdkPixbuf", "2.0")
from gi.repository import GdkPixbuf

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from iconos.harbour import render
from iconos import recursos, tema
import ventanas
import cursor
import catalogo
import framework
import perfil
from instalar import config as instalador

root = Path(sys.argv[1])
shutil.copytree("config/includes.chroot", root, ignore=shutil.ignore_patterns("*.img", "*.pyc", "__pycache__"))
subprocess.run(["bash", "live/native/build.sh", str(root / "usr/local")], check=True)
menu = root / "usr/lib/x86_64-linux-gnu/thunarx-3/fuyi-creator.so"
menu.parent.mkdir(parents=True, exist_ok=True)
shutil.move(root / "usr/local/lib/fuyi/creator.so", menu)
home = root / "etc/skel/.config"
share = root / "usr/local/share/fuyi"
framework.install(share)
# El nombre mostrado por GLib, los monitores del sistema y la consola coincide
# con la ISO. ID_LIKE y el nombre de la serie conservan la compatibilidad de APT.
version = (share / "VERSION").read_text().strip()
release = f'''PRETTY_NAME="FuyiOS {version}"
NAME="FuyiOS"
ID=fuyios
ID_LIKE=debian
VERSION_ID="{version}"
VERSION="{version}"
VERSION_CODENAME=trixie
IMAGE_ID=live
LOGO=distributor-logo
HOME_URL="https://github.com/Arcynox/FuyiOS"
BUG_REPORT_URL="https://github.com/Arcynox/FuyiOS/issues"
'''
for path in (root / "etc/os-release", root / "usr/lib/os-release"):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(release)
for name in ("issue", "issue.net"):
    (root / "etc" / name).write_text(f"FuyiOS {version}\n")
shutil.copy2("CHANGELOG.md", share / "CHANGELOG.md")
for aviso in ("LICENSE", "CREDITOS.md"):
    shutil.copy2(aviso, share / aviso)
render(share / "icons")
autostart = home / "autostart/fuyi-desktop.desktop"
autostart.write_text("""[Desktop Entry]
Type=Application
Name=FuyiOS · Fondo
Exec=/usr/local/bin/fuyi-fondo
OnlyShowIn=XFCE;
""")
shutil.copy2("live/sesion.sh", root / "usr/local/bin/fuyi-fondo")
# Esperar a la bandeja para evitar que NetworkManager cree también el icono
# clásico de X11. Si no aparece, arrancar igualmente con el modo de respaldo.
(home / "autostart/nm-applet.desktop").write_text("""[Desktop Entry]
Type=Application
Name=Conexiones de red
Exec=sh -c "gdbus wait --session --timeout 5 org.kde.StatusNotifierWatcher; exec nm-applet --indicator"
Icon=nm-device-wireless
OnlyShowIn=XFCE;
NoDisplay=true
""")
# Mantener los lanzadores reales en lugar de los alias de XFCE.
apps = home.parent / ".local/share/applications"
apps.mkdir(parents=True, exist_ok=True)
for archivo, nombre in (("xfce4-mail-reader", "Correo"), ("xfce4-terminal-emulator", "Terminal"),
                        ("xfce4-file-manager", "Archivos"), ("xfce4-web-browser", "Navegador"),
                        ("vim", "Vim")):
    (apps / (archivo + ".desktop")).write_text(
        f"[Desktop Entry]\nType=Application\nName={nombre}\nHidden=true\n")
# Notas se inicia desde Harbour cuando hace falta.
(home / "autostart/xfce4-notes-autostart.desktop").write_text(
    "[Desktop Entry]\nType=Application\nName=Notas\nHidden=true\n")
# La imagen Live proporciona los lanzadores que se van a ejecutar. Las pruebas
# de la capa independiente pueden construirla sin disponer de la imagen base.
if len(sys.argv) > 2:
    perfil.instalar(root, Path(sys.argv[2]))
# El repositorio del medio se reserva para Calamares.
sources = root / "etc/apt/sources.list"
sources.parent.mkdir(parents=True, exist_ok=True)
# El helper sources-media quita base.list antes de usar el repositorio del
# medio. Así no espera por espejos externos en un equipo sin conexión.
sources.write_text("")
(sources.parent / "sources.list.d").mkdir(exist_ok=True)
(sources.parent / "sources.list.d/base.list").write_text(
    (share / "debian.list").read_text().replace(" main\n", " main non-free-firmware\n"))
shutil.copyfile(sources.parent / "sources.list.d/base.list", share / "drivers.list")
desktop = runpy.run_path("tools/reference/bin/fuyi-desktop", run_name="fondos")
for name in desktop["THEMES"]:
    desktop["landscape"](2560, 1440, name).write_to_png(str(share / (name + ".png")))

# Las vistas se generan una sola vez. El reloj nunca lee los originales de alta resolución.
views = share / "vistas"
views.mkdir()
with (share / "fondos.tsv").open(encoding="utf-8") as stream:
    for filename, *_ in csv.reader(stream, delimiter="\t"):
        source = str(share / filename)
        _, w, h = GdkPixbuf.Pixbuf.get_file_info(source)
        scale = max(208/w, 117/h)
        image = GdkPixbuf.Pixbuf.new_from_file_at_scale(source, round(w*scale), round(h*scale), False)
        pix = image.new_subpixbuf((image.get_width()-208)//2, (image.get_height()-117)//2, 208, 117)
        # La zona superior central determina el contraste y el tono de las tarjetas.
        sky = pix.new_subpixbuf(76, 7, 56, 18).scale_simple(1, 1, GdkPixbuf.InterpType.BILINEAR)
        r, g, b = sky.get_pixels()[:3]
        light = .2126*r + .7152*g + .0722*b > 145
        base = 51 if light else 212
        mean = (r+g+b)/3
        rgb = [max(18, min(255, round(base + .65*(v-mean)))) for v in (r,g,b)]
        (views / (Path(filename).stem + ".color")).write_text("#" + bytes(rgb).hex())
        pix.savev(str(views / (Path(filename).stem + ".jpg")), "jpeg", ["quality"], ["90"])
        # Suavizar el paisaje detrás de los iconos sin cargar el original en cada apertura.
        soft = pix.scale_simple(42, 24, GdkPixbuf.InterpType.HYPER)
        soft = soft.scale_simple(768, 432, GdkPixbuf.InterpType.HYPER)
        soft.savev(str(views / (Path(filename).stem + "-apps.jpg")), "jpeg", ["quality"], ["94"])

conf = home / "xfce4/xfconf/xfce-perchannel-xml"
(conf / "xfce4-desktop.xml").write_text("""<channel name="xfce4-desktop" version="1.0">
  <property name="desktop-menu" type="empty">
    <property name="show" type="bool" value="true"/>
    <property name="show-icons" type="bool" value="true"/>
  </property>
  <property name="desktop-icons" type="empty">
    <property name="style" type="int" value="2"/>
    <property name="file-icons" type="empty">
      <property name="show-home" type="bool" value="false"/>
      <property name="show-filesystem" type="bool" value="false"/>
      <property name="show-trash" type="bool" value="false"/>
      <property name="show-removable" type="bool" value="false"/>
    </property>
  </property>
</channel>""")
ventanas.render(root / "usr/share/themes/Fuyi/xfwm4")
ventanas.render(root / "usr/share/themes/Fuyi-dark/xfwm4", dark=True)
ventanas.configure(conf)
# El valor de respaldo de xfdesktop 4.20 se usa antes de iniciar xfconf.
fallback = root / "usr/share/backgrounds/xfce/xfce-x.svg"
fallback.parent.mkdir(parents=True)
# El escritorio inicial no necesita decodificar la foto de cámara de 6 MB.
inicio = views / "inicio"
inicio.mkdir()
wall = GdkPixbuf.Pixbuf.new_from_file_at_scale(str(share / "FitzRoy.jpg"), 2560, -1, True)
wall.savev(str(inicio / "FitzRoy.jpg"), "jpeg", ["quality"], ["94"])
fallback.symlink_to("/usr/local/share/fuyi/vistas/inicio/FitzRoy.jpg")
settings = conf / "xsettings.xml"
settings.write_text(settings.read_text().replace("Papirus", "FuyiOS"))
style = ET.parse(settings)
gtk = style.find("property[@name='Gtk']")
ET.SubElement(gtk, "property", name="DecorationLayout", type="string", value=":minimize,maximize,close")
style.write(settings, encoding="utf-8", xml_declaration=True)
panel_file = conf / "xfce4-panel.xml"
panel = ET.parse(panel_file)
panels = panel.find("property[@name='panels']")
plugins = panel.find("property[@name='plugins']")
menu = plugins.find("property[@name='plugin-1']")
ET.SubElement(menu, "property", name="button-title", type="string", value="FuyiOS")
ET.SubElement(menu, "property", name="button-icon", type="string", value="/usr/local/share/fuyi/icons/monte.svg")
top = panels.find("property[@name='panel-1']/property[@name='plugin-ids']")
recursos.install(root)
cursor.install(root)
tema.install(root)
# XFCE carga el icono del menú como una superficie sin tinte de GTK.
# Los dos acabados salen del mismo dibujo vectorial.
brand = share / "originales/monte.svg"
shutil.copyfile(brand, share / "icons/monte.svg")
(share / "icons/monte-blanco.svg").write_text(
    brand.read_text().replace('color="#000000"', 'color="#ffffff"')
)
catalogo.compile_store(share)
instalador.preparar(root, Path(sys.argv[2]) if len(sys.argv)>2 else None)
modules = root / "usr/share/xfce4/panel/plugins"
modules.mkdir(parents=True, exist_ok=True)
(modules / "fuyibarra.desktop").write_text("""[Xfce Panel]
Type=X-XFCE-PanelPlugin
Name=Barra de FuyiOS
Comment=Menús y accesos del escritorio
Icon=preferences-desktop
X-XFCE-Module=fuyibarra
X-XFCE-Internal=TRUE
X-XFCE-API=2.0
""")
for index, name in [(22, "notification-plugin"), (23, "fuyibarra"), (29, "fuyibarra"),
                    (24, "fuyibarra"), (25, "fuyibarra"), (26, "fuyibarra")]:
    ET.SubElement(plugins, "property", name=f"plugin-{index}", type="string", value=name)
top.clear()
top.attrib.update(name="plugin-ids", type="array")
plugins.remove(plugins.find("property[@name='plugin-9']"))
for index in (1, 23, 3, 4, 5, 22, 26, 24, 25, 6):
    ET.SubElement(top, "value", type="int", value=str(index))
clock = plugins.find("property[@name='plugin-6']")
for name, typ, value in [("digital-layout", "uint", "3"), ("digital-time-format", "string", "%a %-d   %H:%M"),
                          ("digital-time-font", "string", "Inter Medium 10")]:
    ET.SubElement(clock, "property", name=name, type=typ, value=value)
bar = panels.find("property[@name='panel-1']")
bar.find("property[@name='size']").set("value", "30")
ET.SubElement(bar, "property", name="icon-size", type="uint", value="18")
tray = plugins.find("property[@name='plugin-4']")
ET.SubElement(tray, "property", name="icon-size", type="int", value="18")
ET.SubElement(tray, "property", name="symbolic-icons", type="bool", value="true")
ET.SubElement(tray, "property", name="single-row", type="bool", value="true")

(conf / "xfce4-notifyd.xml").write_text("""<channel name="xfce4-notifyd" version="1.0">
  <property name="notification-log" type="bool" value="true"/>
  <property name="log-max-size-enabled" type="bool" value="true"/>
  <property name="log-max-size" type="uint" value="50"/>
  <property name="do-not-disturb" type="bool" value="false"/>
</channel>""")
panels.insert(1, ET.Element("value", type="int", value="2"))
ET.SubElement(plugins, "property", name="plugin-28", type="string", value="showdesktop")
dock = ET.SubElement(panels, "property", name="panel-2", type="empty")
for key, typ, value in [
    ("position", "string", "p=10;x=0;y=0"), ("position-locked","bool","true"),
    ("length", "double", "1"), ("length-adjust", "bool", "true"),
    ("size", "uint", "56"), ("autohide-behavior", "uint", "0")
]:
    ET.SubElement(dock, "property", name=key, type=typ, value=value)
ids = ET.SubElement(dock, "property", name="plugin-ids", type="array")
# Un solo módulo ordena juntos los accesos de fábrica y las apps abiertas.
ET.SubElement(ids, "value", type="int", value="27")
ET.SubElement(plugins, "property", name="plugin-27", type="string", value="fuyibarra")
for i, (name, icon, cmd) in enumerate([
    ("Aplicaciones","apps","/usr/local/bin/fuyi-aplicaciones"),
    ("Archivos","files","thunar"),
    ("Internet","web","/usr/local/bin/fuyi-tienda --web"),
    ("Editor","edit","/usr/local/bin/fuyi-tienda --texto"),
    ("Terminal","terminal","/usr/local/bin/xfce4-terminal"),
    ("Notas","notes","xfce4-notes"),
    ("Apps Lib","store","/usr/local/bin/fuyi-tienda"),
    ("Creator","fuyi","/usr/local/bin/fuyi"),
    ("Personalizar","wall","/usr/local/bin/fuyi-fondo --elegir"),
    ("Centro de control","settings","/usr/local/bin/fuyi-control"),
    ("Papelera","trash","thunar trash:///"),
], 11):
    # Reservar los identificadores 21–25 para los módulos de la barra superior.
    if i >= 21:
        i += 5
    folder = home / f"xfce4/panel/launcher-{i}"
    folder.mkdir(parents=True)
    link = folder / "fuyi.desktop"
    if icon == "terminal":
        icon = "originales/xfce4-terminal" if (share / "originales/xfce4-terminal.svg").is_file() else "blank"
    else:
        icon = "icons/" + icon
    link.write_text(f"[Desktop Entry]\nType=Application\nName={name}\nIcon=/usr/local/share/fuyi/{icon}.svg\nExec={cmd}\n")
    link.chmod(0o755)
ET.indent(panel)
panel.write(panel_file, encoding="utf-8", xml_declaration=True)
(home / "gtk-3.0").mkdir()
# GTK carga la paleta por separado. Cambiar la barra no reescribe el CSS del usuario.
gtk_dir = home / "gtk-3.0"
for name in ("metal", "glass-light", "glass-dark"):
    shutil.copyfile(f"live/barra/{name}.css", share / f"topbar-{name}.css")
shutil.copyfile("live/barra/tareas.css", share / "topbar-tareas.css")
shutil.copyfile(share / "topbar-metal.css", gtk_dir / "barra.css")
(gtk_dir / "gtk.css").write_text(
    '@import url("barra.css");\n' + Path("live/sistema.css").read_text() + Path("live/barra.css").read_text()
)
