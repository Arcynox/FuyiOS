#!/bin/bash
set -euo pipefail
root=$(realpath "$1/root")
conf=$(realpath live/minimo)
[[ "$root" == "$PWD"/.vm/live/*/root && -s "$root/var/lib/dpkg/status" && ! -e "$root/usr/sbin/policy-rc.d" ]]
# Los únicos archivos de escritura pertenecen a la copia extraída.
trap 'if [[ ! -s "$root/usr/sbin/policy-rc.d" ]]; then unlink "$root/usr/sbin/policy-rc.d" 2>/dev/null || :; fi' EXIT
bwrap --unshare-all --as-pid-1 --die-with-parent --new-session --uid 0 --gid 0 \
  --clearenv --setenv PATH /usr/sbin:/usr/bin:/sbin:/bin --setenv HOME /root \
  --bind "$root" / --chdir / --proc /proc --dev /dev --tmpfs /tmp --tmpfs /run \
  --ro-bind /usr/lib/x86_64-linux-gnu/libeatmydata.so.1 /run/nosync.so --setenv LD_PRELOAD /run/nosync.so \
  --ro-bind "$PWD/.vm/live/kernel" /run/kernel \
  --ro-bind "$conf" /run/fuyi --ro-bind "$conf/policy-rc.d" /usr/sbin/policy-rc.d \
  --ro-bind "$conf/initramfs.conf" /etc/initramfs-tools/update-initramfs.conf \
  /bin/bash /run/fuyi/purgar
