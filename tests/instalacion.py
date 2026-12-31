"""Pruebas sin privilegios, con cuentas, discos y gestores de paquetes simulados."""
import importlib
import os
import subprocess
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from live.instalar import equipo, config
from live import catalogo

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    share = root / "usr/local/share/fuyi"
    share.mkdir(parents=True)
    (root / "usr/local/libexec").mkdir()
    catalogo.compile_store(share)
    config.preparar(root)
    assert os.access(root / "usr/local/libexec/fuyi-equipo", os.X_OK)
    basic = ["firefox-esr", "fuyi-musica", "parole", "mousepad", "atril"]
    plan = equipo.choices(basic, share)
    for keys in [[], basic[:-1], basic + ["--help"], basic + ["gimp", "gimp"],
                 ["vlc", *basic[1:]], [*basic[:2], "fuyi-musica", *basic[3:]]]:
        try:
            equipo.choices(keys, share)
            raise AssertionError(keys)
        except (KeyError, ValueError):
            pass
    calls = []
    equipo.packages(plan, calls.append)
    assert not calls
    extended = equipo.choices(["google-chrome", "vlc", "vlc", "geany", "atril", "gimp"],share)
    equipo.packages(extended,calls.append)
    assert len(calls)==4 and calls[0][-1]=="update"
    assert calls[1].count("vlc")==1 and {"geany", "gimp", "--no-remove"} <= set(calls[1])
    assert calls[-1][-1]=="app/com.google.Chrome/x86_64/stable"

    # Asociaciones reales de GIO en un directorio exclusivo de la prueba.
    os.environ.update(HOME=tmp, XDG_CONFIG_HOME=tmp, XDG_DATA_HOME=tmp, XDG_DATA_DIRS=tmp)
    apps = root/"applications"
    apps.mkdir()
    # GIO conserva el índice de aplicaciones durante la vida del proceso.
    missing = subprocess.run([sys.executable, "-c",
        "from live.instalar import equipo; from pathlib import Path; import sys; "
        "sys.exit(equipo.preferences(equipo.choices(sys.argv[2:], Path(sys.argv[1]))))",
        str(share), *basic])
    assert missing.returncode == 12
    for app in plan:
        (apps/app.desktop).write_text(f"[Desktop Entry]\nType=Application\nName={app.key}\nExec=/bin/true %U\n")
    assert equipo.preferences(plan)==0
    from gi.repository import Gio
    for entry in plan:
        for mime in equipo.MIMES[entry.role]:
            assert Gio.AppInfo.get_default_for_type(mime, False).get_id()==entry.desktop
    with patch.object(equipo, "INSTALLED", root/"sin-instalar"), patch.object(equipo.subprocess,"run",
            return_value=SimpleNamespace(returncode=1)):
        assert equipo.target(plan,basic,"-")==64
        assert not equipo.INSTALLED.exists()

    # La copia de fstab queda restaurada aun cuando Calamares se interrumpe.
    def route(name):
        return root / Path(name).relative_to("/")

    medium = root / "imagen"
    medium.touch()
    table = route("/etc/fstab")
    table.parent.mkdir()
    table.write_text("medio de prueba")
    runtime = root / "runtime"
    marker = root / "etc/fuyios/instalado"
    with patch.multiple(equipo, LIVE=medium, INSTALLED=marker, RUNTIME=runtime, Path=route):
        def cancel(*args, **kwargs):
            assert not table.exists()
            assert (runtime/"plan").read_text().splitlines() == basic
            return SimpleNamespace(returncode=0)

        with patch.object(equipo.subprocess,"run",side_effect=cancel):
            assert equipo.launch(basic)==10
        assert table.read_text()=="medio de prueba" and not (runtime/"plan").exists()
        with patch.object(equipo.subprocess,"run",side_effect=OSError):
            try:
                equipo.launch(basic)
                raise AssertionError("Se esperaba la interrupción")
            except OSError:
                pass
        assert table.read_text()=="medio de prueba" and not (runtime/"plan").exists()

        # El destino conserva la solicitud incluso si falla la red después de copiar.
        for path in (route("/etc/os-release"), route("/usr/lib/os-release")):
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("IMAGE_ID=live\n")
        route("/etc/apt").mkdir()
        (share/"drivers.list").write_text("fuentes de prueba")
        (share/"VERSION").write_text("0.9")
        keys = [item.key for item in extended]
        with patch.object(equipo,"DATA",share), patch.object(equipo,"checked",side_effect=OSError), \
             patch.object(equipo.pwd,"getpwnam",return_value=SimpleNamespace(pw_uid=1001)), \
             patch.object(equipo.subprocess,"run",return_value=SimpleNamespace(returncode=0)):
            assert equipo.target(extended,keys,"prueba")==12
            assert equipo.target(extended,keys,"prueba")==64
        assert (marker.parent/"1001").read_text().splitlines()==keys
        assert marker.read_text()=="0.9"
        assert route("/etc/os-release").read_text()=="IMAGE_ID=installed\n"
        assert route("/etc/apt/sources.list").read_text()=="fuentes de prueba"

    # Cada inicio usa un proceso nuevo para no reutilizar la caché de GIO.
    # Simulamos la cuenta y dpkg, pero resolvemos los .desktop con GIO real.
    login = """
import sys
from pathlib import Path
from unittest.mock import patch
from live.instalar import equipo
from gi.repository import Gio
equipo.DATA = Path(sys.argv[1])
equipo.INSTALLED = Path(sys.argv[2])
resolve = equipo.choices
with patch.object(equipo.os, "getuid", return_value=1001), patch.object(
        equipo.os, "geteuid", return_value=1001), patch.object(
        equipo, "choices", side_effect=lambda keys: resolve(keys, equipo.DATA)), patch.object(
        equipo.subprocess, "run") as query:
    query.return_value.stdout = sys.argv[3].encode()
    result = equipo.main(["inicio"])
    for app in resolve(sys.argv[4:], equipo.DATA):
        for mime in equipo.MIMES.get(app.role, ()):
            assert Gio.AppInfo.get_default_for_type(mime, False).get_id() == app.desktop
    sys.exit(result)
"""
    def first_login(status, expected):
        return subprocess.run([sys.executable, "-c", login, str(share), str(marker),
                               status, *expected]).returncode

    assert first_login("", basic) == 12
    for app in extended:
        if app.role != "extra":
            (apps/app.desktop).write_text(f"[Desktop Entry]\nType=Application\nName={app.key}\nExec=/bin/true %U\n")
    # Si falta sólo el extra, tampoco aplicar preferencias parciales.
    assert first_login("", basic) == 12
    assert first_login("installed", keys) == 0
    assert (marker.parent/"1001").read_text().splitlines() == keys

    cal = SimpleNamespace(globalstorage=Mock(), utils=Mock())
    with patch.dict(sys.modules,libcalamares=cal):
        job = importlib.import_module("live.instalar.cal_module")
    cal.globalstorage.value.return_value = "prueba"
    with patch.object(job,"Path",return_value=root):
        assert job.run() and not cal.utils.target_env_call.called
        (root/"plan").write_text("\n".join(basic))
        for code in [64,12,0]:
            cal.utils.target_env_call.return_value = code
            assert bool(job.run()) == (code==64)
            cal.utils.target_env_call.assert_called_with(
                ["/usr/local/libexec/fuyi-equipo","destino","prueba",*basic])
            if code != 64:
                assert (root/"completo").read_text()==str(code)
print("Instalación, orígenes, selección por cuenta y asociaciones de archivos OK")
