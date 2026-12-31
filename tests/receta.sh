#!/bin/bash
# Prueba el motor de recetas con Git, make y terminal simulados, sin red ni privilegios.
set -euo pipefail
bin=$(readlink -f "$1")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work/home"
export XDG_DATA_HOME="$work/data"
export XDG_CONFIG_HOME="$work/config"
export FUYI_DATA="$work/share/fuyi"
export FAKE_LOG="$work/tools.log"
export FAKE_TERMINAL_LOG="$work/terminal.log"
fake="$work/tools"
mkdir -p "$HOME" "$XDG_DATA_HOME" "$XDG_CONFIG_HOME" "$FUYI_DATA/recetas" "$FUYI_DATA/tienda" "$fake"
commit=0123456789abcdef0123456789abcdef01234567

cat >"$fake/git" <<'SH'
#!/bin/sh
set -eu
printf 'git %s\n' "$*" >> "$FAKE_LOG"
if [ "${FAKE_FAIL:-}" = git ] && [ "$1" = "-C" ] && [ "$3" = "fetch" ]; then
    exit 1
fi
if [ "$1" = "init" ]; then
    last=
    for arg in "$@"; do last=$arg; done
    mkdir -p "$last/.git"
    : >"$last/.git/HEAD"
    exit 0
fi
if [ "$1" = "-C" ]; then
    path=$2
    case "$3" in
        fetch)
            last=
            for arg in "$@"; do last=$arg; done
            printf '%s\n' "$last" >"$path/.git/FAKE_COMMIT"
            ;;
        checkout)
            cat "$path/.git/FAKE_COMMIT" >"$path/.git/HEAD"
            ;;
        *)
            exit 9
            ;;
    esac
    exit 0
fi
exit 9
SH

cat >"$fake/make" <<'SH'
#!/bin/sh
set -eu
printf 'make %s\n' "$*" >> "$FAKE_LOG"
if [ "${FAKE_FAIL:-}" = make ]; then
    exit 1
fi
for arg in "$@"; do
    case "$arg" in
        PREFIX=*)
            prefix=${arg#PREFIX=}
            mkdir -p "$prefix/bin"
            cat >"$prefix/bin/demo" <<'BIN'
#!/bin/sh
printf 'demo:%s\n' "$*"
BIN
            chmod 0755 "$prefix/bin/demo"
            ;;
    esac
done
SH

cat >"$fake/xfce4-terminal" <<'SH'
#!/bin/sh
set -eu
: >"$FAKE_TERMINAL_LOG"
for arg in "$@"; do
    printf 'ARG=%s\n' "$arg" >> "$FAKE_TERMINAL_LOG"
done
env | grep -E '^(PATH|XDG_DATA_DIRS|FUYI_RECETA_PREFIJO)=' | sort >>"$FAKE_TERMINAL_LOG"
printf 'TERMINAL OK\n'
SH
chmod 0755 "$fake/git" "$fake/make" "$fake/xfce4-terminal"
export PATH="$fake:/usr/bin:/bin"

recipe() {
    name=$1
    terminal=${2:-true}
    cat >"$FUYI_DATA/recetas/$name.json" <<JSON
{
  "clave": "$name",
  "nombre": "Demo",
  "descripcion": "Receta de prueba.",
  "categoria": "Terminal",
  "repo": "https://example.com/demo.git",
  "commit": "$commit",
  "paquetes": ["git", "make"],
  "pasos": [["make", "-C", "{fuente}", "-j{jobs}"], ["make", "-C", "{fuente}", "PREFIX={prefijo}", "install"]],
  "ejecutable": "bin/demo",
  "terminal": $terminal,
  "argumentos": ["--demo"]
}
JSON
}
recipe demo
recipe fail-demo
recipe uninstalled
touch "$FUYI_DATA/tienda/demo.svg"

expect_failure() {
    key=$1
    pattern=$2
    set +e
    out=$("$bin" instalar "$key" 2>&1)
    code=$?
    set -e
    [ "$code" -ne 0 ]
    [ -n "$out" ]
    grep -Fq -- "$pattern" <<<"$out"
    [ ! -e "$XDG_DATA_HOME/fuyi/recetas/$key/prefijo" ]
    [ ! -e "$XDG_DATA_HOME/fuyi/recetas/$key/estado" ]
    [ ! -e "$XDG_DATA_HOME/applications/$key.desktop" ]
}

set +e
usage=$("$bin" 2>&1)
usage_code=$?
set -e
[ "$usage_code" = 64 ]
grep -Fq "Uso: fuyi-receta" <<<"$usage"

python3 - "$FUYI_DATA/recetas" "$commit" <<'PY'
import json
from pathlib import Path
import sys
folder = Path(sys.argv[1])
commit = sys.argv[2]
base = json.loads((folder / "demo.json").read_text())
def write(key, recipe):
    recipe["clave"] = key
    (folder / (key + ".json")).write_text(json.dumps(recipe))
write("bad-extra", base | {"extra": True})
write("bad-repo", base | {"repo": "http://example.com/demo.git"})
write("bad-commit", base | {"commit": "abc"})
write("bad-package", base | {"paquetes": ["bash"]})
write("bad-program", base | {"pasos": [["sh", "-c", "echo"]]})
write("bad-placeholder", base | {"pasos": [["make", "{otro}"]]})
write("bad-executable", base | {"ejecutable": "../demo"})
write("bad-terminal", base | {"terminal": "true"})
write("bad-args", base | {"argumentos": ["linea\ninvalida"]})
PY
expect_failure bad-extra "no es válida"
expect_failure bad-repo "no es válida"
expect_failure bad-commit "no es válida"
expect_failure bad-package "dependencias de la receta"
expect_failure bad-program "programa no permitido"
expect_failure bad-placeholder "pasos de la receta"
expect_failure bad-executable "ejecutable de la receta"
expect_failure bad-terminal "receta no es válida"
expect_failure bad-args "argumentos de la receta"

state="$XDG_DATA_HOME/fuyi/recetas/demo"
mkdir -p "$state"
exec 8>"$state/bloqueo"
flock -n 8
set +e
locked=$("$bin" instalar demo 2>&1)
locked_code=$?
set -e
exec 8>&-
[ "$locked_code" = 67 ]
grep -Fq "otra instalación" <<<"$locked"

set +e
out=$(FAKE_FAIL=make "$bin" instalar fail-demo 2>&1)
code=$?
set -e
[ "$code" -ne 0 ]
grep -Fq "No se pudo compilar" <<<"$out"
failstate="$XDG_DATA_HOME/fuyi/recetas/fail-demo"
[ -f "$failstate/registro.log" ]
for missing in estado prefijo fuente compilacion progreso; do
    [ ! -e "$failstate/$missing" ]
done
[ ! -e "$XDG_DATA_HOME/applications/fail-demo.desktop" ]

[ -z "$("$bin" instalar demo)" ]
[ "$(cat "$state/estado")" = "$commit" ]
[ -x "$state/prefijo/bin/demo" ]
[ ! -e "$state/progreso" ]
desktop="$XDG_DATA_HOME/applications/demo.desktop"
grep -Fq "Exec=$bin abrir demo" "$desktop"
grep -Fq "Icon=$FUYI_DATA/tienda/demo.svg" "$desktop"
grep -Fq "X-Fuyi-Receta=demo" "$desktop"
grep -Fq "make -C $state/fuente PREFIX=$state/prefijo install" "$FAKE_LOG"

before=$(wc -l <"$FAKE_LOG")
[ -z "$("$bin" instalar demo)" ]
[ "$(wc -l <"$FAKE_LOG")" = "$before" ]

out=$("$bin" abrir demo)
grep -Fq "TERMINAL OK" <<<"$out"
grep -Fq "ARG=--hold" "$FAKE_TERMINAL_LOG"
grep -Fq "ARG=--execute" "$FAKE_TERMINAL_LOG"
grep -Fq "ARG=$state/prefijo/bin/demo" "$FAKE_TERMINAL_LOG"
grep -Fq "ARG=--demo" "$FAKE_TERMINAL_LOG"
grep -Fq "FUYI_RECETA_PREFIJO=$state/prefijo" "$FAKE_TERMINAL_LOG"
grep -Fq "PATH=$state/prefijo/bin:" "$FAKE_TERMINAL_LOG"
grep -Fq "XDG_DATA_DIRS=$state/prefijo/share:" "$FAKE_TERMINAL_LOG"

set +e
missing=$("$bin" abrir uninstalled 2>&1)
missing_code=$?
set -e
[ "$missing_code" -ne 0 ]
grep -Fq "no está instalada" <<<"$missing"

echo "Motor de recetas nativo OK"
