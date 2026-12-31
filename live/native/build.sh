#!/bin/bash
set -euo pipefail
dest=${1:?directorio de salida}
mkdir -p "$dest/bin" "$dest/libexec"
export PKG_CONFIG_PATH="$PWD/.vm/live/dev/usr/lib/x86_64-linux-gnu/pkgconfig:${PKG_CONFIG_PATH:-}"
includes=(-I.vm/live/dev/usr/include -I.vm/live/dev/usr/include/gstreamer-1.0 -I/usr/include/gstreamer-1.0)
flags=(-std=c++17 -O2 -Wall -Wextra -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wl,-z,relro,-z,now)
g++ "${flags[@]}" "${includes[@]}" live/native/framework.cpp $(pkg-config --cflags --libs glib-2.0) -l:libjson-c.so.5 -o "$dest/bin/fuyi-app"
g++ "${flags[@]}" live/native/upgrade.cpp $(pkg-config --cflags --libs glib-2.0) -o "$dest/libexec/fuyi-actualizar"
g++ "${flags[@]}" live/native/javascript.cpp $(pkg-config --cflags --libs javascriptcoregtk-4.1) -o "$dest/libexec/fuyi-js"
g++ "${flags[@]}" "${includes[@]}" live/native/{apps,widgets,escritorio}.cpp $(pkg-config --cflags --libs gtk+-3.0 libwebp gio-unix-2.0 xi xtst x11 sqlite3) -l:libjson-c.so.5 -l:libgstreamer-1.0.so.0 -l:libgstpbutils-1.0.so.0 -o "$dest/bin/fuyi"
g++ "${flags[@]}" "${includes[@]}" live/native/receta.cpp $(pkg-config --cflags --libs glib-2.0) -l:libjson-c.so.5 -o "$dest/bin/fuyi-receta"
for name in bienvenida control novedades fondos actualizaciones drivers tienda widgets acciones aplicaciones buscar iconos musica; do
 ln -sf fuyi "$dest/bin/fuyi-$name"
done
mkdir -p "$dest/lib/fuyi"
cc -std=c11 -O2 -fPIC -shared live/native/terminal.c $(pkg-config --cflags --libs gtk+-3.0) -o "$dest/lib/fuyi/terminal.so"
install -m 755 live/terminal.sh "$dest/bin/xfce4-terminal"
g++ "${flags[@]}" -shared -fPIC live/native/web-widget.cpp $(pkg-config --cflags --libs webkit2gtk-4.1) -o "$dest/lib/fuyi/web-widget.so"
g++ "${flags[@]}" -fPIC -shared -Wl,-z,defs live/native/menu-creator.cpp \
    -isystem .vm/live/dev/usr/include/thunarx-3 -isystem /usr/include/thunarx-3 -L.vm/live/dev/usr/lib/x86_64-linux-gnu \
    $(pkg-config --cflags --libs gtk+-3.0) -l:libthunarx-3.so.0 -o "$dest/lib/fuyi/creator.so"
