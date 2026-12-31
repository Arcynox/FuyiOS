import sys
sys.dont_write_bytecode = True
sys.path.insert(0, "tools/reference/bin")
import os
import runpy
import tempfile
from pathlib import Path
from xml.etree import ElementTree

root = Path("config/includes.chroot")
for xml in root.rglob("*.xml"):
    ElementTree.parse(xml)
os.environ["FUYI_DEMO"] = "1"
app = runpy.run_path(str(Path("tools/reference/bin") / "fuyi"), run_name="fuyi")
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / "creator.json"
    save = app["save_group"]
    save(path, " Trabajo ", ["editor.desktop"])
    for name, ids in [("", ["a"]), ("Prueba", []), ("Trabajo", ["b"])]:
        try:
            save(path, name, ids)
        except ValueError:
            continue
        raise AssertionError(name)
    assert app["load_groups"](path) == {"Trabajo": ["editor.desktop"]}
    if app["Gtk"].init_check()[0]:
        app["Home"].__init__.__globals__["FILE"] = path
        window = app["Home"]()
        window.show_all()
        assert window.tabs.get_n_pages() == 3
        from gi.repository import Gdk
        window.tabs.set_current_page(1)
        event = Gdk.Event.new(Gdk.EventType.KEY_PRESS)
        event.keyval = Gdk.KEY_f
        event.state = Gdk.ModifierType.CONTROL_MASK
        window.emit("key-press-event", event)
        assert window.tabs.get_current_page() == 0 and window.get_focus() == window.search
        window.schedule.start("Trabajo", 1, True)
        assert window.close_requested() and not window.get_visible()
        window.show_all()
        window.remove_group("Trabajo")
        assert not window.schedule.active
        window.destroy()
        assert app["load_groups"](path) == {}
        print("Interfaz OK")
    elif os.getenv("FUYI_REQUIRE_GUI"):
        raise RuntimeError("GTK sin pantalla")
print("XML y Creator OK")

desktop = runpy.run_path(str(Path("tools/reference/bin") / "fuyi-desktop"), run_name="harbour")
for theme in desktop["THEMES"]:
    assert desktop["landscape"](800, 600, theme).get_width() == 800
if app["Gtk"].init_check()[0]:
    with tempfile.TemporaryDirectory() as folder:
        desktop["Desktop"].read.__globals__["CONFIG"] = Path(folder) / "desktop.ini"
        window = desktop["Desktop"]()
        window.show_all()
        window.toggle(app["Gtk"].CheckButton(active=False), "Notas")
        assert not window.widgets["Notas"].get_visible()
        window.save("Paisaje", "Glaciar")
        window.destroy()
        restored = desktop["Desktop"]()
        restored.show_all()
        assert restored.theme == "Glaciar"
        assert not restored.widgets["Notas"].get_visible()
        restored.destroy()
        print("Harbour y preferencias OK")

# La sesión de la ISO debe ejecutar XFCE y sus lanzadores nativos.
import subprocess
import sys
with tempfile.TemporaryDirectory() as folder:
    layer = Path(folder) / "layer"
    subprocess.run([sys.executable, "live/preparar.py", str(layer)], check=True)
    subprocess.run(["bash", "tests/native.sh", str(layer / "usr/local")], check=True)
    # Mantener los casos históricos con una copia separada, nunca en la capa instalada.
    import shutil
    reference = Path(folder) / "reference"
    shutil.copytree("tools/reference/bin", reference / "bin")
    (reference / "share").symlink_to(layer / "usr/local/share")
    home = layer / "etc/skel/.config"
    desktop_icons = ElementTree.parse(next(home.rglob("xfce4-desktop.xml"))).find("property[@name='desktop-icons']")
    assert desktop_icons.find("property[@name='style']").get("value") == "2"
    assert all(prop.get("value") == "false" for prop in desktop_icons.findall("property[@name='file-icons']/property"))
    actions = {a.findtext("name"): a for a in ElementTree.parse(home / "Thunar/uca.xml").findall("action")}
    for label, mode in [("Vista rápida", "vista"), ("Reducir peso de imagen…", "reducir")]:
        assert actions[label].findtext("command") == f"/usr/local/bin/fuyi-acciones {mode} %f"
    assert actions["Renombrar archivos…"].findtext("command") == "thunar --bulk-rename %F"
    assert actions["Comprimir…"].findtext("command") == "/usr/local/bin/fuyi-acciones comprimir %F"
    assert actions["Comprimir…"].find("directories") is not None
    convert = actions["Convertir imagen…"]
    assert convert.findtext("command") == "/usr/local/bin/fuyi-acciones convertir %f"
    assert convert.find("image-files") is not None and convert.find("directories") is None
    assert " non-free" not in (layer / "usr/local/share/fuyi/debian.list").read_text()
    assert (layer / "usr/local/share/fuyi/rar.list").read_text().strip() == "deb https://deb.debian.org/debian trixie non-free"
    panel = ElementTree.parse(next(home.rglob("xfce4-panel.xml")))
    assert len(panel.findall("./property[@name='panels']/value")) == 2
    dock_ids = panel.findall(".//property[@name='panel-2']/property[@name='plugin-ids']/value")
    assert [node.get("value") for node in dock_ids] == ["27"]
    assert len(list(home.glob("xfce4/panel/launcher-*/*.desktop"))) == 11
    for shortcut in ("xfce4-mail-reader", "xfce4-file-manager", "xfce4-web-browser", "xfce4-terminal-emulator", "vim"):
        assert "Hidden=true" in (home.parent / ".local/share/applications" / (shortcut + ".desktop")).read_text()
    assert "Hidden=true" in (home / "autostart/xfce4-notes-autostart.desktop").read_text()
    assert (layer / "usr/local/share/fuyi/drivers.list").read_text() == (layer / "usr/local/share/fuyi/debian.list").read_text().replace(" main\n", " main non-free-firmware\n")
    assert "file:/run/live" not in (layer / "etc/apt/sources.list").read_text()
    assert "--session" not in (home / "autostart/fuyi-desktop.desktop").read_text()
    assert (layer / "usr/local/share/fuyi/Anochecer.png").is_file()
    from gi.repository import GdkPixbuf
    icons = set()
    for launcher in home.glob("xfce4/panel/launcher-*/*.desktop"):
        icon = next(line[5:] for line in launcher.read_text().splitlines() if line.startswith("Icon="))
        image = GdkPixbuf.Pixbuf.new_from_file_at_scale(str(layer / icon.lstrip("/")), 64, 64, True)
        assert image.get_width() == image.get_height() == 64
        icons.add(icon)
    assert len(icons) == 11
    from iconos import tema as tema_iconos, MARCAS
    assert {p.stem for p in MARCAS.glob("*.png")} == tema_iconos.BRANDS
    theme = layer / "usr/share/icons/FuyiOS"
    assert "Inherits=Adwaita,hicolor" in (theme / "index.theme").read_text()
    assert not tema_iconos.APLICACIONES & tema_iconos.BRANDS
    for key in tema_iconos.APLICACIONES:
        assert key in tema_iconos.NAMES
        assert "<image" not in tema_iconos.svg(key, True)
    for alias, key in tema_iconos.EQUIVALENTES.items():
        assert tema_iconos.svg(alias) == tema_iconos.svg(key)
    for key in tema_iconos.NAMES:
        for variant, side in (("compactos", 32), ("grandes", 160)):
            icon = theme / variant / ("fuyi-" + key + ".svg")
            assert icon.resolve().is_relative_to(layer)
            pix = GdkPixbuf.Pixbuf.new_from_file_at_scale(str(icon), side, side, True)
            assert pix.get_width() == pix.get_height() == side
            assert pix.get_has_alpha() and pix.get_pixels()[3] == 0
    # Cada paleta tiene arte compacto y grande. Las marcas se heredan del tema original.
    from iconos import duotono
    assert len((layer / "usr/local/share/fuyi/tonos.tsv").read_text().splitlines()) == len(duotono.TONOS)
    assert {"Rojo","Naranja","Amarillo","Lima","Bosque"} <= duotono.TONOS.keys()
    for tono in duotono.TONOS:
        assert duotono.FIJOS["Invertido-" + tono] == duotono.FIJOS["Oscuro-" + tono][::-1]
    for estilo in ("Color", "Blanco", "Oscuro", "Invertido"):
        for key in tema_iconos.APLICACIONES | {"files", "trash", "trash-full"}:
            dibujos = {(theme.parent / f"FuyiOS-{estilo}-{tono}" / "compactos" /
                        f"fuyi-{key}.svg").read_bytes() for tono in duotono.TONOS}
            assert len(dibujos) == len(duotono.TONOS), (estilo, key)
    variantes = list(theme.parent.glob("FuyiOS-Fondo-*"))
    assert len(variantes) == 11
    assert 'value="FuyiOS"' in next(home.rglob("xsettings.xml")).read_text()
    assert len({(v / "compactos/fuyi-files.svg").read_bytes() for v in variantes}) > 1
    for variante in variantes + [theme.parent / ("FuyiOS-" + k) for k in duotono.FIJOS]:
        assert "Inherits=FuyiOS," in (variante / "index.theme").read_text()
        for k in tema_iconos.NAMES:
            for tam in ("compactos", "grandes"):
                archivo = variante / tam / ("fuyi-" + k + ".svg")
                if k in tema_iconos.BRANDS or k == "fuyios":
                    assert not archivo.exists()
                else:
                    assert archivo.is_file()
        muestra = variante / "compactos/fuyi-preferences-system-notifications.svg"
        dibujo = GdkPixbuf.Pixbuf.new_from_file_at_scale(str(muestra), 40, 40, True)
        assert dibujo.get_pixels()[3] == 0
        assert dibujo.get_pixels()[20*dibujo.get_rowstride()+20*4+3] == 255
    # La tienda, el tema y Harbour comparten el logo de cada marca.
    share = layer / "usr/local/share/fuyi"
    # Las ubicaciones no reciben el marco de las apps. El vacío alrededor de
    # la pestaña, la boca del cesto y el reloj es transparente a ambas escalas.
    for modo in ("FuyiOS","FuyiOS-Fondo-FitzRoy","FuyiOS-Blanco-Rojo","FuyiOS-Oscuro-Azul","FuyiOS-Invertido-Rosa"):
        for tam,lado in (("compactos",32),("grandes",128)):
            def imagen_tema(clave):
                archivo = theme.parent / modo / tam / (("fuyi-" if clave in tema_iconos.NAMES else "")+clave+".svg")
                return GdkPixbuf.Pixbuf.new_from_file_at_scale(str(archivo),lado,lado,True).get_pixels()
            for clave in ("files","trash","clock","settings","xfce4-terminal"):
                pixeles = imagen_tema(clave)
                if clave in ("files", "trash"):
                    assert pixeles[4*(lado*(lado//16)+lado*3//4)+3] == 0
                else:
                    assert pixeles[4*(lado*(lado//2)+lado//2)+3] > 240
                assert sum(a>128 for a in pixeles[3::4]) > lado*lado//4
            assert imagen_tema("folder") == imagen_tema("files")
            assert imagen_tema("user-trash-full") != imagen_tema("user-trash")
            assert imagen_tema("folder-pictures") != imagen_tema("folder-documents")
    assert {"firefox-esr", "inkscape"} <= tema_iconos.BRANDS
    for key in tema_iconos.BRANDS:
        logo = tema_iconos.brand_image(key)
        original = (share / "originales" / (key + ".svg")).read_text()
        assert logo in original and logo in (share / "compactos" / (key + ".svg")).read_text()
        if (share / "tienda" / (key + ".svg")).exists():
            assert original == (share / "tienda" / (key + ".svg")).read_text()
    assert (share / "icons/web.svg").read_bytes() == (share / "originales/firefox-esr.svg").read_bytes()
    assert any("Exec=/usr/local/bin/fuyi-aplicaciones" in launcher.read_text()
               for launcher in home.glob("xfce4/panel/launcher-*/*.desktop"))
    assert "cmd=/usr/local/bin/fuyi-buscar" in (layer / "usr/local/bin/fuyi-fondo").read_text()
    network = (home / "autostart/nm-applet.desktop").read_text()
    assert network.index("org.kde.StatusNotifierWatcher") < network.index("nm-applet --indicator")
    for name in ("powershell", "code-insiders"):
        repo = (layer / ("usr/local/share/fuyi/" + name + ".list")).read_text()
        assert "https://packages.microsoft.com/" in repo
        key = repo.split("signed-by=/", 1)[1].split("]", 1)[0]
        assert (layer / key).read_text().startswith("-----BEGIN PGP PUBLIC KEY BLOCK-----")
    plugin_names = [item.get("name") for item in panel.findall("./property[@name='plugins']/property")]
    assert len(plugin_names) == len(set(plugin_names))
    terminal = ElementTree.parse(next(home.rglob("xfce4-terminal.xml")))
    assert len(terminal.find("property[@name='color-palette']").get("value").split(";")) == 16
    assert terminal.find("property[@name='misc-show-unsafe-paste-dialog']").get("value") == "true"
    print("Capa XFCE e iconos OK")
    theme = layer / "usr/share/themes/Fuyi/xfwm4"
    wm = ElementTree.parse(next(home.rglob("xfwm4.xml")))
    assert wm.find(".//property[@name='theme']").get("value") == "Fuyi"
    assert wm.find(".//property[@name='restore_on_move']").get("value") == "true"
    for prop in ("mousewheel_rollup", "scroll_workspaces"):
        assert wm.find(f".//property[@name='{prop}']").get("value") == "false"
    shortcuts = ElementTree.parse(next(home.rglob("xfce4-keyboard-shortcuts.xml")))
    for direction in ("Left", "Right", "Up", "Down"):
        key = shortcuts.find(f".//property[@name='<Super>{direction}']")
        assert key.get("value") == f"tile_{direction.lower()}_key"
    release = (layer / "etc/os-release").read_text()
    assert release == (layer / "usr/lib/os-release").read_text()
    assert f'PRETTY_NAME="FuyiOS {Path("VERSION").read_text().strip()}"' in release
    assert "Name=FuyiOS\n" in (layer / "usr/share/xsessions/xfce.desktop").read_text()
    for launcher in (layer / "usr/local/share/applications").glob("*.desktop"):
        for line in launcher.read_text().splitlines():
            if line.startswith(("Name=", "Comment=")):
                assert not any(word in line.lower() for word in ("xfce", "debian")), line
    assert wm.find(".//property[@name='wrap_windows']").get("value") == "false"
    assert wm.find(".//property[@name='double_click_action']").get("value") == "maximize"
    assert wm.find(".//property[@name='button_layout']").get("value") == "|HMC"
    settings = ElementTree.parse(next(home.rglob("xsettings.xml")))
    assert settings.find(".//property[@name='DecorationLayout']").get("value") == ":minimize,maximize,close"
    tiles = list(theme.glob("*.xpm"))
    assert len(tiles) == 60
    for tile in tiles:
        image = GdkPixbuf.Pixbuf.new_from_file(str(tile))
        assert image.get_has_alpha()
    fallback = layer / "usr/share/backgrounds/xfce/xfce-x.svg"
    assert (layer / str(fallback.readlink()).lstrip("/")).is_file()

    # Simular las utilidades de la sesión sin modificar el escritorio anfitrión.
    fake = Path(folder) / "bin"
    fake.mkdir()
    for cmd, body in {
        "zenity": 'echo "$OPTION"',
        "xrandr": 'echo "Virtual-1 connected"',
        "xfdesktop": "exit 0",
        "xfce4-panel": 'echo "$*" >> "$HOME/reinicios"',
        "xfconf-query": """
if [ "$4" = "/Net/IconThemeName" ] && [ "$#" -eq 4 ]; then
    echo "$ICONOS"
elif [ "$3" = "-l" ]; then
    if [ "$ICONOS" = "restaurado" ]; then
        for n in 0 1 2 3; do
            echo "/backdrop/screen0/monitorVirtual-1/workspace$n/last-image   $FUYI_DATA/Aurora.png"
        done
    else
        echo '/backdrop/screen0/monitorVirtual1/workspace0/last-image'
    fi
else
    echo "$*"
fi""",
    }.items():
        path = fake / cmd
        path.write_text("#!/bin/sh\n" + body + "\n")
        path.chmod(0o755)

    def personalize(option, iconos="FuyiOS-Fondo-FitzRoy"):
        env = dict(os.environ, HOME=folder, XDG_CONFIG_HOME=str(home), FUYI_DATA=str(layer / "usr/local/share/fuyi"),
                   OPTION=option, ICONOS=iconos, PATH=f"{fake}:/usr/bin:/bin")
        args = [str(layer / "usr/local/bin/fuyi-fondo")]
        if option in ("Aurora", "Bariloche", "FitzRoy", "Iguazu", "Taton", "Junin", "Jaaukanigas"):
            args.extend(["--aplicar", option])
        elif option.startswith("dock:"):
            args.extend(["--disposicion", option.split(":")[1]])
        elif option.startswith("quick:"):
            args.extend(["--ajuste",option.split(":")[1]])
        elif option:
            args.append("--elegir")
        return subprocess.check_output(args, env=env, text=True)

    assert "Adwaita-dark" in personalize("quick:Oscura")
    assert "EnableAnimations" in personalize("quick:Reducidos")
    assert "last-image" not in personalize("")
    assert "FuyiOS-Fondo-Aurora" in personalize("Aurora")
    assert "/Net/IconThemeName" not in personalize("Aurora", "FuyiOS-Color-Rojo")
    assert personalize("Aurora").count("Aurora.png") == 5
    assert "Aurora.png" in personalize("")
    assert "last-image" not in personalize("", "restaurado")
    assert personalize("Bariloche").count("Bariloche.jpg") == 5
    assert "Bariloche.jpg" in personalize("")
    assert personalize("FitzRoy").count("FitzRoy.jpg") == 5
    gallery = runpy.run_path(str(reference / "bin/fuyi-fondos"), run_name="fondos")
    views = layer / "usr/local/share/fuyi/vistas"
    colors = [bytes.fromhex(f.read_text()[1:]) for f in views.glob("*.color")]
    for name in ("Iguazu", "Taton", "Junin", "Jaaukanigas"):
        assert personalize(name).count(name + ".jpg") == 5
    assert len(colors) == 11 and min(c[1] for c in colors) < 128 < max(c[1] for c in colors)
    assert len(list(views.glob("*-apps.jpg"))) == len(gallery["ITEMS"]) == 11
    assert sum(item[4] == "CC0 1.0" for item in gallery["ITEMS"]) == 8
    assert fallback.readlink().name == "FitzRoy.jpg"
    if app["Gtk"].init_check()[0]:
        # Las pruebas de paisajes terminan en Jaaukanigas. Restaurar el fondo inicial antes de abrir GTK.
        personalize("FitzRoy")
        gallery["Gallery"].__init__.__globals__["PREF"] = home / "fuyi/paisaje"
        chooser = gallery["Gallery"]()
        chooser.show_all()
        assert not chooser.apply.get_sensitive()
        chooser.flow.select_child(chooser.flow.get_child_at_index(2))
        assert chooser.apply.get_sensitive() and "Papa Pic" in chooser.credit.get_text()
        chooser.flow.select_child(chooser.flow.get_child_at_index(5))
        assert not chooser.source.get_visible()
        chooser.destroy()
    assert "Adwaita-dark" in personalize("Oscura")
    assert "Fuyi-dark" in personalize("quick:Oscura")
    assert "string -s Fuyi" in personalize("Clara")
    import configparser
    for variant in ("Fuyi", "Fuyi-dark"):
        frames = layer / "usr/share/themes" / variant / "xfwm4"
        assert len(list(frames.glob("*.xpm"))) == 60
        colors = configparser.ConfigParser()
        colors.read_string("[theme]\n" + (frames / "themerc").read_text())
        for state in ("active", "inactive"):
            bg = GdkPixbuf.Pixbuf.new_from_file(str(frames / f"title-3-{state}.xpm")).get_pixels()[:3]
            fg = bytes.fromhex(colors["theme"][state + "_text_color"][1:])
            assert abs(sum(bg)-sum(fg)) > 240
    assert "uint -s 42" in personalize("Compacto")
    assert personalize("Reducidos").count("bool -s false") == 2
    assert personalize("Suaves").count("bool -s true") == 2
    gtk_css = home / "gtk-3.0/gtk.css"
    palette = home / "gtk-3.0/barra.css"
    preference = home / "fuyi/barra"
    restarts = Path(folder) / "reinicios"
    base_css = gtk_css.read_text()
    assert '@import url("barra.css")' in base_css
    assert palette.read_bytes() == (layer / "usr/local/share/fuyi/topbar-metal.css").read_bytes()
    symbols = layer / "usr/local/share/fuyi/icons"
    logos = []
    for variant, ink in (("monte", 0), ("monte-blanco", 255)):
        file = symbols / f"{variant}.svg"
        assert "<image" not in file.read_text()
        icon = GdkPixbuf.Pixbuf.new_from_file_at_scale(str(file), 18, 18, True)
        assert icon.get_has_alpha() and icon.get_width() == 18
        pixels = icon.get_pixels()
        assert {tuple(pixels[i:i+3]) for i in range(0, len(pixels), 4) if pixels[i+3] == 255} == {(ink,)*3}
        assert 0 in pixels[3::4]
        logos.append(pixels[3::4])
    assert logos[0] == logos[1]
    for choice, style in (("Vidrio blanco", "glass-light"), ("quick:glass-dark", "glass-dark"),
                          ("quick:Barra metalica", "metal")):
        symbol = "monte-blanco" if style == "glass-dark" else "monte"
        assert f"/plugins/plugin-1/button-icon -n -t string -s {symbols}/{symbol}.svg" in personalize(choice)
        assert preference.read_text().strip() == style
        assert palette.read_bytes() == (layer / f"usr/local/share/fuyi/topbar-{style}.css").read_bytes()
        assert gtk_css.read_text() == base_css
        if app["Gtk"].init_check()[0]:
            app["Gtk"].CssProvider().load_from_path(str(gtk_css))
    personalize("")
    assert restarts.read_text().splitlines() == ["-r"] * 3
    palette.unlink()
    personalize("")
    assert palette.read_bytes() == (layer / "usr/local/share/fuyi/topbar-metal.css").read_bytes()
    assert restarts.read_text().splitlines() == ["-r"] * 4
    try:
        personalize("quick:../inexistente")
        raise AssertionError("Se aceptó un estilo desconocido")
    except subprocess.CalledProcessError as error:
        assert error.returncode == 2
    assert preference.read_text().strip() == "metal"
    # La ausencia de una paleta debe dejar el último estilo utilizable.
    missing = layer / "usr/local/share/fuyi/topbar-glass-light.css"
    saved = missing.read_bytes()
    missing.unlink()
    try:
        personalize("quick:glass-light")
        raise AssertionError("Se aplicó una paleta inexistente")
    except subprocess.CalledProcessError as error:
        assert error.returncode == 1
    finally:
        missing.write_bytes(saved)
    assert preference.read_text().strip() == "metal"
    assert palette.read_bytes() == (layer / "usr/local/share/fuyi/topbar-metal.css").read_bytes()
    assert restarts.read_text().splitlines() == ["-r"] * 4
    for mode in ("izquierda", "derecha", "tareas", "abajo"):
        calls = personalize("dock:" + mode)
        if mode == "tareas":
            assert "/panels/panel-1/plugin-ids -a -t int -s 29 -t int -s 24" in calls
            assert "/panels -a -t int -s 1\n" in calls
            assert "/panels/panel-1/size -n -t uint -s 42" in calls
            assert palette.read_bytes() == (layer / "usr/local/share/fuyi/topbar-tareas.css").read_bytes()
        if mode == "abajo":
            assert "/panels -a -t int -s 1 -t int -s 2" in calls
            assert palette.read_bytes() == (layer / "usr/local/share/fuyi/topbar-metal.css").read_bytes()
        assert (home / "fuyi/disposicion").read_text().strip() == mode
    assert restarts.read_text().splitlines() == ["-r"] * 8
    import struct
    from live import cursor
    for name, (tip, aliases) in cursor.SHAPES.items():
        path = layer / "usr/share/icons/FuyiCursor/cursors" / name
        data = path.read_bytes()
        assert data[:4] == b"Xcur"
        for i, size in enumerate(cursor.SIZES):
            kind, nominal, offset = struct.unpack_from("<3I", data, 16+i*12)
            assert (kind, nominal) == (cursor.IMAGE, size)
            assert struct.unpack_from("<4I", data, offset+16) == (
                size, size, *(round(v*size/24) for v in tip))
            assert offset+36+4*size*size <= len(data)
        for alias in aliases.split():
            assert (path.parent / alias).samefile(path)
    print("Tema XFWM y personalización OK")

    news = runpy.run_path(str(reference / "bin/fuyi-novedades"), run_name="news")
    changelog = (news["SHARE"] / "CHANGELOG.md").read_text()
    assert changelog == Path("CHANGELOG.md").read_text()
    versions = news["releases"](changelog)
    current = Path("VERSION").read_text().strip()
    assert next(iter(versions)) == current
    assert list(versions) == sorted(versions, key=lambda v: tuple(map(int, v.split("."))), reverse=True)
    assert len(versions) == changelog.count("\n## ")
    top = panel.findall(".//property[@name='panel-1']/property[@name='plugin-ids']/value")
    assert panel.find(".//property[@name='panel-1']/property[@name='size']").get("value") == "30"
    assert panel.find(".//property[@name='panel-1']/property[@name='icon-size']").get("value") == "18"
    assert panel.find(".//property[@name='panel-2']/property[@name='autohide-behavior']").get("value") == "0"
    ids = [item.get("value") for item in top]
    assert "9" not in ids and panel.find(".//property[@value='tasklist']") is None
    assert "21" not in ids and panel.find(".//property[@value='cpugraph']") is None
    assert ids[:4] == ["1", "23", "3", "4"]
    assert (layer / "etc/X11/Xsession.d/55fuyi-glass").is_file()
    for index in ("23", "24", "25", "26"):
        assert ids.count(index) == 1
        assert panel.find(f".//property[@name='plugin-{index}']").get("value") == "fuyibarra"
    assert panel.find(".//property[@name='plugin-6']/property[@name='digital-time-format']").get("value") == "%a %-d   %H:%M"
    from configparser import ConfigParser
    registration = ConfigParser()
    registration.read(layer / "usr/share/xfce4/panel/plugins/fuyibarra.desktop")
    plugin_info = registration["Xfce Panel"]
    assert plugin_info["Type"] == "X-XFCE-PanelPlugin"
    assert plugin_info["X-XFCE-Module"] == "fuyibarra"
    assert plugin_info["X-XFCE-API"] == "2.0"
    for name in ("systray", "pulseaudio", "notification-plugin"):
        plugin = panel.find(f".//property[@value='{name}']")
        assert plugin is not None
        index = plugin.get("name").split("-")[-1]
        assert panel.find(f".//property[@name='panel-1']/property[@name='plugin-ids']/value[@value='{index}']") is not None
    control = runpy.run_path(str(reference / "bin/fuyi-control"), run_name="control")
    assert all(0 <= used <= total for _, used, total, _ in control["resources"]())
    if app["Gtk"].init_check()[0]:
        reader = news["News"](versions, current)
        reader.show_all()
        assert reader.listing.get_selected_row().version == current
        for row in reader.listing.get_children():
            reader.listing.select_row(row)
            assert versions[row.version][1] == reader.detail.get_children()[1].get_text()
        reader.search.set_text("GRAFICO SEGURO")
        assert reader.listing.get_selected_row().version == "0.2.1"
        reader.search.set_text("inexistente-999")
        assert reader.detail.get_children()[0].get_text().startswith("No hay versiones")
        reader.search.set_text("")
        assert reader.listing.get_selected_row().version == current
        reader.destroy()
        calls = []
        def fake_command(args):
            calls.append(args)
            return "false"
        control["Control"].sync.__globals__["command"] = fake_command
        center = control["Control"]()
        center.show_all()
        def test_width(widget, width):
            area = widget.get_allocation()
            area.width = width
            widget.size_allocate(area)
        test_width(center, 390)
        assert center.columns == 1
        test_width(center, 530)
        assert center.columns == 2
        center.mute.clicked()
        center.quiet.clicked()
        assert ["pactl", "set-sink-mute", "@DEFAULT_SINK@", "toggle"] in calls
        assert any("/do-not-disturb" in cmd and cmd[-1] == "true" for cmd in calls)
        assert center.timer is not None
        center.hide()
        assert center.timer is None
        center.destroy()
        print("Interfaz de Novedades y Centro de control OK")
    print("Historial de versiones y panel OK")

    updates = runpy.run_path(str(reference / "bin/fuyi-actualizaciones"), run_name="actualizaciones")
    assert not updates["LIVE"]
    if app["Gtk"].init_check()[0]:
        updater = updates["Updates"]()
        updater.show_all()
        bar, pill = updater.bar.get_allocation(), updater.pill.get_allocation()
        assert (pill.width, pill.height) == (112, 32)
        assert (pill.y-bar.y, bar.x+bar.width-pill.x-pill.width) == (8, 8)
        buttons = updater.pill.get_children()
        assert [button.get_accessible().get_name() for button in buttons] == [
            "Minimizar", "Maximizar", "Cerrar"]
        assert buttons[1] == updater.zoom_button
        assert [b.get_style_context().has_class("quit") for b in buttons] == [False, False, True]
        assert updater.get_titlebar() == updater.bar
        updater.busy = True
        buttons[2].clicked()
        ctx = app["GLib"].MainContext.default()
        while ctx.pending():
            ctx.iteration(False)
        assert updater.get_visible() and (updater.motion is None or updater.mode == "open")
        updater.busy = False
        assert not updater.check.get_sensitive() and not updater.apply.get_sensitive()
        from unittest.mock import Mock
        proc = Mock()
        proc.communicate_utf8_finish.return_value = (True, '{"rows":[["test","1","2"]],"token":"abc"}', "")
        proc.get_successful.return_value = True
        updater.finished(proc, None, True)
        assert len(updater.rows) == 1 and updater.token == "abc"
        updater.destroy()
    print("Interfaz de actualizaciones OK")

    store = runpy.run_path(str(reference / "bin/fuyi-tienda"), run_name="store")
    catalog = store["CATALOG"]
    assert len({a.package for a in catalog}) == len(catalog) >= 16
    assert not {"gnome-mines", "supertuxkart", "0ad"} & {a.package for a in catalog}
    recipe_names = {a.package for a in catalog if a.recipe}
    assert {"btop", "fastfetch", "tty-clock", "cmatrix", "cbonsai", "ninvaders"} <= recipe_names
    assert all(not a.external for a in catalog if a.recipe)
    assert not store["LIVE"]
    assert store["normalized"]("Edición") == "edicion"
    if app["Gtk"].init_check()[0]:
        shop = store["Store"]()
        shop.show_all()
        loop = app["GLib"].MainContext.default()
        while shop.checking:
            loop.iteration(True)
        test_width(shop, 590)
        test_width(shop, 830)
        mail_row = next(row for row in shop.categories.get_children() if row.get_child().get_text() == "Correo")
        shop.categories.select_row(mail_row)
        assert {a.package for a, (row, *_) in shop.rows.items() if row.get_visible()} == {
            a.package for a in catalog if a.category == "Correo"}
        shop.search.set_text("inexistente")
        assert "Sin resultados" in shop.heading.get_text()
        shop.categories.select_row(shop.categories.get_row_at_index(0))
        shop.search.set_text("musica")
        assert {"parole", "spotify", "lmms"} <= {a.package for a, (row, *_) in shop.rows.items() if row.get_visible()}
        shop.search.set_text("")
        shop.installed = {"firefox-esr"}
        shop.categories.select_row(shop.categories.get_row_at_index(1))
        assert [a.package for a, (row, *_) in shop.rows.items() if row.get_visible()] == ["firefox-esr"]
        shop.categories.select_row(shop.categories.get_row_at_index(0))
        shop.rows[catalog[1]][1].clicked()
        assert "ISO" in shop.status.get_text()
        recipe_app = next(a for a in catalog if a.package == "btop")
        shop.rows[recipe_app][1].clicked()
        assert "ISO" in shop.status.get_text()
        shop.destroy()
    print("Catálogo y filtros OK")

from unittest.mock import patch
events = []
schedule = app["Schedule"](events.append, lambda: None, events.append)
with patch.object(app["GLib"], "timeout_add_seconds", return_value=128) as create, \
        patch.object(app["GLib"], "source_remove") as remove:
    schedule.start("Estudio", 5, False)
    create.assert_called_once_with(300, schedule.fire, "Estudio")
    assert not schedule.fire("Estudio") and not schedule.active
    schedule.start("Pausa", 15, True)
    assert schedule.fire("Pausa") and schedule.fire("Pausa")
    schedule.stop("Pausa")
    remove.assert_called_once_with(128)
    assert not schedule.active and events == ["Estudio", "Pausa", "Pausa"]
    for invalid in [0, 2, -1, 1440]:
        try:
            schedule.start("Inválido", invalid, False)
        except ValueError:
            continue
        raise AssertionError(invalid)
    def unavailable(name):
        raise ValueError("Aplicación no disponible")
    schedule.launch = unavailable
    schedule.start("Error", 1, True)
    assert not schedule.fire("Error") and not schedule.active
    assert events[-1] == "Aplicación no disponible"
action = ElementTree.parse(root / "etc/skel/.config/Thunar/uca.xml").find("action")
assert action.findtext("command") == "/usr/local/bin/fuyi --elegir"
assert action.findtext("icon").endswith("fuyi.svg")
print("Temporizadores y acceso contextual de Creator OK")

# El componente 0070-tzdata de la imagen base trunca la zona después del segundo segmento.
for script in ("live/iso.sh", "configurar.sh"):
    assert "timezone=America/Buenos_Aires " in Path(script).read_text()

# Los originales del diseñador se prueban en una capa temporal, sin tocar iconos/simbolos.
from iconos import recursos as iconos, harbour
from live import catalogo
with tempfile.TemporaryDirectory() as tmp:
    layer = Path(tmp)
    source = layer / "svg"
    source.mkdir()
    symbols, names = iconos.check()
    assert {Path(n).stem for n in names} <= set(symbols) | tema_iconos.NAMES.keys()
    catalogo.compile_store(layer)
    rows = [line.split("\t") for line in (layer / "catalogo.tsv").read_text().splitlines()]
    assert [row[:6] for row in rows] == [list(a[:6]) for a in catalog]
    import json
    apps = json.loads((layer / "catalogo.json").read_text())
    assert set(apps) == {row[0] for row in rows}
    sample_recipe = {
        "repo": "https://example.com/demo.git",
        "commit": "0123456789abcdef0123456789abcdef01234567",
        "paquetes": ["make", "git"],
        "pasos": [["make", "-C", "{fuente}", "-j{jobs}"],
                  ["cmake", "-S", "{fuente}", "-B", "{compilacion}",
                   "-DCMAKE_INSTALL_PREFIX={prefijo}"]],
        "ejecutable": "bin/demo",
        "terminal": True,
        "argumentos": ["--demo"],
    }
    normalized = catalogo.normalize_recipe("demo", sample_recipe)
    assert normalized["paquetes"] == ["git", "make"]
    assert normalized["pasos"] == sample_recipe["pasos"]
    invalid_recipes = [
        ("campo", {"extra": True}), ("repo", {"repo": "http://example.com/demo.git"}),
        ("raíz", {"repo": "https://example.com/"}), ("commit corto", {"commit": "abc"}),
        ("commit mayúsculas", {"commit": "A" * 40}), ("paquete", {"paquetes": ["bash"]}),
        ("paquetes tipo", {"paquetes": "make"}), ("sin pasos", {"pasos": []}),
        ("programa", {"pasos": [["sh", "-c", "echo"]]}),
        ("variable", {"pasos": [["make", "{otro}"]]}),
        ("argumento vacío", {"pasos": [["make", ""]]}),
        ("ruta", {"ejecutable": "../demo"}), ("ruta absoluta", {"ejecutable": "/bin/demo"}),
        ("terminal tipo", {"terminal": "true"}),
        ("argumento control", {"argumentos": ["linea\ninvalida"]}),
        ("argumento tipo", {"argumentos": [1]}),
    ]
    for label, change in invalid_recipes:
        try:
            catalogo.normalize_recipe("demo", json.loads(json.dumps(sample_recipe | change)))
        except ValueError:
            pass
        else:
            raise AssertionError(f"Se aceptó receta inválida: {label}")
    mail = {row[0]: row[10] for row in rows if row[2] == "Correo"}
    for key in ("thunderbird", "geary", "evolution", "claws-mail"):
        assert mail[key] == "apt"
    for key in ("betterbird", "tuta-mail", "proton-mail", "mailspring", "fastmail"):
        assert mail[key] == "flatpak"
    assert "Sin ícono publicado" in (layer / "tienda/no-icon.svg").read_text()
    assert "Sin ícono publicado" in (layer / "tienda/musicgen.svg").read_text()
    assert {"steam", "discord", "telegram", "slack", "spotify", "vscode", "vscodium", "clion", "idea", "pycharm"} <= {
        row[0] for row in rows if row[10] == "flatpak"}
    assert {"lmms", "powershell", "code-insiders", "blender", "libreoffice", "shotcut"} <= {
        row[0] for row in rows if row[10] == "apt"}
    for key, appdata in apps.items():
        assert appdata.get("detalle", "").strip()
        metadata = layer / "fichas" / (key + ".json")
        if not metadata.is_file():
            continue
        record = json.loads(metadata.read_text())
        if "votos" in record:
            assert len(record["votos"]) == 5 and all(type(n) is int and n >= 0 for n in record["votos"])
        for idx, url in enumerate(record.get("capturas", [])):
            assert isinstance(url, str) and url and not any(char in url for char in "\r\n\t")
            assert "://" not in url or url.startswith("https://")
            shot = layer / "fichas" / f"{key}-{idx}.img"
            GdkPixbuf.Pixbuf.new_from_file_at_scale(str(shot), 90, 90, True)
    allowed = set((layer / "paquetes.txt").read_text().splitlines())
    assert allowed == {a.package for a in catalog if not a.external and not a.recipe}
    compilation = set((layer / "compilacion.txt").read_text().splitlines())
    assert compilation == set(catalogo.BUILD_PACKAGES)
    assert recipe_names == {"btop", "fastfetch", "tty-clock", "cmatrix", "cbonsai", "ninvaders"}
    rows_by_key = {row[0]: row for row in rows}
    for key in recipe_names:
        app = apps[key]
        assert app["comando"] == f"fuyi-receta abrir {key}"
        assert "web" not in app and "flathub" not in app and "flatpak" not in app
        row = rows_by_key[key]
        assert row[10:] == ["receta", "-", "-"]
        assert key not in allowed
        recipe = json.loads((layer / "recetas" / f"{key}.json").read_text())
        assert recipe["clave"] == key and recipe["commit"] == app["receta"]["commit"]
        assert recipe["ejecutable"] == app["receta"]["ejecutable"]
        assert recipe["terminal"] is True
        assert recipe["paquetes"] == sorted(set(app["receta"]["paquetes"]) | {"git"})
        deps = (layer / "recetas" / f"{key}.deps").read_text().splitlines()
        assert deps == recipe["paquetes"] and set(deps) <= compilation
        assert "git" in deps
    assert "libncurses-dev" in (layer / "recetas" / "tty-clock.deps").read_text().splitlines()
    assert {"chromium", "firefox-esr", "angelfish", "elinks"} <= allowed
    assert {"brave", "tor-browser", "servo"} <= {a.package for a in catalog if a.external}
    expected_custom = {
        "photocraft", "vectorcraft", "filmcraft", "lightcraft", "pdfcraft", "effectcraft",
        "anicraft", "designcraft", "figcraft", "texturecraft", "materialcraft", "soundcraft",
        "wordcraft", "deckcraft", "cadcraft", "gridcraft"}
    custom = {key for key, app in apps.items() if "flatpakref" in app or "flatpak" in app}
    assert custom == expected_custom
    for key in expected_custom:
        app = apps[key]
        assert app["categoria"] == "ArtCraft"
        assert app["web"].startswith("https://getartcraft.com/apps/")
        assert app["flatpakref"].startswith("https://getartcraft.com/apps/")
        assert app["flatpakref"].endswith("-oci.flatpakref")
        assert app["flatpak"].startswith("ai.storyteller.")
        assert "flathub" not in app and "comando" not in app
        assert rows_by_key[key][10:] == ["flatpak", app["flatpak"], app["flatpakref"]]
        assert key not in allowed
    for key, hub in (("sober", "org.vinegarhq.Sober"), ("vinegar", "org.vinegarhq.Vinegar"),
                     ("lutris", "net.lutris.Lutris"), ("bottles", "com.usebottles.bottles"),
                     ("obs-studio", "com.obsproject.Studio")):
        assert apps[key]["flathub"] == hub
        assert rows_by_key[key][10:] == ["flatpak", hub, "-"]
    for row in rows:
        assert len(row) == 13
        if row[10] == "flatpak":
            assert row[11] != "-" and row[0] not in allowed
            if row[0] in expected_custom:
                assert row[12] == apps[row[0]]["flatpakref"]
            else:
                assert row[12] == "-"
        else:
            assert row[12] == "-"
        if row[0] == "brave":
            assert row[10:] == ["flatpak", "com.brave.Browser", "-"]
        if row[0] == "nativefier":
            assert row[10] == "web"
        assert (row[10] == "apt") == (row[0] in allowed)
        if row[8] == "1":
            GdkPixbuf.Pixbuf.new_from_file_at_scale(str(layer / "tienda" / (row[0] + ".svg")), 48, 48, True)
        if row[7] != "-":
            assert row[6] != "0" and (layer / "fichas" / (row[0] + "-0.img")).exists()
            assert "portada" not in apps[row[0]]
            GdkPixbuf.Pixbuf.new_from_file(str(layer / "tienda" / row[7]))
    assert len(names) == 38
    for key in ("audio-volume-high", "network-wired", "video-display", "preferences-system-notifications",
                "preferences-system", "utilities-system-monitor", "system-search-symbolic", "preferences-system-symbolic",
                "fuyi-widgets-symbolic"):
        svg = Path("iconos/simbolos") / (key + ".svg")
        assert "<image" not in svg.read_text()
        assert GdkPixbuf.Pixbuf.new_from_file_at_scale(str(svg), 16, 16, True).get_width() == 16
    from PIL import Image
    from io import BytesIO
    for key in expected_custom:
        with Image.open(Path("iconos/tienda") / (key + ".png")) as image:
            assert image.mode == "RGBA" and image.size == (256, 256)
    for key in ("sober", "vinegar", "lutris", "bottles", "obs-studio"):
        with Image.open(Path("iconos/tienda") / (key + ".png")) as image:
            assert image.mode == "RGBA" and image.size == (128, 128)
    sample = Image.new("RGB", (32, 32), (0, 191, 99))
    sample.paste("white", (4, 4, 28, 28))
    sample.putpixel((16, 16), (0, 191, 99))
    sample.save(layer / "green.png")
    result = Image.open(BytesIO(iconos.png_data(layer / "green.png")))
    assert result.getpixel((0, 0))[3] == 0
    assert result.getpixel((16, 16)) == (0, 191, 99, 255)
    target = layer / "usr/local/share/fuyi/icons"
    target.mkdir(parents=True)
    for key in ("web", "edit", "store", "monte"):
        (target / (key + ".svg")).write_text("reserva")
    entries = layer / "usr/local/share/applications"
    entries.mkdir(parents=True)
    for program in iconos.APPS:
        (entries / (program + ".desktop")).write_text("Icon=anterior\n")
    blank = (root / "usr/local/share/fuyi/blank.svg").read_bytes()
    (target.parent / "blank.svg").write_bytes(blank)
    harbour.render(target)
    iconos.install(layer, source)
    assert (target / "store.svg").read_bytes() == blank
    assert (target / "monte.svg").read_text() == "reserva"
    assert "/fuyi/blank.svg" in (entries / "fuyi-tienda.desktop").read_text()
    assert not list((target.parent / "originales").iterdir())
    (source / "firefox-esr.svg").write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><circle cx="32" cy="32" r="24"/></svg>')
    iconos.install(layer, source)
    assert (target / "web.svg").read_bytes() == (source / "firefox-esr.svg").read_bytes()
    assert (target / "edit.svg").read_bytes() != blank
    ElementTree.parse(target / "edit.svg")
    from fuyi_ui import original
    pix = original("sin-original", 48)
    assert pix.get_width() == pix.get_height() == 48
    assert bytes(pix.get_pixels()[24*pix.get_rowstride()+24*4:][:4]) == bytes([255]*4)
    for name in names:
        size = "30 24" if name == "monte.svg" else "512 512"
        (source / name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {size}"><circle cx="12" cy="12" r="10"/></svg>')
    iconos.install(layer, source)
    for key, alias in iconos.DOCK.items():
        assert (target / (alias + ".svg")).read_bytes() == (source / (key + ".svg")).read_bytes()
    for program, key in iconos.APPS.items():
        assert (entries / (program + ".desktop")).read_text().strip().endswith("/originales/" + key + ".svg")
    assert len(list((target.parent / "originales").glob("*.svg"))) == len(names)
    # PNG con transparencia, incluso cuando existe un SVG del mismo nombre.
    png = GdkPixbuf.Pixbuf.new(GdkPixbuf.Colorspace.RGB, True, 8, 128, 128)
    png.fill(0xff000080)
    png.savev(str(source / "firefox-esr.png"), "png", [], [])
    iconos.install(layer, source)
    assert (target / "web.svg").read_bytes() == (target.parent / "originales/firefox-esr.svg").read_bytes()
    output = GdkPixbuf.Pixbuf.new_from_file(str(target / "web.svg"))
    pos = output.get_rowstride()*32 + 32*4
    assert output.get_pixels()[pos:pos+4] == bytes([255, 0, 0, 128])
    (source / "monte.svg").write_bytes((source / "store.svg").read_bytes())
    try:
        iconos.check(source)
    except ValueError:
        pass
    else:
        raise AssertionError("Se aceptó una marca de proporción incorrecta")
print("Mapa y sustitución de iconos OK")

widgets = runpy.run_path(str(Path("tools/reference/bin") / "fuyi-widgets"), run_name="widgets")
assert widgets["search_key"](" MÚSICA ") == "musica"
assert widgets["snap"](102, [90,100], 0, 120) == 100
assert widgets["snap"](111, [90,100], 0, 120) == 111
prefs = dict(widgets["DEFAULT"], note=True)
for w, h in [(640,480), (800,600), (1280,800), (1920,1080), (1080,1920)]:
    all_on = dict(prefs, **dict.fromkeys(widgets["NAMES"], True))
    boxes, _ = widgets["positions"](w, h, all_on)
    assert set(boxes) == set(widgets["NAMES"]) | {"edit"}
    for key,(x,y,a,b) in boxes.items():
        assert 0 <= x <= w-a and 46 <= y <= h-b-87
        for other,(u,v,c,d) in boxes.items():
            assert key == other or x+a <= u or u+c <= x or y+b <= v or v+d <= y
    tiles, factor = widgets["layout"](w, h, prefs)
    assert max(y+height for x,y,width,height in tiles.values()) * factor <= h-134
    assert 292*factor+16 < (w-392*max(.62,min(w/1160,h/710,1.35)))/2
    for key, (x,y,width,height) in tiles.items():
        for other, (a,b,c,d) in tiles.items():
            assert key == other or x+width <= a or a+c <= x or y+height <= b or b+d <= y
if widgets["Gtk"].init_check()[0]:
    Gtk = widgets["Gtk"]
    with tempfile.TemporaryDirectory() as temp:
        config = Path(temp) / "widgets.json"
        widgets["edit"].__globals__.update(HOME=Path(temp), PREF=config)

        def save_widgets():
            for dialog in Gtk.Window.list_toplevels():
                if dialog.get_title() == "Editar widgets":
                    dialog.response(Gtk.ResponseType.OK)
                    break
            return False

        widgets["GLib"].idle_add(save_widgets)
        widgets["edit"]()
        assert config.exists() and widgets["preferences"]() == widgets["DEFAULT"]
        focused = []
        def cancel_note():
            for dialog in Gtk.Window.list_toplevels():
                if dialog.get_title() == "Editar widgets":
                    entry = dialog.get_focus()
                    focused.append(isinstance(entry, Gtk.Entry) and not isinstance(entry, Gtk.SearchEntry))
                    if focused[-1]:
                        entry.set_text("Texto descartado")
                    dialog.response(Gtk.ResponseType.CANCEL)
                    break
            return False

        widgets["GLib"].idle_add(cancel_note)
        widgets["edit"]("settings", "note")
        assert focused == [True] and widgets["preferences"]() == widgets["DEFAULT"]
        board = widgets["Board"]()
        assert board.get_visible()
        from types import SimpleNamespace
        tile = board.tiles["month"]
        tile.press(tile, SimpleNamespace(button=1, x_root=20, y_root=20))
        tile.motion(tile, SimpleNamespace(x_root=-10000, y_root=-10000))
        tile.release(tile, SimpleNamespace(button=1))
        assert widgets["preferences"]()["positions"]["month"] == [0, 0]
        board.reload()
        assert widgets["positions"](800, 600, board.prefs)[0]["month"][:2] == (0, 46)
        board.activate("timer", 0, 0)
        assert board.started
        board.activate("timer", 1, 0)
        assert not board.started
        config.write_text(widgets["json"].dumps(dict.fromkeys(widgets["NAMES"], False)))
        board.reload()
        assert not board.get_visible()
        board.destroy()
print("Distribución de widgets OK")
