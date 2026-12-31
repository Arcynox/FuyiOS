# Pruebas de FuyiOS 0.9.65

28 de diciembre de 2026 · Edición Live amd64

## Arranque

Probamos las imágenes locales en QEMU con KVM, dos CPU virtuales, 4096 MiB de RAM, VGA estándar a 1280 × 800 y sin disco de usuario. Tomamos una captura por segundo desde el inicio del comando. Consideramos completo el escritorio cuando se ven el paisaje, la barra superior, Harbour y los widgets. En 0.9.65 también debe verse Bienvenida.

| Imagen y modo | Escritorio completo |
| --- | ---: |
| 0.9.64 local, BIOS | 52 s y 67 s |
| 0.9.65, BIOS | Más de 70 s en la primera prueba con carga de disco, 60 s en la repetición |
| 0.9.65, arranque directo de QEMU | 39 s |
| 0.9.65, UEFI con OVMF | 82 s |

El arranque directo incluye el tiempo de extracción del núcleo y del initramfs. Se salta la lectura por el cargador virtual. Conserva la misma sesión Live. Usá `make rapido` para repetirlo, `make probar` para BIOS o `make uefi` para OVMF.

La carga de disco y la caché del anfitrión variaron mientras se compilaban las pruebas. Son observaciones de esta máquina virtual. Con tan pocas muestras no podemos atribuir una aceleración sostenida al sistema ni estimar el tiempo en una PC física. Queda un intervalo de pantalla negra al pasar de Plymouth a Xfce.

## Interacciones comprobadas

- El arranque normal mostró el monte y el sol de FuyiOS, el indicador de actividad y el saludo de Bienvenida.
- En la ISO elegimos Geany con las flechas y Espacio, confirmamos la instalación desde Debian, esperamos el mensaje de finalización y abrimos el editor con Super + Espacio.
- En 800 × 600 con tema oscuro y efectos reducidos y en 1440 × 900 con tema claro probamos Bienvenida, la selección y la vuelta, Acerca de FuyiOS y una búsqueda de VLC en Apps Lib con entrada y salida de la ficha.
- En una pantalla virtual con compositor comprobamos que la capa de minimización no recibe clics ni toma el foco y que desaparece al terminar. Con efectos reducidos no se crea.

## Alcance

No hay instalador a disco ni persistencia. No se probaron todas las combinaciones de apps, dispositivos, pantallas, redes o GPU. El selector de bienvenida valida el grupo de seis programas y la lista de paquetes permitidos. La descarga real comprobada fue la de Geany.
