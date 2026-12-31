# Cómo está armado FuyiOS

[Documentación](README.md) · [Construcción](construccion.md) · [Contribuciones](../CONTRIBUTING.md)

FuyiOS parte de Debian GNU/Linux 13 con Xfce 4.20. La receta de la ISO prepara una base y una capa propia. Los archivos del repositorio que definen el sistema se mantienen separados de las imágenes generadas.

```mermaid
flowchart TD
    A["Debian Live amd64"] --> B["live/minimo.sh"]
    B --> C["filesystem.squashfs"]
    D["config/includes.chroot"] --> E["live/preparar.py"]
    F["live/native y recursos"] --> E
    E --> G["fuyi.squashfs"]
    C --> H["live/iso.sh"]
    G --> H
    H --> I["ISO Live en dist/"]
    I --> J["Sesión Xfce"]
    I --> K["Calamares en VM de prueba"]
```

## Del código al escritorio

1. El [Makefile](../Makefile) lee [VERSION](../VERSION). El [armado](../live/iso.sh) verifica la base e invoca la [receta mínima](../live/minimo.sh). Las listas de [paquetes](../live/minimo/) determinan qué conservar y retirar.
2. [Preparación](../live/preparar.py) copia [el árbol del sistema](../config/includes.chroot/) y ejecuta la [compilación nativa](../live/native/build.sh). Por ejemplo, un archivo bajo `config/includes.chroot/etc/` termina bajo `/etc/` en la imagen.
3. El armado incluye ambas capas, el núcleo, el initramfs y los menús de arranque. [La verificación de la ISO](../tests/base-live.sh) comprueba el contenido antes de probarla.
4. [Bienvenida](../live/native/bienvenida.hpp) permite probar la sesión o elegir aplicaciones. La [integración de Calamares](../live/instalar/) prepara la instalación y los valores iniciales de la cuenta. [La sesión](../live/sesion.sh) aplica las preferencias de escritorio.

## Dónde hacer un cambio

| Área | Implementación | Prueba relacionada |
| --- | --- | --- |
| Panel, Harbour e Inicio | [Barra](../live/barra.c), [Harbour](../live/harbour.h), [Inicio](../live/native/inicio.hpp) | [Panel](../tests/barra.c) |
| Ventanas y diálogos | [Controles](../live/native/marco.h), [geometría](../live/native/ventanas.hpp), [componentes GTK](../live/native/ui.hpp) | [Ventanas](../tests/ventanas.cpp) |
| Archivos | [Vista previa en Thunar](../live/native/preview.h), [operaciones](../live/native/archivos.hpp) | [Vista previa](../tests/preview.c), [archivos](../tests/archivos.cpp) |
| Creator | [Editor](../live/native/creator.hpp), [flujos](../live/native/flujo.hpp), [agenda](../live/native/agenda.hpp) | [Editor](../tests/creator-ui.cpp) |
| Apps Lib | [Catálogo](../config/includes.chroot/usr/local/share/fuyi/catalogo.json), [fichas](../live/native/store_detail.hpp), [recetas](../ejemplos/fuyiscript/) | [Tienda](../tests/tienda.cpp) |
| Controladores y actualizaciones | [Hardware](../live/native/hardware.hpp), [actualizador](../live/native/upgrade.cpp) | [Controladores](../tests/drivers.cpp), [actualización](../tests/upgrade.cpp) |
| Identidad visual | [Íconos](../iconos/README.md), [objetos vectoriales](../iconos/objetos.py), [estilos GTK](../live/sistema.css) | [Íconos](../tests/iconos.cpp) |
| Instalación y primer ingreso | [Configuración](../live/instalar/config.py), [módulo de Calamares](../live/instalar/cal_module.py) | [Instalación](../tests/instalacion.py) |

Las aplicaciones nativas comparten [código C++17 y GTK 3](../live/native/apps.cpp). Para extenderlas, consultá la [API local](framework.md) y los [criterios de interacción](interfaz.md).

## Qué queda fuera de la ISO

Los prototipos de [tools/reference](../tools/reference/) apoyan el desarrollo y las pruebas históricas. La ruta alternativa de [live-build](../configurar.sh) es independiente de `make iso`. La caché de construcción queda en `.vm/` y los resultados locales en `dist/`. Ninguno se versiona.
