"""Validación y montaje de originales sobre los recursos de reserva."""
import base64
from io import BytesIO
from PIL import Image, ImageChops, ImageDraw, ImageFilter
import csv
from pathlib import Path
import re
import shutil
from xml.etree import ElementTree

import gi
gi.require_version("GdkPixbuf", "2.0")
from gi.repository import GdkPixbuf

from . import RAIZ, SIMBOLOS
APPS = {"fuyi": "fuyi", "fuyi-control": "settings", "fuyi-fondos": "fondos",
        "fuyi-tienda": "store", "fuyi-novedades": "novedades",
        "fuyi-actualizaciones": "actualizaciones", "fuyi-drivers": "drivers"}
DOCK = {"firefox-esr": "web", "mousepad": "edit"}


def check(source=SIMBOLOS):
    with open(RAIZ / "mapa.csv", encoding="utf-8") as f:
        names = [row["Archivo"] for row in csv.DictReader(f)]
    if len(names) != len(set(names)):
        raise ValueError("Hay nombres repetidos en mapa.csv")
    files = {}
    for path in sorted(source.iterdir()):
        if path.name.startswith("."):
            continue
        if (path.suffix not in (".png", ".svg") or path.stem + ".svg" not in names
                or not path.is_file()):
            raise ValueError(f"{path} no figura en iconos/mapa.csv")
        if path.stem not in files or path.suffix == ".png":
            files[path.stem] = path
    for path in files.values():
        if path.suffix == ".png":
            fmt, w, h = GdkPixbuf.Pixbuf.get_file_info(str(path))
            if not fmt or fmt.get_name() != "png":
                raise ValueError(f"{path} no es un PNG válido")
        else:
            svg = ElementTree.parse(path).getroot()
            _, _, w, h = map(float, re.split(r"[ ,\s]+", svg.get("viewBox", "").strip()))
        ratio = 1.25 if path.stem == "monte" else 1
        if w <= 0 or h <= 0 or abs(w/h - ratio) > .001:
            raise ValueError(f"{path} necesita una proporción de {ratio}")
        GdkPixbuf.Pixbuf.new_from_file_at_scale(str(path), 64, 64, True)
    return files, names


def png_data(path, *, limit=256):
    """Aplicar la clave de color solo al verde conectado al borde del lienzo."""
    with Image.open(path) as image:
        key = (0, 191, 99)
        if image.mode != "RGB" or image.getpixel((0, 0)) != key:
            return path.read_bytes()
        delta = ImageChops.difference(image, Image.new("RGB", image.size, key))
        r, g, b = delta.split()
        distance = ImageChops.lighter(r, ImageChops.lighter(g, b))
        mask = distance.point(lambda d: 255 if d > 12 else 0)
        ImageDraw.floodfill(mask, (0, 0), 128)
        outside = mask.point(lambda d: 255 if d == 128 else 0)
        # Descontaminar la franja suavizada sin tocar los verdes del interior.
        rim = ImageChops.subtract(outside.filter(ImageFilter.MaxFilter(5)), outside)
        rgba = image.convert("RGBA")
        rgba.putalpha(ImageChops.invert(outside))
        pixels = rgba.load()
        stride = image.width
        for edge in re.finditer(b"\xff", rim.tobytes()):
            y, x = divmod(edge.start(), stride)
            red, green, blue, _ = pixels[x, y]
            alpha = max(red/255, (191-green)/191, (blue-99)/156, (99-blue)/99, (green-191)/64)
            if 0 < alpha < 1 and green > red and green > blue:
                rgb = [round(k+(c-k)/alpha) for c,k in zip((red,green,blue),key)]
                pixels[x, y] = (*rgb, round(255*alpha))
        output = BytesIO()
        rgba.thumbnail((limit, limit), Image.Resampling.LANCZOS)
        rgba.save(output, format="PNG")
        return output.getvalue()


def export(path, output):
    if path.suffix == ".svg":
        shutil.copyfile(path, output)
        return
    # Conservar los píxeles y el alfa sin cambiar las rutas de XFCE o Thunar.
    width, height = (30, 24) if output.stem == "monte" else (64, 64)
    raw = png_data(path)
    data = base64.b64encode(raw).decode("ascii")
    output.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
                      f'width="{width}" height="{height}" viewBox="0 0 {width} {height}">'
                      f'<image width="{width}" height="{height}" xlink:href="data:image/png;base64,{data}"/></svg>')


def install(root, source=SIMBOLOS):
    files, _ = check(source)
    dest = root / "usr/local/share/fuyi/originales"
    dest.mkdir(exist_ok=True)
    for key, path in files.items():
        output = dest / (key + ".svg")
        export(path, output)
        fallback = dest.parent / "icons" / (DOCK.get(key, key) + ".svg")
        if fallback.exists():
            shutil.copyfile(output, fallback)
    for app, key in APPS.items():
        entry = root / "usr/local/share/applications" / (app + ".desktop")
        filename = f"originales/{key}.svg" if key in files else "blank.svg"
        icon = f"/usr/local/share/fuyi/{filename}"
        entry.write_text(re.sub(r"^Icon=.*$", "Icon="+icon, entry.read_text(), flags=re.M))
