"""Pruebas del contrato JSON contra la capa compilada, sin una sesión gráfica."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

root = Path(sys.argv[1])
cli = root / "bin/fuyi-app"
with tempfile.TemporaryDirectory() as tmp:
    env = dict(os.environ, XDG_DATA_HOME=tmp + "/data", XDG_RUNTIME_DIR=tmp + "/runtime")

    def call(*args, ok=True):
        p = subprocess.run([cli, *args], capture_output=True, text=True, env=env, timeout=8)
        result = json.loads(p.stdout)
        assert (p.returncode == 0) == ok, (args, result, p.stderr)
        if not ok:
            assert result["error"]
        return result

    apps = {app["id"]: app for app in call("list")}
    for key in ("desktop", "dock", "files", "music", "settings", "terminal", "appslib",
                "windowmanager", "notificationcenter", "controlcenter", "systemmonitor", "updater", "drivers"):
        assert "com.arcynox.fuyios." + key in apps
    assert call("info", "org.fuyios.appstore")["id"] == "com.arcynox.fuyios.appslib"
    for identity, app in apps.items():
        if "desktopEntry" in app:
            entry = (root / "share/applications" / app["desktopEntry"]).read_text()
            assert "X-Fuyi-Application-ID=" + identity in entry
            assert "Exec=" + " ".join(app["command"]) in entry
            assert app["version"] == (root / "share/fuyi/VERSION").read_text().strip()
    call("stop", "org.fuyios.dock", ok=False)
    call("start", "org.fuyios.windowmanager", ok=False)
    call("unregister", "org.fuyios.desktop", ok=False)
    call("info", "../etc/passwd", ok=False)
    manifest = Path(tmp) / "test.json"
    for name, command in (("python", [sys.executable, "-c", "import time; time.sleep(30)"]),
                          ("native", ["/usr/bin/sleep", "30"])):
        id_ = "net.example." + name
        app = dict(schema=1, id=id_, name=name, developer="Prueba", version="1.2",
                   lifecycle="managed", command=command, permissions=[], capabilities=["example"],
                   dependencies=[], protocols=["example"], fileAssociations=["text/plain"],
                   backgroundServices=[])
        for change in ({"command": ["sleep"]}, {"id": "org.fuyios.dock"}, {"id": "com.arcynox.fuyios.fake"}, {"id": "invalid"},
                       {"schema": 2}, {"permissions": "all"}, {"lifecycle": "session"}):
            manifest.write_text(json.dumps(app | change))
            call("register", manifest, ok=False)
        manifest.write_text(json.dumps(app))
        assert call("validate", manifest) == app
        call("info", id_, ok=False)
        call("register", manifest)
        assert call("resolve", "example")[0]["id"] == id_
        assert call("resolve", "text/plain")[0]["id"] == id_
        call("register", manifest, ok=False)
        assert call("info", id_)["state"] == "stopped"
        pid = call("start", id_)["startedPid"]
        try:
            running = call("start", id_)
            assert running["pids"] == [pid] and running["canStop"]
            call("unregister", id_, ok=False)
        finally:
            assert call("stop", id_)["state"] == "stopping"
        for _ in range(60):
            if call("info", id_)["state"] == "stopped":
                break
            time.sleep(.03)
        call("stop", id_, ok=False)
        call("unregister", id_)
        call("info", id_, ok=False)
print("Identidades y ciclo de vida de Fuyi Application Framework OK")
