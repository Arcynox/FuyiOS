"""Cruzar los módulos y el firmware de la misma base Live, sin cargar módulos."""
from collections import defaultdict
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import subprocess
import sys


def module_name(path):
    return Path(path).name.split(".ko")[0].replace("-", "_")


def generate(root):
    owners = {}
    for manifest in sorted((root / "var/lib/dpkg/info").glob("firmware-*.list")):
        for path in manifest.read_text().splitlines():
            if "/lib/firmware/" in path:
                name = path.split("/lib/firmware/", 1)[1]
                owners[re.sub(r"\.(xz|zst|gz)$", "", name)] = manifest.stem

    kernel, = (root / "usr/lib/modules").iterdir()
    aliases = defaultdict(list)
    for line in (kernel / "modules.alias").read_text().splitlines():
        if line.startswith(("alias pci:", "alias usb:", "alias sdio:")):
            _, pattern, module = line.split()
            aliases[module].append(pattern)

    deps, providers, categories = {}, {}, {}
    for line in (kernel / "modules.dep").read_text().splitlines():
        path, dependencies = line.split(":", 1)
        if not path.startswith(("kernel/drivers/net/", "kernel/drivers/scsi/",
                                "kernel/drivers/gpu/drm/", "kernel/sound/")):
            continue
        module = module_name(path)
        deps[module] = [module_name(p) for p in dependencies.split()]
        if "/net/wireless/" in path:
            categories[module] = "Wi-Fi"
        elif "/net/ethernet/" in path or "/net/usb/" in path:
            categories[module] = "Red"
        files = subprocess.check_output(
            ["/usr/sbin/modinfo", "-F", "firmware", kernel / path], text=True).splitlines()
        providers[module] = {owners[f] for f in files if f in owners}

    for module in sorted(aliases.keys() & deps.keys()):
        packages = set(providers[module])
        # modules.dep incluye dependencias transitivas, por ejemplo el chip de un adaptador USB.
        for dep in deps[module]:
            packages.update(providers.get(dep, ()))
        # Algunos módulos compartidos declaran firmware de varios fabricantes.
        # Ante la duda se usan las reglas específicas del Centro.
        package = next(iter(packages)) if len(packages) == 1 else "-"
        kind = categories.get(module, "-")
        if package != "-" or kind != "-":
            yield "\t".join([module, kind, package, *aliases[module]]) + "\n"


if __name__ == "__main__":
    with TemporaryDirectory() as work:
        subprocess.run(["unsquashfs", "-no-progress", "-no-xattrs", "-d", work,
                        sys.argv[1], "usr/lib/modules", "var/lib/dpkg/info/firmware-*.list"],
                       check=True, stdout=subprocess.DEVNULL)
        rows = list(generate(Path(work)))
        Path(sys.argv[2]).write_text("".join(rows))
        print(f"Índice de controladores de la base Live · {len(rows)} módulos")
