#!/bin/sh
# La decoración es exclusiva del emulador. GTK restaura el entorno antes de crear el shell.
module=/usr/local/lib/fuyi/terminal.so
if [ -r "$module" ]; then
    export FUYI_PREV_MODULES="${GTK_MODULES:-}"
    export GTK_MODULES="${GTK_MODULES:+$GTK_MODULES:}$module"
fi
exec /usr/bin/xfce4-terminal "$@"
