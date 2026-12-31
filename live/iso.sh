#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
cache=.vm/live
mkdir -p "$cache" dist
base=debian-live-13.8.0-amd64-xfce.iso
sha=99e40aa5a1602454f28042a1199852e90c283182f29ba3736cb4f3f0fe174dae
if [[ ! -s $cache/$base ]]; then
  for release in current-live archive/13.8.0-live; do
    if curl -fL --retry 2 "https://cdimage.debian.org/debian-cd/$release/amd64/iso-hybrid/$base" -o "$cache/$base.tmp"; then
      mv "$cache/$base.tmp" "$cache/$base"
      break
    fi
  done
fi
echo "$sha  $cache/$base" | sha256sum -c
version=$(cat VERSION)
out=FuyiOS-$version-amd64.iso
work=$(mktemp -d "$cache/remix.XXXXXX")
bash live/minimo.sh "$cache/$base" "$work" "$sha"
/usr/bin/python3 live/preparar.py "$work/root" "$work/filesystem.squashfs"
/usr/bin/python3 live/firmware.py "$work/filesystem.squashfs" "$work/root/usr/local/share/fuyi/firmware.tsv"
./live/idioma.sh "$cache/$base" "$work"
./live/inter.sh "$cache" "$work"
/usr/bin/python3 live/arranque/tema.py "$work"
cc -O2 live/reloj.c -o "$work/root/usr/local/bin/fuyi-reloj" $(pkg-config --cflags --libs gtk+-3.0)
cc -O2 live/imagenes.c -o "$work/root/usr/local/libexec/fuyi-imagenes" $(pkg-config --cflags --libs gtk+-3.0 x11 libsoup-3.0 libwebp)
moddir="$work/root/usr/lib/x86_64-linux-gnu/xfce4/panel/plugins"
mkdir -p "$moddir"
cc -fPIC -shared -O2 live/barra.c -o "$moddir/libfuyibarra.so" \
  "$work/idioma/usr/lib/x86_64-linux-gnu/libxfce4panel-2.0.so.4.0.0" $(pkg-config --cflags --libs gtk+-3.0 gio-unix-2.0 x11) -l:libwnck-3.so.0 -lm
mksquashfs "$work/root" "$work/fuyi.squashfs" -noappend -all-root -no-progress -comp zstd -Xcompression-level 8
# live-config 0070-tzdata solo lee dos segmentos. tzdata convierte este alias al nombre canónico.
opts="boot=live components locales=es_AR.UTF-8 keyboard-layouts=latam timezone=America/Buenos_Aires username=fuyi hostname=fuyios"
# El cargador EFI localiza el medio por la ruta /.disk/info.
printf 'FuyiOS %s Live amd64\n' "$version" > "$work/info"
cat > "$work/grub.cfg" <<GRUB
set default=0
set timeout=2
set menu_color_normal=light-gray/black
set menu_color_highlight=white/blue
menuentry 'Iniciar FuyiOS $version' {
 linux /live/vmlinuz $opts quiet splash loglevel=3 findiso=\${iso_path}
 initrd /live/initrd.img
}
menuentry 'FuyiOS $version - modo grafico seguro' {
 linux /live/vmlinuz $opts nomodeset findiso=\${iso_path}
 initrd /live/initrd.img
}
GRUB
cat > "$work/isolinux.cfg" <<BIOS
DEFAULT vesamenu.c32
PROMPT 0
TIMEOUT 20
MENU TITLE FuyiOS $version
MENU COLOR screen 37;40 #ffffffff #ff101826 none
MENU COLOR border 30;44 #ff64748b #ff101826 none
MENU COLOR title 1;37;44 #ffffffff #ff101826 none
MENU COLOR unsel 37;44 #ffd2ddeb #ff101826 none
MENU COLOR sel 7;37;40 #ffffffff #ff2469db none
MENU COLOR tabmsg 37;40 #ffbdc9dc #ff101826 none
MENU COLOR timeout 1;37;40 #ffffffff #ff101826 none
MENU COLOR timeout_msg 37;40 #ffbdc9dc #ff101826 none
MENU TABMSG Enter para iniciar    Tab para editar opciones
MENU AUTOBOOT Inicio en # segundo{,s}
LABEL live
 MENU LABEL Iniciar FuyiOS
 MENU DEFAULT
 LINUX /live/vmlinuz
 INITRD /live/initrd.img
 APPEND $opts quiet splash loglevel=3
LABEL safe
 MENU LABEL Modo grafico seguro
 LINUX /live/vmlinuz
 INITRD /live/initrd.img
 APPEND $opts nomodeset
BIOS
xorriso -osirrox on -indev "$cache/$base" -extract /md5sum.txt "$work/md5sum.txt" -extract /sha256sum.txt "$work/sha256sum.txt"
for algo in md5sum sha256sum; do
  file="$work/$algo.txt"
  chmod u+w "$file"
  sed -i -E '/ (\.\/)?(live\/filesystem.squashfs|live\/filesystem.packages|isolinux\/isolinux.cfg|boot\/grub\/grub.cfg|md5sum.txt|sha256sum.txt)$/d' "$file"
  sed -i -E '/ (\.\/)?((firmware|install|pool-udeb)\/|\.disk\/(base_installable|udeb_include)$|isolinux\/install.cfg$|boot\/grub\/install(_start)?.cfg$)/d' "$file"
  sed -i -E '/ (\.\/)?live\/(initrd\.img|vmlinuz)(-.*)?$/d' "$file"
  sed -i -E '/ (\.\/)?(\.disk\/(info|generator|mkisofs)|boot\/grub\/(live-theme\/.*|theme.cfg|config.cfg|splash.png)|isolinux\/(splash.png|stdmenu.cfg|live.cfg|menu.cfg|utilities.cfg))$/d' "$file"
  for item in .disk/info live/vmlinuz live/initrd.img live/filesystem.squashfs live/filesystem.packages live/fuyi.squashfs isolinux/isolinux.cfg boot/grub/grub.cfg; do
    hash=$("$algo" "$work/${item##*/}" | cut -d' ' -f1)
    echo "$hash  ./$item" >> "$file"
  done
done
xorriso -indev "$cache/$base" -outdev "$work/out.iso" \
  -volid "FUYIOS_${version//./_}" -publisher "Arcynox" -application_id "FuyiOS" \
  -rm_r /install /pool-udeb /firmware /boot/grub/live-theme -- \
  -rm /debian /.disk/generator /.disk/mkisofs /boot/grub/theme.cfg /boot/grub/config.cfg /boot/grub/splash.png -- \
  -rm /isolinux/splash.png /isolinux/stdmenu.cfg /isolinux/live.cfg /isolinux/menu.cfg /isolinux/utilities.cfg -- \
  -map "$work/info" /.disk/info \
  -rm /live/vmlinuz-6.12.117+deb13-amd64 /live/initrd.img-6.12.117+deb13-amd64 -- \
  -map "$work/vmlinuz" /live/vmlinuz -map "$work/initrd.img" /live/initrd.img \
  -rm /.disk/base_installable /.disk/udeb_include /isolinux/install.cfg /boot/grub/install.cfg /boot/grub/install_start.cfg -- \
  -map "$work/filesystem.squashfs" /live/filesystem.squashfs \
  -map "$work/filesystem.packages" /live/filesystem.packages \
  -map "$work/fuyi.squashfs" /live/fuyi.squashfs \
  -map "$work/grub.cfg" /boot/grub/grub.cfg \
  -map "$work/isolinux.cfg" /isolinux/isolinux.cfg \
  -map "$work/md5sum.txt" /md5sum.txt -map "$work/sha256sum.txt" /sha256sum.txt \
  -boot_image any replay -commit -end
mv "$work/out.iso" "dist/$out"
(cd dist && sha256sum "$out" > "$out.sha256")
echo "dist/$out"
