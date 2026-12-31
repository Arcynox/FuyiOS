"""Job de Calamares posterior a la creación de la cuenta y las fuentes APT."""
from pathlib import Path
import libcalamares


def pretty_name():
    return "Configurar las aplicaciones de FuyiOS"


def run():
    runtime = Path("/run/fuyi-instalador")
    account = libcalamares.globalstorage.value("username") or "-"
    plan = runtime / "plan"
    if not plan.is_file():
        return ("Falta la selección de aplicaciones", "Iniciá el instalador desde Bienvenida.")
    keys = plan.read_text().splitlines()
    # Nunca ejecutar la instalación en el equipo Live.
    code = libcalamares.utils.target_env_call(
        ["/usr/local/libexec/fuyi-equipo", "destino", account, *keys])
    if code not in (0, 12):
        return ("No se pudo configurar FuyiOS", "Revisá el registro de instalación antes de reiniciar.")
    if code == 12:
        libcalamares.utils.warning("Las descargas se retomarán desde Bienvenida en el primer inicio.")
    (runtime / "completo").write_text(str(code))
    return None
