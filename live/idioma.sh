#!/bin/bash
# Ejecutar únicamente después de verificar el SHA-256 de la ISO de Debian.
set -euo pipefail
iso=$1
work=$2
src=$work/idioma
lba=$(xorriso -indev "$iso" -find /live/filesystem.squashfs -exec report_lba -- 2>/dev/null |
    awk -F, '/^File data lba:/ {print $2+0}')
[[ $lba =~ ^[0-9]+$ && $lba -gt 0 ]]
lib=usr/lib/x86_64-linux-gnu
unsquashfs -no-progress -o "$((lba * 2048))" -d "$src" "$iso" \
    usr/bin/localedef "$lib/libxfce4panel-2.0.so.4.0.0" "$lib/libc.so.6" "$lib/ld-linux-x86-64.so.2" \
    usr/share/i18n/locales usr/share/i18n/charmaps/UTF-8.gz
gzip -dc "$src/usr/share/i18n/charmaps/UTF-8.gz" > "$src/UTF-8"
mkdir -p "$work/root/usr/lib/locale"
I18NPATH="$PWD/$src/usr/share/i18n" "$src/$lib/ld-linux-x86-64.so.2" --library-path "$src/$lib" \
    "$src/usr/bin/localedef" --no-archive -i es_AR -f "$PWD/$src/UTF-8" "$work/root/usr/lib/locale/es_AR.utf8"
test -s "$work/root/usr/lib/locale/es_AR.utf8/LC_CTYPE"
