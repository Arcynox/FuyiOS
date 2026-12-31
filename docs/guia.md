# Guía de FuyiOS

[Portada](../README.md) · [Índice de documentación](README.md) · [Probar la ISO](#probar-la-iso) · [Desarrollo](#desarrollo) · [Historial](../CHANGELOG.md)

Esta guía reúne las instrucciones de uso y construcción de FuyiOS. Los números de versión de los títulos indican cuándo se documentó cada función. Algunas capturas corresponden a versiones anteriores.

| Si querés… | Consultá |
| --- | --- |
| Empezar | [Bienvenida](#bienvenida-y-primer-inicio) · [Instalador experimental](#instalador-experimental) · [Buscar](#buscar-apps-y-ajustes) |
| Personalizar el escritorio | [Barra y Harbour](#aplicaciones) · [Íconos](#color-de-los-íconos) · [Widgets](#widgets-del-escritorio) |
| Trabajar con archivos | [Imágenes del navegador](#guardar-imágenes-del-navegador) · [Archivos](#archivos-en-el-escritorio) · [Creator](#flujos-de-creator) |
| Administrar aplicaciones | [Apps Lib](#apps-lib-y-atajos) · [Centro de control](#centro-de-control-y-novedades) |
| Preparar una prueba | [Construcción](construccion.md) · [Compatibilidad](pruebas.md) · [Mapa del código](arquitectura.md) |

## Bienvenida y primer inicio

Al arrancar en modo normal, el monte y el sol identifican el inicio gráfico. Si la pantalla queda en negro, reiniciá y elegí **Modo gráfico seguro**. Ese modo conserva los mensajes de diagnóstico.

En **Bienvenida**, pulsá **Enter** o elegí **Probar FuyiOS** para abrir el escritorio sin descargar nada. **Elegir aplicaciones** configura tu sesión. El instalador experimental está separado de estas dos opciones. Podés volver a abrir Bienvenida desde **Super + Espacio**.

Abrí **Primeros pasos** con **F1** en Bienvenida o desde **Ayuda → Primeros pasos** en la barra superior. En una pantalla chica, abrí **Menú → Ayuda**. La guía funciona sin conexión. Elegí un tema en la lista de la izquierda con un clic o con **↑** y **↓**. Al pie de cada explicación hay un botón para abrir la herramienta. **Esc** cierra la guía.

### Elegir aplicaciones

Si querés personalizar tu sesión antes de empezar, hacé clic en **Elegir aplicaciones** en Bienvenida.

1. Elegí el navegador, las aplicaciones de música y video, el editor de texto y el lector de PDF. Cada menú muestra el origen. Firefox, Música de FuyiOS, Parole, Mousepad y Atril vienen incluidos. Podés elegir Chrome desde Flathub, Chromium desde Debian o usar VLC para música y video.
2. En el segundo paso podés sumar aplicaciones como Writer, GIMP o Thunderbird. Marcá las que quieras con **Tab** y **Espacio**. Podés dejar todas sin marcar. **Volver** y **Esc** conservan la selección. **Alt + ←** y **Alt + →** recorren los pasos.
3. Revisá los nombres y los orígenes. Si elegiste VLC para música y video, cuenta como una sola descarga. **Usar solo las incluidas** retira las apps adicionales y te deja revisar la selección antes de continuar. **Aplicar selección** descarga lo que falte y guarda las preferencias de la sesión. En modo Live los cambios se pierden al apagar.

## Instalador experimental

**Usá únicamente una máquina virtual con un disco descartable sin datos.** La [prueba de la 0.9.74](pruebas-0.9.74.md) cubre BIOS, un disco virtual vacío y las aplicaciones incluidas sin red. Calamares comprueba un mínimo de 25 GiB de almacenamiento y 2 GiB de RAM. Reservá espacio adicional para tus aplicaciones.

En la 0.9.75 probamos UEFI en QEMU sin red, con una unidad virtual vacía de 32 GiB y las aplicaciones incluidas. En el primer intento, con el disco del anfitrión bajo carga, la configuración del arranque agotó el límite de 600 segundos. En el segundo, con la ISO final y sin compilaciones simultáneas, Calamares terminó y pudimos [iniciar sesión con contraseña desde el disco](estado/0.9.75-escritorio.png) sin la ISO. Quedan pendientes el cifrado y el hardware físico.

En la 0.9.80 [probamos la ISO final en disco virtual](pruebas-0.9.80.md). Al iniciar, elegí tu cuenta y escribí la contraseña. También podés ingresar el nombre de usuario manualmente.

![Pantalla de acceso](estado/0.9.80-acceso.png)

En la 0.9.79 volvimos a probar [la instalación y el inicio desde disco](pruebas-0.9.79.md) en una VM UEFI sin red.

Con **Instalar FuyiOS**, el último paso ofrece **Abrir instalador**. Calamares permite elegir el idioma de instalación, la región, la distribución del teclado, las particiones y la cuenta. Las aplicaciones propias de FuyiOS siguen en español. Revisá el disco de destino en el resumen. Si tenés dudas, cancelá antes de confirmar. Escribir las particiones puede borrar datos.

El instalador copia las dos capas del medio. Los paquetes adicionales de Debian y las aplicaciones de Flathub requieren internet y se instalan para el equipo. Flathub puede ofrecer software propietario sujeto a sus propias condiciones. Los enlaces y tipos de archivo se asocian en la cuenta creada durante la instalación. Si quedan descargas pendientes, al ingresar podés revisar la selección, volver a intentar o elegir las aplicaciones incluidas. Para cambiar los valores más adelante, abrí **Apps Lib**.

## Buscar apps y ajustes

Usá la lupa del escritorio o pulsá **Super + Espacio** para abrir **Buscar**. Al inicio aparecen accesos a Archivos, Música, Centro de control y Apps Lib cuando están disponibles.

Escribí un nombre o una palabra clave. Por ejemplo, probá `mp4` para encontrar Música, `resolucion` para ir a Pantallas o `tema oscuro` para buscar Apariencia. La búsqueda ignora mayúsculas y tildes. También podés escribir lo que querés hacer.

| Si escribís | Al pulsar Enter |
| --- | --- |
| `bajar el volumen` | Se abre Sonido para que elijas el nivel. |
| `cambiar el fondo de pantalla` | Se abre Fondos. |
| `cambiar el navegador predeterminado` | Se abre Apps predeterminadas. |
| `mis descargas` o `papelera` | Se abre la ubicación en Archivos. |
| `instalar VLC` | Se abre la ficha en Apps Lib. Revisá el origen y pulsá **Instalar** si querés continuar. |

El Centro de control reconoce las mismas frases para encontrar ajustes. Las carpetas personales aparecen si están configuradas en tu cuenta. Buscar usa los nombres de esos accesos, sin recorrer el contenido de tus archivos. Las sugerencias de Apps Lib salen del catálogo local. Con **Esc** en la ficha volvés a los resultados de la tienda.

- **↑** y **↓** cambian la selección. **Re Pág** y **Av Pág** avanzan por bloques de resultados. **Ctrl + Inicio** y **Ctrl + Fin** van al primero y al último.
- **Enter** abre la selección. También podés hacer clic en una fila.
- **Ctrl + L** selecciona la consulta para reemplazarla. Si no hay coincidencias, pulsá **Borrar búsqueda** para empezar de nuevo.
- Pulsá **Esc** o hacé clic fuera del buscador para cerrarlo.

## Guardar imágenes del navegador

Arrastrá una imagen hasta la zona azul. Cuando el navegador entrega los píxeles y la composición está activa, también podés soltarla sobre el escritorio. Se guarda como **Imagen** con la extensión correspondiente y un número si ya existe otra. Se admiten PNG, JPEG, GIF y WebP de hasta 24 MiB.

Si el navegador ofrece HTML y un enlace web, soltalo en la zona azul para descargar la imagen. El enlace debe apuntar al archivo y funcionar sin iniciar sesión. Si el sitio bloquea el arrastre, usá **Guardar imagen como…** en el navegador.

## Color de los íconos

Las cuentas nuevas usan **Originales**, con un color distinto para cada herramienta. Entrá en **Centro de control → Íconos**. El cambio se aplica en la sesión y se ve en la grilla y en Harbour.

![Íconos de aplicaciones en dos tamaños](estado/0.9.81-iconos.png)

Las carpetas, la papelera y las herramientas conservan su silueta. El tono cambia
la tapa de la carpeta, el cuerpo de la bolsa o los detalles de metal. La papelera
de Harbour muestra papeles cuando hay elementos para recuperar.

![Centro de control en Originales](estado/0.9.79-control.png)

![Muestras de Harbour en originales, del fondo, azul sobre blanco y lima sobre grafito](estado/0.9.74-harbour.png)

| Estilo | Resultado |
| --- | --- |
| Del fondo | Usa un color extraído de la foto o ilustración de Fondos. Cambia cuando elegís otro paisaje. |
| Color | Tiñe el objeto o el fondo. En amarillo y lima los símbolos oscuros mejoran el contraste. |
| Blanco | Usa superficies claras con detalles del color elegido. |
| Oscuro | Usa superficies de grafito con detalles del color elegido. |
| Grafito | Combina detalles blancos con superficies oscuras. |
| Originales | Recupera las ilustraciones multicolor. |

Podés elegir rojo, naranja, amarillo, verde lima, verde oscuro, turquesa, azul, violeta o rosa. El tono fijo se conserva al cambiar de paisaje. Los íconos personalizados, las marcas y el logo de FuyiOS mantienen sus colores. Para volver a usar la paleta en una app personalizada, abrí su ficha y elegí **Restaurar original**.

## Música y su widget

Abrí **Música** y elegí **Carpeta** o **Archivos**. Cada selección reemplaza la cola. Podés elegir varios archivos juntos y escuchar el audio de un MP4. La compatibilidad depende de los códecs de GStreamer disponibles en la sesión.

Recorré la colección por artista, álbum o canción. La carátula determina el color de la biblioteca cuando el archivo incluye una imagen. Pasá el puntero sobre la portada para ver los controles. En una ventana ancha, la biblioteca queda a la derecha.

| Tecla | Acción en Música |
| --- | --- |
| Ctrl + O | Elegir archivos |
| Ctrl + Espacio | Reproducir o pausar |
| Ctrl + ← / → | Tema anterior o siguiente |
| Esc | Salir del artista o álbum abierto |

Agregá **Música** desde **Editar widgets** para controlar la misma cola desde el escritorio.

## Edición mínima · 0.9.2

La imagen arranca en español de Argentina. Incluye las aplicaciones de FuyiOS, Firefox, Thunar, Mousepad, Notas, Terminal,
Atril, Ristretto, Parole, Xarchiver y Captura de pantalla. También conserva
la conexión a redes, sonido, energía, accesibilidad y los controladores y
el firmware de la base. La lista de programas que podés instalar en
Apps Lib es independiente de lo que viene preinstalado.

Retiramos LibreOffice, Synaptic, Calamares, herramientas de desarrollo,
impresión, escaneo y grabación de discos, utilidades duplicadas, métodos
de entrada y diccionarios adicionales. Esto limita la impresión, el escaneo
y la escritura en algunos idiomas desde la sesión recién iniciada.
El reproductor y los visores básicos funcionan sin instalar otra aplicación.

## Centro de controladores · 0.9.75

Abrí **Centro de control → Dispositivos → Controladores** o buscá **drivers**
en Aplicaciones. Elegí **Configurar automáticamente** para consultar Debian, instalar los paquetes compatibles detectados y comprobarlos en una sola operación. Requiere confirmación y permisos de administración. Para ver primero el plan, elegí **Revisar**. Si conectás
otro dispositivo, tocá **Chequear**. El Centro usa los módulos de Linux de la
ISO para reconocer dispositivos PCI, USB y SDIO. Podés alternar entre
**Ver equipo** y **Ver paquetes**. «Activo en Linux» significa que el equipo
tiene un controlador asociado. Para probar el funcionamiento físico, usá el
dispositivo, por ejemplo conectándote a una red o reproduciendo sonido.

**Instalar todo** aplica las versiones que revisaste y sus dependencias
en la sesión Live y comprueba que se hayan instalado y configurado. Si ves
**Chequeo parcial**, revisá qué dispositivo está sin controlador o qué
versión quedó pendiente. Los cambios se pierden al reiniciar o apagar. Algunos
dispositivos necesitan volver a conectarse para cargar el firmware nuevo.
Los módulos incluidos en el kernel se renuevan con la ISO. El Centro no
instala controladores privativos externos ni modifica la BIOS.

## Actualizaciones y estabilidad · 0.9.0

Abrí **Ayuda → Actualizaciones** o **Centro de control → Actualizaciones**.
Pulsá **Buscar actualizaciones** y autorizá la consulta de los repositorios
del sistema. Revisá las versiones disponibles antes de pulsar **Actualizar**.
El sistema comprueba el espacio temporal y vuelve a comparar la lista antes de
aplicar los cambios. Si cambió, repetí la búsqueda. Esperá a que termine
cualquier instalación de Apps Lib.

Se usa la actualización conservadora de paquetes. Los paquetes que requieren
instalar o eliminar otras dependencias pueden quedar pendientes. Los cambios
se pierden al apagar. Para actualizar la versión de FuyiOS descargá una nueva ISO.

## Barra superior y aplicaciones · 0.9.55

Abrí **Accesos rápidos** con el ícono de dos deslizadores junto al reloj.
También podés abrirlo con **Super + B**, elegir con las flechas y confirmar con **Enter**. Empezás en **Ventanas**. La opción siguiente, **Carpetas**, te lleva a tu carpeta personal y a los accesos configurados en tu cuenta. **Esc** cierra el menú.
En **Barra superior** podés ver el acabado actual y elegir **Metal plateado** (inicial), **Vidrio blanco** o **Vidrio negro**.
El monte y el sol del menú de FuyiOS se ven en negro sobre metal y vidrio blanco y en blanco sobre vidrio negro.
Los dos vidrios dejan ver el fondo si están activos los efectos de composición.
También podés cambiar el acabado desde **Personalizar**. La elección dura
toda la sesión Live y es independiente del tema claro u oscuro de las ventanas.
La lupa abre la búsqueda y el ícono de tres paneles abre el editor de widgets.

En **Accesos rápidos** también podés cambiar el tema y los efectos,
abrir Fondos, Widgets, Pantallas y Sonido o entrar al Centro de control.
En **Editar widgets → Ajustes** desactivá **Usar tema del sistema** si
preferís que las tarjetas conserven su apariencia al cambiar de tema.

En Creator, Apps Lib y Novedades, **Ctrl+F** enfoca la búsqueda y **Esc**
borra el filtro. En ventanas angostas, la grilla del Centro de control se
acomoda al ancho disponible. En Apps Lib, **↓** lleva al primer resultado y **Enter**
abre su ficha. Usá **Esc** o **Alt + ←** para volver a la lista. En el panel
lateral, recorré las secciones con **↑** y **↓**.

La barra compara el ancho de sus menús con el del monitor y los reúne
en **Menú** si falta espacio. Harbour elige su tamaño según la pantalla
hasta que selecciones uno manualmente en **Personalizar** durante esa sesión.

## Paisajes argentinos

Al arrancar aparece el Fitz Roy. Para cambiarlo, abrí **Personalizar → Fondo → Ver galería**
en Harbour o buscá **Fondos de FuyiOS** en Aplicaciones. Elegí una miniatura y pulsá
**Usar fondo**. Las imágenes y los créditos están incluidos en la ISO.

El reloj muestra la fecha debajo de la hora. Al elegir un paisaje, la hora,
la fecha y los widgets toman su color de la parte superior del fondo.
Con los efectos reducidos, las tarjetas se vuelven opacas.

Los menús de la barra superior controlan el escritorio de FuyiOS.
La barra omite la lista de tareas. Usá **Alt + Tab** para recuperar ventanas
minimizadas. Cada aplicación conserva sus propios menús.

### Créditos de las fotografías

Las ocho fichas de Wikimedia Commons indican [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/deed.es),
que permite la redistribución y el uso comercial. Se conservan los JPEG originales.
Durante la construcción se generan vistas reducidas para la galería.
La declaración CC0 corresponde a estas fotografías, no al resto de FuyiOS.

| Paisaje | Autor | Resolución |
| --- | --- | --- |
| [Fitz Roy, Santa Cruz](https://commons.wikimedia.org/wiki/File:Fitz_Roy_%28Unsplash%29.jpg) | Arto Marttinen | 3793 × 2596 |
| [Glaciar Perito Moreno, Santa Cruz](https://commons.wikimedia.org/wiki/File:Perito_Moreno_Glacier,_Argentina_%28Unsplash_L9RtyL_hzUg%29.jpg) | Patrícia Cassol Pereira | 8320 × 6240 |
| [Salinas Grandes](https://commons.wikimedia.org/wiki/File:Salinas_Grandes_%2849740119912%29.jpg) | Papa Pic | 4556 × 3018 |
| [Playa Sin Viento, Bariloche](https://commons.wikimedia.org/wiki/File:Playa_sin_viento._Bariloche._Argentina.jpg) | Guirrez | 1600 × 1200 |
| [Cataratas del Iguazú, Misiones](https://commons.wikimedia.org/wiki/File:Iguazu-streams-2_23_08_11_800000.jpeg) | Grandmaster Huon | 8142 × 3788 |
| [Camino a Tatón, Catamarca](https://commons.wikimedia.org/wiki/File:Tat%C3%B3n,_Catamarca.jpg) | GtPLzcat89 | 4000 × 2880 |
| [Amanecer en Junín, Buenos Aires](https://commons.wikimedia.org/wiki/File:Jun%C3%ADn_Amanecer_20090410_1.jpg) | Germanramos | 3872 × 2592 |
| [Jaaukanigás, Santa Fe](https://commons.wikimedia.org/wiki/File:Jaaukanig%C3%A1s_-_Las_Toscas.jpg) | Paroaria Capovilla | 4096 × 1842 |

## Creator y escritorio

### Aplicaciones

En **Íconos** o **Centro de control → Íconos**, elegí una aplicación y pulsá **Elegir imagen…**. Compará el resultado y pulsá **Aplicar**. Harbour se actualiza al guardar. Aplicaciones y Buscar leen el cambio al abrirse. **Personalizados** filtra los cambios. **Anterior** recupera la última imagen reemplazada y **Restaurar original** vuelve al ícono del sistema. Las copias se guardan en `~/.config/fuyi/iconos`.

En **Centro de control** usá **Ctrl + F** para buscar un ajuste. Elegí con **↑** y **↓** o saltá al primer y al último resultado con **Ctrl + Inicio** y **Ctrl + Fin**. **Enter** abre el ajuste. Volvé con **Esc** o **Alt + ←** para retomar la búsqueda. Los paneles compatibles se integran en la ventana de FuyiOS. También podés abrirlos por separado o buscar un ajuste con **Super + Espacio**. En **Ayuda → Acerca de FuyiOS**, **Copiar datos** copia la versión, la base, la arquitectura, el núcleo y la memoria, sin incluir el nombre del equipo ni el de tu cuenta.

En **Apps Lib** probá buscar `artcraft capas` o `flatpak ai.storyteller.photocraft`. En **Aplicaciones** también podés combinar palabras del nombre y de la categoría de las apps vinculadas al catálogo. Las flechas cruzan de página al llegar al borde de la grilla.

En **Centro de control → Barra y Harbour → Elegir distribución**, elegí abajo, izquierda o derecha. La **Barra de tareas** reemplaza las dos barras por una sola abajo. Abrí **Inicio** con un clic o con Super izquierda si la tecla estaba libre. Tenés Buscar a su lado y la bandeja y el reloj a la derecha.

Usá el clic derecho para anclar, desanclar o reordenar aplicaciones. La barra guarda sus accesos por separado de Harbour. Un clic en la aplicación activa minimiza su ventana y otro la restaura. Si hay varias ventanas, elegí una en la lista. Para volver al diseño anterior elegí cualquiera de las tres ubicaciones de Harbour.

En **Inicio** escribí parte del nombre de una aplicación instalada. La búsqueda incluye todas las categorías e ignora los acentos. Con **Enter** abrís el primer resultado, con **Ctrl + F** volvés al buscador y con **Esc** cerrás el menú. Para elegir favoritas, entrá en **Todas** y pulsá la estrella de cada app. Podés sacar la última favorita y dejar la lista vacía.

La columna izquierda de Inicio muestra tu perfil y abre tu carpeta personal, Descargas, Documentos, Imágenes y Música si están disponibles. Las descripciones provienen de las aplicaciones instaladas. El botón de encendido muestra las opciones de sesión. En **Centro de control → Barra y Harbour** podés cambiar el color de Inicio y la barra. Los cinco colores se guardan por cuenta.

![Inicio con favoritas a 1280 × 800](estado/0.9.79-inicio.png)

![Inicio oscuro a 800 × 600](estado/0.9.79-inicio-oscuro.png)

Harbour marca las aplicaciones abiertas con un punto sólido. Con **clic derecho** o **Ctrl + clic** en un ícono podés ver las acciones que ofrece la app, como abrir la carpeta personal desde Archivos. En Harbour inferior, el ícono bajo el puntero sobresale del dock y sus vecinos se elevan un poco. Los botones conservan su lugar. Al pasar rápido entre íconos, el movimiento continúa desde la posición y la velocidad que ya tenían. Si preferís evitar el movimiento del dock y las transiciones de Aplicaciones, elegí **Reducir efectos** en Accesos rápidos.

Un punto debajo del ícono indica que la aplicación tiene ventanas abiertas. Hacé clic para volver a la ventana o restaurarla si está minimizada. Si hay varias, elegí por título en el menú del ícono. La marca indica la ventana activa y **Minimizada** identifica las que podés recuperar. El menú **Ventana** de la barra reúne las ventanas de todas las aplicaciones. Las demás apps abiertas aparecen junto a la Papelera.

Hacé clic derecho sobre un ícono para **Fijar en el dock**, **Quitar del dock** o **Cerrar aplicación**. Si quitás una app abierta, queda visible hasta que cierres su última ventana. Para fijarla hace falta que tenga un lanzador instalado. El acceso a Aplicaciones siempre se conserva.

Arrastrá los íconos para ordenarlos. También podés usar **Mayús + F10** y elegir **Mover a la izquierda** o **Mover a la derecha**. El orden de los accesos fijos se guarda en `~/.config/fuyi/harbour.ini`. En una sesión Live sin persistencia, los cambios se pierden al apagar la máquina virtual.

Para buscar, hacé clic debajo del reloj, usá la lupa del panel o pulsá **Super + Espacio**. Escribí el nombre, seleccioná con las flechas y abrí con **Enter**. **Esc** cierra la búsqueda.

Pulsá el ícono de Aplicaciones en Harbour para ver las apps instaladas a pantalla completa. Escribí el nombre y usá **Enter** para abrir la primera coincidencia. Movete con las flechas y cambiá de página con la rueda, el panel táctil o **Av Pág** y **Re Pág**. Si aparecen puntos debajo de la grilla, podés pulsarlos para ir a una página. **Ctrl + L** o **Ctrl + F** seleccionan el texto del filtro. **Esc** lo borra. Con el campo vacío, **Esc** cierra la grilla. Al abrir la grilla de nuevo también aparecen las apps de Flatpak que tengan un lanzador visible.

### Flujos de Creator

![Creator después de grabar y repetir dos pasos en un escritorio de prueba](estado/0.9.62-creator.png)

Para preparar fotos para la web, abrí **Creator → Flujos**. Si todavía no tenés
flujos guardados, vas a encontrar un ejemplo editable. Reduce el lado mayor a
1280 px sin agrandar las fotos chicas y convierte cada imagen a WebP con calidad
85. Pulsá **Guardar**. En **Archivos**, seleccioná una o varias imágenes locales,
hacé clic derecho y elegí **Preparar para la web**.

#### Grabar y repetir una tarea

1. Pulsá **Grabar** o **Ctrl + R**. Si ya tenés pasos, podés agregar la grabación al final.
2. Elegí si querés incluir navegación y atajos. Al pulsar **Empezar** tenés tres segundos para preparar la ventana de destino.
3. Hacé clic, arrastrá o usá la rueda. La barra flotante te permite pausar y seguir. **F8** termina la grabación o interrumpe una reproducción del escritorio.
4. Revisá las posiciones y los tiempos. Probá **Paso** antes de usar **Ejecutar** y guardá con **Ctrl + S**.

La grabación funciona en X11 con XInput y XTest. Guarda hasta 128 pasos y espera
hasta un minuto entre eventos grabados. El teclado opcional reconoce navegación,
Tab, Intro, Esc, F5 y atajos comunes con Ctrl. Para escribir, agregá **Escribir
texto** en el editor. Los textos que agregás a mano se guardan con el flujo.
Evitá incluir contraseñas, tokens y datos privados.

Los clics usan píxeles de pantalla. Si cambiás la resolución o movés una ventana,
revisá la posición. También podés agregar **Buscar en pantalla**, elegir un recorte
exacto de hasta 512 × 512 px y escribir `{punto}` en el campo de coordenadas de
**Ratón y rueda**. La búsqueda compara el recorte a la misma escala durante hasta
30 segundos. Para apuntar a una ventana concreta, usá **Controlar ventana** con
un fragmento distintivo de su título.

#### Programar y consultar resultados

Elegí **Programar** en el editor o **Agenda → Programar flujo**. Podés ejecutar
una vez, todos los días, un día de la semana o cada 1 a 10.080 minutos. La agenda
usa la hora local y requiere una sesión iniciada. Si hay tareas activas, cerrar
Creator oculta la ventana. Al iniciar sesión vuelve a cargar los horarios guardados.
Las tareas de escritorio que controlan la entrada se omiten si llevan más de un
minuto de atraso. Dejá preparada la ventana correcta para una reproducción.

Para procesar fotos nuevas, agregá **Copiar a carpeta** al final de un flujo de
imágenes, elegí una carpeta de salida distinta y guardá. En **Programar**, elegí
**Al llegar un archivo** y seleccioná la carpeta que querés observar. Se procesan
los archivos nuevos compatibles del primer nivel, sin recorrer subcarpetas.
Los archivos que ya estaban ahí quedan intactos. Podés encadenar carpetas si
las salidas de las tareas no forman un ciclo.

Desde **Agenda** podés editar, pausar, reanudar y quitar horarios. Al cambiar un
flujo programado y guardarlo, sus horarios quedan en pausa hasta que los revises.
El historial local conserva hasta 500 ejecuciones con origen, estado, pasos y
tiempos. Podés exportarlo a CSV o vaciarlo. Los horarios están en
`~/.config/fuyi/agenda.ini` y el registro en `~/.local/state/fuyi/creator.db`.
En la sesión Live sin persistencia se pierden al apagar.

#### Variables y acciones de escritorio

Los pasos de escritorio admiten `{archivo}`, `{nombre}`, `{cantidad}` y `{fecha}`.
La ruta y el nombre corresponden al primer elemento del paso. Con **Definir
variable** o **Pedir un dato**, elegí un nombre como `cliente` y usá `{cliente}`
más adelante. **Repetir acción** aplica el paso de escritorio siguiente hasta
100 veces. Con `{vuelta}` accedés al número de repetición. **Si son iguales**
decide si se ejecuta el siguiente paso de escritorio.

**Leer texto** admite UTF-8 de hasta 64 KiB. **Leer datos binarios** convierte
hasta 48 KiB a Base64. **Leer valor INI** recibe una ruta y `Sección/Clave`.
El resultado queda en `{salida}`. **Guardar texto**, **Guardar datos binarios** y
**Descargar archivo** crean archivos nuevos y dejan la ubicación en `{ruta}`.
Las descargas requieren HTTPS y admiten hasta 64 MiB.

**Ejecutar JavaScript** usa JavaScriptCore en un proceso con un límite de cinco
segundos de CPU. Por ejemplo, `datos.nombre.toUpperCase()` guarda el nombre en
mayúsculas en `{salida}`. **Ejecutar programa** separa el programa de los argumentos
y expande variables en los argumentos. Si esperás a que termine, admite hasta dos
minutos y devuelve hasta 64 KiB de salida de texto. Los procesos que iniciás en
segundo plano siguen por su cuenta. Revisá los programas y el código de cualquier
flujo importado antes de ejecutarlo. El archivo de intercambio omite los horarios
y los destinos de escritura.

#### Plantillas y biblioteca

En la barra superior, el botón de cuatro cuadrados abre **Plantillas**. Elegí
una de las 18 propuestas y ajustá los pasos. Podés arrastrar archivos locales
desde Archivos al área de pasos y confirmar para probar el flujo antes de guardarlo.
Al terminar, **Ver resultado** abre la carpeta de salida.

| Categoría | Qué podés hacer |
| --- | --- |
| Entrada y ventanas | Reproducir clics y teclas, esperar un color o una imagen y manejar ventanas por título. |
| Control y variables | Esperar, repetir, comparar, guardar valores y trabajar con el portapapeles. |
| Datos e Internet | Leer texto, INI y binarios, ejecutar JavaScript, descargar por HTTPS y preparar un borrador de correo. |
| Sistema e interacción | Abrir aplicaciones, ejecutar un programa, bloquear la sesión y mostrar avisos o pedir datos. |
| Selección | Leer el primer nivel de carpetas, filtrar por nombre o tipo, ordenar y limitar la cantidad. Se omiten elementos ocultos y enlaces al leer carpetas. |
| Imágenes | Cambiar tamaño y formato, girar, reflejar, recortar al centro, aplicar efectos, enmarcar y firmar copias. |
| Archivos | Agregar prefijos y sufijos, renombrar lotes, comprimir, generar listados y elegir una carpeta de destino. |
| PDF | Unir documentos, crear un álbum con imágenes, extraer una página en PNG o recuperar el texto seleccionable. |
| Multimedia | Extraer la pista de un video o convertir audio local a MP3, WAV, FLAC u Ogg Vorbis con GStreamer. |
| Texto | Unir, limpiar, ordenar y quitar líneas repetidas, reemplazar texto, cambiar mayúsculas o contar palabras. Usá UTF-8 de hasta 16 MiB por archivo. |

Para preparar una carpeta de fotos, probá **Últimas diez fotos**. El flujo toma
las imágenes visibles, las ordena por fecha, reduce las primeras diez a 1280 px,
las convierte a WebP y crea un ZIP. Al leer una carpeta, el resultado queda junto
a la carpeta seleccionada. Para cambiar ese destino, agregá **Copiar a carpeta**.

En **Renombrar lote**, usá **Variables** para insertar `{nombre}` (nombre del paso
anterior sin extensión), `{fecha}` (día local de la ejecución) y `{n}` (posición
desde 001). Por ejemplo, `{n} - {nombre}` produce `001 - Glaciar.png`. Ordená los
archivos primero si querés numerarlos por fecha, nombre o tamaño.

Usá **Ctrl + Z** para deshacer y **Ctrl + Mayús + Z** para rehacer cambios en el
editor. **Ctrl + N** abre el selector de tipo de flujo. Cada tarjeta permite duplicar el paso.
Desde **⋮** podés duplicar, eliminar, importar o exportar un flujo completo.
El archivo `.flujo` incluye los textos de tus acciones y omite la ruta de destino.
Al importarlo, revisá los pasos, volvé a elegir el destino si corresponde y marcá
**En el menú** para publicarlo en Archivos. Guardá el archivo exportado en una
unidad persistente si querés conservarlo al apagar la sesión Live.

#### Crear tu propio flujo

1. Usá **+ → Clic derecho** para empezar vacío o **Crear acción en Creator…** desde el clic derecho
   en Archivos para que Creator proponga una entrada según la selección.
2. Escribí el nombre que querés ver en el menú y elegí qué recibe el flujo. Si
   seleccionás varios elementos, todos deben coincidir con la entrada.
3. Buscá con **Ctrl + F** y agregá acciones con un clic, con el teclado o arrastrándolas
   desde la biblioteca. Arrastrá el título de un paso sobre otro o usá las flechas para
   cambiar el orden. Cada paso trabaja con el resultado del anterior.
4. Probá con **Paso** o **Ejecutar** (**Ctrl + Enter**). Elegí archivos de una misma
   carpeta. El registro muestra qué se hizo y cuánto tardó. **Detener** interrumpe el
   flujo al terminar la operación en curso. Las copias ya guardadas se conservan.
5. Guardá con **Ctrl + S**. Para editar, elegí el flujo en la lista superior.
   Desmarcá **En el menú** y guardá para ocultarlo, o elegí **⋮ → Eliminar flujo**.

**Extraer página** convierte la página elegida de cada PDF en PNG. **Girar o reflejar**
y **Cambiar tamaño** también producen PNG. Para obtener JPEG, WebP, TIFF o BMP,
agregá **Convertir imagen** después. Las imágenes animadas se exportan como una
imagen fija. **Agregar sufijo** cambia el nombre de la copia. **Comprimir** reúne
la selección en ZIP, 7z o TAR.GZ y permite empezar con carpetas.

Los pasos de transformación guardan el resultado final junto a los originales. Usá
**Copiar a carpeta** como último paso para elegir otro destino. Si ya existe el
nombre, Creator numera la copia. Los flujos están en `~/.config/fuyi/acciones.ini`
y se pierden al apagar una sesión Live sin persistencia.

### Abrir aplicaciones juntas con Creator

1. Abrí **Creator** desde el ícono de los eslabones en Harbour.
2. Entrá en **Grupos** y escribí el nombre de tu grupo, por ejemplo «Estudio». Buscá y marcá las aplicaciones que quieras abrir juntas.
3. Pulsá **Guardar grupo**. Elegí **Abrir** para ejecutarlo ahora o **Programar** para elegir un intervalo de 1, 5, 15, 30 o 60 minutos.
4. Activá **Repetir** solo si querés volver a abrir las aplicaciones en cada intervalo. Algunas pueden crear ventanas nuevas cada vez.
5. Cuando haya una tarea pendiente, cerrar Creator oculta la ventana. Abrila otra vez y pulsá **Detener** para cancelarla. Las tareas terminan al salir de la sesión.

**Archivos** abre en vista de lista. Usá **Ctrl + 1** para ver íconos
y **Ctrl + 2** para volver a la lista. El botón del ojo muestra u oculta la
vista previa. Al seleccionar un archivo local, el panel indica su tipo,
tamaño y fecha de modificación. Para imágenes compatibles muestra también
sus dimensiones y una miniatura. Si no hay miniatura disponible se usa el
ícono del tipo de archivo.

**Copiar ruta** copia la ubicación de un archivo o carpeta local. Con **Vista rápida** podés abrir una imagen o un texto sin salir de la carpeta. Cerrá con **Esc**. Si seleccionás varios elementos, el panel muestra cuántos hay.

![Archivos con una foto seleccionada](estado/0.9.80-archivos.png)

En Archivos, hacé clic derecho sobre una carpeta o un archivo y elegí
**Abrir grupo de Creator…**. El acceso abre el grupo elegido. El archivo seleccionado
no se envía a las aplicaciones.

### Reloj y tipografía

El escritorio muestra la fecha y la hora arriba, centradas sobre el fondo.
Desde **Personalizar** podés mostrar u ocultar el reloj. La imagen incluye cinco
variantes de Inter y su licencia.

### Archivos en el escritorio

Hacé clic derecho sobre un archivo en el escritorio o en **Archivos**. También podés seleccionarlo y usar **Mayús + F10**. La copia se guarda al lado del original. Si el nombre existe, elegí otro.

- **Comprimir…** admite archivos y carpetas de una misma ubicación. ZIP, 7z y TAR.GZ funcionan sin conexión. GZ comprime un archivo individual. Con contraseña, ZIP usa AES y conserva los nombres visibles. Para ocultarlos o usar tildes, elegí 7z.
- **RAR** ofrece instalar el paquete propietario desde el repositorio de paquetes al confirmar la primera compresión de la sesión Live. Consulta el componente `non-free` únicamente para esa operación. La [licencia de RAR](https://www.rarlab.com/license.htm) permite 40 días de prueba. Con contraseña también oculta los nombres.
- **Vista rápida** abre imágenes y textos UTF-8 (hasta 256 KiB de texto). En Archivos usá Espacio para abrir y Esc o Espacio para cerrar. Los botones de carpeta y copia permiten abrir la carpeta de origen y copiar la ruta completa (**Ctrl + Mayús + C**). Usá **Ctrl + rueda** para cambiar el zoom, **Ctrl + 0** para ajustar la imagen a la ventana y **Ctrl + 1** para verla al tamaño original. El giro es solo de vista. Las acciones de exportación trabajan sobre el original.
- **Reducir peso de imagen…** permite ajustar calidad y lado mayor. Solo guarda una copia WebP o JPEG si pesa menos. El original sigue intacto.
- **Convertir imagen…** guarda una imagen fija en PNG, JPEG, WebP, TIFF o BMP. JPEG y WebP permiten ajustar la calidad. JPEG y BMP usan blanco para las áreas transparentes. La copia puede perder metadatos o animación.

### Widgets del escritorio

Abrí **Editar widgets** en la barra superior o con el clic derecho sobre una
tarjeta. Buscá por nombre con **Ctrl + F** o elegí una categoría. Pulsá **+**
para agregar un widget, o arrastrá la vista previa al lugar que quieras en el
escritorio. **Esc** cancela el arrastre. Si hay otra tarjeta en ese lugar, se
busca el espacio libre más cercano.

Elegí **En el escritorio** para ver los widgets activos. Pulsá una vista activa
o usá el clic derecho en cualquier vista para comparar los tres tamaños de
esa tarjeta. Para quitarla, pulsá **Quitar del escritorio** o el botón de la
esquina. La galería guarda los cambios en la sesión y permite **Deshacer**
el último. **Listo** cierra la galería.

El selector **Moderno / Clásico** cambia el estilo de todos los widgets.
En **Ajustes** podés elegir el tema, el modo compacto, el contenido y la
distribución, o restablecer posiciones y tamaños por separado. En el
escritorio podés mover una tarjeta con el mouse o **Ctrl + flechas**.
Agregá **Mayús** para moverla de a un píxel.

Con una tarjeta activa, **Tab** y **Mayús + Tab** cambian el foco. **Enter** abre la acción principal y **Esc** cierra el panel. En Nota y Agenda podés editar el contenido directamente. En Música usá Espacio para pausar y las flechas para cambiar de tema. Espacio también pausa el GIF y el cronómetro. En la calculadora usá los números y los operadores, Enter para calcular y Supr para borrar. En los juegos usá las flechas, **F** para alternar banderas en Buscaminas y **R** para reiniciar.

- **Suscripciones** muestra los próximos cobros del mes y suma por separado ARS y USD, incluido hoy. Abrí la tarjeta o **Calendario**, elegí un día y pulsá **+ Agregar**. Pulsá un servicio para editarlo o eliminarlo. Si el mes es corto, se toma su último día. Los avisos se muestran el día anterior y el del cobro mientras funciona el escritorio, aunque ocultes la tarjeta. Los datos se guardan localmente en `suscripciones.json`.
- **Reloj mundial** muestra dos ciudades, con fecha y esfera de día o de noche. Pulsá para cambiarlas. El calendario permite recorrer otros meses.
- **Contactos** guarda hasta doce fichas en la configuración local. Elegí una, completala y guardá para mostrarla en el escritorio.
- **Mosaico** usa la foto elegida en Ajustes. Mové una pieza vecina al hueco para ordenar la imagen. **Buscaminas** tiene cinco minas. Alterná entre abrir y marcar con el control inferior izquierdo. El primer movimiento es seguro.
- **Traductor** consulta Google al confirmar. Pulsá el resultado para leerlo completo o copiarlo. Evitá enviar datos confidenciales.
- **Bolsa** muestra el último precio informado por Yahoo Finance y los cierres disponibles del último mes. **Seguimiento de vuelos** busca por indicativo en adsb.lol y reconoce algunos códigos comerciales, como AR. Si no hay señal, usá **Horarios** con el número de vuelo en Flightradar24. Volvé a consultar para actualizar los datos.
- **Google** abre un selector al pulsar su logo para cambiar entre Google, Bing, DuckDuckGo, Brave, Ecosia y Startpage, con sus logos oficiales. **Web, Google y Diccionarios** usan WebKit en la tarjeta. La sesión es temporal y admite páginas HTTPS. Algunos sitios pueden limitar la vista. Usá **Listo** o Escape para volver. Se recuerda el último símbolo, vuelo y dirección sin parámetros. Los logos de los buscadores son marcas de sus respectivos titulares.
- **GIF en bucle** reproduce archivos locales de hasta 12 MB y 2048 × 2048 y ocupa toda la tarjeta. Pulsala para cambiar el archivo; en el menú contextual elegí 1 × 1, 2 × 2 o 4 × 4.
- **Calendario, reloj analógico, hora con foto, foto y recursos** muestran
  datos locales. Recursos incluye la batería cuando el equipo la informa.
- **Nota y agenda** se editan en **Ajustes**. La agenda admite
  tres líneas manuales, sin alarmas.
- **Buscar aplicaciones** muestra un campo redondeado con lupa y atajo; pulsalo para abrir la búsqueda del sistema.
- **Música** abre el reproductor al pulsar la parte superior. Abajo
  podés pausar, reanudar o cambiar de tema.
- **Buscar aplicaciones, calculadora, conversor y cronómetro** se activan
  con un clic. El conversor admite distancia, temperatura y peso.
- **Clima** está desactivado de inicio. Al habilitarlo, FuyiOS consulta
  la temperatura, el estado del tiempo y cinco máximas diarias de una de ocho ciudades argentinas
  cada 30 minutos en [Open-Meteo](https://open-meteo.com/).
  Para distribución comercial, revisá las [condiciones del servicio](https://open-meteo.com/en/terms).

Los ajustes se guardan en la sesión Live.

## Apps Lib y atajos

Abrí **Apps Lib** desde la bolsa azul de Harbour. Podés explorar aplicaciones
por categoría o buscar una tarea como «música». El catálogo funciona sin conexión.

En **Internet → Correo** podés instalar Thunderbird, Geary, Evolution y Claws Mail mediante APT, o Betterbird, Mailspring, Tuta Mail, Proton Mail y Fastmail desde Flathub. Las apps de servicios específicos requieren una cuenta compatible. Consultá sus fichas para ver las condiciones.

En **Predeterminadas**, elegí el navegador principal y las aplicaciones para texto, imágenes, correo, documentos, música y video. Pulsá **Elegir** en cada fila para confirmar. Los accesos de Internet y Editor del dock usan estas preferencias durante la sesión Live. Con **Ver opciones** podés buscar alternativas en la tienda. **Alt + ←** te devuelve a la fila que estabas configurando.

En **Instaladas** figuran las apps del catálogo presentes en tu equipo, según el registro de paquetes de Debian, Flatpak y las recetas de FuyiOS. Pulsá **Abrir** para usarlas o la flecha circular para actualizar la lista. Si una fuente no responde, podés seguir usando las apps comprobadas. Si una búsqueda queda vacía en una sección, **Buscar en todas las apps** permite revisar las coincidencias de otras categorías.

En **Actualizaciones**, pulsá **Buscar actualizaciones** para consultar los paquetes pendientes del sistema. **Actualizar todo** requiere confirmación. En la demo de escritorio las preferencias son temporales y la consulta de APT solo lee la caché local.

![Apps Lib con destacados y accesos a categorías](estado/apps-lib.png)

En **Descubrir**, elegí una portada para ver la aplicación o una tarjeta de **Categorías** para explorar sus apps. Los puntos de abajo permiten cambiar de portada. Cada tarjeta muestra cuántas opciones hay. **Ver todas** abre el índice completo, también disponible desde la barra lateral. Usá la flecha de regreso o **Alt + Izquierda** para volver al lugar donde estabas.

![Índice de categorías en Apps Lib](estado/apps-lib-categorias.png)

Las colecciones permiten abrir o instalar apps desde la misma fila. **Todas las apps** muestra el catálogo completo. La barra lateral reúne las categorías en Internet, Creatividad, Productividad, Entretenimiento y Programación.

Pulsá el nombre o el ícono de cualquier aplicación para abrir su ficha. El origen aparece junto a la acción de instalación. Ampliá una captura y usá **←** y **→** para recorrer las demás. **Esc** cierra la vista previa. Desde la ficha, **Esc** o **Alt + Izquierda** te devuelve al resultado. Las reseñas se guardan en la configuración de FuyiOS del usuario y no se publican. En la sesión Live se pierden al apagar.

![Ficha de Geary en Apps Lib](estado/apps-lib-ficha.png)

En **Producción musical** encontrás LMMS y enlaces a MusicGen y ACE-Step. En **Programación** podés explorar ediciones de Visual Studio Code y los IDE de JetBrains. La ficha distingue los proyectos externos de las opciones instalables. Algunos paquetes de Flathub son comunitarios y pueden requerir una cuenta o licencia. Los juegos y los modelos de IA pueden necesitar una GPU real o más memoria y almacenamiento que los disponibles en la sesión Live.

En **Creatividad**, la colección **ArtCraft** reúne 16 aplicaciones nativas en desarrollo, como PhotoCraft, VectorCraft, FilmCraft y WordCraft. Se instalan como Flatpak desde el repositorio OCI oficial de ArtCraft y la ficha identifica ese origen. En **Juegos** sumamos Sober, Vinegar y Lutris; en **Utilidades**, Bottles; y en **Edición de video**, OBS Studio.

También sumamos apps comerciales y comunitarias desde Flathub: Zoom, Signal, Element, Mattermost, Zulip y Jitsi Meet en **Mensajería**; ONLYOFFICE, WPS Office, calibre, Zotero, Okular, Xournal++ y Foliate en **Documentos**; Obsidian, Joplin, Logseq y Standard Notes en **Editores de texto**; y Todoist, TickTick, Bitwarden, 1Password, AnyDesk, RustDesk, Dropbox, Nextcloud, LocalSend, Flameshot, JDownloader, qBittorrent, Flatseal, Warehouse y Mission Center en **Utilidades**. En **Creatividad** agregamos Pinta, darktable, RawTherapee y HandBrake; en **Producción musical**, MuseScore, Ardour, Tenacity y Hydrogen; en **Reproductores**, Strawberry, Audacious, mpv, Kodi, Stremio, Plex, Jellyfin Desktop y FreeTube; en **Desarrollo**, Postman, Insomnia, DBeaver Community, Beekeeper Studio, GitKraken, Zed, Arduino IDE, Termius y Bruno; y en **Juegos**, Heroic Games Launcher, RetroArch, Prism Launcher, Dolphin Emulator y PPSSPP. Todas se instalan desde la tienda sin usar la terminal y requieren conexión a internet; las cuentas o licencias se indican en cada ficha.

En **Terminal**, btop++, Fastfetch, CMatrix, cbonsai y tty-clock se descargan desde GitHub, se compilan y se instalan para el usuario sin abrir una terminal. En **Juegos**, nInvaders también se compila desde su código fuente. Requieren conexión a internet y espacio temporal en la sesión Live. La tienda muestra el origen del código y el avance de la compilación.

PowerShell y Visual Studio Code Insiders usan APT con fuentes temporales separadas y las [claves públicas de Microsoft](https://learn.microsoft.com/linux/packages) en `/usr/local/share/fuyi`. Para PowerShell se usa `microsoft-2025.asc` de la fuente de Microsoft para la serie 13. Para Insiders se usa `microsoft.asc` del repositorio de VS Code. Cada fuente se limita a la operación solicitada con `signed-by`.

### Agregar una aplicación

Editá [catalogo.json](../config/includes.chroot/usr/local/share/fuyi/catalogo.json). El campo `categoria` alimenta la barra lateral, el índice y los contadores. Las categorías nuevas aparecen en **Otras categorías** hasta que las ubiques en un grupo.
Las secciones **Navegadores**, **Web en terminal**, **Web alternativa** y **Apps web** separan las herramientas por uso. **Instalar** usa APT o Flathub. **Ver proyecto** abre un enlace externo sin instalar software.

Para aplicaciones de APT, cada clave es el nombre del paquete. Para proyectos externos, usá un identificador único y el campo `web` con la URL HTTPS en lugar de `comando`. Por ejemplo, para sumar un editor de imágenes, copiá la entrada «pinta» al objeto principal y separala de la anterior con una coma.

```json
{
  "pinta": {
    "nombre": "Pinta",
    "categoria": "Editores de fotos",
    "descripcion": "Dibujá y retocá imágenes.",
    "detalle": "Trabajá con capas y usá el historial para deshacer los últimos cambios.",
    "comando": "pinta",
    "color": "307566",
    "flathub": "com.github.PintaProject.Pinta",
    "orden": 9,
    "recomendada": true
  }
}
```

Para usar Flathub como instalador, especificá `web` y `flathub` sin `comando`. Verificá que haya una versión estable para x86_64. Con `comando`, APT sigue siendo el instalador y el ID de Flathub se utiliza para los recursos de la ficha.

Para un Flatpak publicado en un repositorio OCI propio, agregá `web`, `flatpak` y `flatpakref` (URL HTTPS terminada en `.flatpakref`) sin `comando`, `apt` ni `flathub`. Apps Lib instala con `flatpak install --user --noninteractive -y <flatpakref>` y muestra el origen del dominio; por ejemplo, `getartcraft.com` aparece como ArtCraft. El campo `desarrollador` se muestra como autor cuando la ficha no tiene `autor`.

Para una app que se compila desde código fuente, agregá `receta` y usá `comando` con `fuyi-receta abrir <clave>`, sin `web` ni campos de Flatpak. La receta fija `repo` HTTPS, `commit` SHA-1 de 40 caracteres, `paquetes` de compilación permitidos, `pasos` argv ejecutados sin shell, `ejecutable` relativo al prefijo, `terminal` y `argumentos` opcionales. Los pasos admiten `make` y `cmake` con los marcadores `{fuente}`, `{compilacion}`, `{prefijo}` y `{jobs}`. Al instalar, la tienda pide confirmación, instala las herramientas declaradas con permisos de administrador y compila como usuario en `~/.local/share/fuyi/recetas/<clave>`. El código se descarga en la versión fijada y se verifica antes de compilar. Hay ejemplos en las entradas `btop`, `fastfetch`, `cmatrix`, `cbonsai`, `ninvaders` y `tty-clock`.

Ejecutá `make fichas` para actualizar automáticamente las capturas desde [Flathub](https://flathub.org/) y [la galería de capturas de paquetes](https://screenshots.debian.net/) y los recuentos de estrellas desde [GNOME ODRS](https://odrs.gnome.org/). Los archivos de `fichas/` incluyen la procedencia de las imágenes y el ID de cada valoración. Las capturas son ilustrativas y pueden corresponder a otras versiones. El catálogo se compila sin conexión con la última copia disponible.

Los últimos tres campos son opcionales.

- Para aplicar el marco automáticamente, guardá el logo sin marco en `iconos/tienda/pinta.png`. El nombre del archivo coincide con la clave del catálogo.
- Si completás `flathub`, ejecutá `make logos` para descargar o renovar los logos disponibles. Este paso necesita internet y no instala aplicaciones.
- Los diseños terminados de FuyiOS y el campo `icono` (archivo PNG o SVG en `iconos/`) tienen prioridad. Sin diseño terminado, la compilación centra el logo o el indicador «no icon» sobre `iconos/Icon-base2.png`.
El orden positivo y único incluye la app en el carrusel. La primera captura de la ficha se usa como portada. Si no hay captura, se usa el color hexadecimal.
Las recomendaciones siguen el orden del archivo. Las categorías se crean automáticamente.

Probá los cambios con `make tienda`. Al preparar la ISO se generan miniaturas, el catálogo TSV, las recetas validadas y las listas de paquetes autorizados. `paquetes.txt` reúne las apps de APT y `compilacion.txt` las herramientas que una receta puede instalar al compilar. Los proyectos externos y las recetas quedan fuera de `paquetes.txt`. Revisá los paquetes y comandos antes de distribuir la ISO.

Al elegir Instalar se pide confirmación. La tienda descarga el paquete y sus dependencias
desde los repositorios del sistema o Flathub. El primer uso de Flathub instala Flatpak mediante APT si hace falta y registra el repositorio para el usuario. En la sesión Live estos cambios son temporales.
Los programas grandes pueden superar el espacio disponible. Probá primero con Calculadora.

| Atajo | Acción |
| --- | --- |
| Super + Espacio | Buscar aplicaciones |
| Super + T | Abrir la terminal |
| Super + E | Abrir Archivos |

Super suele ser la tecla con el logotipo de Windows. Algunos atajos pueden quedar
capturados por el escritorio anfitrión.

El formato regional argentino se prepara al crear la ISO. El menú de arranque
ahora espera dos segundos. QEMU usa la CPU del equipo con KVM cuando hay permisos
y recurre a emulación por software cuando no los hay.

### Fuyiscript experimental

**Fuyiscript** es una herramienta del equipo anfitrión para sumar apps al catálogo
y descargar sus recursos. No se instala en la ISO: los archivos `.fyscript` se
validan en el repositorio antes de compilar. Hay [ejemplos listos](../ejemplos/fuyiscript/)
para una app de APT y una plantilla de Flatpak OCI propio.

Cada archivo describe una app con bloques en mayúsculas. Los obligatorios son
`[APP_NAME]`, `[APP_BIO]`, `[APP_CATEGORY]`, `[APP_COLOR]` y `[INSTALL]`;
la clave sale de `[APP_ID]` o del nombre del archivo. Podés sumar `[APP_DETAIL]`,
`[APP_DEV_NAME]`, `[APP_ORDER]`, `[APP_RECOMMENDED]`, `[SYSTEM_REQ]` y
`[APP_REQUIEREMENTS]`. Se aceptan los alias `APP_DESCRIPTION`, `APP_DEVELOPER`,
`APP_REQUIREMENTS`, `SYSTEM_REQUIREMENTS` y `APP_CAPTURES`.

- `[INSTALL]` admite `apt`, `comando`, `web`, `flathub`, `flatpak` y
  `flatpakref` (o `paquete`, `command` y `sitio`). Usá `apt`/`comando` para
  APT, `web` (+ `flathub` opcional) para un enlace externo, o `web` +
  `flatpak` + `flatpakref` para un repositorio OCI propio.
- `[APP_ICON]` recibe un archivo local, una URL HTTPS o un recurso
  `github:owner/repo@rama/ruta` (o `github:owner/repo/ruta`). Se guarda como
  PNG con transparencia de hasta 256 px.
- `[APP_PHOTOS]` recibe hasta ocho capturas locales, HTTPS o recursos
  `github:`. Se guardan en `fichas/<clave>-N.img` y la ficha conserva su
  procedencia para la vista previa.
- `[COMMANDS]` automatiza descargas por app en `fuentes/<clave>/`:
  `descargar URL -> destino` baja un archivo HTTPS (también acepta un recurso
  `github:owner/repo@rama/ruta`), `clonar URL#rama -> destino` clona un
  repositorio Git HTTPS y `proyecto owner/repo@rama -> destino` clona GitHub o
  usa su archivo comprimido si Git no está disponible. También se aceptan los
  alias `download`, `git` y `github`. Si el origen es un repositorio,
  `github:owner/repo@rama -> destino` equivale a `proyecto`.
- El destino de un comando se indica con `-> ruta/relativa`; si ya existe se
  conserva, salvo `--forzar`. Solo se aceptan orígenes HTTPS y los archivos
  locales se resuelven desde la carpeta del script. Los destinos de una misma
  app no pueden repetirse ni superponerse.

```sh
/usr/bin/python3 live/fuyiscript.py validar ejemplos/fuyiscript/pinta.fyscript
/usr/bin/python3 live/fuyiscript.py compilar ejemplos/fuyiscript/pinta.fyscript
/usr/bin/python3 live/fuyiscript.py descargar mi-app.fyscript --sin-red
```

`compilar` actualiza `catalogo.json`; `descargar` procesa recursos y comandos
sin tocar el catálogo. `validar` no escribe ni usa la red. Antes de modificar
archivos se validan todos los scripts, se rechazan claves y órdenes repetidos
y se preparan las descargas y clones en una carpeta temporal; si algo falla se
revierte lo escrito. Usá `--sin-red` para permitir solo recursos locales,
`--forzar` para reemplazar destinos de comandos y `--catalogo`, `--iconos`,
`--fichas` o `--fuentes` para cambiar las carpetas. `make fuyiscript ARGS="…"`
es un atajo. El equipo anfitrión necesita Pillow, GdkPixbuf para SVG y curl;
Git es opcional. Las descargas limitan el tamaño y tiempo, y los archivos de
GitHub se extraen sin enlaces ni rutas fuera de destino.

## Centro de control y Novedades

Abrí **Centro de control** desde el icono de los deslizadores en Harbour.
Desde ahí podés silenciar el sonido, activar No molestar, revisar el uso de
memoria y espacio y abrir las herramientas de configuración. La campana del
panel superior muestra avisos recientes. El registro de notificaciones está
activado en la sesión Live y se puede desactivar desde **Avisos**.

**Novedades de FuyiOS** aparece en el menú de aplicaciones y en el Centro de
control. Elegí una versión o buscá una función, por ejemplo «ventanas».
El historial está incluido en la ISO y funciona sin internet.

## Probar la ISO

En un equipo con APT, instalá las herramientas de construcción y virtualización.

```sh
sudo apt install \
  bubblewrap eatmydata gettext util-linux build-essential pkg-config make curl 7zip poppler-utils \
  libgtk-3-dev libwnck-3-0 libxtst-dev libxi-dev libsqlite3-dev libthunarx-3-dev libwebkit2gtk-4.1-dev libwebp-dev libsoup-3.0-dev libjson-c-dev librsvg2-common \
  libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev \
  python3-pil python3-gi python3-gi-cairo gir1.2-gtk-3.0 \
  qemu-system-x86 qemu-system-gui ovmf kmod initramfs-tools-core \
  squashfs-tools cpio xorriso xvfb xauth
```

Desde la raíz del proyecto, ejecutá los siguientes comandos sin `sudo`.

```sh
make iso
make verificar
make probar
```

`make probar` usa la resolución del monitor si está disponible. Si la ventana no entra completa, elegí una resolución más chica. Por ejemplo, usá `make probar ANCHO=1280 ALTO=720`.

Con `make rapido`, QEMU carga el núcleo y el initramfs desde la ISO y usa los parámetros de su entrada normal. Esta opción omite la prueba del cargador.

Usá `make uefi` para arrancar con el firmware OVMF en lugar de BIOS.
`make verificar` comprueba la suma de la versión actual y muestra sus entradas de arranque.

En Harbour, abrí **Personalizar FuyiOS** desde el ícono de paisaje.
Seleccioná una opción y pulsá Aplicar. Podés volver a abrir el menú para cambiar otro ajuste.

| Ajuste | Opciones |
| --- | --- |
| Reloj | Mostrar u ocultar la fecha y la hora sobre el fondo |
| Fondo | Galería con ocho fotografías argentinas y las ilustraciones Anochecer, Aurora y Glaciar |
| Apariencia | Clara u oscura para aplicaciones que usan el tema GTK |
| Harbour | Automático al iniciar, compacto (42 px), normal (56 px) o grande (68 px) |
| Efectos | Suaves o reducidos. Reducidos desactiva el compositor y las animaciones GTK. |

### Ventanas y menús · 0.9.56

Arrastrá desde el espacio libre junto al título. Hacé doble clic para maximizar
o volver al tamaño anterior. Ajustá el tamaño desde los bordes o las esquinas.
La barra y Harbour tienen espacio reservado. En las ventanas propias se guarda
la posición, el tamaño anterior y si la dejaste maximizada durante la sesión Live.
Con **Ctrl + W** cerrás la ventana. Si hay una operación en curso, la app te avisa.

Mantené pulsada **Super** y usá **←**, **→**, **↑** o **↓** para ubicar la ventana en la mitad que
elijas. Repetí la combinación para recuperarla. Con las flechas del teclado
numérico y **Super** podés pasarla a otro monitor. **Alt + F10** maximiza o
restaura y **Alt + F9** minimiza. Desde **Super + B → Ventanas** podés
mostrar el escritorio y recuperar todas las ventanas juntas.

Los diálogos se abren sobre la ventana que los llamó. Para omitir las
transiciones elegí **Accesos rápidos → Reducir efectos**.

En Archivos, la vista previa empieza plegada en pantallas angostas.
Podés desplegarla con el botón del ojo.

Apps Lib usa una superficie sólida. Las demás ventanas propias conservan el vidrio de Terminal con un tinte claro u oscuro según el tema. En Novedades y Apps Lib la navegación lateral
queda opaca y conserva la selección al desplazar el contenido. Las apps
GTK 3 compatibles como Thunar y Mousepad comparten la decoración. Los
documentos conservan sus colores. Firefox mantiene su propia interfaz.

En **Accesos rápidos**, el cambio de tema ajusta también los marcos de
las aplicaciones externas. Los menús contextuales de GTK 3 usan el mismo resaltado y separadores.
Hacé clic derecho sobre un widget para cambiar el fondo, abrir los ajustes
del escritorio o quitar la tarjeta.

**Terminal** está en Harbour y en **Archivo → Abrir Terminal**. También se
abre con **Super + T**. La cabecera, las pestañas y la consola comparten
un fondo oscuro con el paisaje difuminado en ambos temas. El efecto usa una
miniatura del fondo y transparencia suave. Sin composición se usa un fondo
opaco. La cápsula de la derecha permite minimizar,
maximizar o restaurar y cerrar. Para consultar el historial usá la rueda
o **Mayús + Re Pág** y **Mayús + Av Pág**. El menú contextual permite
abrir las preferencias y mostrar la barra de menús.

El lanzador de Terminal carga una decoración GTK 3 exclusiva para ventanas
normales de Terminal. La consola conserva sus atajos y el aviso de
pegado inseguro. Para iniciar el emulador con el marco del sistema en un
proceso independiente, usá `/usr/bin/xfce4-terminal --disable-server`.

[Guía de interacción de FuyiOS](interfaz.md)

Las apps propias, Archivos y Terminal comparten los controles de la derecha.
El gestor de ventanas mantiene el mismo orden al minimizar, maximizar o restaurar y cerrar.
Las aplicaciones externas que dibujan su propio marco pueden verse distintas.

El bloc amarillo abre Notas.
Los archivos del escritorio siguen disponibles en Thunar aunque se oculten sus iconos.

QEMU arranca la ISO con 4 GB de RAM y sin discos del equipo. Si la imagen de
esta versión ya existe en dist/, la reutiliza. También podés montarla como
DVD en una VM amd64 vacía. El modo gráfico seguro desactiva el ajuste de
resolución del kernel. Sin aceleración KVM el arranque puede tardar varios minutos.

**Usá la sesión Live sin instalar.** Los cambios se pierden al apagar.
El [instalador experimental](#instalador-experimental) requiere una máquina virtual con un disco vacío separado. El comando de prueba no le conecta ningún disco.

## Reconstruir después de editar

Cerrá la máquina virtual y ejecutá `make iso`. El resultado está en
`dist/FuyiOS-<versión>-amd64.iso`. Para comprobar el archivo:

```sh
(cd dist && sha256sum -c FuyiOS-*.iso.sha256)
```

La primera ejecución descarga la imagen base y el paquete de fuentes Inter. Comprueba ambas sumas SHA-256
antes de crear la imagen. Reservá al menos 25 GB libres para el primer armado. La carpeta .vm/live
guarda la base y los directorios de trabajo. El script live/preparar.py
genera los fondos y la configuración del escritorio. live/iso.sh agrega la capa
SquashFS, modifica los menús de BIOS y UEFI y conserva el arranque híbrido.
La construcción de la base mínima se ejecuta como usuario normal en Linux
amd64. Requiere soporte de espacios de nombres de usuario sin privilegios,
Bubblewrap y libeatmydata. La receta fija el kernel firmado y su
metapaquete en `live/minimo/kernel.sha256`. Se descargan y verifican antes de
instalarlos solo en la copia aislada. El arranque usa ese mismo kernel y el
initramfs generado para sus módulos. En la primera compilación, live/minimo.sh extrae
la imagen y APT retira paquetes dentro de un entorno aislado de la red y de
los archivos del anfitrión. Las listas en live/minimo/conservar y
live/minimo/retirar definen la selección. El resultado se guarda en caché
por suma de la ISO y de la receta. Si cambia la receta se vuelve a generar.
El manifiesto final se encuentra en /live/filesystem.packages de la ISO.
Ejecutá `make verificar` para comprobar la imagen y sus programas esenciales.
La lista de config/package-lists se aplica solo a la ruta alternativa de
live-build de configurar.sh. No se incluye la ISO en Git.

## Aplicaciones nativas · 0.9.10

El escritorio Live ejecuta el panel y el reloj en C. Creator, Apps Lib, Fondos,
Novedades, Centro de control, Actualizaciones, Música y Widgets comparten un binario
C++17 con GTK 3. Vista rápida, el conversor y el compresor comparten el mismo ejecutable nativo. Cada acceso conserva su nombre de comando. El asistente de
actualizaciones se compila aparte y se ejecuta mediante Polkit. Los grupos y
las preferencias de widgets siguen usando JSON en la carpeta de configuración.

Las herramientas de construcción y las pruebas históricas de
`tools/reference` usan Python fuera de la capa instalada. La imagen base
conserva sus propias dependencias. El prototipo de escritorio
se usa para generar los fondos ilustrados durante la construcción.

## Desarrollo

- `make nativo` compila las aplicaciones en `.vm/live/native`.
- `xvfb-run -a env FUYI_REQUIRE_GUI=1 make test` incluye las pruebas de inicio de los binarios con preferencias aisladas.

- `make novedades` abre el historial local sin arrancar la máquina virtual.
- `make test` valida scripts, configuración y aplicaciones locales.
- `make escritorio` abre el prototipo GTK de diseño. La sesión Live utiliza su propio reloj nativo.
- `make tienda` permite probar el catálogo en el equipo anfitrión con las instalaciones deshabilitadas.
- `make fuyiscript ARGS="validar ejemplos/fuyiscript/pinta.fyscript"` usa Fuyiscript sin instalarlo en la ISO.
- `make demo` inicia Creator en modo de prueba.
- `make compilar-vm` es el proceso experimental anterior de live-build, separado de dist/.

## Git y versiones

Para preparar una contribución, seguí la [guía de colaboración](../CONTRIBUTING.md). Si mantenés la distribución, consultá el [procedimiento de publicación](publicacion.md) para versionar, verificar y etiquetar una entrega. Las [etiquetas](https://github.com/Arcynox/FuyiOS/tags) identifican el código fuente.
