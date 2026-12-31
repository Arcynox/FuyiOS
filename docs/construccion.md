# Construir y probar FuyiOS

[Documentación](README.md) · [Pruebas](pruebas.md) · [Arquitectura](arquitectura.md)

El resultado es una ISO Live amd64 que arranca desde un DVD virtual. Para probar el escritorio en QEMU no hace falta preparar particiones ni conectar un disco. Al cerrar la sesión Live se pierden los cambios.

## 1. Preparar el equipo

- Linux amd64 con al menos 25 GB libres para el armado inicial y memoria suficiente para dedicar 4 GB a QEMU.
- Internet durante la primera construcción. Se descargan la base Debian, el núcleo y recursos verificados por la receta.
- Bubblewrap y espacios de nombres de usuario sin privilegios disponibles. Para UEFI, instalá OVMF.

En Debian o Ubuntu instalá Git y las [dependencias de construcción](guia.md#probar-la-iso). Si ya tenés el repositorio, seguí desde su raíz. Para obtener esta rama de desarrollo, usá el siguiente comando.

```sh
git clone --single-branch --no-tags --branch codex/fuente-limpia --depth 1 https://github.com/Arcynox/FuyiOS.git
cd FuyiOS
cat VERSION
```

El archivo VERSION identifica la versión del código. Para modificar el proyecto en desarrollo, seguí [Cómo contribuir](../CONTRIBUTING.md).

## 2. Crear la imagen

Desde la raíz y como usuario normal, ejecutá cada paso solo si terminó bien el anterior.

```sh
make iso
make verificar
make probar
```

| Comando | Qué esperar |
| --- | --- |
| `make iso` | Imagen y suma SHA-256 en `dist/`. El registro de construcción queda en `.vm/live/iso.log`. |
| `make verificar` | Valida la suma local, las entradas de arranque y el contenido esencial de las dos capas. |
| `make probar` | Abre QEMU con el menú de arranque. Elegí **Iniciar FuyiOS** y después **Probar FuyiOS**. |

Para la 0.9.81 la imagen se llama `dist/FuyiOS-0.9.82-amd64.iso`. La suma de una compilación local verifica esa copia. No presupongas que dos compilaciones generan los mismos bytes.

## 3. Elegir cómo arrancar

| Objetivo | Comando |
| --- | --- |
| Ver el menú y probar el modo gráfico seguro | `make probar` |
| Ajustar la ventana a una pantalla pequeña | `make probar ANCHO=1280 ALTO=720` |
| Comprobar el arranque UEFI con OVMF | `make uefi` |
| Ir directo al núcleo sin probar el menú | `make rapido` |

> [!WARNING]
> El instalador sigue en pruebas. Para ensayar una instalación, seguí la [guía del instalador](guia.md#instalador-experimental) en una VM con un único disco descartable vacío. No conectes discos físicos. El arranque Live predeterminado no agrega un disco de destino.

## Si algo falla

- **Aparece una versión anterior.** Cerrá QEMU y repetí los tres pasos después de editar. Si el archivo ya existe, `make probar` puede reutilizarlo.
- **La verificación falla.** Conservá el registro y la primera línea de error. Revisá espacio libre y descargas antes de volver a construir. No distribuyas esa imagen.
- **Bubblewrap no puede iniciar.** Comprobá los requisitos del anfitrión. Evitá ejecutar toda la construcción como administrador.
- **La pantalla queda negra.** Reiniciá con `make probar` y elegí el modo gráfico seguro. Anotá la resolución y el modelo de GPU al [informar el problema](https://github.com/Arcynox/FuyiOS/issues/new/choose).
