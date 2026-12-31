"""Símbolos de dos tonos. Cada objeto conserva su volumen al cambiar de paleta."""
from colorsys import rgb_to_hsv, hsv_to_rgb
from PIL import Image

if __package__:
    from . import objetos
else:
    import objetos

# Las dos tintas se mantienen separadas del dibujo, incluso en los detalles calados.
# Nombre, color de la baldosa, tinta sobre blanco y tinta sobre grafito.
TONOS = {
    "Rojo": ("Rojo", "#ec4149", "#e73240", "#ff5360"),
    "Naranja": ("Naranja", "#f47520", "#e6600e", "#ff943d"),
    "Amarillo": ("Amarillo", "#ffcf27", "#d99600", "#ffda4a"),
    "Lima": ("Verde lima", "#b4e535", "#77ad0e", "#bbed44"),
    "Bosque": ("Verde oscuro", "#126547", "#116649", "#4dc693"),
    "Turquesa": ("Turquesa", "#079ea2", "#078589", "#34d8d3"),
    "Azul": ("Azul", "#2079ee", "#1465d6", "#58aaff"),
    "Violeta": ("Violeta", "#8652e2", "#763cc4", "#b28aff"),
    "Rosa": ("Rosa", "#e53d8b", "#d61f75", "#ff71ae"),
}
BLANCO = "#f9f9fb"
OSCURO = "#232429"
FIJOS = {"Grafito": (OSCURO, "#ffffff")}
for clave, (_, color, tinta, luz) in TONOS.items():
    FIJOS["Color-" + clave] = (color, OSCURO if clave in ("Amarillo", "Lima") else "#ffffff")
    FIJOS["Blanco-" + clave] = (BLANCO, tinta)
    FIJOS["Oscuro-" + clave] = (OSCURO, luz)
    FIJOS["Invertido-" + clave] = (luz, OSCURO)


def paisaje(path):
    """Buscar el matiz predominante sin dejar que la nieve o las sombras lo apaguen."""
    pesos = [0.] * 72
    saturacion = valor = total = 0.
    with Image.open(path) as vista:
        for r, g, b in vista.convert("RGB").getdata():
            h, s, v = rgb_to_hsv(r/255, g/255, b/255)
            if .14 < v and s > .10:
                peso = s*v
                pesos[round(h*72) % 72] += peso
                saturacion += s*peso
                valor += v*peso
                total += peso
    i = max(range(72), key=lambda n: sum(pesos[(n+j)%72] for j in range(-3,4)))
    grupo = [(j, pesos[(i+j)%72]) for j in range(-4,5)]
    suma = sum(p for j,p in grupo)
    h = ((i + sum(j*p for j,p in grupo)/suma)/72) % 1 if suma else .59
    # Conservar el matiz del paisaje y limitar el brillo debajo del símbolo blanco.
    s = .54 + .40*saturacion/total if total else .70
    v = .58 + .40*valor/total if total else .82
    r, g, b = hsv_to_rgb(h, s, v)
    k = min(1, .47/(.213*r+.715*g+.072*b))
    return "#" + bytes(round(255*k*c) for c in (r,g,b)).hex(), "#ffffff"


def mezclar(color, destino, peso):
    return "#" + bytes(round(v*(1-peso) + destino*peso)
                       for v in bytes.fromhex(color[1:])).hex()


def simbolo(key):
    tinta, hueco = 'url(#ink)', 'url(#base)'

    def pieza(d, color=tinta):
        return f'<path d="{d}" fill="{color}" fill-rule="evenodd"/>'

    def trazo(d, ancho=6, color=tinta):
        return f'<path d="{d}" stroke-width="{ancho}" stroke="{color}" fill="none"/>'

    def punto(x, y, r, color=tinta):
        return f'<circle cx="{x:g}" cy="{y:g}" r="{r}" fill="{color}"/>'

    def caja(x, y, w, h, radio=5, color=tinta):
        return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radio}" fill="{color}"/>'

    if key=="widgets":
        return caja(18,20,64,25,7)+caja(18,51,29,29,7)+caja(53,51,29,29,7)
    if key == "aspecto":
        return ''.join(f'<g transform="rotate({45*i} 50 50)">'+caja(44,15,12,24,6)+'</g>' for i in range(8))+punto(50,50,8)
    if key == "iconos":
        return (caja(20,20,27,27,7)+punto(67,33,14)+pieza("M34 51L50 67L34 83L18 67Z")+caja(54,54,26,26,7))
    if key == "actualizaciones":
        return trazo("M77 42A28 28 0 0 0 26 35L21 43M20 25L21 43L38 39M23 58A28 28 0 0 0 74 65L79 57M80 75L79 57L62 61",6.5)
    if key == "gnome-calculator":
        return trazo("M21 33H43M32 22V44M57 33H79M24 60L40 76M40 60L24 76M57 62H79M57 74H79",6)
    if key == "contacts":
        return punto(50,35,16)+pieza("M21 74C23 47 77 47 79 74Q79 79 73 79H27Q21 79 21 74Z")
    if key == "tasks":
        return trazo("M19 29L25 35L37 22M19 51L25 57L37 44M19 73L25 79L37 66M49 29H80M49 51H80M49 73H80",5.5)
    if key == "messages":
        return pieza("M50 20C8 20 5 63 30 72L26 83L44 76C91 82 100 20 50 20Z")+''.join(punto(x,48,4,hueco) for x in (35,50,65))
    if key == "maps":
        return pieza("M50 85C43 76 22 56 22 40A28 28 0 0 1 78 40C78 56 57 76 50 85Z")+punto(50,41,12,hueco)
    if key == "network-wired":
        return trazo("M18 38Q50 10 82 38M29 50Q50 31 71 50M40 62Q50 53 60 62",7)+punto(50,73,4.6)
    if key == "espacios":
        return trazo("M18 38L50 20L82 38L50 56ZM18 51L50 69L82 51M18 64L50 82L82 64",5.4)
    if key == "efectos":
        return pieza("M42 20Q45 47 70 51Q45 55 42 82Q38 55 14 51Q38 47 42 20ZM72 14Q74 27 86 29Q74 31 72 45Q70 31 58 29Q70 27 72 14Z")
    if key in ("unidades","archive"):
        return (caja(18,21,64,58,10)+caja(23,55,54,18,6,hueco)+punto(65,64,4)+
                (trazo("M42 35H58",5,hueco) if key=="archive" else punto(50,37,10,hueco)+punto(50,37,4)))
    if key == "inicio":
        return trazo("M50 17V46M34 26A29 29 0 1 0 66 26",8)
    if key == "predeterminadas":
        return caja(20,20,60,60,15)+trazo("M33 49L46 62L68 38",6,hueco)
    if key == "accesibilidad":
        return punto(50,25,9)+trazo("M22 38Q50 44 78 38M50 42V56M35 80L50 55L65 80",7)
    if key == "configuracion":
        return trazo("M20 28H80M20 50H80M20 72H80",5)+''.join(punto(x,y,8.5)+punto(x,y,3.5,hueco) for x,y in ((38,28),(63,50),(43,72)))
    if key == "novedades":
        return caja(24,16,52,68,7)+trazo("M35 53H65M35 64H56",5,hueco)+caja(34,27,32,15,2,hueco)
    raise KeyError(key)


def degradado(nombre, tonos):
    paradas = ''.join(f'<stop offset="{offset}%" stop-color="{color}"/>' for offset, color in tonos)
    return (f'<linearGradient id="{nombre}" gradientUnits="userSpaceOnUse" x1="50" y1="1" x2="50" y2="99">'
            + paradas + '</linearGradient>')


def svg(key, compact, colores, marco):
    if key in objetos.OBJECTS:
        return objetos.svg(key, compact, colores)
    fondo, frente = colores
    # Las herramientas abstractas usan esmalte y un símbolo en relieve.
    if key in ("inicio","predeterminadas","accesibilidad","aspecto","efectos","network-wired","actualizaciones"):
        marco = "M50 2A48 48 0 1 1 49.99 2Z"
    base = degradado("base", [(0, mezclar(fondo,255,.8)), (8,mezclar(fondo,255,.32)),
                              (43, fondo), (75,mezclar(fondo,0,.2)),(94,mezclar(fondo,255,.1)),
                              (100,mezclar(fondo,0,.3))])
    tinta = degradado("ink", [(10, mezclar(frente,255,.53)),(49,frente),(85,mezclar(frente,0,.17))])
    borde = degradado("rim", [(0,mezclar(fondo,0,.29)),(80,mezclar(fondo,0,.61)),(100,"#162330")])
    lado = 48 if compact else 512
    cuerpo = simbolo(key)
    sombra = cuerpo.replace('url(#ink)', '#111627').replace('url(#base)', 'none')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{lado}" height="{lado}" '
            'viewBox="0 0 100 100" stroke-linejoin="round" stroke-linecap="round">'
            f'<defs>{base}{tinta}{borde}<linearGradient id="gloss" x2="0" y2="1">'
            '<stop stop-color="white" stop-opacity=".58"/><stop offset="1" stop-color="white" stop-opacity=".07"/>'
            f'</linearGradient><clipPath id="edge"><path d="{marco}"/></clipPath></defs>'
            f'<path d="{marco}" fill="url(#base)" stroke="url(#rim)" stroke-width="1.4"/>'
            f'<g clip-path="url(#edge)" transform="translate(2.2 2) scale(.956)">'
            '<path d="M0 0H100V39Q50 59 0 39Z" fill="url(#gloss)"/>'
            f'<path d="{marco}" stroke="white" stroke-width="2.4" fill="none" opacity=".45"/></g>'
            f'<g opacity=".32" transform="translate(0 2)">{sombra}</g>{cuerpo}</svg>')


def instalar(root, nombres, protegidos, dibujar):
    datos = root / "usr/local/share/fuyi"
    (datos / "tonos.tsv").write_text("".join(
        f"{clave}\t{nombre}\t{color}\n" for clave, (nombre, color, _, _) in TONOS.items()))
    carpeta = root / "usr/share/icons"
    plantilla = (carpeta / "FuyiOS/index.theme").read_text()
    plantilla = plantilla.replace("Inherits=Adwaita,hicolor", "Inherits=FuyiOS,Adwaita,hicolor")
    paletas = FIJOS.copy()
    for foto in sorted((root / "usr/local/share/fuyi/vistas").glob("*.jpg")):
        if not foto.stem.endswith("-apps"):
            paletas["Fondo-" + foto.stem] = paisaje(foto)
    for nombre, colores in paletas.items():
        tema = carpeta / ("FuyiOS-" + nombre)
        tema.mkdir(exist_ok=True)
        (tema / "index.theme").write_text(plantilla.replace("Name=FuyiOS", f"Name={tema.name}\nHidden=true"))
        for variante in ("compactos","grandes"):
            dest = tema / variante
            dest.mkdir(exist_ok=True)
            for key, aliases in nombres.items():
                if key in protegidos:
                    continue
                archivo = dest / ("fuyi-"+key+".svg")
                archivo.write_text(dibujar(key, variante=="compactos", colores))
                for alias in aliases.split():
                    atajo = dest / (alias + ".svg")
                    if not atajo.exists():
                        atajo.symlink_to(archivo.name)
