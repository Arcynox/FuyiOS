#!/usr/bin/python3 -I
"""Puente entre Bienvenida, Calamares y el primer inicio. Nunca particiona discos."""
from dataclasses import dataclass
import fcntl
import os
from pathlib import Path
import pwd
import subprocess
import sys

DATA = Path("/usr/local/share/fuyi")
LIVE = Path("/run/live/medium/live/fuyi.squashfs")
INSTALLED = Path("/etc/fuyios/instalado")
RUNTIME = Path("/run/fuyi-instalador")
ROLES = ("web", "audio", "video", "texto", "pdf")
MIMES = {
    "web": ("x-scheme-handler/https", "x-scheme-handler/http", "text/html", "application/xhtml+xml"),
    "audio": ("audio/mpeg", "audio/mp4", "audio/flac", "audio/ogg", "audio/x-wav", "audio/x-opus+ogg"),
    "video": ("video/mp4", "video/webm", "video/x-matroska", "video/x-msvideo", "video/mpeg"),
    "texto": ("text/plain",),
    "pdf": ("application/pdf",)
}


@dataclass(frozen=True)
class Choice:
    role: str
    key: str
    title: str
    source: str
    ref: str
    desktop: str
    exe: str


def choices(keys, data=DATA):
    entries = {}
    for line in (data / "elecciones.tsv").read_text(encoding="utf8").splitlines():
        entry = Choice(*line.split("\t"))
        entries[entry.role, entry.key] = entry
    extras = keys[len(ROLES):]
    if not len(ROLES) <= len(keys) <= len(ROLES)+10 or len(set(extras)) != len(extras):
        raise ValueError("Selección incompleta o duplicada")
    return [entries[role, key] for role, key in zip((*ROLES, *["extra"]*len(extras)), keys)]


def packages(plan, invoke):
    """Resolver una sola vez las apps compartidas entre música y video."""
    apt = list(dict.fromkeys(x.ref for x in plan if x.source == "apt"))
    hub = list(dict.fromkeys(x.ref for x in plan if x.source == "flatpak"))
    if hub and not Path("/usr/bin/flatpak").exists():
        apt.append("flatpak")
    if apt:
        cmd = ["/usr/bin/apt-get", "-o", "Acquire::Retries=1", "-o", "Acquire::https::Timeout=20",
               "-o", "Dir::Etc::sourcelist=/usr/local/share/fuyi/debian.list",
               "-o", "Dir::Etc::sourceparts=-", "-o", "APT::Get::List-Cleanup=0"]
        invoke(cmd + ["-o", "APT::Update::Error-Mode=any", "update"])
        invoke(cmd + ["-y", "--no-remove", "--no-install-recommends", "install", *apt])
    if hub:
        invoke(["/usr/bin/flatpak", "remote-add", "--system", "--if-not-exists", "flathub",
                "https://dl.flathub.org/repo/flathub.flatpakrepo"])
        for app in hub:
            invoke(["/usr/bin/flatpak", "install", "--system", "--noninteractive", "-y",
                    "flathub", f"app/{app}/x86_64/stable"])


def launch(keys):
    if not LIVE.is_file() or INSTALLED.exists():
        return 64
    RUNTIME.mkdir(mode=0o700, exist_ok=True)
    with (RUNTIME / "lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        plan = RUNTIME / "plan"
        (RUNTIME / "completo").unlink(missing_ok=True)
        # Como el lanzador de Debian, apartar la fstab del medio sólo en Live.
        table, backup = Path("/etc/fstab"), Path("/etc/fstab.fuyi-apartada")
        if backup.exists():
            return 67
        if table.is_file():
            table.rename(backup)
        try:
            plan.write_text("\n".join(keys)+"\n")
            result = subprocess.run(["/usr/bin/calamares"], stdout=subprocess.DEVNULL, check=False)
            if result.returncode:
                return 1
            receipt = RUNTIME / "completo"
            return int(receipt.read_text()) if receipt.exists() else 10
        finally:
            if backup.exists():
                backup.rename(table)
            plan.unlink(missing_ok=True)
            (RUNTIME / "completo").unlink(missing_ok=True)


def target(plan, keys, account):
    # Sólo el job, dentro de la raíz montada por Calamares, crea la marca.
    if INSTALLED.exists() or subprocess.run(["/usr/bin/systemd-detect-virt", "--chroot"]).returncode:
        return 64
    user = pwd.getpwuid(1000) if account == "-" else pwd.getpwnam(account)
    if user.pw_uid < 1000 or user.pw_uid >= 65534:
        return 64
    INSTALLED.parent.mkdir(parents=True, exist_ok=True)
    INSTALLED.write_text((DATA / "VERSION").read_text())
    for path in (Path("/etc/os-release"), Path("/usr/lib/os-release")):
        path.write_text(path.read_text().replace("IMAGE_ID=live", "IMAGE_ID=installed"))
    # Mantener las mismas fuentes HTTPS que en la sesión Live.
    Path("/etc/apt/sources.list").write_text((DATA / "drivers.list").read_text())
    Path("/etc/motd").write_text("FuyiOS · Arcynox\n")
    Path("/usr/local/share/applications/fuyi-sistema.desktop").unlink(missing_ok=True)
    request = INSTALLED.parent / str(user.pw_uid)
    request.write_text("\n".join(keys)+"\n")
    # Una caída de red tras particionar no debe invalidar la instalación.
    try:
        packages(plan, checked)
    except (subprocess.CalledProcessError, OSError):
        # El usuario puede retomar la selección desde Bienvenida al ingresar.
        return 12
    return 0


def checked(argv):
    subprocess.run(argv, check=True, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)


def preferences(plan):
    # Sólo en la sesión del usuario. Nunca se escribe un HOME desde el instalador.
    from gi.repository import Gio
    apps = {}
    for item in plan:
        if item.role == "extra":
            if subprocess.run(["/usr/bin/dpkg-query", "-W", "-f=${db:Status-Status}", item.ref],
                              capture_output=True).stdout != b"installed":
                return 12
            continue
        try:
            app = Gio.DesktopAppInfo.new(item.desktop)
        except TypeError:
            app = None
        if not app and item.source != "flatpak":
            app = next((a for a in Gio.AppInfo.get_all()
                        if a.should_show() and Path(a.get_executable() or "").name == item.exe), None)
        if not app:
            return 12
        apps[item.role] = app
    for role, app in apps.items():
        for mime in MIMES[role]:
            if not app.set_as_default_for_type(mime):
                return 13
    return 0


def main(argv):
    if not argv or not (DATA / "VERSION").is_file():
        return 64
    action, *keys = argv
    account = keys.pop(0) if action == "destino" and keys else None
    if action == "inicio" and not keys and os.geteuid() != 0 and INSTALLED.is_file():
        keys = (INSTALLED.parent / str(os.getuid())).read_text().splitlines()
        action = "preferencias"
    plan = choices(keys)
    if action == "preferencias" and os.geteuid() != 0:
        if not (LIVE.is_file() or INSTALLED.is_file()):
            return 64
        os.environ["XDG_DATA_DIRS"] = "/var/lib/flatpak/exports/share:" + (
            os.environ.get("XDG_DATA_DIRS") or "/usr/local/share:/usr/share")
        from gi.repository import GLib
        try:
            return preferences(plan)
        except GLib.Error:
            return 13
    if os.geteuid() != 0:
        return 64
    os.environ.update(PATH="/usr/sbin:/usr/bin:/sbin:/bin", DEBIAN_FRONTEND="noninteractive")
    if action == "instalar":
        return launch(keys)
    if action == "destino" and account:
        return target(plan, keys, account)
    if action == "descargar" and (LIVE.is_file() or INSTALLED.is_file()):
        with open("/run/fuyi-apt.lock", "a") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            packages(plan, checked)
        return 0
    return 64


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (KeyError, ValueError):
        sys.exit(64)
    except BlockingIOError:
        sys.exit(67)
    except (OSError, subprocess.CalledProcessError):
        sys.exit(1)
