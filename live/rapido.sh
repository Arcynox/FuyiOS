#!/bin/bash
# El cargador de QEMU recibe los mismos archivos y parámetros que el menú BIOS.
set -euo pipefail
iso=$1
shift
work=$(mktemp -d)
trap 'rm -f "$work"/{vmlinuz,initrd.img,isolinux.cfg}; rmdir "$work"' EXIT
xorriso -osirrox on -indev "$iso" \
    -extract /live/vmlinuz "$work/vmlinuz" \
    -extract /live/initrd.img "$work/initrd.img" \
    -extract /isolinux/isolinux.cfg "$work/isolinux.cfg"
opts=$(awk '$1=="APPEND" {sub(/^[[:space:]]*APPEND[[:space:]]+/,""); print; exit}' "$work/isolinux.cfg")
[[ $opts == boot=live* ]]
"$@" -kernel "$work/vmlinuz" -initrd "$work/initrd.img" -append "$opts"
