"""Probar el flujo privilegiado sin tocar los repositorios del equipo."""
import runpy
from types import SimpleNamespace
from unittest.mock import patch, mock_open

helper = runpy.run_path("tools/reference/libexec/fuyi-actualizar")
main = helper["main"]
plan = helper["plan"]
sample = "Inst alpha [1.0] (1.1 Debian:13/stable [amd64])\n"
token = plan(sample)["token"]
assert plan(sample)["rows"] == [("alpha", "1.0", "1.1")]
assert plan("")["rows"] == []
for bad in ("Remv alpha [1.0]", "Inst alpha (1.0 Debian)", "Purg alpha"):
    try:
        plan(bad)
    except ValueError:
        continue
    raise AssertionError(bad)

with patch("os.geteuid", return_value=0), patch("pathlib.Path.is_dir", return_value=True), \
     patch("builtins.open", mock_open()), patch("fcntl.flock") as lock, \
     patch("subprocess.check_output", return_value="Installed-Size: 42\nSize: 500\n"), \
     patch("shutil.disk_usage") as usage, patch.dict(main.__globals__, run=lambda *args: sample):
    assert main(["--help"]) == 64
    assert main(["buscar", "otro"]) == 64
    lock.side_effect = BlockingIOError()
    try:
        main(["buscar"])
    except BlockingIOError:
        pass
    else:
        raise AssertionError("Se ignoró el bloqueo")
    lock.side_effect = None
    calls = []
    def simulate(*args):
        calls.append(args)
        return sample
    main.__globals__["run"] = simulate
    assert main(["0"*64]) == 65
    usage.return_value = SimpleNamespace(free=0)
    assert main([token]) == 66
    assert ("-y", "upgrade") not in calls
    usage.return_value = SimpleNamespace(free=2**30)
    assert main([token]) == 0
    assert calls.count(("-y", "upgrade")) == 1
print("Plan de actualización, bloqueo y espacio temporal OK")
