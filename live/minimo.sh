#!/bin/bash
# Recibe la base que ya verificó iso.sh. No ejecutar como root.
set -euo pipefail
export LC_ALL=C
iso=$1
output=$2
[[ $EUID != 0 ]]
cache=.vm/live
key=$(sha256sum live/minimo.sh live/minimo/* | sha256sum | cut -d' ' -f1)
dest=$cache/base-$3-$key
if [[ ! -e "$dest/verified" ]]; then
    # Sumas del índice firmado de trixie-security del 24 de diciembre de 2026.
    # Nunca pasar paquetes sin verificar al sistema de construcción aislado.
    mkdir -p "$cache/kernel"
    while read -r hash deb; do
        if [[ ! -s "$cache/kernel/$deb" ]]; then
            path="pool/updates/main/l/linux-signed-amd64/$deb"
            for mirror in https://deb.debian.org/debian-security \
                https://snapshot.debian.org/archive/debian-security/20261225T000000Z; do
                if curl -fsSL --retry 2 "$mirror/$path" -o "$cache/kernel/$deb.tmp" &&
                    echo "$hash  $cache/kernel/$deb.tmp" | sha256sum -c; then
                    mv "$cache/kernel/$deb.tmp" "$cache/kernel/$deb"
                    break
                fi
            done
        fi
    done <live/minimo/kernel.sha256
    (cd "$cache/kernel" && sha256sum -c ../../../live/minimo/kernel.sha256)
    work=$(mktemp -d "$cache/debian.XXXXXX")
    echo "Preparando Debian mínimo en $work"
    lba=$(xorriso -indev "$iso" -find /live/filesystem.squashfs -exec report_lba -- 2>/dev/null |
          awk -F, '/^File data lba:/ {print $2+0}')
    [[ $lba =~ ^[0-9]+$ && $lba -gt 0 ]]
    offset=$((lba * 2048))
    unsquashfs -lln -o "$offset" "$iso" >"$work/modes"
    unsquashfs -no-xattrs -no-progress -o "$offset" -d "$work/root" "$iso"
    unshare -Ur unsquashfs -no-progress -o "$offset" -d "$work/caps" "$iso" \
      usr/lib/x86_64-linux-gnu/gstreamer1.0/gstreamer-1.0/gst-ptp-helper
    bash live/minimo/aislar.sh "$work"
    unshare -Ur bash live/minimo/empaquetar.sh "$work"
    mkdir "$dest"
    mv "$work/filesystem.squashfs" "$work/filesystem.packages" "$dest/"
    cp "$work"/root/boot/vmlinuz-* "$dest/vmlinuz"
    cp "$work"/root/boot/initrd.img-* "$dest/initrd.img"
    (cd "$dest" && sha256sum filesystem.squashfs filesystem.packages vmlinuz initrd.img >verified)
    # Limitar la limpieza al directorio temporal recién creado.
    python3 -c 'import shutil,sys; shutil.rmtree(sys.argv[1])' "$work"
fi
(cd "$dest" && sha256sum -c verified)
ln "$dest"/{filesystem.squashfs,filesystem.packages,vmlinuz,initrd.img} "$output/"
