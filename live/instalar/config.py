"""Integración con la versión de Calamares incluida en Debian Live 13."""
import shutil
from pathlib import Path
import subprocess
import tempfile

from .catalogo import generar


def preparar(root, image=None):
    share = root / "usr/local/share/fuyi"
    generar(share)
    here = Path(__file__).parent
    shutil.copy2(here / "equipo.py", root / "usr/local/libexec/fuyi-equipo")
    module = root / "usr/lib/calamares/modules/fuyi"
    module.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(here / "cal_module.py", module / "main.py")
    (module / "module.desc").write_text(
        '---\ntype: job\nname: fuyi\ninterface: python\nscript: main.py\nweight: 8\n')
    if image is None:
        return
    # Partir de las etapas y auxiliares de la base verificada, sin copiar
    # temas, imágenes ni diapositivas de la distribución en el repositorio.
    dest = root / "etc/calamares"
    dest.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(["unsquashfs", "-quiet", "-no-progress", "-d", tmp, str(image),
                        "etc/calamares/settings.conf", "etc/calamares/modules/users.conf"], check=True)
        original = Path(tmp) / "etc/calamares"
        config = (original / "settings.conf").read_text()
        users = (original / "modules/users.conf").read_text()
    for before, after in (
        ("branding: debian", "branding: fuyi"),
        ("prompt-install: false", "prompt-install: true"),
        ("disable-cancel-during-exec: false", "disable-cancel-during-exec: true\nhide-back-and-next-during-exec: true"),
        ("  - sources-final\n  - umount", "  - sources-final\n  - fuyi\n  - umount"),
    ):
        if config.count(before) != 1:
            raise ValueError("Revisá la configuración de Calamares de la base")
        config = config.replace(before, after)
    (dest / "settings.conf").write_text(config)
    modules = dest / "modules"
    modules.mkdir(exist_ok=True)
    # Sin conexión Calamares recurre a Nueva York si faltan estos campos.
    (modules / "locale.conf").write_text('---\nregion: "America"\nzone: "Argentina/Buenos_Aires"\n')
    # Los grupos de servicio de impresoras y escáner pueden no existir en la base reducida.
    users = users.replace("    - lpadmin\n", "").replace("    - scanner\n", "")
    (modules / "users.conf").write_text(users.replace("minLength: -1", "minLength: 8"))
    (modules / "unpackfs.conf").write_text("""---
unpack:
  - source: "/run/live/medium/live/filesystem.squashfs"
    sourcefs: "squashfs"
    destination: ""
  - source: "/run/live/medium/live/fuyi.squashfs"
    sourcefs: "squashfs"
    destination: ""
""")
    (modules / "packages.conf").write_text("""---
backend: apt
operations:
  - remove:
      - live-boot
      - live-config
      - live-config-systemd
      - live-tools
      - calamares-settings-debian
      - calamares
""")
    (modules / "finished.conf").write_text("""---
restartNowEnabled: true
restartNowChecked: false
restartNowCommand: "systemctl -i reboot"
""")
    (modules / "welcome.conf").write_text("""---
showSupportUrl: true
showKnownIssuesUrl: false
showReleaseNotesUrl: true
requirements:
    requiredStorage: 25
    requiredRam: 2.0
    check: [ storage, ram, power, root ]
    required: [ storage, ram, root ]
""")
    brand = dest / "branding/fuyi"
    brand.mkdir(parents=True)
    shutil.copyfile(share / "originales/fuyios.svg", brand / "fuyi.svg")
    shutil.copyfile(here / "instalacion.qml", brand / "instalacion.qml")
    shutil.copyfile(here / "estilo.qss", brand / "stylesheet.qss")
    version = (share / "VERSION").read_text().strip()
    (brand / "branding.desc").write_text(f"""---
componentName: fuyi
welcomeStyleCalamares: true
welcomeExpandingLogo: true
windowExpanding: normal
windowSize: 800px,560px
windowPlacement: center
strings:
    productName: FuyiOS
    shortProductName: FuyiOS
    version: "{version}"
    shortVersion: "{version}"
    versionedName: "FuyiOS {version}"
    shortVersionedName: "FuyiOS {version}"
    bootloaderEntryName: FuyiOS
    productUrl: https://github.com/Arcynox/FuyiOS
    supportUrl: https://github.com/Arcynox/FuyiOS/issues
    releaseNotesUrl: https://github.com/Arcynox/FuyiOS/releases
sidebar: widget
navigation: widget
slideshow: instalacion.qml
slideshowAPI: 1
images:
    productLogo: fuyi.svg
    productIcon: fuyi.svg
    productWelcome: fuyi.svg
style:
    SidebarBackground: "#142239"
    SidebarText: "#FFFFFF"
    SidebarTextCurrent: "#FFFFFF"
    SidebarBackgroundCurrent: "#0969ED"
""")
