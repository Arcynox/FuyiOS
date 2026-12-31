#!/bin/sh
set -eu
base=${FUYI_DATA:-/usr/local/share/fuyi}
prefs="${XDG_CONFIG_HOME:-$HOME/.config}/fuyi"
mkdir -p "$prefs"
setprop() {
    xfconf-query -c "$1" -p "$2" -n -t "$3" -s "$4" ||
        xfconf-query -c "$1" -p "$2" -s "$4"
}
apply_bar() {
    style=$1
    if [ "$(cat "$prefs/disposicion" 2>/dev/null || true)" = tareas ]; then
        printf '%s\n' "$style" > "$prefs/barra"
        exit 0
    fi
    case "$style" in metal|glass-light|glass-dark) ;; *) return 2 ;; esac
    css="$base/topbar-$style.css"
    case "$style" in
        glass-dark) symbol=monte-blanco ;;
        *) symbol=monte ;;
    esac
    dir="${XDG_CONFIG_HOME:-$HOME/.config}/gtk-3.0"
    if [ ! -s "$css" ] || [ ! -s "$base/icons/$symbol.svg" ]; then
        zenity --error --text="No se pudo cargar el estilo de la barra superior."
        return 1
    fi
    refresh=false
    if ! cmp -s "$css" "$dir/barra.css"; then
        mkdir -p "$dir"
        tmp=$(mktemp "$dir/barra.css.XXXXXX")
        if ! cp "$css" "$tmp" || ! mv "$tmp" "$dir/barra.css"; then
            rm -f "$tmp"
            zenity --error --text="No se pudo guardar el estilo de la barra superior."
            return 1
        fi
        refresh=true
    fi
    setprop xfce4-panel /plugins/plugin-1/button-icon string "$base/icons/$symbol.svg"
    printf '%s\n' "$style" > "$prefs/barra"
    if [ "$refresh" = true ]; then
        xfce4-panel -r >/dev/null 2>&1 || true
    fi
}
wallpaper() {
    case "$1" in
        Anochecer|Aurora|Glaciar) file="$base/$1.png" ;;
        FitzRoy|PeritoMoreno|SalinasGrandes|Bariloche|Iguazu|Taton|Junin|Jaaukanigas) file="$base/$1.jpg" ;;
        *) return 1 ;;
    esac
    # Una lectura para todos los monitores. Evitar escrituras duplicadas
    # y la recarga de xfdesktop cuando XFCE ya restauró el paisaje.
    current=$(xfconf-query -c xfce4-desktop -l -v 2>/dev/null || true)
    outputs=$(xrandr --query | awk '$2=="connected"{print $1}')
    changes=$(printf '%s\n' "$current" | awk -v outputs="$outputs" -v file="$file" '
        $1 ~ /^\/backdrop\/.*\/last-image$/ {
            key=$1; sub(/^[^[:space:]]+[[:space:]]+/, ""); image[key]=$0
        }
        END {
            count=split(outputs, names)
            for (i=1; i<=count; ++i) for (n=0; n<4; ++n) {
                key="/backdrop/screen0/monitor" names[i] "/workspace" n "/last-image"
                if (!(key in image)) image[key]=""
            }
            for (key in image) if (image[key]!=file) print key
        }')
    [ -n "$changes" ] || return 0
    while IFS= read -r prop; do
        setprop xfce4-desktop "$prop" string "$file"
    done <<EOF
$changes
EOF
    xfdesktop --reload || true
}
# XFCE define los paneles y los complementos con arreglos de enteros.
panel_ids() {
    property=$1
    shift
    values="$*"
    set -- -c xfce4-panel -p "$property" -a
    for id in $values; do
        case "$id" in *[!0-9]*) return 2 ;; esac
        set -- "$@" -t int -s "$id"
    done
    xfconf-query "$@"
}

panel_profile() {
    dir="${XDG_CONFIG_HOME:-$HOME/.config}/gtk-3.0"
    mkdir -p "$dir"
    if [ "$1" = tareas ]; then
        if [ ! -f "$prefs/panel-original" ]; then
            xfconf-query -c xfce4-panel -p /panels/panel-1/plugin-ids |
                awk '/^[[:space:]]*[0-9]+[[:space:]]*$/ {print $1}' > "$prefs/panel-original"
        fi
        panel_ids /panels 1
        panel_ids /panels/panel-1/plugin-ids 29 24 27 3 4 5 22 25 6 28
        setprop xfce4-panel /panels/panel-1/position string "p=10;x=0;y=0"
        setprop xfce4-panel /panels/panel-1/size uint 42
        setprop xfce4-panel /plugins/plugin-6/digital-time-format string "%H:%M"
        cp "$base/topbar-tareas.css" "$dir/barra.css"
    elif [ -f "$prefs/panel-original" ]; then
        original=$(cat "$prefs/panel-original")
        panel_ids /panels/panel-1/plugin-ids ${original:-1 23 3 4 5 22 26 24 25 6}
        panel_ids /panels 1 2
        setprop xfce4-panel /panels/panel-1/position string "p=6;x=0;y=0"
        setprop xfce4-panel /panels/panel-1/size uint 30
        setprop xfce4-panel /plugins/plugin-1/button-title string FuyiOS
        setprop xfce4-panel /plugins/plugin-6/digital-time-format string "%a %-d   %H:%M"
        style=$(cat "$prefs/barra" 2>/dev/null || echo metal)
        case "$style" in glass-dark) symbol=monte-blanco ;; glass-light|metal) symbol=monte ;; *) style=metal symbol=monte ;; esac
        setprop xfce4-panel /plugins/plugin-1/button-icon string "$base/icons/$symbol.svg"
        cp "$base/topbar-$style.css" "$dir/barra.css"
        rm -f "$prefs/panel-original"
    fi
}
distribuir() {
    mode=0 length=1 adjust=true
    case "$1" in
        izquierda) position=7 mode=1 ;;
        derecha) position=3 mode=1 ;;
        abajo) position=10 ;;
        tareas) position=10 length=100 adjust=false ;;
        *) return 2 ;;
    esac
    panel_profile "$1"
    panel=/panels/panel-2
    setprop xfce4-panel "$panel/mode" uint "$mode"
    setprop xfce4-panel "$panel/position" string "p=$position;x=0;y=0"
    setprop xfce4-panel "$panel/length" double "$length"
    setprop xfce4-panel "$panel/length-adjust" bool "$adjust"
    printf '%s\n' "$1" > "$prefs/disposicion"
    shortcut=/commands/custom/Super_L
    program='/usr/local/bin/fuyi-aplicaciones --inicio'
    current=$(xfconf-query -c xfce4-keyboard-shortcuts -p "$shortcut" 2>/dev/null || true)
    if [ "$1" = tareas ]; then
        if [ -z "$current" ] || { [ -e "$prefs/super-harbour" ] && [ "$current" = "xfce4-panel --plugin-event=applicationsmenu:popup:bool:false" ]; }; then
            setprop xfce4-keyboard-shortcuts "$shortcut" string "$program"
            touch "$prefs/super-harbour"
        fi
    elif [ -e "$prefs/super-harbour" ]; then
        if [ "$current" = "$program" ]; then
            xfconf-query -c xfce4-keyboard-shortcuts -p "$shortcut" -r
        fi
        rm -f "$prefs/super-harbour"
    fi
    xfce4-panel -r
}
if [ "${1:-}" = "--disposicion" ]; then
    distribuir "${2:-}"
    exit
fi
if [ "${1:-}" = "--harbour" ]; then
    current=$(cat "$prefs/disposicion" 2>/dev/null || echo abajo)
    chosen() { if [ "$1" = "$current" ]; then echo TRUE; else echo FALSE; fi; }
    selection=$(zenity --list --radiolist --title="Barra y Harbour" --width=520 --height=365 \
        --text="Elegí dónde tener tus aplicaciones y ventanas abiertas." \
        --column="" --column="Clave" --column="Diseño" --column="Ubicación" --hide-column=2 --print-column=2 \
        --ok-label="Aplicar" --cancel-label="Cancelar" \
        "$(chosen abajo)" abajo Harbour Abajo \
        "$(chosen izquierda)" izquierda Harbour Izquierda \
        "$(chosen derecha)" derecha Harbour Derecha \
        "$(chosen tareas)" tareas "Barra de tareas" "Abajo · Super abre Inicio") || exit 0
    distribuir "$selection"
    exit
fi
if [ "${1:-}" = "--aplicar" ]; then
    wallpaper "$2"
    printf '%s\n' "$2" > "$prefs/paisaje"
    # La preferencia vive en XFCE. Respetar también los temas instalados por el usuario.
    case "$(xfconf-query -c xsettings -p /Net/IconThemeName 2>/dev/null || true)" in
        FuyiOS-Fondo-*) setprop xsettings /Net/IconThemeName string "FuyiOS-Fondo-$2" ;;
    esac
    if [ ! -f "$prefs/sin-reloj" ] && [ -x /usr/local/bin/fuyi-reloj ]; then
        /usr/local/bin/fuyi-reloj actualizar &
    fi
    exit 0
fi
if [ "${1:-}" != "--elegir" ] && [ "${1:-}" != "--ajuste" ]; then
    if [ -x /usr/local/libexec/fuyi-imagenes ]; then
        /usr/local/libexec/fuyi-imagenes >/dev/null 2>&1 &
    fi
    if [ ! -f "$prefs/sin-reloj" ] && [ -x /usr/local/bin/fuyi-reloj ]; then
        /usr/local/bin/fuyi-reloj >/dev/null 2>&1 &
    fi
    if [ -x /usr/local/bin/fuyi-widgets ]; then
        /usr/local/bin/fuyi-widgets &
    fi
    # Respetar las carpetas de la cuenta y el idioma seleccionado en Calamares.
    bookmarks="${XDG_CONFIG_HOME:-$HOME/.config}/gtk-3.0/bookmarks"
    if [ ! -e "$bookmarks" ] && command -v xdg-user-dir >/dev/null; then
        for folder in DOWNLOAD DOCUMENTS PICTURES; do
            path=$(xdg-user-dir "$folder") || continue
            if [ "$path" != "$HOME" ] && [ -d "$path" ]; then
                LC_ALL=C gio info -a standard::name "$path" 2>/dev/null | sed -n 's/^uri: //p'
            fi
        done > "$bookmarks"
    fi
    if [ -x /usr/local/bin/fuyi-bienvenida ] && [ ! -f "$prefs/bienvenida" ]; then
        (
            if [ -f /etc/fuyios/instalado ] && [ -f "/etc/fuyios/$(id -u)" ]; then
                if /usr/local/libexec/fuyi-equipo inicio; then
                    printf '1' > "$prefs/bienvenida"
                else
                    /usr/local/bin/fuyi-bienvenida --retomar
                fi
            else
                /usr/local/bin/fuyi-bienvenida
            fi
        ) &
    fi
    # El fondo de respaldo ya viene instalado. Evitar recargarlo en cada arranque.
    if [ -s "$prefs/paisaje" ]; then
        wallpaper "$(cat "$prefs/paisaje")"
    fi
    if [ -s "$prefs/barra" ]; then
        apply_bar "$(cat "$prefs/barra")" || true
    fi
    for key in space t b; do
        case "$key" in
            space) cmd=/usr/local/bin/fuyi-buscar ;;
            t) cmd=/usr/local/bin/xfce4-terminal ;;
            b) cmd="xfce4-panel --plugin-event=fuyibarra:accesos" ;;
        esac
        prop="/commands/custom/<Super>$key"
        if ! xfconf-query -c xfce4-keyboard-shortcuts -p "$prop" >/dev/null 2>&1; then
            setprop xfce4-keyboard-shortcuts "$prop" string "$cmd"
        fi
    done
    exit 0
fi
if [ "${1:-}" = "--ajuste" ]; then
    case "${2:-}" in Clara|Oscura|Suaves|Reducidos|metal|glass-light|glass-dark|"Barra metalica"|"Barra de vidrio clara"|"Barra de vidrio oscura") choice=$2 ;; *) exit 2 ;; esac
else
choice=$(zenity --list --title="Personalizar FuyiOS" --text="Elegí un ajuste para aplicarlo a tu sesión." \
    --column="Ajuste" --column="Opción" --print-column=2 --width=460 --height=560 --ok-label="Aplicar" \
    Widgets "Editar widgets" Fondo "Ver galería" \
    Reloj Mostrar Reloj Ocultar \
    Apariencia Clara Apariencia Oscura \
    "Barra superior" "Metal plateado" "Barra superior" "Vidrio blanco" "Barra superior" "Vidrio negro" \
    Harbour "Barra y Harbour" Harbour "Ajustes avanzados del panel" \
    Harbour Compacto Harbour Normal Harbour Grande \
    Efectos Suaves Efectos Reducidos) || exit 0
fi
case "$choice" in
    "Editar widgets") exec /usr/local/bin/fuyi-widgets --editar ;;
    "Ver galería") exec /usr/local/bin/fuyi-fondos ;;
    Mostrar)
        rm -f "$prefs/sin-reloj"
        /usr/local/bin/fuyi-reloj mostrar & ;;
    Ocultar)
        touch "$prefs/sin-reloj"
        /usr/local/bin/fuyi-reloj ocultar ;;
    Clara|Oscura)
        theme=Adwaita
        frame=Fuyi
        if [ "$choice" = Oscura ]; then
            theme=Adwaita-dark
            frame=Fuyi-dark
        fi
        setprop xfwm4 /general/theme string "$frame"
        setprop xsettings /Net/ThemeName string "$theme" ;;
    "Barra y Harbour") exec /usr/local/bin/fuyi-control panel ;;
    "Ajustes avanzados del panel") exec xfce4-panel --preferences ;;
    Compacto|Normal|Grande)
        case "$choice" in Compacto) size=42 ;; Normal) size=56 ;; Grande) size=68 ;; esac
        touch "$prefs/dock-manual"
        setprop xfce4-panel /panels/panel-2/size uint "$size" ;;
    metal|"Metal plateado"|"Barra metalica") apply_bar metal ;;
    glass-light|"Vidrio blanco"|"Barra de vidrio clara") apply_bar glass-light ;;
    glass-dark|"Vidrio negro"|"Barra de vidrio oscura") apply_bar glass-dark ;;
    Suaves|Reducidos)
        enabled=true
        [ "$choice" != Reducidos ] || enabled=false
        setprop xsettings /Gtk/EnableAnimations bool "$enabled"
        setprop xfwm4 /general/use_compositing bool "$enabled" ;;
esac
