# Íconos de FuyiOS

El escritorio, el menú Inicio, Harbour y Apps Lib usan el mismo tema. Esta carpeta contiene sus fuentes. Para ver los íconos desde un gestor de archivos, abrí `generados/grandes/` después de ejecutar `make iconos` desde la raíz del proyecto.

## Dónde editar

| Recurso | Fuente | Uso |
| --- | --- | --- |
| Aplicaciones | [tema.py](tema.py) | Dibujos, nombres de lanzadores y equivalencias entre aplicaciones |
| Carpetas y papelera | [objetos.py](objetos.py) | Siluetas sin marco y estados de papelera vacía y llena |
| Colores | [duotono.py](duotono.py) | Nueve tonos, inversión de colores y paletas derivadas del fondo |
| Identidad y controles | [simbolos/](simbolos/) | SVG del arranque, la barra y el Centro de control |
| Marcas del escritorio | [marcas/](marcas/) | PNG de Firefox y otras aplicaciones que conservan su diseño |
| Apps Lib | [tienda/](tienda/README.md) | Resolución de íconos sin distribuir las imágenes del catálogo |
| Recursos de reserva | [harbour.py](harbour.py) y [recursos.py](recursos.py) | Preparación de lanzadores y validación de archivos |

El [mapa](mapa.csv) identifica los accesos y símbolos que deben existir. El registro completo del tema está en `NAMES`. Un mismo dibujo puede responder a varios nombres de GTK.

## Agregar un ícono

1. Para una aplicación del sistema, registrá la clave en `NAMES` y definí su dibujo en `aplicacion` y su pertenencia a `APLICACIONES`. Si comparte diseño con otra, usá `EQUIVALENTES`. Para objetos sin marco usá `OBJECTS`.
2. Para una marca del escritorio, usá `marcas/<clave>.png` y registrala en `BRANDS`. Las apps exclusivas de Apps Lib usan el tema de íconos instalado o una inicial. Conservá los permisos y créditos de terceros.
3. Para un símbolo del panel, actualizá el mapa y agregá un SVG con fondo transparente en `simbolos/`. El monte tiene proporción 5:4. Los demás símbolos son cuadrados.
4. Ejecutá `make iconos` y `make test`. Revisá los tamaños de panel y de lanzador sobre fondos claros y oscuros. Probá el cambio de paleta desde la aplicación Íconos.

## Probar cambios

La tarea `make iconos` comprueba el mapa, las marcas y el renderizado. Escribe las variantes de hasta 48 px en `generados/compactos/` y el resto en `generados/grandes/`. Git excluye esa salida local. La instalación genera el tema directamente desde las fuentes.

Los estilos **Oscuro** e **Invertido** intercambian fondo y símbolo. Las marcas externas, el logo de FuyiOS y los íconos elegidos por cada persona conservan su identidad. Los cambios de esta entrega se registran en el [historial de versiones](../CHANGELOG.md).
