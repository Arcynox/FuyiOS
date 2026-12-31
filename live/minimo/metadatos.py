"""Reconstruir los propietarios y modos especiales de la base Debian verificada."""
from pathlib import Path
import os
import re
import stat
import sys

work = Path(sys.argv[1])
root = work / "root"
if os.getuid() != 0 or Path("/proc/self/uid_map").read_text().split()[-1] != "1":
    raise SystemExit("Se necesita un espacio de usuario aislado")
# La única capacidad extendida de esta edición corresponde al auxiliar PTP.
helper = Path("usr/lib/x86_64-linux-gnu/gstreamer1.0/gstreamer-1.0/gst-ptp-helper")
if (root / helper).is_file():
    src = work / "caps" / helper
    if src.read_bytes() != (root / helper).read_bytes():
        raise ValueError("El auxiliar PTP cambió")
    os.setxattr(root / helper, "security.capability", os.getxattr(src, "security.capability"))

with (work / "pseudo").open("w") as out, (work / "modes").open() as source:
    print("var/cache/apt/archives/partial m 700 42 0", file=out)
    for line in source:
        mode, owner, size, date, time, raw = line.rstrip().split(None, 5)
        if mode[0] == "l" or (owner == "0/0" and not set(mode) & set("sStT")):
            continue
        name = raw.removeprefix("squashfs-root/")
        if not re.fullmatch(r"[a-zA-Z0-9_+./-]+", name) or ".." in name.split("/"):
            raise ValueError(name)
        path = root / name
        if not path.exists() or path.is_symlink():
            continue
        bits = stat.S_IMODE(path.stat().st_mode)
        for i, mask in ((3, stat.S_ISUID), (6, stat.S_ISGID), (9, stat.S_ISVTX)):
            if mode[i] in "sStT":
                bits |= mask
        uid, gid = owner.split("/")
        print(name, "m", format(bits, "o"), uid, gid, file=out)
