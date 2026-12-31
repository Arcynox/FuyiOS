# Ejemplos de Fuyiscript

Fuyiscript es una herramienta experimental del equipo anfitrión: vive en
[`live/fuyiscript.py`](../../live/fuyiscript.py) y no se instala en la ISO.

- [`pinta.fyscript`](pinta.fyscript) suma una app de APT con ID de Flathub.
  No necesita red porque no declara ícono, capturas ni comandos.
- [`plantilla-artcraft.fyscript`](plantilla-artcraft.fyscript) muestra un
  Flatpak con repositorio OCI propio, ícono, capturas y descargas desde enlaces
  y GitHub. Usa dominios de ejemplo: cambialos por recursos reales antes de
  compilar. `validar` no accede a la red; `compilar` sí descarga.

Desde la raíz del repositorio:

```sh
make fuyiscript ARGS="validar ejemplos/fuyiscript/pinta.fyscript"
make fuyiscript ARGS="compilar ejemplos/fuyiscript/pinta.fyscript"
```

`compilar` modifica el catálogo, `.vm/recursos/tienda/`, `fichas/` y `fuentes/`.
Para revisar o descargar recursos sin tocar `catalogo.json`, usá `descargar`.
Con `--sin-red` solo se permiten archivos locales. Más detalle en la
[guía principal](../../docs/guia.md#fuyiscript-experimental).
