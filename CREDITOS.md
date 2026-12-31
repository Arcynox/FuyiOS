# FuyiOS es un producto de Arcynox

El código original y su documentación se publican bajo la licencia MIT. Conservá el aviso de copyright de Arcynox y el texto de LICENSE en las copias o porciones sustanciales. La licencia se aplica al aporte propio de FuyiOS. Cada componente externo mantiene sus condiciones, incluidos los recursos gráficos y las marcas.

## Componentes de la edición Live

- **Debian GNU/Linux 13 (trixie)** aporta la base Live amd64 y los paquetes. La receta parte de Debian Live 13.8.0 Xfce e incorpora el núcleo Linux y módulos de Debian indicados en live/minimo/kernel.sha256.
- **Xfce 4.20** aporta la sesión, el panel, Xfwm4 y Thunar. Las apps de FuyiOS usan GTK 3, GLib, Cairo y Pango. La reproducción usa GStreamer y los widgets web, WebKitGTK.
- **Calamares** y la configuración de Debian Live proporcionan el instalador, sus traducciones, las etapas de particionado y la creación de cuentas. FuyiOS incorpora su propia presentación y un módulo para aplicar las elecciones de Apps Lib. Las licencias de esos paquetes se distribuyen en `/usr/share/doc/calamares/copyright` y `/usr/share/doc/calamares-settings-debian/copyright`.
- **XFS** está representado por las utilidades xfsprogs. La imagen Live usa SquashFS y una capa temporal para los cambios de la sesión.
- **Inter**, de Rasmus Andersson y colaboradores, se incluye con su licencia SIL Open Font License. Adwaita aporta los íconos de reserva.

La lista efectiva de paquetes y versiones de la base está en /live/filesystem.packages del medio. Consultá los avisos de cada paquete en /usr/share/doc/<paquete>/copyright y sus fuentes en https://sources.debian.org/. FuyiOS es un proyecto independiente de Debian y Xfce.

## Paisajes e íconos

Las fotos de Argentina conservan sus créditos y términos de origen. La guía de uso (docs/guia.md) identifica cada paisaje, autor y enlace. Los logos de Apps Lib pertenecen a sus respectivos proyectos. Apps Lib utiliza el tema instalado o una inicial. Los recursos del escritorio para Firefox ESR, Parole y Ristretto identifican a sus respectivos proyectos. La presencia de una aplicación en el catálogo no implica que esté incluida en la imagen ni que se distribuya con licencia MIT.
