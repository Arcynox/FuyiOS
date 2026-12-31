# Pruebas de FuyiOS 0.9.72

29 de diciembre de 2026 · Edición Live amd64

## Primer uso sin terminal

Estos recorridos sirven para repetir la revisión después de un cambio en el escritorio. Para probarlos desde cero, arrancá una sesión Live sin conectar un disco de usuario.

| Tarea | Recorrido | Qué comprobar |
| --- | --- | --- |
| Orientarte sin internet | Pulsá **F1** en Bienvenida. Pasá de Inicio a Aplicaciones y Archivos con **↓**. Volvé con **↑** y cerrá con **Esc**. | El tema seleccionado, el texto y el botón cambian juntos. En Archivos se explica cómo guardar una copia antes de apagar. |
| Empezar sin descargas | En **Elegir aplicaciones**, marcá una app adicional, revisá la selección y volvé. Después elegí **Usar solo las incluidas**. | La selección se conserva al volver. Podés retirar las descargas antes de aplicar cambios. |
| Recuperar una ventana | Con una aplicación abierta, minimizala y pulsá **Super + B**. Abrí **Ventanas** y elegí su nombre. | La ventana vuelve al frente. El menú **Carpetas** permite acceder a las ubicaciones personales. |
| Encontrar un ajuste | En Centro de control, buscá `iconos`. Usá las flechas para elegir Apariencia, pulsá **Enter** y volvé con **Alt + ←**. | Se conservan la consulta y la selección. Si el panel tarda en abrir, se puede volver o abrirlo por separado. |
| Evaluar una aplicación | En Apps Lib, buscá `google chrome`, abrí la ficha y ampliá una captura. Cambiá de imagen con las flechas y pulsá **Esc** dos veces. | Se identifica el origen antes de instalar. El primer **Esc** cierra la captura y el segundo devuelve el foco al resultado. |
| Elegir un navegador | Desde **Predeterminadas**, pulsá **Ver opciones** junto a Navegador principal. Volvé con **Alt + ←**. | El foco vuelve al mismo botón. Explorar la categoría no cambia el navegador. |

## Pruebas de interfaz

Usamos pantallas virtuales con el tema claro a 1440 × 900 y el oscuro a 800 × 600. Repetimos Bienvenida y Primeros pasos con efectos reducidos a 640 × 480. Al recorrer la guía detectamos que las flechas movían el foco sin cambiar el texto. Corregimos la navegación y agregamos una prueba para ambas direcciones en [tienda.cpp](../tests/tienda.cpp).

En una sesión aislada simulamos una consulta lenta y un fallo de la consulta de paquetes de Debian. Apps Lib mostró el estado de carga, conservó los resultados disponibles de otras fuentes y permitió reintentar. En Centro de control probamos un panel lento y otro que no pudo iniciarse.

El archivo `catalogo.tsv` generado para la imagen contiene 195 fichas a partir del [catálogo del proyecto](../config/includes.chroot/usr/local/share/fuyi/catalogo.json). Hay 41 entradas de APT, 126 de Flatpak, 6 recetas y 22 enlaces a proyectos. **Instaladas** muestra únicamente las coincidencias con ese catálogo.

## Sesión Live

Arrancamos con `make probar` en QEMU con KVM, BIOS, dos CPU virtuales, 4096 MiB de RAM y pantalla de 1280 × 800. Restringimos la red y no conectamos discos de usuario.

Desde [Bienvenida](estado/0.9.72-bienvenida.png) abrimos [Primeros pasos](estado/0.9.72-primeros-pasos.png) con **F1**, seleccionamos Aplicaciones con el teclado y cerramos la guía con **Esc**. **Enter** abrió el escritorio. Con **Super + Espacio** buscamos `instalar chrome`. Apps Lib recuperó la búsqueda al volver con **Esc** y mostró Google Chrome antes que Chromium. **Super + B** mostró Apps Lib en la lista de ventanas.

Estas pruebas cubren el uso del escritorio temporal. Quedan pendientes la instalación completa en disco, el primer inicio de la cuenta instalada y las pruebas de wifi, audio y controladores en equipos físicos. No descargamos aplicaciones de terceros en esta sesión.
