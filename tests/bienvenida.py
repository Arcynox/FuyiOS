"""Ejercitar la selección de paquetes sin usar privilegios, APT ni la red."""
from pathlib import Path
import subprocess
import tempfile

source = Path("config/includes.chroot/usr/local/libexec/fuyi-instalar").read_text()
with tempfile.TemporaryDirectory() as directory:
    temp = Path(directory)
    allowed = "libreoffice-writer gimp vlc inkscape geany audacity".split()
    (temp / "paquetes.txt").write_text("\n".join(allowed + ["mousepad"]) + "\n")
    # Solo se simulan el contexto Live, la ubicación de los datos y apt-get.
    script = source.replace('{ [ -d /run/live/medium ] || [ -f /etc/fuyios/instalado ]; } && [ "$(id -u)" = 0 ]', 'true')
    script = script.replace("/usr/local/share/fuyi/", "./").replace("/run/fuyi-apt.lock", "./apt.lock")
    script = script.replace("    apt-get ", "    echo ")
    assert "apt-get" not in script and "/run/" not in script

    def simulate(*args):
        result = subprocess.run(["sh", "-s", "--", *args], input=script, text=True,
                                cwd=temp, stdout=subprocess.PIPE)
        return result.returncode, result.stdout.splitlines()

    for bad in [(), ("bienvenida",), ("bienvenida", "mousepad"), ("bienvenida", "vlc", "-o"),
                ("bienvenida", "vlc", "geany gimp"), ("vlc", "geany"), ("bienvenida", *allowed, "vlc")]:
        assert simulate(*bad) == (64, []), bad
    for valid in [("geany",), ("bienvenida", "geany", "gimp"), ("bienvenida", *allowed)]:
        code, log = simulate(*valid)
        assert code == 0 and len(log) == 2 and log[0].endswith(" update")
        packages = valid[1:] if valid[0] == "bienvenida" else valid
        assert log[1].endswith(" --no-remove --no-install-recommends install " + " ".join(packages))
    (temp / "paquetes.txt").write_text("vlc\n")
    assert simulate("bienvenida", "vlc", "geany") == (64, [])
print("Bienvenida y selección conjunta de aplicaciones OK")
