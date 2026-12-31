"""Genera los marcos, controles y preferencias de XFWM de la sesión Live."""

from xml.etree import ElementTree as ET


def tile(folder, name, width, height, pixel, palette):
    rows = ["".join(pixel(x, y) for x in range(width)) for y in range(height)]
    colors = [f"{key} c {value}" for key, value in palette.items()]
    lines = [f"{width} {height} {len(colors)} 1", *colors, *rows]
    data = ",\n".join(f'"{line}"' for line in lines)
    (folder / (name + ".xpm")).write_text("/* XPM */\nstatic char * frame[] = {\n" + data + "\n};\n")


def glyph(name, x, y):
    if name == "hide":
        return abs(x) <= 5 and 2 <= y <= 3
    if name == "close":
        return max(abs(x), abs(y)) <= 4 and abs(abs(x) - abs(y)) <= 1
    if name == "maximize":
        return 4 <= max(abs(x), abs(y)) <= 5
    if name == "maximize-toggled":
        return max(abs(x+1), abs(y-1)) == 4 or (max(abs(x-1), abs(y+1)) == 4 and (y < -3 or x > 3))
    if name == "menu":
        return abs(x) <= 5 and y in (-4, 0, 4)
    if name.startswith("shade"):
        return abs(x) <= 5 and abs(y+2-abs(x)) <= 1
    return x*x + y*y <= 12


def render(folder, dark=False):
    folder.mkdir(parents=True)
    active_text = "#F2F5FB" if dark else "#202634"
    muted_text = "#ABB3C2" if dark else "#667080"
    # El interior de la cápsula mide 30 px. Las tres piezas comparten el degradado.
    shades = "ABCDEFGHIJKLMNO"
    gradient = ("454D5D", "353C49") if dark else ("FFFFFF", "E7ECF3")
    start, end = (bytes.fromhex(value) for value in gradient)
    fill = {}
    for i, key in enumerate(shades):
        t = i / (len(shades) - 1)
        rgb = bytes(round(a + (b - a) * t) for a, b in zip(start, end))
        fill[key] = "#" + rgb.hex()
    (folder / "themerc").write_text(f"""active_text_color={active_text}
inactive_text_color={muted_text}
button_offset=8
button_spacing=0
full_width_title=true
frame_border_top=7
maximized_offset=12
show_app_icon=false
title_shadow_active=false
title_shadow_inactive=false
title_vertical_offset_active=0
title_vertical_offset_inactive=0
""")
    for state in ("active", "inactive", "prelight", "pressed"):
        inactive = state == "inactive"
        colors = {"_": "None", ".": "#F6F7FA" if inactive else "#FAFBFD",
                  "#": muted_text if inactive else active_text,
                  "+": "#F0F3F8", "s": "#EFF2F7", "h": "#D7DFEB",
                  "o": "#E0E4EA" if inactive else "#CFD6E1"}
        if dark:
            colors.update({".": "#282C35" if inactive else "#232834",
                           "+": "#323844", "s": "#1C202A", "h": "#596579",
                           "o": "#414856" if inactive else "#565D6B"})
        if state in ("active", "inactive"):
            for number in range(1, 6):
                tile(folder, f"title-{number}-{state}", 4, 48, lambda x,y: ".", colors)
            for side in ("left", "right", "bottom"):
                w, h = (7, 7)
                tile(folder, f"{side}-{state}", w, h, lambda x,y: ".", colors)
            for side in ("left", "right"):
                def corner(x, y):
                    u = x if side == "left" else 16-x
                    return "_" if max(0, 16.5-u)**2 + max(0, 16.5-y)**2 > 289 else "."
                tile(folder, f"top-{side}-{state}", 17, 48, corner, colors)
                def lower(x, y):
                    u = x if side == "left" else 6-x
                    return "_" if (6.5-u)**2 + (.5+y)**2 > 49 else "."
                tile(folder, f"bottom-{side}-{state}", 7, 7, lower, colors)
        if not inactive:
            colors.update(fill)
        for name in ("close", "hide", "maximize", "maximize-toggled", "menu",
                     "shade", "shade-toggled", "stick", "stick-toggled"):
            palette = colors.copy()
            width = 36 if name.startswith("maximize") else 38
            if state in ("prelight", "pressed"):
                if name == "close" or name.startswith("maximize"):
                    accent = ("#D53946", "#AE2034") if name == "close" else ("#126DDC", "#0954BA")
                    palette["h"], palette["#"] = accent[state == "pressed"], "#FFFFFF"
                elif state == "pressed":
                    palette["h"] = "#64748C" if dark else "#BACDE5"

            def button(x, y):
                dx = x - width//2 + (1 if name == "close" else -1 if name == "hide" else 0)
                dy = y - 25
                if glyph(name, dx, dy):
                    return "#"
                if state in ("prelight", "pressed") and dx*dx+dy*dy < 169:
                    return "h"
                edge = x if name == "hide" else width-1-x if name == "close" else 18
                distance = max(0, 15.5-edge)**2 + (y-24.5)**2
                if distance > 256:
                    return "s" if distance < 324 and y > 25 and not inactive else "."
                if distance > 225:
                    return "o"
                if inactive:
                    return "+"
                return shades[(y - 10) // 2]
            tile(folder, f"{name}-{state}", width, 48, button, palette)


def configure(conf):
    (conf / "xfwm4.xml").write_text("""<channel name="xfwm4" version="1.0">
  <property name="general" type="empty">
    <property name="theme" type="string" value="Fuyi"/>
    <property name="button_layout" type="string" value="|HMC"/>
    <property name="title_alignment" type="string" value="center"/>
    <property name="title_font" type="string" value="Inter SemiBold 10"/>
    <property name="use_compositing" type="bool" value="true"/>
    <property name="show_frame_shadow" type="bool" value="true"/>
    <property name="show_popup_shadow" type="bool" value="true"/>
    <property name="shadow_opacity" type="int" value="35"/>
    <property name="frame_opacity" type="int" value="100"/>
    <property name="placement_mode" type="string" value="center"/>
    <property name="placement_ratio" type="int" value="100"/>
    <property name="restore_on_move" type="bool" value="true"/>
    <property name="double_click_action" type="string" value="maximize"/>
    <property name="wrap_windows" type="bool" value="false"/>
    <property name="mousewheel_rollup" type="bool" value="false"/>
    <property name="scroll_workspaces" type="bool" value="false"/>
    <property name="cycle_minimized" type="bool" value="true"/>
    <property name="cycle_draw_frame" type="bool" value="false"/>
    <property name="tile_on_move" type="bool" value="true"/>
    <property name="snap_to_windows" type="bool" value="true"/>
    <property name="snap_width" type="int" value="6"/>
    <property name="move_opacity" type="int" value="100"/>
    <property name="resize_opacity" type="int" value="100"/>
  </property>
</channel>""")

    # XFCE combina estos valores con los de Debian al crear el perfil. XFWM sólo
    # admite una tecla por acción, por eso reasignamos también el teclado numérico.
    channel = ET.Element("channel", name="xfce4-keyboard-shortcuts", version="1.0")
    wm = ET.SubElement(channel, "property", name="xfwm4", type="empty")
    defaults = ET.SubElement(wm, "property", name="default", type="empty")
    for key in ("Left", "Right", "Up", "Down"):
        ET.SubElement(defaults, "property", name="<Super>" + key, type="string",
                      value=f"tile_{key.lower()}_key")
        ET.SubElement(defaults, "property", name="<Super>KP_" + key, type="string",
                      value=f"move_window_to_monitor_{key.lower()}_key")
    ET.indent(channel)
    ET.ElementTree(channel).write(conf / "xfce4-keyboard-shortcuts.xml", encoding="utf-8")
