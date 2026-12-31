# Recursos de Apps Lib

Las fichas se construyen desde el [catálogo](../../config/includes.chroot/usr/local/share/fuyi/catalogo.json). Los logos del catálogo externo quedan fuera del repositorio y de la ISO.

El escritorio aporta los diseños del sistema. Las demás aplicaciones buscan su ícono en el tema GTK local por identificador y nombre de paquete. Si falta, se usa una inicial. La tarea opcional `make logos` permite revisar originales de Flathub en `.vm/recursos/tienda/` sin incorporarlos a la entrega.
