# Iconos de FuyiOS

## Aplicaciones del sistema

Los 20 diseños de `APLICACIONES` se generan como SVG desde `aplicacion` en [tema_iconos.py](../live/tema_iconos.py). Comparten una curva continua, iluminación superior y relieve suave. A 48 px o menos se omite la textura. La función `baldosa` conserva la geometría al pasar de Originales a Color, Blanco, Oscuro, Invertido, Grafito o Del fondo. La función `entintar` adapta las luces y sombras del dibujo a cada paleta antes de componer el borde.

Archivos, los directorios y la papelera usan las siluetas sin marco de `objetos.py`. Oscuro e Invertido intercambian los dos colores del tema. Las marcas externas como Firefox conservan sus originales en `BRANDS`. Los accesos a Fondos y Configuración comparten sus dibujos mediante `EQUIVALENTES`.

## Tema del sistema

El tema FuyiOS se genera en [live/tema_iconos.py](../live/tema_iconos.py). Para ver los SVG sin armar una ISO, ejecutá `/usr/bin/python3 live/tema_iconos.py .vm/iconos`. La carpeta `compactos` contiene la versión para 48 px o menos. La carpeta `grandes` contiene los SVG con lienzo de 512 px. En la app Íconos podés cambiar entre 40, 80 y 160 px.

Cada dibujo se registra en `NAMES` con sus nombres en el tema de FuyiOS. El Centro de control y Buscar usan la misma selección de [ajustes.hpp](../live/native/ajustes.hpp). El monte con sol identifica al sistema y los eslabones identifican a Creator. La barra superior conserva las siluetas adaptables y los indicadores de estado. Los íconos que elegís personalmente siguen teniendo prioridad en Aplicaciones y Harbour.

Apps Lib conserva las marcas externas dentro del marco del tema y usa la inicial del nombre cuando no hay una imagen publicada. El tema hereda de Adwaita para los recursos que no tienen diseño propio.

## Siluetas de objetos

[objetos.py](../live/objetos.py) dibuja las carpetas, el cesto, la cámara y otras herramientas con su contorno propio. La luz viene de arriba. El dibujo ocupa un lienzo transparente de 100 unidades y la sombra de contacto se apoya cerca de la base. El tamaño compacto simplifica tramas, reflejos y marcas del reloj.

![Carpetas, papelera llena, Música, Apps Lib, Creator, ajustes y herramientas en su color original](../docs/estado/0.9.63-objetos.png)

## Colores de la sesión

[duotono.py](../live/duotono.py) dibuja los símbolos compactos y grandes. La tabla `TONOS` alimenta el selector y los estilos de GTK. Cada tono define el color de la baldosa, la tinta sobre blanco y la tinta sobre grafito. El tono automático se calcula a partir de las vistas de Fondos al preparar la ISO.

Los temas derivados heredan de FuyiOS. Las marcas incluidas en `BRANDS` y el logo `fuyios` conservan su dibujo. Si agregás una ilustración propia a `NAMES`, registrala en `OBJECTS` para conservar su silueta en todas las paletas. Para un símbolo con marco, usá `illustration` y `simbolo`. Comprobá ambas escalas con `make test`.

## Recursos de reserva y originales anteriores

El instalador carga los originales anteriores y luego aplica el tema. Los siguientes nombres y formatos corresponden a esa primera etapa. Para cambiar el dibujo predeterminado de una aplicación que ya tiene diseño en el tema, editá su ilustración en el generador.

La compilación lee los PNG de [esta carpeta](./) con los nombres de [la planilla](FuyiOS-iconos.xlsx). En los archivos RGB con fondo verde `#00BF63`, convierte el exterior a transparente al generar la ISO. Los originales quedan intactos. Los seis controles de ajustes y los tres de la barra tienen SVG en [svg/](svg/).

También podés guardar PNG en [png/](png/) con los nombres de [mapa.csv](mapa.csv), cambiando la extensión a .png. Por ejemplo, usá `iconos/png/store.png`. También podés usar [svg/](svg/). El PNG de png/ tiene prioridad sobre la raíz y los SVG. Podés avanzar de a uno. Si falta un diseño, Harbour, la Tienda, las ventanas de FuyiOS y los botones del Centro de control usan [blank.svg](../config/includes.chroot/usr/local/share/fuyi/blank.svg). La barra superior mantiene sus símbolos funcionales. Los archivos de reserva no cuentan como originales.

| Prioridad | Entrega | Iconos nuevos |
| --- | --- | ---: |
| 1 | Harbour de izquierda a derecha | 10 |
| 2 | Fondos, Novedades, Actualizaciones | 3 |
| 3 | Software de la Tienda | 14 |
| 4 | Herramientas del Centro de control | 6 |
| 5 | Marca, lupa, widgets y deslizadores de la barra | 4 |

## Cómo exportar

- PNG con transparencia, idealmente de 1024 × 1024 px para apps y 96 × 96 para símbolos. Para `monte.png` usá 120 × 96 px. No se agrega una máscara al diseño.
- Si preferís SVG, exportá un archivo por icono, con fondo exterior transparente, figuras vectoriales y un atributo `viewBox`. Convertí las fuentes a trazados e incluí todos los recursos en el archivo.
- Para apps, usá un lienzo cuadrado. Sugerimos `viewBox="0 0 100 100"`, con el contorno propio del objeto y margen para la sombra. También sirven originales cuadrados de 512 o 1024. Revisá que se lean a 48 y 16 px.
- Para la barra superior, usá siluetas sin caja que se puedan teñir según el estilo. La barra usa `svg/monte.svg` (5:4) con `fill="currentColor"` y `color="#000000"` para generar también la versión blanca. Acerca de FuyiOS usa la variante en color del monte. Para los otros tres símbolos usá un cuadrado de 24 unidades. Los botones del Centro de control se muestran a 16 px sobre tema claro u oscuro.
- Guardá los editables y pruebas fuera de `svg/` y `png/`. Incluí los créditos y licencias de recursos de terceros antes de distribuirlos.

## Cómo probar

Desde la raíz, ejecutá `make iconos` para revisar nombres, proporciones y lectura de los archivos. Después usá `make test`, `make iso` y `make probar`. La compilación incorpora los diseños en la siguiente ISO. El comando de prueba por sí solo reutiliza la ISO que ya existe.

## Qué se comparte

- Firefox y Mousepad usan `firefox-esr.svg` y `mousepad.svg` en Harbour y en la Tienda. La hoja Tienda de la planilla indica los nombres de los originales para los 16 programas.
- Creator, Tienda y Centro de control comparten sus iconos con Harbour. Las seis apps de FuyiOS los usan en el menú y sus ventanas.
- Personalizar y Fondos comparten `wallpaper.png` hasta que agregues archivos independientes. `settings.svg` abre el Centro de control. `preferences-system.svg` identifica Ajustes avanzados dentro de ese centro.
- El catálogo muestra los SVG propios incluso antes de instalar la app. Los lanzadores externos y los iconos internos de cada programa conservan su tema. La batería, el volumen y la red del panel tienen estados dinámicos y requieren una familia de símbolos aparte.
