# Arranque, apagado e interfaz · 30 de diciembre de 2026

Instalamos la ISO final 0.9.81 (SHA-256 `6602dd0ea5d6ed571f98095a5485fc99dddf3b8863658cd3911a01150ace18a5`) con Calamares en QEMU/KVM, OVMF, tres CPU virtuales, 3200 MiB de RAM y un disco VirtIO vacío de 32 GiB. Sin red, con aplicaciones incluidas, cuenta local y contraseña. Apagamos la sesión Live y retiramos la ISO antes de medir. Pasaron `make test`, `make iso`, `make verificar`, `make probar` y `git diff --check`.

## Mediciones

Usamos un reloj monotónico desde Enter al ejecutar `systemctl reboot` o `systemctl poweroff` en la VM. Registramos los eventos RESET y SHUTDOWN de QEMU y buscamos la pantalla de acceso en capturas a intervalos de aproximadamente un segundo.

| Prueba | Hasta el reinicio de la VM | Desde el reinicio hasta LightDM | Total hasta LightDM |
| --- | ---: | ---: | ---: |
| 1 | 3,1 s | 34,3 s | 37,4 s |
| 2 | 4,4 s | 28,9 s | 33,3 s |

El apagado completo hasta SHUTDOWN tardó 3,9 s. En el primer arranque desde disco, [systemd-analyze](estado/0.9.81-arranque.png) informó 15,740 s para núcleo y espacio de usuario, sin firmware ni GRUB. Comprobamos dos segundos en grub.cfg y cuatro en TimeoutStopUSec de mpris-proxy. Si ese proceso no responde al cierre, systemd puede terminarlo al vencer el plazo. No se modificó la espera general.

La demora intermitente observada en la 0.9.80 no reapareció. No aislamos su causa ni probamos un dispositivo Bluetooth físico. Las cifras son observaciones en esta VM, sin comparación controlada de rendimiento. El instalador sigue siendo experimental.

## Interfaz

En Creator, con cambios sin guardar a 1280 × 800, [Enter canceló el descarte](estado/0.9.81-confirmacion.png) y el botón rojo permitió descartar. En la instalación a 800 × 600 con tema oscuro, [el menú contextual](estado/0.9.81-menu.png) mantuvo sus acciones y la selección por teclado. Revisamos los [íconos originales](estado/0.9.81-iconos.png) en dos tamaños. La suite comprueba también que XFCE no reescriba el fondo cuando coincide con la preferencia guardada.
