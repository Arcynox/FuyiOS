#!/bin/bash
set -euo pipefail
export LC_ALL=C
work=$1
root=$work/root
dpkg-query --admindir="$root/var/lib/dpkg" -W -f='${binary:Package}\t${Version}\t${db:Status-Status}\n' |
  awk '$3=="installed"{print $1"\t"$2}' | sort >"$work/filesystem.packages"
# El espacio de usuario mapea solo al constructor. -pf repone los grupos de
# shadow, sudo, LightDM y otros servicios sin usar sudo en el anfitrión.
python3 live/minimo/metadatos.py "$work"
mksquashfs "$root" "$work/filesystem.squashfs" -noappend -no-progress -no-exports \
  -pf "$work/pseudo" -comp zstd -Xcompression-level 12 -b 256K -processors 4
unsquashfs -lln "$work/filesystem.squashfs" >"$work/output.modes"
grep -q '^-rwsr-xr-x 0/0 .*squashfs-root/usr/bin/sudo$' "$work/output.modes"
grep -q '^-rw-r----- 0/42 .*squashfs-root/etc/shadow$' "$work/output.modes"
grep -q '^drwx.* [1-9][0-9]*/.*squashfs-root/var/lib/lightdm$' "$work/output.modes"
