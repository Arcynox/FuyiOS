"""Agregar el tema de Plymouth a la sesión y al initramfs sin modificar la caché."""
from pathlib import Path
import shutil
import subprocess
import sys
import gi

gi.require_version("GdkPixbuf", "2.0")
from gi.repository import GdkPixbuf

work = Path(sys.argv[1])
overlay = work / "splash"
theme = overlay / "usr/share/plymouth/themes/fuyi"
theme.mkdir(parents=True)
for name in ("fuyi.script", "fuyi.plymouth"):
    shutil.copyfile(Path(__file__).with_name(name), theme / name)
conf = overlay / "etc/plymouth/plymouthd.conf"
conf.parent.mkdir(parents=True)
conf.write_text("[Daemon]\nTheme=fuyi\nShowDelay=0\n")
logo = Path("iconos/simbolos/monte.svg").read_text().replace("#000000", "#e1f3ff").replace("<path ", '<path fill="#ff786a" ', 1)
pulse = '<svg xmlns="http://www.w3.org/2000/svg" width="28" height="4"><rect width="28" height="4" rx="2" fill="#8bd2ff"/></svg>'
for name, svg, width, height in (("monte", logo, 120, 96), ("pulso", pulse, 28, 4)):
    loader = GdkPixbuf.PixbufLoader.new_with_type("svg")
    loader.set_size(width, height)
    loader.write(svg.encode())
    loader.close()
    loader.get_pixbuf().savev(f"{theme}/{name}.png", "png", [], [])

shutil.copytree(overlay, work / "root", dirs_exist_ok=True)
# Linux acepta archivos newc consecutivos alineados a cuatro bytes.
# initrd.img es un enlace duro a la base verificada. Reemplazarlo por una copia.
initrd = work / "initrd.img"
out = work / "splash.img"
shutil.copyfile(initrd, out)
with out.open("ab") as stream:
    stream.write(bytes(-out.stat().st_size % 4))
    # cpio escribe directamente en el descriptor. Vaciar primero el búfer
    # de Python para que el relleno quede antes de la cabecera newc.
    stream.flush()
    paths = sorted(str(p.relative_to(overlay)) for p in overlay.rglob("*"))
    subprocess.run(["cpio", "--quiet", "-o", "-H", "newc", "--owner=0:0", "--reproducible"],
                   cwd=overlay, input=("\n".join(paths) + "\n").encode(), stdout=stream, check=True)
out.replace(initrd)
