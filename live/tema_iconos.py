"""Ilustraciones vectoriales de FuyiOS. Unidades de dibujo sobre un lienzo de 100."""
import os
import re
import shutil
from base64 import b64encode
from functools import lru_cache
from io import BytesIO
from random import Random
from PIL import Image
from pathlib import Path
from xml.sax.saxutils import escape

if __package__:
    from . import iconos, duotono, objetos
else:
    import iconos, duotono, objetos

# La misma curva continua define el bisel, la máscara y los reflejos.
SHELL = "M21 2H79Q98 2 98 21V79Q98 98 79 98H21Q2 98 2 79V21Q2 2 21 2Z"
WHITE = "#fff"
DARK = "#23232a"


@lru_cache
def grain():
    # Textura fija, sin depender del generador aleatorio del escritorio.
    random = Random(37)
    texture = Image.new("L", (96,96))
    texture.putdata([random.randrange(256) for _ in range(96*96)])
    data = BytesIO()
    texture.save(data, "PNG")
    return b64encode(data.getvalue()).decode()


def path(d, fill, extra=""):
    return f'<path d="{d}" fill="{fill}" {extra}/>'


def line(d, color, width=2):
    return path(d, "none", f'stroke="{color}" stroke-width="{width}"')


def rect(x, y, w, h, radius, fill):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" fill="{fill}"/>'


def dot(x, y, radius, fill):
    return f'<circle cx="{x}" cy="{y}" r="{radius}" fill="{fill}"/>'


def group(body, transform="", opacity=1):
    return f'<g transform="{transform}" opacity="{opacity}">{body}</g>'


def scale(body, factor, x=50, y=50):
    return group(body, f"translate({x} {y}) scale({factor}) translate(-50 -50)")


def raised(body, depth=1.4):
    # La silueta se pinta en una segunda pasada, incluso para grupos multicolores.
    return group(body, f"translate(0 {depth})", .34).replace('<g ', '<g filter="url(#shade)" ', 1) + body


class Art:
    def __init__(self, compact):
        self.compact = compact
        self.defs = []

    def gradient(self, *colors, direction="v"):
        kind = "radialGradient" if direction == "r" else "linearGradient"
        axis = {"v": 'x2="0" y2="1"', "h": 'x2="1" y2="0"', "d": 'x2="1" y2="1"',
                "r": 'cx=".5" cy=".5" r=".5"'}[direction]
        key = f"g{len(self.defs)}"
        stops = ""
        for i, c in enumerate(colors):
            color, _, alpha = c.partition("/")
            stops += f'<stop offset="{i/(len(colors)-1):.4f}" stop-color="{color}" stop-opacity="{alpha or 1}"/>'
        self.defs.append(f'<{kind} id="{key}" {axis}>{stops}</{kind}>')
        return f"url(#{key})"

    def render(self, color, figure):
        g = self.gradient
        rim = g("#000/.26", "#000/.08", "#000/.02", "#fff/.12")
        shine = g("#fff/.23", "#fff/.05", "#000/.075")
        base = path(SHELL, color) + path(SHELL, rim)
        base += scale(path(SHELL, color), .986, 50, 50.25)
        base += scale(path(SHELL, shine), .971, 50, 50.6)
        if not self.compact:
            base += scale(line(SHELL, "#fff", .4), .956, 50, 51).replace('fill="none"', 'fill="none" opacity=".34"')
        outline = line(SHELL, "#170908", 1.15 if self.compact else .85)
        size = 48 if self.compact else 512
        if self.compact:
            figure = scale(figure, 1.07)
        else:
            figure += (f'<image width="100" height="100" opacity=".044" '
                       f'xlink:href="data:image/png;base64,{grain()}"/>')
        return (f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
                f'width="{size}" height="{size}" viewBox="0 0 100 100" stroke-linejoin="round" stroke-linecap="round">'
                '<defs><clipPath id="tile">' + path(SHELL, WHITE) + '</clipPath>'
                '<filter id="shade" color-interpolation-filters="sRGB"><feColorMatrix type="matrix" '
                'values="0 0 0 0 .05 0 0 0 0 .015 0 0 0 0 .02 0 0 0 1 0"/></filter>'
                + "".join(self.defs) + '</defs><g clip-path="url(#tile)">' + base + figure
                + '</g>'+ group(outline, opacity=.28) + '</svg>')


def calculator(a):
    g = a.gradient
    body = ""
    for x, y in ((30, 30), (70, 30), (30, 70), (70, 70)):
        hot = x == y == 70
        body += dot(x, y+.7, 17.9, g("#332f2c", "#bbb"))
        body += dot(x, y, 17, g("#ffe299", "#ff750a", "#f86305") if hot else g("#383838", "#696969"))
    body += line("M23 30H37M30 23V37M65 25L75 35M75 25L65 35M23 70H37", "#eee", 3.1)
    body += line("M63 66H77M63 74H77", "#9c3d06", 3.6)
    return "#727272", body


def illustration(a, key):
    g = a.gradient
    metal = g("#96989a", "#fff", "#bbbfc2", "#717175", direction="h")
    ivory = g("#fff", "#f4f2ef", "#dcdcdc")
    red = g("#ff8581", "#f43e41", "#d31f2e")
    green = g("#acff98", "#63dd26", "#4db518")
    blue = g("#65d3ff", "#2876ff")
    if key == "gnome-calculator":
        return calculator(a)
    if key == "fuyios":
        brand = Path("iconos/svg/monte.svg").read_text()
        sun, mountain = brand[brand.index("<path"):brand.rindex("</svg>")].strip().splitlines()
        snow = g("#65ccff", "#289ced", "#1259b0")
        summit = f'<g fill="{snow}">{mountain}</g>'
        sunrise = g("#ff4945", "#d60b20")
        symbol = f'<g fill="{sunrise}">{sun}</g>' + summit
        return WHITE, raised(group(symbol,"translate(9 15) scale(2.72)"), .65)
    if key in ("widgets","iconos","espacios"):
        body=""
        for x,y,c in ((16,16,red),(53,16,blue),(16,53,green),(53,53,g("#ffda46","#ff7e16"))):
            if key=="widgets" and y==16 and x==53:
                continue
            body+=raised(rect(x,y,68 if key=="widgets" and y==16 else 31,31,9,c if key=="iconos" else ivory))
        if key=="iconos":
            body+=raised(group(rect(45,30,43,43,13,g("#ffc3fd","#aa42d9")),"rotate(15 67 52)"))
        return {"widgets":"#5663ef","espacios":"#18a492","iconos":"#25232e"}[key],body
    if key in ("archive","actualizaciones"):
        box=rect(32,0,36,33,0,g("#998970","#c3b398","#807463",direction="h"))
        box+=path("M32 33L38 27L44 33L50 27L56 33L62 27L68 33V37H32Z","#c8b89f")
        arrow=path("M58 46H73V65H85L65 88L45 65H58Z",green)
        if key=="archive":
            arrow=rect(44,34,12,46,2,"#786652")
            for i in range(6):
                arrow+=rect(44+5*(i%2),35+i*6,7,5,1,ivory)
            arrow+=rect(41,71,18,15,4,metal)+rect(46,77,8,5,1,DARK)
        return "#c8b89f",box+raised(arrow)
    if key=="novedades":
        page=rect(17,18,66,65,7,ivory)+rect(25,28,50,8,2,DARK)+rect(25,42,22,21,2,blue)
        page+=line("M53 44H74M53 52H74M53 60H74M25 71H74","#778292",3)
        return "#4979d4",raised(page)+raised(dot(80,21,13,red)+line("M80 15V22M80 27V27.5",WHITE,3))
    if key=="tasks":
        body=""
        for y,c in ((30,"#ab4af8"),(70,"#75c944")):
            body+=dot(30,y,15,g("#ddd","#fff"))+line(f"M23 {y}l6 7 12-17",c,5)
            body+=rect(54,y-3,28,6,3,g("#979797","#ddd"))
        return "#f4f3f2",raised(body,.8)
    if key=="contacts":
        figure=dot(56,39,12,g("#613725","#79412d"))+path("M33 74Q37 54 56 54Q75 54 79 74Z","#733d2a")
        return "#b78c78",rect(0,0,16,100,0,"#98664f")+line("M16 0V100","#77442e",1)+raised(figure)
    if key=="messages":
        bubble=rect(14,21,72,57,22,ivory)+path("M61 75L81 84L75 65Z","#e6e6df")
        bubble+=rect(38,40,6,8,1,"#415931")+rect(56,40,6,8,1,"#415931")+line("M34 54Q50 69 66 54","#415931",4)
        return "#65cf23",raised(bubble)
    if key=="maps":
        body=path("M0 45Q19 46 21 67T48 100H0Z","#73dbf9")+path("M62 0H100V60L62 47Z","#e7ace8")
        body+=path("M58 49L100 64V100H58Z","#f7cc66")+line("M60 0V100M0 28L100 66",WHITE,11)
        body+=raised(path("M50 84Q25 54 25 37A25 25 0 1 1 75 37Q75 54 50 84",red)+dot(50,39,14,g("#970900","#db2424")))
        return "#72da77",body
    if key=="network-wired":
        body=dot(50,74,6,ivory)
        for r in (19,32,45):
            body+=line(f"M{50-.76*r} {74-.65*r}A{r} {r} 0 0 1 {50+.76*r} {74-.65*r}",WHITE,6)
        return "#168fe4",raised(body)
    if key=="efectos":
        stars=""
        for x,y,r in ((42,54,33),(74,27,14),(74,74,10)):
            stars+=group(path("M0 -1Q.1 -.1 1 0Q.1 .1 0 1Q-.1 .1 -1 0Q-.1 -.1 0 -1",ivory),f"translate({x} {y}) scale({r})")
        return "#9657da",raised(stars)
    if key=="aspecto":
        petals=""
        for i,c in enumerate(("#ff3850","#ff731b","#ffc32a","#62ce2c","#3bd0c1","#1081fd","#9965e3","#fe4da6")):
            petals+=group(rect(38,11,24,55,12,c),f"rotate({45*i} 50 50)",.83)
        return "#fafafa",raised(petals+dot(50,50,11,g("#fff69d","#ffb806")))
    if key=="unidades":
        return "#656574",raised(rect(28,11,44,34,4,metal)+rect(34,18,10,9,1,DARK)+rect(56,18,10,9,1,DARK)+rect(21,37,58,52,11,ivory)+dot(50,65,8,blue))
    if key in ("inicio","accesibilidad","predeterminadas"):
        if key=="inicio":
            return "#fd6031",raised(line("M32 25A31 31 0 1 0 68 25M50 13V48",WHITE,8))
        if key=="accesibilidad":
            return "#2079d8",raised(dot(50,24,9,ivory)+line("M24 38H76M50 39V55L34 80M50 55L66 80",WHITE,8))
        return "#41bc77",raised(dot(50,50,34,ivory)+line("M31 50L45 63L70 36","#33a873",7))
    if key=="configuracion":
        body=""
        for y,x in ((26,36),(50,65),(74,45)):
            body+=rect(16,y-3,68,6,3,"#41434b")+raised(dot(x,y,10,ivory))
        return "#657599",body
    raise KeyError(key)


# Nombres de tema que usan los lanzadores de Debian y las ubicaciones de Thunar.
NAMES = {
    "musica":"fuyi-musica multimedia-player", "calendar":"office-calendar x-office-calendar org.gnome.Calendar",
    "clock":"org.gnome.clocks gnome-clocks", "drivers":"fuyi-drivers", "ristretto":"org.xfce.ristretto",
    "gnome-calculator":"org.gnome.Calculator accessories-calculator galculator",
    "contacts":"x-office-address-book org.gnome.Contacts", "aspecto":"org.xfce.settings.appearance",
    "notes":"org.xfce.notes xfce4-notes", "krita":"org.kde.krita",
    "actualizaciones":"fuyi-actualizaciones system-software-update", "tasks":"org.gnome.Todo",
    "messages":"org.gnome.Chat", "maps":"org.gnome.Maps", "xfce4-terminal":"org.xfce.terminal org.xfce.terminal-settings utilities-terminal",
    "files":"org.xfce.thunar org.xfce.filemanager system-file-manager folder folder-open", "thunderbird":"org.xfce.mailreader",
    "firefox-esr":"org.xfce.webbrowser firefox", "utilities-system-monitor":"org.xfce.taskmanager",
    "settings":"fuyi-control", "apps":"harbour.apps", "mousepad":"org.xfce.mousepad accessories-text-editor",
    "store":"fuyi-tienda", "fuyi":"", "fuyios":"org.xfce.about distributor-logo", "wall":"harbour.wall",
    "trash":"user-trash harbour.trash", "fondos":"fuyi-fondos", "novedades":"fuyi-novedades",
    "widgets":"fuyi-widgets", "iconos":"fuyi-iconos", "buscar":"org.xfce.appfinder",
    "libreoffice-writer":"libreoffice-startcenter", "parole":"org.xfce.parole",
    "gimp":"org.gimp.GIMP", "inkscape":"org.inkscape.Inkscape", "kdenlive":"org.kde.kdenlive",
    "vlc":"org.videolan.VLC", "audacity":"org.audacityteam.Audacity", "geany":"org.geany.Geany",
    "gnome-builder":"org.gnome.Builder", "audio-volume-high":"multimedia-volume-control",
    "network-wired":"preferences-system-network", "video-display":"org.xfce.settings.display",
    "preferences-system-notifications":"org.xfce.notification", "preferences-system":"org.xfce.settings.manager",
    "archive":"xarchiver", "atril":"org.gnome.Evince", "camera":"org.xfce.screenshooter",
    "portapapeles":"xfce4-clipman-plugin", "escritorio":"org.xfce.xfdesktop user-desktop", "panel":"org.xfce.panel",
    "ventanas":"org.xfce.xfwm4", "efectos":"org.xfce.xfwm4-tweaks", "espacios":"org.xfce.workspaces",
    "teclado":"org.xfce.settings.keyboard", "mouse":"org.xfce.settings.mouse", "color":"org.xfce.settings.color",
    "energia":"org.xfce.powermanager", "unidades":"org.xfce.volman", "inicio":"org.xfce.session",
    "predeterminadas":"org.xfce.settings.default-applications", "accesibilidad":"org.xfce.settings.accessibility",
    "configuracion":"org.xfce.settings.editor",
    "home":"user-home", "downloads":"folder-download", "documents":"folder-documents",
    "videos":"folder-videos", "pictures":"folder-pictures", "folder-music":"folder-music",
    "trash-full":"user-trash-full",
}


# Estos originales ya traen su marco blanco. La clave verde sólo se quita
# del exterior, como en la importación de los originales del diseñador.
BRANDS = frozenset({
    "firefox-esr", "inkscape", "audacity", "geany", "libreoffice-writer",
    "krita", "gimp", "gnome-builder", "thunderbird", "vlc", "kdenlive",
    "parole", "ristretto",
})


@lru_cache
def brand_image(name):
    stem = iconos.ALIASES.get(name, name)
    data = iconos.png_data(Path("iconos") / (stem + ".png"), limit=640)
    return b64encode(data).decode("ascii")


# Las utilidades comparten el mismo borde y la misma luz. Las marcas y los
# directorios quedan fuera del conjunto aunque tengan lanzadores en Harbour.
APLICACIONES = frozenset("""
    settings store musica notes xfce4-terminal gnome-calculator clock
    utilities-system-monitor mousepad fuyi apps fondos actualizaciones
    drivers novedades widgets iconos buscar calendar camera
""".split())
EQUIVALENTES = {"wall": "fondos", "preferences-system": "settings"}


def aplicacion(a, key):
    g = a.gradient
    blanco = g("#fff", "#fafafa", "#dedee2")
    azul = g("#8ae3ff", "#258ef6")
    rojo = g("#ff7872", "#f33342")
    gris = g("#ffffff", "#d6d7d9", "#acafb5")
    if key == "settings":
        dientes = "".join(group(rect(44, 12, 12, 76, 3, blanco), f"rotate({i*30} 50 50)") for i in range(6))
        return "#929da9", raised(dientes + dot(50,50,31,blanco) + dot(50,50,17,g("#657483","#a2afbb")))
    if key == "drivers":
        llave = path("M39 100V75Q7 54 29 18V44L50 56L71 44V18Q93 54 61 75V100Z", blanco)
        return "#adbcc4", raised(llave + path("M33 21L50 11L67 21V40L50 50L33 40Z", gris))
    if key == "store":
        bolsa = line("M35 40V32A15 15 0 0 1 65 32V40", "#fff", 6)
        bolsa += path("M19 34H81L86 78Q86 84 79 84H21Q14 84 14 78Z", blanco)
        return "#247cf6", raised(bolsa + line("M50 46V70M38 58L50 70L62 58", "#2886fa", 6))
    if key == "musica":
        disco = dot(50,50,38,g("#fff","#aac6e9","#ffeab2","#adcde8","#fff",direction="d"))
        disco += dot(50,50,15,"#77757c") + dot(50,50,8,"#28272c")
        return "#29292c", raised(disco) + raised(rect(59,35,54,30,7,g("#fa2467","#ff70a3")))
    if key in ("xfce4-terminal", "utilities-system-monitor"):
        term = key == "xfce4-terminal"
        pantalla = rect(12,13,76,74,18,g("#173d17" if term else "#182953","#05060a",direction="r"))
        if not a.compact:
            for y in range(25,80,4 if term else 14):
                pantalla += group(rect(16,y,68,.7,0,WHITE), opacity=.09)
        trazo = "M26 36L43 44L26 52M48 58H66" if term else "M13 57H24L32 34L43 68L51 51H60L67 27L76 57H87"
        color = "#70ff68" if term else "#7edbff"
        pantalla += group(line(trazo,color,9), opacity=.16) + line(trazo,color,4)
        return "#27272a", raised(pantalla)
    if key == "mousepad":
        pagina = rect(21,13,58,74,7,blanco)
        texto = line("M31 30H67M31 41H67M31 52H52M31 63H58", "#7096b9", 3)
        return "#309af3", raised(pagina + texto + line("M61 50H71M66 50V73M61 73H71",DARK,3))
    if key == "notes":
        nota = rect(16,16,65,68,9,blanco)
        nota += line("M18 34H79M18 50H79M18 66H79","#c7c3b8",1.5)
        nota += line("M30 17V83","#efacaa",1.5)
        lapiz = rect(62,15,12,57,2,g("#e49321","#ffe578","#ec8e03",direction="h"))
        lapiz += rect(62,10,12,9,3,rojo) + rect(62,18,12,5,0,gris)
        lapiz += path("M62 72H74L68 87Z","#edc68f") + path("M66 82H70L68 87Z",DARK)
        return "#ffac1f", raised(nota) + raised(group(lapiz,"rotate(30 68 50)"))
    if key == "clock":
        reloj = dot(50,50,40,g("#ffd1d1","#fff6f2"))
        for i in range(12):
            reloj += group(rect(48,14,4,10 if i%3 == 0 else 6,2,"#a17d7c"),f"rotate({30*i} 50 50)")
        reloj += line("M31 39L50 50L76 34",DARK,4) + dot(50,50,6,DARK) + dot(50,50,3,"#ac5355")
        return "#ff4347", raised(reloj)
    if key == "calendar":
        hoja = rect(15,16,70,68,14,g("#fff","#ffd7d4"))
        for x in (32,50,68):
            hoja += rect(x-4,11,8,16,4,blanco)
        for i in range(1,11):
            hoja += dot(29+i%4*14,40+i//4*13,5 if i == 6 else 3.4,"#724747")
        return "#f74247", raised(hoja)
    if key == "apps":
        return "#5551bd", raised("".join(rect(17+i%3*24,17+i//3*24,18,18,6,blanco) for i in range(9)))
    if key == "fuyi":
        cadena = line("M40 48Q36 45 36 39V29A14 14 0 0 1 64 29V39Q64 45 60 48"
                      "M40 52Q36 55 36 61V71A14 14 0 0 0 64 71V61Q64 55 60 52M50 36V64", WHITE, 7)
        return "#4675fa", raised(group(cadena,"rotate(42 50 50)"))
    if key == "fondos":
        sol = dot(68,32,13,"#fff3ae")
        cerros = path("M0 68L36 32L78 80H0Z","#7969a8") + path("M0 88L72 49L100 66V100H0Z","#484083")
        return g("#ff7479","#ffcc89","#fe847e"), sol+cerros
    if key == "buscar":
        lupa = line("M62 62L81 81",WHITE,10) + dot(43,43,28,blanco) + dot(43,43,22,azul)
        return "#168def", raised(lupa)
    if key == "camera":
        lente = dot(64,63,25,DARK) + dot(64,63,19,g("#7663d5","#131326","#444653",direction="r"))
        return "#eeeeef", raised(rect(13,13,74,74,16,g("#ff7572","#ffda82","#f17e37")) + lente + dot(57,56,4,WHITE))
    return illustration(a, key)


# Una curva continua deja el mismo margen óptico en las dos escalas.
CONTORNO = "M50 4C85 4 96 15 96 50S85 96 50 96S4 85 4 50S15 4 50 4Z"


def entintar(arte, figura, colores):
    """Aplicar la paleta al dibujo antes de agregar las luces del bisel."""
    fondo, tinta = colores
    if fondo == duotono.BLANCO:
        oscuro, medio, luz = duotono.mezclar(tinta, 0, .68), tinta, objetos.mix(tinta, fondo, .72)
    elif fondo == duotono.OSCURO:
        oscuro, medio, luz = fondo, objetos.mix(fondo, tinta, .46), tinta
    else:
        oscuro, medio, luz = duotono.mezclar(fondo, 0, .66), fondo, "#ffffff"
        if tinta == duotono.OSCURO:
            oscuro, luz = "#ffffff", tinta

    def color(m):
        rgb = m[1]
        if len(rgb) == 3:
            rgb = "".join(c*2 for c in rgb)
        r, g, b = bytes.fromhex(rgb)
        valor = (.24*r + .64*g + .12*b) / 255
        # Separar acentos saturados del papel y el metal que los rodean.
        if r > b + 95 and r > g:
            valor *= .68
        if valor < .48:
            return objetos.mix(oscuro, medio, valor/.48)
        return objetos.mix(medio, luz, (valor-.48)/.52)

    # Sólo colores literales. Los identificadores de degradados quedan intactos.
    patron = re.compile(r'#([0-9a-fA-F]{6}|[0-9a-fA-F]{3})(?=")')
    arte.defs = [patron.sub(color, d) for d in arte.defs]
    return patron.sub(color, figura)


def baldosa(key, compact, colores=None):
    a = Art(compact)
    fondo, figura = aplicacion(a, key)
    if colores:
        fondo = colores[0]
        figura = entintar(a, figura, colores)
    brillo = a.gradient("#fff/.54", "#fff/.08", "#fff/.0", "#fff/.0", "#000/.025")
    bisel = a.gradient("#000/.26", "#000/.035", "#fff/.0", "#fff/.18")
    caja = path(CONTORNO, fondo) + path(CONTORNO, bisel)
    caja += scale(path(CONTORNO, fondo), .968)
    caja += scale(path(CONTORNO, brillo), .948)
    caja += scale(figura, 1 if compact else .94)
    if not compact:
        caja += (f'<image width="100" height="100" opacity=".027" '
                 f'xlink:href="data:image/png;base64,{grain()}"/>')
    borde = group(line(CONTORNO, "#181221", 1 if compact else .8), opacity=.31)
    lado = 48 if compact else 512
    return (f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
            f'width="{lado}" height="{lado}" viewBox="0 0 100 100" stroke-linecap="round" stroke-linejoin="round">'
            '<defs><clipPath id="tile">' + path(CONTORNO, WHITE) + '</clipPath>'
            '<filter id="shade" color-interpolation-filters="sRGB"><feColorMatrix type="matrix" '
            'values="0 0 0 0 .05 0 0 0 0 .015 0 0 0 0 .02 0 0 0 1 0"/></filter>'
            + "".join(a.defs) + '</defs><g clip-path="url(#tile)">' + caja + '</g>' + borde + '</svg>')


def variante(name, compact, colores):
    key = EQUIVALENTES.get(name, name)
    if key in APLICACIONES:
        return baldosa(key, compact, colores)
    return duotono.svg(name, compact, colores, SHELL)


def svg(name, compact=False):
    key = EQUIVALENTES.get(name, name)
    if key in APLICACIONES:
        return baldosa(key, compact)
    if name in BRANDS:
        # El marco ocupa el 80 % del lienzo de los PNG originales.
        side = 48 if compact else 512
        return (f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
                f'width="{side}" height="{side}" viewBox="0 0 100 100">'
                f'<clipPath id="tile">{path(SHELL, WHITE)}</clipPath>'
                f'<g clip-path="url(#tile)">{path(SHELL, WHITE)}'
                f'<image x="-5" y="-5" width="110" height="110" '
                f'xlink:href="data:image/png;base64,{brand_image(name)}"/></g>'
                f'{group(line(SHELL, DARK, .85), opacity=.28)}</svg>')
    if name in objetos.OBJECTS:
        return objetos.svg(name, compact)
    a=Art(compact)
    return a.render(*illustration(a,name))


def framed(logo, title="", color="#72829c"):
    if logo:
        body = f'<image x="14" y="14" width="72" height="72" preserveAspectRatio="xMidYMid meet" xlink:href="data:image/png;base64,{logo}"/>'
    else:
        body = ('<desc>Sin ícono publicado</desc><text x="50" y="69" text-anchor="middle" '
                f'font-family="Inter,sans-serif" font-size="54" font-weight="700" fill="{color}">'
                f'{escape(title[:1].upper() or "?")}</text>')
    return Art(False).render("#fafafa",body)


def install(root):
    share = root / "usr/local/share/fuyi"
    theme = root / "usr/share/icons/FuyiOS"
    theme.mkdir(parents=True,exist_ok=True)
    (theme/"index.theme").write_text("""[Icon Theme]
Name=FuyiOS
Comment=Íconos de FuyiOS
Inherits=Adwaita,hicolor
Directories=compactos,grandes

[compactos]
Size=32
MinSize=12
MaxSize=48
Type=Scalable

[grandes]
Size=128
MinSize=49
MaxSize=1024
Type=Scalable
""")
    # Los símbolos de volumen y red del panel dependen del estado del sistema.
    for compact, directory in ((True,"compactos"),(False,"grandes")):
        dest = share / ("compactos" if compact else "originales")
        dest.mkdir(exist_ok=True)
        aliases = theme/directory
        aliases.mkdir(exist_ok=True)
        for key, names in NAMES.items():
            output = dest/(key+".svg")
            output.write_text(svg(key,compact))
            for name in ["fuyi-"+key, *names.split()]:
                alias = aliases/(name+".svg")
                if not alias.is_symlink():
                    alias.symlink_to(os.path.relpath(output,aliases))
    duotono.instalar(root, NAMES, BRANDS | {"fuyios"}, variante)
    originals=share/"originales"
    for name in ("apps","files","web","edit","term","notes","store","fuyi","wall","settings","trash"):
        key={"web":"firefox-esr","edit":"mousepad","term":"xfce4-terminal"}.get(name,name)
        shutil.copyfile(originals/(key+".svg"),share/"icons"/(name+".svg"))
    shutil.copyfile(originals/"iconos.svg",share/"iconos.svg")
    for entry in (share.parent/"applications").glob("fuyi*.desktop"):
        key={"fuyi-control":"settings","fuyi-tienda":"store"}.get(entry.stem,entry.stem.removeprefix("fuyi-"))
        if key in NAMES:
            entry.write_text(re.sub(r"^Icon=.*$",f"Icon=/usr/local/share/fuyi/originales/{key}.svg",entry.read_text(),flags=re.M))


if __name__ == "__main__":
    import sys
    folder=Path(sys.argv[1])
    for compact in (True,False):
        dest=folder/("compactos" if compact else "grandes")
        dest.mkdir(parents=True,exist_ok=True)
        for key in NAMES:
            (dest/(key+".svg")).write_text(svg(key,compact))
