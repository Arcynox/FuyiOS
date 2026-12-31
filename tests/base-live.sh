#!/bin/bash
# Comprobar el contenido publicado y el manifiesto, no los paquetes del host.
set -euo pipefail
export LC_ALL=C
iso=$1
work=$(mktemp -d)
trap 'rm -f "$work"/{packages,paths,grub-defaults,installed,sha256sum.txt,initrd.img,vmlinuz,initrd-files,entry}; rmdir "$work"' EXIT
version=$(cat VERSION)
xorriso -indev "$iso" -pvd_info 2>/dev/null | grep -Fx "Volume Id    : FUYIOS_${version//./_}"
for entry in /.disk/info /boot/grub/grub.cfg /isolinux/isolinux.cfg; do
    xorriso -osirrox on -indev "$iso" -extract "$entry" "$work/entry" 2>/dev/null
    content=$(cat "$work/entry")
    rm -f "$work/entry"
    grep -Fq "FuyiOS $version" <<<"$content"
    if [[ "$entry" = /isolinux/isolinux.cfg ]]; then
        grep -Fqx 'MENU TABMSG Enter para iniciar    Tab para editar opciones' <<<"$content"
        grep -Fqx 'MENU AUTOBOOT Inicio en # segundo{,s}' <<<"$content"
    fi
    if grep -Eiq 'xfce|debian' <<<"$content"; then exit 1; fi
done
xorriso -osirrox on -indev "$iso" -extract /live/filesystem.packages "$work/packages" \
  -extract /live/initrd.img "$work/initrd.img" -extract /live/vmlinuz "$work/vmlinuz" \
  -extract /sha256sum.txt "$work/sha256sum.txt"
cut -f1 "$work/packages" | cut -d: -f1 | sort -u >"$work/installed"
if grep -Ex "(gnome-mines|supertuxkart|0ad)(-data.*)?" "$work/installed"; then exit 1; fi
for name in $(cat live/minimo/conservar); do
    grep -Fxq "$name" "$work/installed" || { echo "Falta $name"; exit 1; }
done
if grep -xFf <(tr ' ' '\n' <live/minimo/retirar) "$work/installed"; then exit 1; fi
if grep -E ' (\./)?(install|firmware|pool-udeb)/' "$work/sha256sum.txt"; then exit 1; fi
for name in filesystem.squashfs filesystem.packages fuyi.squashfs initrd.img vmlinuz; do
    test "$(grep -Fc " ./live/$name" "$work/sha256sum.txt")" = 1
done
lba=$(xorriso -indev "$iso" -find /live/filesystem.squashfs -exec report_lba -- 2>/dev/null |
    awk -F, '/^File data lba:/ {print $2+0}')
[[ $lba =~ ^[0-9]+$ && $lba -gt 0 ]]
unsquashfs -ls -o "$((lba * 2048))" "$iso" >"$work/paths"
for cmd in calamares rsync unsquashfs xfce4-session xfwm4 xfce4-panel thunar pdftoppm pdftotext pdfunite firefox-esr pkexec sudo mousepad xrandr xfce4-terminal 7z tar gzip notify-send paplay spd-say xflock4 curl; do
    grep -Fxq "squashfs-root/usr/bin/$cmd" "$work/paths" || { echo "Falta $cmd"; exit 1; }
done
if grep -E '^squashfs-root/usr/bin/(soffice|libreoffice|xsane|xfburn|quodlibet)$' "$work/paths"; then exit 1; fi
grep -Fq '/thunarx-3/thunar-uca.so' "$work/paths"
grep -Fq '/libwebp.so.7' "$work/paths"
kernel=$(awk 'NR==1 {split($2,p,"_"); sub(/^linux-image-/,"",p[1]); print p[1]}' live/minimo/kernel.sha256)
grep -Fxq "linux-image-$kernel" "$work/installed"
grep -Fxq "squashfs-root/usr/lib/modules/$kernel/modules.dep" "$work/paths"
unsquashfs -cat -o "$((lba * 2048))" "$iso" "boot/vmlinuz-$kernel" | cmp - "$work/vmlinuz"
unsquashfs -cat -o "$((lba * 2048))" "$iso" "boot/initrd.img-$kernel" >"$work/entry"
size=$(stat -c %s "$work/entry")
cmp -n "$size" "$work/entry" "$work/initrd.img"
offset=$(( (size+3)/4*4 ))
test "$(dd if="$work/initrd.img" bs=1 skip="$offset" count=6 status=none)" = 070701
tail -c "+$((offset+1))" "$work/initrd.img" | cpio --quiet -it >"$work/paths"
grep -Fxq "etc/plymouth/plymouthd.conf" "$work/paths"
tail -c "+$((offset+1))" "$work/initrd.img" | cpio --quiet -i --to-stdout etc/plymouth/plymouthd.conf | grep -Fx 'Theme=fuyi'
for item in fuyi.plymouth fuyi.script monte.png pulso.png; do
    grep -Fxq "usr/share/plymouth/themes/fuyi/$item" "$work/paths"
done
for name in vmlinuz initrd.img; do
    grep -Fxq "$(sha256sum "$work/$name" | cut -d' ' -f1)  ./live/$name" "$work/sha256sum.txt"
done
TMPDIR="$work" lsinitramfs "$work/entry" >"$work/initrd-files"
grep -Fq "lib/modules/$kernel/" "$work/initrd-files"
grep -Fxq "scripts/live" "$work/initrd-files"
echo "Kernel, módulos e initramfs Live verificados · $kernel"
echo "Base Live verificada · $(wc -l <"$work/packages") paquetes"
# Verificar también la capa propia, incluso si la base conserva Python para otras aplicaciones.
native_lba=$(xorriso -indev "$iso" -find /live/fuyi.squashfs -exec report_lba -- 2>/dev/null |
    awk -F, '/^File data lba:/ {print $2+0}')
[[ $native_lba =~ ^[0-9]+$ && $native_lba -gt 0 ]]
native_offset=$((native_lba * 2048))
unsquashfs -cat -o "$native_offset" "$iso" etc/os-release | grep -Fx "PRETTY_NAME=\"FuyiOS $version\""
unsquashfs -cat -o "$native_offset" "$iso" usr/local/share/applications/fuyi-ayuda.desktop |
    grep -Fx 'Exec=/usr/local/bin/fuyi-bienvenida --ayuda'
unsquashfs -cat -o "$native_offset" "$iso" etc/skel/.local/share/applications/xfce4-terminal.desktop |
    grep -Fx 'Name[es_AR]=Terminal'
unsquashfs -ls -o "$native_offset" "$iso" >"$work/paths"
for notice in LICENSE CREDITOS.md; do
    unsquashfs -cat -o "$native_offset" "$iso" "usr/local/share/fuyi/$notice" | cmp - "$notice"
done
if grep -Ei '(^|/)(referencias-[^/]+/|agents?\.md$|[^/]+\.pdf$|\.env(\.|$))' "$work/paths"; then exit 1; fi
grep -Fxq "squashfs-root/usr/lib/x86_64-linux-gnu/thunarx-3/fuyi-creator.so" "$work/paths"
grep -Fxq "squashfs-root/etc/skel/.config/autostart/fuyi-creator.desktop" "$work/paths"
if grep -E '/usr/local/.*(\.pyc?$|/fuyi-desktop$|/__pycache__)' "$work/paths"; then exit 1; fi
for cmd in fuyi fuyi-bienvenida fuyi-musica fuyi-iconos fuyi-control fuyi-fondos fuyi-novedades fuyi-widgets fuyi-tienda fuyi-aplicaciones fuyi-buscar fuyi-acciones fuyi-actualizaciones fuyi-drivers fuyi-receta; do
    grep -Fxq "squashfs-root/usr/local/bin/$cmd" "$work/paths"
done
for icon in fuyios musica settings; do
    for folder in originales compactos; do
        grep -Fxq "squashfs-root/usr/local/share/fuyi/$folder/$icon.svg" "$work/paths"
    done
done
grep -Fxq "squashfs-root/usr/share/icons/FuyiOS/index.theme" "$work/paths"
for theme in Fondo-FitzRoy Color-Lima Blanco-Rojo Oscuro-Naranja Grafito; do
    grep -Fxq "squashfs-root/usr/share/icons/FuyiOS-$theme/compactos/fuyi-settings.svg" "$work/paths"
done
grep -Fxq "squashfs-root/usr/local/share/fuyi/tonos.tsv" "$work/paths"
if grep -E '/fichas/.*[.]img$|/tienda/[^/]+[.](jpg|png)$' "$work/paths"; then exit 1; fi
for driver_file in drivers.list firmware.tsv originales/drivers.svg applications/com.arcynox.fuyios.drivers.json; do
    grep -Fxq "squashfs-root/usr/local/share/fuyi/$driver_file" "$work/paths"
done
unsquashfs -cat -o "$native_offset" "$iso" usr/local/share/fuyi/firmware.tsv |
    awk -F '\t' 'NR==FNR {installed[$1]=1; next}
        NF < 4 || ($3 != "-" && !installed[$3]) {exit 1}
        {firmware[$1]=$3}
        END {if (firmware["iwlwifi"] != "firmware-iwlwifi" ||
                 firmware["amdgpu"] != "firmware-amd-graphics" ||
                 firmware["rtw88_8822bu"] != "firmware-realtek" ||
                 firmware["8139cp"] != "-" || firmware["brcmfmac"] != "firmware-brcm80211") exit 1}' "$work/installed" -
echo "Firmware de la ISO y módulos de Linux verificados"
for recipe in btop fastfetch tty-clock; do
    grep -Fxq "squashfs-root/usr/local/share/fuyi/recetas/$recipe.json" "$work/paths"
    grep -Fxq "squashfs-root/usr/local/share/fuyi/recetas/$recipe.deps" "$work/paths"
done
grep -Fxq "squashfs-root/usr/local/share/fuyi/compilacion.txt" "$work/paths"
for name in metal glass-light glass-dark; do
    grep -Fxq "squashfs-root/usr/local/share/fuyi/topbar-$name.css" "$work/paths"
done
for name in preferences-system system-search fuyi-widgets; do
    grep -Fxq "squashfs-root/usr/local/share/fuyi/originales/$name-symbolic.svg" "$work/paths"
done
for name in monte monte-blanco; do
    grep -Fxq "squashfs-root/usr/local/share/fuyi/icons/$name.svg" "$work/paths"
done
grep -Fxq "squashfs-root/etc/skel/.config/gtk-3.0/barra.css" "$work/paths"
# Calamares necesita el repositorio de arranque local aun sin conexión.
for item in /dists/trixie/Release /pool/main/g/grub2; do
    xorriso -indev "$iso" -ls "$item" >/dev/null 2>&1
done
unsquashfs -cat -o "$native_offset" "$iso" etc/systemd/user/mpris-proxy.service.d/50-fuyi.conf |
    grep -Fxq 'TimeoutStopSec=4s'
unsquashfs -cat -o "$native_offset" "$iso" etc/default/grub.d/50-fuyi.cfg >"$work/grub-defaults"
for pair in 5:2 0:0 10:10; do
    GRUB_TIMEOUT=${pair%:*}
    . "$work/grub-defaults"
    test "$GRUB_TIMEOUT" = "${pair#*:}"
done
for item in etc/calamares/settings.conf etc/calamares/modules/locale.conf usr/local/share/fuyi/elecciones.tsv usr/local/libexec/fuyi-equipo usr/lib/calamares/modules/fuyi/main.py; do
    grep -Fxq "squashfs-root/$item" "$work/paths"
done
unsquashfs -cat -o "$native_offset" "$iso" etc/calamares/modules/unpackfs.conf |
    grep -Fq '/run/live/medium/live/fuyi.squashfs'
for cmd in bin/fuyi bin/fuyi-receta bin/fuyi-reloj lib/fuyi/terminal.so libexec/fuyi-actualizar libexec/fuyi-imagenes libexec/fuyi-js; do
    unsquashfs -cat -o "$native_offset" "$iso" "usr/local/$cmd" >"$work/paths"
    readelf -h "$work/paths" >/dev/null
    if readelf -d "$work/paths" | grep -qi libpython; then exit 1; fi
done
panel=usr/lib/x86_64-linux-gnu/xfce4/panel/plugins/libfuyibarra.so
unsquashfs -cat -o "$native_offset" "$iso" "$panel" >"$work/paths"
readelf -h "$work/paths" >/dev/null
if readelf -d "$work/paths" | grep -i libpython; then exit 1; fi
for script in bin/fuyi-fondo bin/xfce4-terminal libexec/fuyi-instalar; do
    unsquashfs -cat -o "$native_offset" "$iso" "usr/local/$script" >"$work/paths"
    if grep -E "python[0-9.]*([[:space:]]|$)" "$work/paths"; then exit 1; fi
done
echo "Capa nativa de FuyiOS verificada"
# La traducción de la base en español trae dos cierres de enlace sin apertura.
unsquashfs -cat -o "$native_offset" "$iso" usr/share/locale/es_AR/LC_MESSAGES/xfce4-settings.mo |
    /usr/bin/python3 -c '
import gettext, io, sys
from xml.etree import ElementTree
catalog = gettext.GNUTranslations(io.BytesIO(sys.stdin.buffer.read()))
source = """Set matching <a href="xfwm4-settings:">Xfwm4 theme</a> if there is one"""
text = catalog.gettext(source)
assert text != source
link = ElementTree.fromstring("<label>" + text + "</label>").find("a")
assert link.attrib["href"] == "xfwm4-settings:" and link.text == "tema de ventanas"
'
