#!/bin/bash
set -euo pipefail
root=$1
/usr/bin/python3 tests/framework.py "$root"
for program in "$root"/bin/fuyi{,-bienvenida,-musica,-actualizaciones,-drivers,-control,-acciones,-aplicaciones,-buscar,-fondos,-novedades,-tienda,-receta,-widgets} "$root/libexec/fuyi-actualizar" "$root/libexec/fuyi-js"; do
    test -x "$program"
    readelf -h "$program" >/dev/null
    if readelf -d "$program" | grep -qi libpython; then exit 1; fi
done
test ! -e "$root/bin/fuyi_ui.py"
test ! -e "$root/bin/fuyi-desktop"
dir=$(mktemp -d)
export XDG_STATE_HOME="$dir/state"
trap 'rm -rf "$dir"' EXIT
g++ -std=c++17 tests/tableros.cpp $(pkg-config --cflags --libs glib-2.0) -o "$dir/tableros"
"$dir/tableros"
g++ -std=c++17 -I.vm/live/dev/usr/include tests/consultas.cpp $(pkg-config --cflags --libs gtk+-3.0) -l:libjson-c.so.5 -o "$dir/consultas"
"$dir/consultas"
g++ -std=c++17 -I.vm/live/dev/usr/include tests/suscripciones.cpp $(pkg-config --cflags --libs gtk+-3.0) -l:libjson-c.so.5 -o "$dir/suscripciones"
"$dir/suscripciones"
g++ -std=c++17 -I.vm/live/dev/usr/include tests/ajustes.cpp $(pkg-config --cflags --libs gtk+-3.0) -l:libjson-c.so.5 -o "$dir/ajustes"
"$dir/ajustes" "$root/share/fuyi/"
g++ -std=c++17 -I.vm/live/dev/usr/include tests/iconos.cpp $(pkg-config --cflags --libs gtk+-3.0) -l:libjson-c.so.5 -o "$dir/iconos"
"$dir/iconos"
g++ -std=c++17 -I.vm/live/dev/usr/include tests/ventanas.cpp $(pkg-config --cflags --libs gtk+-3.0) -l:libjson-c.so.5 -o "$dir/ventanas"
G_DEBUG=fatal-criticals "$dir/ventanas"
g++ -std=c++17 -I.vm/live/dev/usr/include -I.vm/live/dev/usr/include/gstreamer-1.0 -I/usr/include/gstreamer-1.0 tests/widgets.cpp $(pkg-config --cflags --libs gtk+-3.0 libwebp) -l:libjson-c.so.5 -l:libgstreamer-1.0.so.0 -o "$dir/widgets"
"$dir/widgets"
test -s "$root/lib/fuyi/web-widget.so"
g++ -std=c++17 tests/archivos.cpp $(pkg-config --cflags --libs gio-2.0 gdk-pixbuf-2.0 libwebp) -o "$dir/archivos"
if ! command -v 7z >/dev/null && command -v 7zz >/dev/null; then
    ln -s "$(command -v 7zz)" "$dir/7z"
    export PATH="$dir:$PATH"
fi
"$dir/archivos" "$dir"
g++ -std=c++17 -I.vm/live/dev/usr/include/gstreamer-1.0 -I/usr/include/gstreamer-1.0 tests/creator.cpp live/native/escritorio.cpp $(pkg-config --cflags --libs gtk+-3.0 libwebp gio-unix-2.0 xi xtst x11 sqlite3) -l:libgstreamer-1.0.so.0 -o "$dir/creator"
mkdir -p "$dir/bin" "$dir/libexec"
cp "$root/libexec/fuyi-js" "$dir/libexec/"
mv "$dir/creator" "$dir/bin/creator"
FUYI_TEST_JS=1 "$dir/bin/creator" "$dir"
g++ -std=c++17 tests/upgrade.cpp $(pkg-config --cflags --libs glib-2.0) -o "$dir/upgrade"
"$dir/upgrade" "$dir"
echo "Binarios y plan de actualizaciones nativos OK"
bash tests/receta.sh "$root/bin/fuyi-receta"
cc tests/terminal.c $(pkg-config --cflags --libs gtk+-3.0) -o "$dir/terminal"
FUYI_PREV_MODULES="" GTK_MODULES="$root/lib/fuyi/terminal.so" "$dir/terminal" "$root/../../etc/skel/.config/gtk-3.0/gtk.css"
cc tests/preview.c $(pkg-config --cflags --libs gtk+-3.0) -o "$dir/preview"
timeout 12 "$dir/preview"
if [ "${FUYI_REQUIRE_GUI:-0}" != 1 ]; then exit 0; fi
if command -v xvfb-run >/dev/null; then
    g++ -std=c++17 tests/creator-x11.cpp live/native/escritorio.cpp $(pkg-config --cflags --libs gtk+-3.0 gio-unix-2.0 xi xtst x11) -o "$dir/creator-x11"
    xvfb-run -a -s "-screen 0 640x480x24" env GDK_BACKEND=x11 FUYI_XVFB_TEST=1 timeout 15 "$dir/creator-x11" "$dir/recorte.png"
fi
export FUYI_SMOKE=1 FUYI_DATA="$root/share/fuyi/" XDG_CONFIG_HOME="$dir/config" XDG_DATA_HOME="$dir/data" G_DEBUG=fatal-criticals
mkdir -p "$XDG_CONFIG_HOME/fuyi"
echo '{"Trabajo":["mousepad.desktop"]}' >"$XDG_CONFIG_HOME/fuyi/creator.json"
g++ -std=c++17 -I.vm/live/dev/usr/include/gstreamer-1.0 -I/usr/include/gstreamer-1.0 -I.vm/live/dev/usr/include tests/creator-ui.cpp live/native/escritorio.cpp $(pkg-config --cflags --libs gtk+-3.0 libwebp gio-unix-2.0 xi xtst x11 sqlite3) -l:libjson-c.so.5 -l:libgstreamer-1.0.so.0 -o "$dir/creator-ui"
timeout 60 "$dir/creator-ui" "$root/share/fuyi/" "$dir"
echo '{"subscriptions":true,"gif":true,"world":true,"dict":true,"contacts":true,"flight":true,"google":true,"stock":true,"tiles":true,"mines":true,"translate":true,"web":true,"note":true,"text":"Prueba","weather":true,"music":true,"clock":true,"timer":true,"convert":true,"calc":true,"search":true,"agenda":true,"positions":{"month":[0.2,0.4]}}' >"$XDG_CONFIG_HOME/fuyi/widgets.json"
g++ -std=c++17 -I.vm/live/dev/usr/include -I.vm/live/dev/usr/include/gstreamer-1.0 -I/usr/include/gstreamer-1.0 tests/tienda.cpp live/native/escritorio.cpp $(pkg-config --cflags --libs gtk+-3.0 libwebp gio-unix-2.0 xi xtst x11 sqlite3) -l:libjson-c.so.5 -l:libgstreamer-1.0.so.0 -l:libgstpbutils-1.0.so.0 -o "$dir/tienda"
# El recorrido completo incluye cada categoría, el lanzador, Buscar y Bienvenida.
# El límite detecta bloqueos, también en máquinas con carga de E/S.
mkdir -p "$XDG_DATA_HOME/applications"
printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=Brújula de prueba' 'Comment=Orientación y mapas' 'Exec=/bin/true' 'Categories=Utility;' 'Icon=system-search' > "$XDG_DATA_HOME/applications/prueba-inicio.desktop"
timeout --verbose 60 "$dir/tienda"
timeout 10 "$root/bin/fuyi-aplicaciones" --inicio
g++ -std=c++17 -I.vm/live/dev/usr/include tests/drivers.cpp $(pkg-config --cflags --libs gtk+-3.0) -l:libjson-c.so.5 -o "$dir/drivers"
timeout 12 "$dir/drivers"
for name in fuyi fuyi-bienvenida fuyi-musica fuyi-aplicaciones fuyi-buscar fuyi-actualizaciones fuyi-drivers fuyi-control fuyi-fondos fuyi-novedades fuyi-tienda fuyi-widgets fuyi-iconos; do
    timeout 10 "$root/bin/$name"
done
timeout 10 "$root/bin/fuyi-acciones" comprimir "$dir/Prueba con espacios"
timeout 10 "$root/bin/fuyi-acciones" convertir "$dir/Prueba con espacios/copia.png"
timeout 10 "$root/bin/fuyi-acciones" reducir "$dir/Prueba con espacios/copia.png"
timeout 10 "$root/bin/fuyi-acciones" vista "$dir/Prueba con espacios/copia.webp"
timeout 10 "$root/bin/fuyi-acciones" vista README.md
timeout 10 "$root/bin/fuyi-acciones" vista "$dir/falta.png"
timeout 10 "$root/bin/fuyi-widgets" --editar
timeout 10 "$root/bin/fuyi-widgets" --editar settings note
echo "Inicio GTK de las apps nativas y la biblioteca OK"
