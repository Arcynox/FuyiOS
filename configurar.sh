#!/bin/sh
set -eu
cd "$(dirname "$0")"
. /etc/os-release
if [ "$ID" != debian ] || [ "${VERSION_CODENAME:-}" != trixie ]; then
    echo "Prepará una máquina virtual con Debian 13. Ver README.md." >&2
    exit 1
fi
install -m 644 CHANGELOG.md config/includes.chroot/usr/local/share/fuyi/CHANGELOG.md
bash live/native/build.sh config/includes.chroot/usr/local
install -m 755 live/sesion.sh config/includes.chroot/usr/local/bin/fuyi-fondo
lb config --mode debian --distribution trixie --architectures amd64 \
    --binary-images iso-hybrid --debian-installer none \
    --archive-areas "main non-free-firmware" \
    --iso-application FuyiOS --iso-publisher Arcynox \
    --bootappend-live "boot=live components locales=es_AR.UTF-8 keyboard-layouts=latam timezone=America/Buenos_Aires username=fuyi hostname=fuyios"
