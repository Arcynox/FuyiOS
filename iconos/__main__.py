"""Validar el inventario y generar una vista local del tema sin construir la ISO."""
from gi.repository import GLib
from . import RAIZ, MARCAS, recursos, tema
from gi.repository import GdkPixbuf


def generar():
    simbolos, mapa = recursos.check()
    faltantes = {nombre[:-4] for nombre in mapa} - tema.NAMES.keys() - simbolos.keys()
    marcas = {p.stem for p in MARCAS.glob("*.png")}
    if faltantes or marcas != tema.BRANDS:
        raise ValueError(f"Faltan diseños: {sorted(faltantes)}. Revisá las marcas: {sorted(marcas ^ tema.BRANDS)}")
    destino = RAIZ / "generados"
    for carpeta, lado in (("compactos", 40), ("grandes", 160)):
        salida = destino / carpeta
        salida.mkdir(parents=True, exist_ok=True)
        for clave in tema.NAMES:
            archivo = salida / (clave + ".svg")
            archivo.write_text(tema.svg(clave, lado <= 48))
            try:
                GdkPixbuf.Pixbuf.new_from_file_at_scale(str(archivo), lado, lado, True)
            except GLib.Error as error:
                raise ValueError(f"No se pudo cargar {archivo}") from error
    print(f"{len(tema.NAMES)} íconos en dos tamaños · {len(marcas)} marcas · {len(simbolos)} símbolos")
    print(destino)


if __name__ == "__main__":
    generar()
