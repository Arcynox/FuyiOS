#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
data=$(realpath "${1:?Indicá la carpeta que contiene catalogo.tsv}")
test -s "$data/catalogo.tsv" || { echo "Falta catalogo.tsv en $data" >&2; exit 1; }
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
g++ -O2 -std=c++17 -Ilive/native -I.vm/live/dev/usr/include \
    -I.vm/live/dev/usr/include/gstreamer-1.0 -I/usr/include/gstreamer-1.0 \
    tests/fluidez.cpp live/native/escritorio.cpp \
    $(pkg-config --cflags --libs gtk+-3.0 libwebp gio-unix-2.0 xi xtst x11 sqlite3) \
    -l:libjson-c.so.5 -l:libgstreamer-1.0.so.0 -l:libgstpbutils-1.0.so.0 -o "$dir/fluidez"
export HOME=$dir XDG_CONFIG_HOME=$dir/.config XDG_DATA_HOME=$dir/.local/share XDG_CACHE_HOME=$dir/.cache
export FUYI_DATA="$data/" FUYI_DEMO=1 NO_AT_BRIDGE=1 GSETTINGS_BACKEND=memory
xvfb-run -a -s "-screen 0 850x540x24" dbus-run-session --config-file=tests/sesion.conf -- "$dir/fluidez"
