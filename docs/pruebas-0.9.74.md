# Pruebas del escritorio · 0.9.74

## Imágenes

Usá una página HTTP local con un PNG visible en Firefox ESR. El origen de la imagen debe permitir arrastrarla. Probá con un escritorio vacío y después con un archivo llamado `Imagen.png`.

1. Arrastrá la imagen y cancelá con Esc. El aviso debe desaparecer sin dejar archivos ni impedir hacer clic en el escritorio.
2. Repetí el gesto y soltá sobre la zona azul. El aviso muestra el nombre del archivo creado. Al repetirlo, conservá el primero y comprobá que aparece `Imagen (2).png`.
3. Con composición activa, soltá sobre el fondo, lejos de ventanas y del aviso. Comprobá el contenido en el escritorio de la cuenta.
4. Arrastrá un archivo de Thunar. La zona de imágenes debe permanecer oculta y el gestor debe seguir manejando la operación.

En Xvfb, el navegador de la base entregó el PNG desde una página HTTP local. Un origen GTK sin nombre de navegador permitió ensayar los siguientes casos por separado.

| Datos ofrecidos | Comprobación |
| --- | --- |
| Solo JPEG | Se creó un archivo JPG |
| HTML y una URI | El servidor local recibió una petición y se guardó el PNG |
| Solo una URI | El receptor no pidió datos ni creó un archivo |
| PNG y composición simulada | Se guardó la imagen al soltar fuera de la zona azul |

Cada navegador puede ofrecer formatos diferentes según el sitio. Una página que solo ofrece un enlace, una imagen protegida por una sesión o una aplicación que no implementa Xdnd puede requerir **Guardar imagen como…**.

## Costo de los íconos

Se compararon los 38 objetos de `live/objetos.py` en las capas de 0.9.73 y 0.9.74. Para cada conjunto se cargaron los SVG compactos originales en memoria. Se midió el tiempo de CPU del proceso al crear un `GdkPixbufLoader` por SVG, fijar el tamaño a 36 × 36, escribir el contenido y cerrar el cargador. Tras una pasada de calentamiento se alternó el orden durante 15 pasadas.

| Versión | Bytes de SVG | Mediana por conjunto |
| --- | ---: | ---: |
| 0.9.73 | 149 687 | 60,62 ms |
| 0.9.74 | 107 307 | 50,28 ms |

El resultado mide el costo de dibujar estos recursos en el equipo de prueba. No mide el arranque completo ni el tiempo de apertura de aplicaciones.

## Instalación y primer inicio · 30 de diciembre de 2026

La ISO amd64 con SHA-256 `4dd1cd669472a3a032351b30c98b7b82582d32db096b211a9b05ebd77c260000` pasó `make verificar`. Se arrancó en QEMU con KVM, BIOS, 3 CPU virtuales, 4 GiB de RAM, VGA estándar, tableta USB y pantalla de 1024 × 768. La única unidad de destino era un disco virtual VirtIO vacío de 32 GiB. Se usó caché acelerada de QEMU durante la instalación, sin simular cortes de energía.

Se eligieron las aplicaciones incluidas, sin red. Calamares propuso Buenos Aires y formatos de Argentina. Se usó particionado automático con ext4, sin cifrado y con inicio de sesión automático. La pantalla Live se bloqueó por inactividad durante la prueba. Desde una consola de la VM se comprobó que el módulo final de FuyiOS registró código 0 en `/run/fuyi-instalador/completo` y que el destino estaba desmontado.

Tras apagar y retirar la ISO, GRUB arrancó desde el disco. La cuenta de prueba llegó al escritorio. Se verificó que la raíz estaba montada en `/dev/vda1`. En Firefox ESR se abrió la vista previa local de Aurora, se movió la ventana y se soltó la imagen directamente sobre el fondo. El navegador ofreció el contenido como PNG.

![Firefox y la miniatura en el escritorio instalado](estado/0.9.74-arrastre.png)

Después de apagar y encender otra vez sin la ISO, la miniatura y el archivo seguían en el escritorio. El doble clic abrió la imagen en Firefox ESR. Queda por revisar la asociación de PNG con el visor de imágenes.

Siguen pendientes UEFI, cifrado, selección con descargas, inicio manual y equipos físicos. Para evaluar un equipo físico, empezá con la sesión Live sin instalar. Registrá el modelo, GPU, resolución y dispositivos que reconoce **Controladores**. Probá el puntero después de suspender y reanudar, un monitor externo, Wi-Fi, audio, teclado y panel táctil. Anotá por separado qué funciona antes y después de la suspensión.
