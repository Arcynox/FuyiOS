# Instalación de la ISO final 0.9.80 · 30 de diciembre de 2026

Probamos `FuyiOS-0.9.80-amd64.iso` con SHA-256 `33523421cdc84d7bd312127b4f7e1ef21d8397393e5345564d61450d1c78717b`. Pasaron `make test` con interfaz gráfica, `make iso`, `make verificar` y `git diff --check`. Arrancamos esa misma imagen con `make probar` en QEMU/KVM con OVMF, 3 CPU virtuales, 3200 MiB de RAM, sin red y un único disco VirtIO vacío de 32 GiB.

1. En Bienvenida elegimos Instalar FuyiOS, las aplicaciones incluidas y español de Argentina. Seleccionamos el disco descartable completo. Calamares usó GPT, una partición EFI de 300 MiB y raíz ext4. Creamos una cuenta local de prueba sin inicio automático.
2. [Calamares terminó](estado/0.9.80-instalacion.png). Apagamos la VM, retiramos la ISO y arrancamos con el mismo disco y las variables UEFI guardadas.
3. [LightDM](estado/0.9.80-acceso.png) mostró la cuenta. Rechazó una contraseña incorrecta, devolvió el foco al campo y aceptó la correcta. El escritorio abrió con los íconos multicolor.
4. Copiamos una foto a la carpeta personal como Lago.jpg. En [Archivos a 1280 × 800](estado/0.9.80-archivos.png), abrimos Vista rápida, cerramos con Esc y comprobamos la ruta copiada pegándola en la barra de ubicación. Minimizamos la ventana y la restauramos con Alt + Tab sin perder la selección.
5. Tras reiniciar desde disco y volver a ingresar con contraseña, la foto seguía disponible. En [800 × 600 con tema oscuro](estado/0.9.80-archivos-oscuro.png) activamos la vista previa mediante el botón del ojo y comprobamos ambas acciones visibles.

## Pendientes

El primer reinicio tardó más de un minuto mientras systemd esperaba el cierre de `mpris-proxy.service`. El segundo llegó al firmware en menos de 15 segundos. La causa sigue sin determinarse. No medimos cuadros por segundo. No probamos hardware físico, arranque seguro, cifrado, particionado manual ni instalación junto a otro sistema. El instalador continúa en fase experimental.
