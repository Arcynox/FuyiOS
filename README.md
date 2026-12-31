<p align="center">
  <img src="docs/estado/fuyios.svg" width="90" alt="Sol rojo sobre el monte azul de FuyiOS">
</p>

<h1 align="center">FuyiOS</h1>

<p align="center">
  Una distribución de Linux de Arcynox, en español de Argentina.<br>
  Debian 13 · Xfce 4.20 · Live amd64
</p>

<p align="center">
  <a href="https://github.com/Arcynox/FuyiOS/actions/workflows/pruebas.yml"><img src="https://github.com/Arcynox/FuyiOS/actions/workflows/pruebas.yml/badge.svg?branch=main" alt="Estado de las pruebas de main"></a>
  <a href="https://github.com/Arcynox/FuyiOS/tags"><img src="https://img.shields.io/github/v/tag/Arcynox/FuyiOS?label=versi%C3%B3n&amp;color=2469db" alt="Última etiqueta de FuyiOS"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/licencia-MIT-16745b" alt="Licencia MIT"></a>
</p>

<p align="center">
  <a href="https://github.com/Arcynox/FuyiOS/tags">Versiones</a> ·
  <a href="CHANGELOG.md">Novedades</a> ·
  <a href="docs/README.md">Documentación</a> ·
  <a href="TODO.md">Plan hacia la 1.0</a> ·
  <a href="CONTRIBUTING.md">Contribuir</a>
</p>

![FuyiOS 0.9.81 con el Fitz Roy de fondo, Harbour, reloj y widgets de escritorio](docs/estado/0.9.81/escritorio.png)

FuyiOS está pensado para quienes quieren usar Linux sin depender de la terminal. Podés buscar un ajuste por lo que querés hacer, elegir las aplicaciones que abren tus archivos y automatizar tareas desde el escritorio.

**[Probar en una máquina virtual](docs/construccion.md)** · [Ver las seis capturas](docs/galeria.md) · [Consultar compatibilidad](docs/pruebas.md)

> [!IMPORTANT]
> **El instalador es experimental.** Para explorar, elegí **Probar FuyiOS** en la sesión Live. Los cambios se pierden al apagar. Reservá la instalación para una máquina virtual con un disco vacío y descartable. Confirmar el particionado puede borrar datos.

## Un escritorio para el trabajo diario

| [Apps Lib](docs/guia.md#apps-lib-y-atajos) | [Creator](docs/guia.md#flujos-de-creator) |
| --- | --- |
| [![Catálogo de Apps Lib con categorías y aplicaciones destacadas](docs/estado/0.9.81/tienda.png)](docs/estado/0.9.81/tienda.png) | [![Flujo de Creator para preparar imágenes para la web](docs/estado/0.9.81/creator.png)](docs/estado/0.9.81/creator.png) |
| Explorá el catálogo, consultá el origen de cada app y elegí con qué programa abrir tus documentos. | Combiná acciones para reducir fotos, convertirlas a WebP y ejecutar el flujo desde el menú de Archivos. |

- **Buscar.** Pulsá <kbd>Super</kbd> + <kbd>Espacio</kbd> y escribí `bajar el volumen` para abrir Sonido. Super suele ser la tecla con el símbolo de Windows.
- **Personalizar.** En Centro de control → Barra y Harbour, elegí entre el dock y la [barra de tareas con Inicio](docs/galeria.md#barra-de-tareas-e-inicio).
- **Aprender sin conexión.** Pulsá <kbd>F1</kbd> en Bienvenida para abrir Primeros pasos. La [guía de uso](docs/guia.md) también explica cómo recuperar archivos, cambiar los íconos y configurar los widgets.

## Probalo en una máquina virtual

**Código fuente 0.9.82** · [Cambios de la versión](CHANGELOG.md) · [Prueba de instalación UEFI](docs/pruebas-0.9.81.md)

Las capturas y las pruebas de instalación corresponden a versiones anteriores. Para obtener la ISO de esta versión, construí la imagen en Linux amd64. Reservá al menos 25 GB libres, 4 GB de memoria para QEMU y conexión para el primer armado. Antes de empezar, instalá las [dependencias](docs/guia.md#probar-la-iso).

```sh
git clone --single-branch --no-tags --branch codex/fuente-limpia --depth 1 https://github.com/Arcynox/FuyiOS.git
cd FuyiOS
make iso && make verificar && make probar
```

La imagen queda en `dist/FuyiOS-0.9.82-amd64.iso`. QEMU arranca sin conectar los discos del equipo. Consultá la [guía de construcción](docs/construccion.md) para probar UEFI, ajustar la resolución o diagnosticar un fallo.

| Entorno | Alcance de las pruebas |
| --- | --- |
| QEMU con UEFI | [Instalación sin red, reinicios y apagado en 0.9.81](docs/pruebas-0.9.81.md) |
| QEMU con BIOS | [Instalación y primer inicio sin red en 0.9.74](docs/pruebas-0.9.74.md) |
| Equipos físicos, cifrado, Secure Boot y arranque dual | [Validación pendiente](TODO.md) |

## Mapa del proyecto

| Quiero… | Empezar por |
| --- | --- |
| Entender cómo se genera la distribución | [Arquitectura](docs/arquitectura.md) · [Receta de la ISO](live/iso.sh) · [Configuración base](config/includes.chroot/) |
| Trabajar en el escritorio | [Aplicaciones nativas](live/native/) · [Diseño e interacción](docs/interfaz.md) · [Guía de trabajo](example-agent.md) · [Íconos](iconos/README.md) |
| Crear una app o ampliar el catálogo | [API local](docs/framework.md) · [Ejemplos](ejemplos/) · [Fuyiscript](ejemplos/fuyiscript/README.md) |
| Proponer un cambio o informar un problema | [Cómo colaborar](CONTRIBUTING.md) · [Errores y propuestas](https://github.com/Arcynox/FuyiOS/issues/new/choose) · [Seguridad](SECURITY.md) |
| Revisar una entrega | [Pruebas](docs/pruebas.md) · [Publicación de versiones](docs/publicacion.md) |

## Licencia y créditos

**FuyiOS es una distribución creada por Arcynox.** El código y la documentación propios se publican bajo la [licencia MIT](LICENSE). Podés modificarlos y redistribuirlos, incluso comercialmente. Conservá el aviso de copyright de Arcynox y el aviso de permiso en las copias o porciones sustanciales.

Si vas a publicar una versión modificada, te invitamos a [consultarnos antes](https://github.com/Arcynox/FuyiOS/issues/new?template=derivada.yml). Es opcional. La [guía de atribución](docs/atribucion.md) incluye un ejemplo de crédito y explica cómo distinguir tu edición de la original.

Los paquetes, fuentes, fotografías y marcas de terceros conservan sus condiciones. Consultá los [créditos](CREDITOS.md) y las [fuentes de los paisajes](docs/guia.md#créditos-de-las-fotografías). La fotografía del Fitz Roy que aparece en la portada es de Arto Marttinen.
