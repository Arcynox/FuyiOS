# Instalación UEFI y primer inicio · 30 de diciembre de 2026

Usamos QEMU con KVM, firmware OVMF, 3 CPU virtuales, 3200 MiB de RAM y un disco VirtIO descartable de 32 GiB. La VM no tenía red ni acceso a discos físicos.

1. Desde Bienvenida elegimos **Instalar FuyiOS**, mantuvimos las aplicaciones incluidas y abrimos Calamares en español de Argentina.
2. Confirmamos el particionado automático del único disco virtual vacío. El resumen indicaba GPT, una partición EFI de 300 MiB y raíz ext4. Creamos una cuenta de prueba sin inicio automático.
3. Calamares [confirmó que terminó](estado/0.9.79-instalacion.png). Apagamos la VM y volvimos a arrancar con el disco y la misma memoria de firmware, sin la ISO.
4. El primer envío automatizado de usuario y contraseña con Tab falló. Al repetir la contraseña entramos al escritorio. Elegimos barra de tareas e íconos Originales, abrimos Inicio con Super y encontramos Centro de control con el buscador.
5. Reiniciamos, ingresamos el usuario con Enter y esperamos la solicitud de contraseña. Entramos al primer intento. Se conservaron ambas preferencias. Revisamos Inicio en [1280 × 800](estado/0.9.79-inicio.png) y [800 × 600 en oscuro](estado/0.9.79-inicio-oscuro.png).

La prueba de instalación corresponde a la compilación previa a cambiar el tema inicial a Originales y ajustar la elección de monitor y el dibujo de imágenes grandes. No se comprobó cifrado, particionado manual, convivencia con otro sistema ni hardware físico. El instalador sigue siendo experimental.

En la ISO final se completaron `make test`, `make iso`, `make verificar` y `make probar`. En la sesión Live sin disco comprobamos los íconos multicolor y el cambio entre tamaño original y ajuste a ventana con Ctrl + 1 y Ctrl + 0 en FitzRoy.jpg (3793 × 2596). No medimos tiempos de respuesta ni repetimos la instalación de esta última compilación.
