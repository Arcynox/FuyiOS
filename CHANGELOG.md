# Historial de FuyiOS

## 0.9.85 · 2026-12-31

### Primer inicio y galería

- **Bienvenida** Si cerrás la recuperación con descargas pendientes, podés retomarla al volver a entrar. Al aplicar la selección o elegir expresamente ir al escritorio, el aviso deja de aparecer.
- **Pruebas** Simulamos un corte de red y comprobamos con GIO que se conservan las asociaciones anteriores mientras falten aplicaciones y que se aplican las elegidas al completar la instalación.
- **Galería** Seis [capturas de la sesión Live 0.9.84](docs/galeria.md) muestran Archivos, Apps Lib, Creator, Centro de control, Bienvenida e Inicio.

## 0.9.84 · 2026-12-31

### Apps Lib y aplicaciones del sistema

- **Catálogo** Apps Lib usa los íconos instalados y una inicial cuando falta un diseño. La imagen del sistema deja de incluir los logos y las capturas del catálogo externo.
- **Identidad** Las aplicaciones usan identificadores bajo com.arcynox.fuyios. Apps Lib se identifica como com.arcynox.fuyios.appslib. La herramienta fuyi-app reconoce los nombres anteriores.
- **Capturas** Las fichas permiten consultar las capturas publicadas sin incluir una copia de cada imagen en el escritorio.

## 0.9.83 · 2026-12-31

### Un solo tema para el escritorio y Apps Lib

- **Íconos** El escritorio y Apps Lib comparten una carpeta de recursos y generadores. Se retiraron las plantillas antiguas y las copias que se reemplazaban al compilar.
- **Personalización** Se conservan las nueve opciones de color, la inversión de fondo y símbolo, las carpetas y la papelera sin marco y los diseños de aplicaciones externas.
- **Desarrollo** La tarea de íconos valida el inventario y exporta los diseños en dos tamaños sin construir la ISO.

## 0.9.82 · 2026-12-31

### Íconos del sistema y paletas

- **Diseño** Las aplicaciones del sistema estrenan 23 diseños vectoriales con bordes redondeados y relieve suave. Archivos, las carpetas y la papelera conservan su silueta sin marco.
- **Personalización** Oscuro e Invertido intercambian el fondo y el símbolo en los nueve tonos. Los íconos mantienen su forma al cambiar de paleta. Las marcas externas, incluido Firefox, conservan sus diseños.

## 0.9.81 · 2026-12-30

### Inicio de sesión, confirmaciones e íconos

- **Arranque** El menú de GRUB pasa de cinco a dos segundos en la instalación estándar. Se evita recargar el fondo si XFCE ya lo restauró.
- **Apagado** El servicio de controles multimedia Bluetooth tiene cuatro segundos para cerrar antes de que systemd lo termine.
- **Confirmaciones** Cancelar recibe el foco en las acciones destructivas. Los menús de Harbour y la barra incorporan símbolos junto a los comandos.
- **Íconos** Las aplicaciones nativas tienen una base con relieve suave y detalles propios en el estilo Originales.

## 0.9.80 · 2026-12-30

### Archivos, acceso y transiciones

- **Archivos** La vista previa permite copiar la ruta y abrir Vista rápida. Conserva el recuento al ocultarla e indica cuándo un archivo no se puede leer.
- **Acceso** LightDM incorpora el tema oscuro de FuyiOS, selección de cuenta e ingreso manual.
- **Ventanas** La apertura usa un fundido más sutil. Al minimizar, solo se repinta el área recorrida en cada cuadro.

## 0.9.79 · 2026-12-30

### Inicio y herramientas del escritorio

- **Inicio** El botón de nueve puntos abre un menú con perfil, carpetas, categorías y descripciones de aplicaciones. En pantallas angostas se ocultan las etiquetas laterales.
- **Ventanas** Al desconectar un monitor, si el centro queda fuera de pantalla se prioriza el monitor que conserva más superficie de la ventana.
- **Íconos** Las cuentas nuevas usan Originales multicolor. El tema comparte una silueta más cuadrada y un relieve suave en el escritorio y el Centro de control.
- **Vista rápida** Usá Ctrl con la rueda para acercar, Ctrl + 0 para ajustar y Ctrl + 1 para ver al tamaño original. Las fotos grandes se dibujan por región visible. Al llegar al límite de zoom se evitan repintados innecesarios.

## 0.9.78 · 2026-12-30

### Inicio, ventanas y archivos

- **Inicio** La columna lateral reúne las carpetas habituales y las opciones de sesión. Los colores están en Centro de control → Barra y Harbour. Las búsquedas reutilizan las filas de las aplicaciones.
- **Ventanas** Se unifica el espacio para los controles. La animación de minimizar conserva las proporciones y usa una sola transformación por cuadro.
- **Vista rápida** Abrí la carpeta de origen o copiá la ruta con Ctrl + Mayús + C. Las imágenes de hasta ocho megapíxeles reutilizan la superficie de dibujo.
- **Archivos** Al convertir o comprimir, si el nombre está ocupado se propone otro para conservar ambos archivos.

## 0.9.77 · 2026-12-30

### Inicio con favoritas y búsqueda

- **Inicio** En la barra de tareas, el botón de tres trazos o la tecla Super abren la búsqueda, las favoritas y las categorías de las aplicaciones instaladas.
- **Favoritas** La estrella agrega o quita una aplicación. Cada cuenta conserva su selección independiente de los accesos anclados.
- **Color** Océano, Bosque, Ciruela, Arcilla y Grafito combinan el menú con la barra.
- **Ventanas** Se agrupan los eventos de movimiento y tamaño y se evita reescribir geometrías sin cambios.

## 0.9.76 · 2026-12-30

### Una sola barra de tareas

- **Escritorio** La barra de tareas reúne Inicio, Buscar, accesos anclados, ventanas, bandeja y reloj en el borde inferior. Sus accesos se guardan aparte de Harbour.
- **Ventanas** Un clic en una aplicación activa con una sola ventana la minimiza. Otro clic la recupera. Las ventanas nativas reaccionan al cambio del área de trabajo.
- **Rendimiento** La barra evita recalcular los grupos por cada cambio de título del navegador y de la terminal.
- **Hardware** El Centro reconoce más adaptadores de red USB, conexiones compartidas de teléfonos y controles de juegos con controlador activo.

## 0.9.75 · 2026-12-30

### Un escritorio configurable y dos formas de revisar controladores

- **Escritorio** Elegí Harbour abajo o a los costados, o una barra de tareas inferior con nombres. Las aplicaciones abiertas llevan un punto sin brillo. El cursor de FuyiOS incluye flecha, mano y selección de texto.
- **Creator** Los flujos nuevos empiezan en blanco. Al eliminar uno, se identifica por nombre y la selección pasa al flujo vecino.
- **Controladores** Podés configurar automáticamente los paquetes compatibles del equipo con confirmación o revisar el plan a mano.
- **Apps Lib** Se suman 73 aplicaciones de Debian y un acceso a controladores desde juegos.
- **Sesión** Las imágenes se abren con Ristretto en perfiles nuevos. La sesión Live reinicia el temporizador del protector mientras se ejecuta el instalador experimental.

## 0.9.74 · 2026-12-29

### Guardar imágenes y personalizar el escritorio

- **Arrastre** El escritorio reconoce los formatos que ofrece cada aplicación. Acepta PNG, JPEG, GIF y WebP sin consultar el nombre del navegador. Si recibe HTML y una dirección web, la zona azul puede descargar una imagen directa sin usar las cookies del navegador.
- **Íconos** Aplicaciones, Apps Lib, Ajustes, Música y otras herramientas comparten formas de cristal con dos planos de luz. Las carpetas y la papelera conservan su silueta. Los SVG omiten los degradados que no se usan.
- **Ventanas** Si el compositor deja de entregar cuadros al minimizar, el escritorio descarta la animación y libera su captura.
- **Instalación experimental** Calamares propone Buenos Aires sin conexión. Podés cambiar la región antes de instalar.

## 0.9.73 · 2026-12-29

### Imágenes y puntero

- **Escritorio** Al arrastrar desde Firefox aparece una zona para guardar imágenes. Si el nombre ya existe, la copia recibe un número. El límite por imagen es de 24 MiB.
- **Puntero** Las cuentas nuevas usan Adwaita de tamaño 28. Para la VGA estándar de QEMU con el controlador bochs se solicita el cursor por software. Sigue pendiente confirmar el efecto sobre las desapariciones intermitentes.

## 0.9.72 · 2026-12-29

### Primeros pasos y tareas de todos los días

- **Arranque** El menú de inicio en BIOS explica en español cómo iniciar el sistema y muestra la cuenta regresiva en singular o plural.
- **Bienvenida** Al abrir la sesión Live, Enter te lleva al escritorio. El instalador experimental queda separado. Podés revisar cuántas apps agregaste, volver sin perder la selección o quedarte con las incluidas para seguir sin conexión.
- **Ayuda** Abrí Primeros pasos desde Bienvenida, el menú Ayuda o el buscador. La guía funciona sin internet y te lleva a las herramientas para guardar archivos, configurar el sonido y elegir tus apps.
- **Centro de control** Los ajustes se agrupan por tarea. Al buscar, las flechas eligen un resultado y Enter lo abre. Volver conserva el foco y la búsqueda. En Acerca de FuyiOS podés copiar los datos del sistema.
- **Apps Lib** Instaladas reúne las apps del catálogo que ya tenés. La búsqueda prioriza los nombres y permite ampliar la consulta a todas las categorías. Las fichas muestran el origen junto al botón de instalación. Con las flechas podés recorrer las capturas ampliadas.
- **Harbour y barra superior** Con clic derecho o Ctrl + clic podés usar las acciones que ofrece cada app. Super + B da acceso a Ventanas y Carpetas y muestra el acabado actual de la barra.
- **Aplicaciones** El panel táctil distingue los gestos por el momento en que los hacés, incluso si los íconos tardan en aparecer.

## 0.9.71 · 2026-12-29

### Selección y búsqueda mientras escribís

- **Apps Lib** El fondo azul, el texto y el ícono blancos aparecen juntos al cambiar de sección, incluso si el tema anima los botones. Al volver de una ficha podés reconocer la selección de inmediato.
- **Buscar y Centro de control** Al escribir «bajar el volu» ya aparece Sonido. Si la frase todavía puede llevar a dos ajustes distintos, el buscador espera más letras antes de elegir uno.

## 0.9.70 · 2026-12-29

### Buscar, Aplicaciones y Harbour

- **Inicio** Corregimos la alineación del archivo que carga el tema de Plymouth. La verificación de la ISO comprueba la cabecera y la selección del tema de FuyiOS.
- **Buscar** Con Super + Espacio podés escribir «bajar el volumen» o «cambiar el fondo de pantalla». El Centro de control reconoce las mismas frases. También podés abrir la Papelera y carpetas personales desde Buscar.
- **Apps Lib** Si buscás «instalar Chrome», podés revisar la ficha y su origen antes de decidir. Volver conserva la búsqueda y el foco.
- **Aplicaciones** Pasá de página desde los puntos, el teclado o el panel táctil. La grilla conserva el espacio de los íconos al filtrar. Tanto Buscar como Aplicaciones reutilizan sus controles al escribir.
- **Harbour** Los íconos conservan la velocidad al cambiar de dirección y responden a la presión del botón. Al reducir los efectos, la animación en curso se detiene.

## 0.9.69 · 2026-12-29

### Instalación experimental y primer inicio

- **Bienvenida** Podés probar el escritorio o preparar una instalación. Elegí el navegador y las apps de música, video, texto y PDF. Revisá las fuentes y los programas opcionales antes de continuar.
- **Instalador** Calamares permite elegir idioma, región, teclado, disco y cuenta. Conservamos los paquetes de arranque del medio. La instalación completa todavía requiere validación en una máquina virtual.
- **Primer inicio** La cuenta recibe sus preferencias y puede retomar descargas pendientes. Apps Lib y Actualizaciones distinguen el sistema instalado de la sesión temporal.
- **Ventanas** Los avisos breves ya no agrandan la ventana al cerrar durante una operación. Al recuperar una pantalla se recolocan las ventanas casi inaccesibles. Los arrastres interrumpidos se cancelan y la animación de minimizar termina si restaurás enseguida.

## 0.9.68 · 2026-12-28

### Apariencia

- **Tema de ventanas** La opción para combinar el estilo de las apps con el de las ventanas vuelve a mostrar el enlace en español sin etiquetas de formato.

## 0.9.67 · 2026-12-28

### Resultados del buscador

- **Nombres completos** Podés buscar un ajuste por su nombre visible, incluso si pegás el texto con el separador de «Ajustes · Pantallas».
- **Orden de los resultados** El buscador prioriza nombres exactos, comienzos de palabras y términos completos antes de coincidencias parciales. Si escribís «tema», Apariencia aparece antes que Monitor del sistema.

## 0.9.66 · 2026-12-28

### Apertura del buscador y sesión gráfica

- **Buscar** La lupa se expande para mostrar el campo y los resultados. Podés escribir desde el primer instante. Con efectos reducidos se abre directamente.
- **Inicio** La sesión X solicita el azul del arranque como fondo transitorio hasta que Xfce muestra el paisaje.
- **Pruebas** Las comprobaciones gráficas de GitHub usan su propio bus de sesión sin iniciar los servicios del escritorio del anfitrión.

## 0.9.65 · 2026-12-28

### Primer inicio y escritorio

- **Bienvenida** El monte y el sol acompañan el arranque gráfico. Un saludo dibujado a mano te invita a entrar al escritorio o a elegir aplicaciones de Debian. Podés volver a abrir Bienvenida desde Buscar.
- **Aplicaciones** Elegí Writer, GIMP, Inkscape, VLC, Audacity o Geany. Una sola confirmación inicia la descarga del grupo y sus dependencias. La sesión Live se borra al apagar.
- **Movimiento** Harbour responde a la presión y resalta la app activa. Las ventanas compatibles se pliegan hacia su ícono al minimizar. Las filas de Aplicaciones aparecen en secuencia y el Centro de control acompaña la ida y la vuelta. Super + B permite reducir los efectos.
- **Búsqueda** Buscar y Aplicaciones se abren en el monitor del puntero. Ctrl + Inicio y Ctrl + Fin recorren los extremos de los resultados. Las búsquedas equivalentes reutilizan la lista.
- **Distribución** El código propio se publica con licencia MIT y crédito a Arcynox. La imagen incluye los avisos y una copia de inicio más liviana del Fitz Roy.

## 0.9.64 · 2026-12-28

### Ventanas y escritorio

- **Ventanas** Podés moverlas sin que se vuelva a dibujar el paisaje durante el arrastre. Los controles son más amplios. Cerrar y minimizar responden al soltar el botón. Las apps de FuyiOS recuerdan si las dejaste maximizadas y conservan el tamaño anterior para restaurarlas.
- **Organización** Usá Super con una flecha para ocupar media pantalla y repetí el atajo para volver. La rueda sobre el escritorio o el título ya no cambia de espacio ni enrolla la ventana.
- **Harbour y menús** Los íconos se ajustan al ancho de pantalla. Desde Super + B → Ventanas podés mostrar el escritorio, recuperar las ventanas y elegir la que querés usar.
- **Apps Lib** Podés buscar mientras se consulta qué tenés instalado. Enter abre la primera ficha y Volver recupera la selección. El catálogo carga los íconos a medida que avanzás y conserva el tamaño de la ventana en pantallas chicas.
- **Centro de control** La flecha abajo lleva al primer resultado. Esc vuelve al ajuste de origen. La pantalla Acerca de FuyiOS muestra los datos de esta sesión.
- **Identidad** Unificamos el nombre de FuyiOS en el arranque, el inicio de sesión, los menús, las actualizaciones y las aplicaciones del sistema.

## 0.9.63 · 2026-12-27

### Íconos del escritorio

- **Harbour** Las carpetas, la libreta, el reloj y las herramientas tienen siluetas propias. El color que elegís se aplica a las tapas, bordes y detalles de cada objeto.
- **Papelera** El cesto de malla muestra papeles cuando hay archivos para recuperar. Si elegiste un ícono propio, se conserva.
- **Apariencia** Los acabados de vidrio, metal y papel se adaptan a los nueve tonos y al paisaje. Las marcas y el logo de FuyiOS mantienen sus colores.

## 0.9.62 · 2026-12-27

### Grabación y agenda de Creator

- **Grabar** Convertí clics, arrastres, rueda y atajos compatibles en pasos editables. Pausá desde la barra flotante y usá F8 para terminar o interrumpir la reproducción.
- **Agenda** Programá flujos por fecha, día de la semana, intervalo o llegada de archivos a una carpeta. Consultá los tiempos de cada paso y exportá el historial local a CSV.
- **Biblioteca** Elegí entre 67 acciones y 18 plantillas. Combiná archivos, ventanas, búsquedas en pantalla, variables, condiciones, repeticiones y JavaScript. Desde Archivos, el clic derecho ofrece los flujos compatibles con toda la selección.

## 0.9.61 · 2026-12-27

### Biblioteca de Creator

- **Flujos** Elegí entre 30 acciones y 13 plantillas. Probá con archivos arrastrados desde Archivos, duplicá pasos y usá Ctrl + Z para deshacer. Podés guardar un flujo como archivo para recuperarlo en otra sesión.
- **Selección** Leé una carpeta, filtrá por nombre o tipo, ordená por fecha o tamaño y limitá el lote. Renombrá las copias con la fecha, el nombre o un número.
- **Multimedia y documentos** Recortá fotos, agregá marcos o una marca de agua, convertí audio, armá un PDF con imágenes y extraé texto de documentos. También podés limpiar listas y quitar líneas repetidas.

## 0.9.60 · 2026-12-27

### Flujos de Creator

- **Creator** Armá un flujo con acciones de imágenes, PDF y archivos. Podés arrastrar, reordenar y plegar los pasos, probarlos de a uno y ver el resultado y la duración de cada operación.
- **Archivos** Guardá el flujo para usarlo con un clic derecho sobre una selección compatible. Las copias conservan los originales y se numeran si ya existe el nombre de destino.

## 0.9.59 · 2026-12-26

### Íconos, búsqueda y escritorio

- **Íconos** Elegí el color en Centro de control → Íconos. El estilo inicial toma el tono del paisaje. Probá nueve colores sobre fondos claros u oscuros, usá el color como fondo o recuperá los originales. Las marcas y tus imágenes se conservan.
- **Spotlight** Super + Espacio abre los accesos rápidos. Buscá apps y ajustes por nombre o palabra clave y recorré todos los resultados con las flechas o con Re Pág y Av Pág.
- **Harbour** La aplicación activa lleva una línea celeste. Las demás aplicaciones abiertas conservan su punto. Los íconos se amplían sobre su propio botón y los nombres se mantienen dentro de la pantalla.
- **Escritorio** Mejoramos el contraste del reloj y la fecha sobre los paisajes. La lupa responde al puntero y recuerda el atajo cuando hay espacio.
- **Centro de control** En ventanas angostas, el buscador pasa debajo del título. Sonido y avisos muestran su estado y evitan repetir una orden mientras se aplica.
- **Aplicaciones** Esc limpia la búsqueda del lanzador y vuelve a la grilla. Presionalo otra vez para cerrar. Los campos y botones tienen un foco más visible.

## 0.9.58 · 2026-12-26

### Identidad de las aplicaciones

- **Marcas** Firefox, Inkscape y las demás aplicaciones con originales de marca recuperan sus logos sobre blanco en Harbour, Aplicaciones y Apps Lib.
- **FuyiOS** El ícono del sistema vuelve al fondo blanco con el sol rojo y el monte celeste y azul. La barra superior conserva su símbolo monocromático.

## 0.9.57 · 2026-12-26

### Íconos de FuyiOS

- **Nuevo tema** El monte y el sol identifican a FuyiOS. Las aplicaciones, Harbour y los 33 ajustes del Centro de control comparten silueta y relieve. Los símbolos de la barra conservan el fondo transparente.
- **Tamaños** En Íconos podés elegir Compactos, Normales o Grandes. Los dibujos pequeños tienen menos detalle. Si personalizaste una aplicación, se conserva tu elección.

### Música

- **Cola local** Abrí varios archivos o una carpeta con sus subcarpetas. Escuchá MP3, el audio de MP4 y otros formatos locales. Cada selección reemplaza la cola.
- **Biblioteca** Explorá por artista, álbum o canción y ordená por nombre o fecha de modificación. Pasá el puntero sobre la portada para ver los controles. La portada integrada o la imagen de la carpeta le da color a la ventana y al widget Música.
- **Widget** Minimizá la app para seguir escuchando desde el escritorio. Desde el widget podés pausar, cambiar de canción o volver a la biblioteca.

## 0.9.56 · 2026-12-26

### Ventanas y Harbour

- **Controles** Las ventanas de FuyiOS, Archivos y Terminal comparten la cápsula de la derecha. Las transiciones de apertura, minimización y cierre respetan la preferencia de efectos reducidos.
- **Movimiento** Arrastrá desde un espacio libre del encabezado. Con doble clic podés maximizar o restaurar. Las apps propias recuerdan su tamaño y posición en la sesión, y ajustan la ventana al monitor disponible.
- **Escritorio** La barra y Harbour conservan su espacio al maximizar. En pantallas angostas, Archivos inicia con la vista previa plegada.
- **Varias ventanas** Si una app tiene varias ventanas, pulsá su ícono en Harbour para elegir una. Desde el menú Ventana también podés recuperar las minimizadas.

## 0.9.55 · 2026-12-26

### Galería de widgets

- **Agregar al escritorio** Los 25 widgets se pueden buscar por nombre, explorar por categoría y agregar con un clic o arrastrando la vista previa. **En el escritorio** reúne los activos. Podés deshacer el último cambio.
- **Moderno y Clásico** El selector de la galería cambia todas las tarjetas al instante. Moderno usa vidrio suave, esferas limpias y tipografía de alto contraste. Clásico recupera el calendario con anillas, la madera, el papel y el metal.
- **Tamaño y posición** La galería permite comparar tres tamaños por widget. El escritorio busca un lugar libre al soltar, respeta el espacio de la barra y de Harbour y admite mover tarjetas con Ctrl y las flechas.

### Barra superior

- **Logo de FuyiOS** El menú muestra el monte y el sol en negro sobre metal y vidrio claro, y en blanco sobre vidrio oscuro. Harbour y Acerca de FuyiOS conservan el ícono a color.

## 0.9.54 · 2026-12-25

### Centro de controladores

- **Linux 6.12.122** La ISO arranca con el kernel firmado y sus módulos actualizados.
- **Verificación automática** Al abrir el Centro se comparan los paquetes instalados y el kernel activo con las versiones publicadas en los repositorios del sistema. Al terminar una instalación se comprueba cada versión y sus dependencias.
- **Detección del equipo** El Centro reconoce adaptadores PCI, USB y SDIO según los módulos de Linux de la ISO y avisa si hay dispositivos sin controlador o versiones sin confirmar.

## 0.9.53 · 2026-12-25

### Centro de controladores

- **Chequeo del equipo** Desde Aplicaciones o Centro de control → Dispositivos, tocá Chequear para detectar tus dispositivos y buscar controladores y firmware compatibles con tu equipo.
- **Instalar todo** Revisá los paquetes y sus versiones antes de instalarlos juntos. Los cambios duran hasta apagar o reiniciar la sesión Live.

## 0.9.52 · 2026-12-25

### Barra superior

- **Indicadores** Se quitó el gráfico de CPU de los tres estilos. Podés consultar el consumo en Ventana → Procesos.

## 0.9.51 · 2026-12-25

### Barra superior

- **Metal y vidrio** La barra arranca en metal plateado. Desde Accesos rápidos (Super + B) o Personalizar podés elegir vidrio blanco o negro y conservar el estilo durante la sesión.
- **Menús e indicadores** La lupa, los widgets y los controles tienen símbolos que se adaptan al fondo. El reloj suma el día y la fecha, y la selección de los menús se destaca en azul.
- **Preferencias** El cambio de acabado conserva los estilos del escritorio y recupera la elección al volver a iniciar el panel.

## 0.9.50 · 2026-12-24

### Barra superior

- **Aplicación sin Python** El cambio de estilo de la barra usa archivos CSS del sistema y mantiene la verificación de la capa nativa.

## 0.9.49 · 2026-12-24

### Barra superior

- **Estilos de barra** La barra superior se puede usar en modo sólido metálico o vidrio claro/oscuro desde Personalizar.
- **Tipografía y controles** Menús y controles con fuente más firme estilo Mac OS X, mejor contraste y estados de selección más claros.

## 0.9.48 · 2026-12-24

### Tienda

- **Apps como las demás** Al instalar una app compilada queda disponible como aplicación normal: aparece en el escritorio y en Aplicaciones, y la tienda muestra Abrir en lugar de volver a instalarla.

## 0.9.47 · 2026-12-24

### Tienda

- **Instalación más clara** Las apps de receta usan el botón Instalar y la ficha aclara que se instalan con sus herramientas de compilación y quedan disponibles como una app normal en la sesión.

## 0.9.46 · 2026-12-24

### Tienda

- **Más apps de terminal** Apps Lib suma CMatrix, cbonsai y nInvaders como recetas compiladas, con ficha, origen del código y apertura en terminal desde la tienda.
- **Estado más claro** Las apps de receta muestran la acción Compilar, confirman la compilación y avisan cuando quedan listas para abrir.

## 0.9.45 · 2026-12-24

### Tienda

- **Apps compiladas** Apps Lib suma btop++, Fastfetch y tty-clock: la tienda descarga el código fuente fijado por commit, instala las herramientas necesarias, compila, registra el acceso para el usuario y abre la app en una terminal cuando corresponde, todo sin escribir comandos.
- **Progreso y errores** La ficha muestra el origen del código fuente y la instalación informa el avance de la descarga, compilación y errores legibles. Las recetas se validan antes de compilar y solo aceptan programas y dependencias permitidos.

## 0.9.44 · 2026-12-24

### Tienda

- **Apps y utilidades** Apps Lib suma 62 aplicaciones desde Flathub, entre ellas Zoom, Signal, Element, ONLYOFFICE, WPS Office, Obsidian, Todoist, Bitwarden, 1Password, AnyDesk, Dropbox, Pinta, HandBrake, MuseScore, Postman, GitKraken, Arduino IDE y Heroic Games Launcher, con sus logos, fichas y capturas.
- **Instalación integrada** Cada nueva entrada indica su origen y se instala o abre desde la tienda sin escribir comandos; las cuentas y licencias necesarias se describen en el detalle.

## 0.9.43 · 2026-12-23

### Íconos

- **Galería** Buscá una aplicación o un acceso de Harbour, compará el ícono actual con una imagen local y aplicá el cambio para tu usuario.
- **Restauración** El filtro Personalizados reúne los cambios. Podés recuperar el original o volver al ícono personalizado anterior.

## 0.9.42 · 2026-12-23

### Centro de control y aplicaciones

- **Ajustes reunidos** Buscá por nombre o función. En X11, 16 paneles se abren dentro del Centro de control con la opción de abrirlos por separado.
- **Aplicaciones** Se agrupan los accesos de configuración y se mantienen los nombres originales en la búsqueda. Archivos incorpora Renombrar archivos en su menú contextual.
- **Acerca de FuyiOS** Consultá la versión, la arquitectura y el núcleo del sistema desde Ayuda.

## 0.9.41 · 2026-12-23

### Fuyi Application Framework

- **Identidad** El registro incluye 18 componentes del sistema, manifiestos JSON y asociaciones por protocolo y tipo MIME. Las aplicaciones de terceros pueden registrarse por usuario.
- **Ciclo de vida** La herramienta nativa `fuyi-app` informa el estado de ejecución, inicia aplicaciones y solicita el cierre de procesos administrados. Los componentes compartidos de la sesión quedan protegidos.

## 0.9.40 · 2026-12-23

### Materiales de los widgets

- **Clásico** El calendario combina cuero cosido y papel de algodón. La nota se apoya en corcho, los indicadores llevan esferas de mármol y el reproductor combina nogal y rejilla metálica.
- **Moderno** Los reflejos nacarados, el vidrio y la pizarra acompañan los datos. Las fotos y las animaciones conservan su contenido sin texturas encima.

## 0.9.39 · 2026-12-23

### Widgets del escritorio

- **Dos perfiles** Las 25 tarjetas comparten el acabado moderno o clásico. El clásico combina papel, metal y nogal. Podés revisar los cambios en la biblioteca antes de guardarlos.
- **Acciones directas** Editá notas y agenda desde el escritorio, invertí las unidades del conversor y pausá el GIF con Espacio. Los relojes actualizan el segundero y Música muestra el progreso.
- **Teclado y distribución** Tab recorre las tarjetas con foco visible. Las colecciones grandes aprovechan más columnas y conservan las posiciones que elegiste.

## 0.9.38 · 2026-12-23

### Calendario y suscripciones

- **Calendario** Muestra hojas con anillas, fines de semana en rojo y puntos azules en los días de renovación.
- **Suscripciones** El nuevo widget suma los cobros que quedan este mes por moneda. Desde ambas tarjetas podés administrar servicios mensuales y recibir avisos el día anterior y el mismo día.

## 0.9.37 · 2026-12-21

### Prueba en máquina virtual

- **Ventana que entra en pantalla** `make probar` descuenta 96 px del alto detectado para dejar lugar a la barra de la ventana de QEMU y que el dock no quede fuera de pantalla. Podés forzar otro tamaño con `ANCHO` y `ALTO`.

## 0.9.36 · 2026-12-21

### Widgets y escritorio

- **Perfiles de diseño** Los widgets suman dos perfiles en Ajustes: **Moderno · Liquid Glass** (vidrio luminoso) y **Clásico · Mountain Lion** (superficie metálica más opaca, inspirada en OS X).
- **App Widgets** Se agrega el lanzador de Widgets en Aplicaciones para abrir el editor del escritorio.

## 0.9.35 · 2026-12-21

### Widgets y escritorio

- **Acceso rápido** La barra superior suma un botón **Widgets** para abrir la biblioteca sin buscar en menús.
- **Editor más compacto** La ventana de edición de widgets usa un tamaño más chico para que entre completa en pantalla.

## 0.9.34 · 2026-12-21

### Widgets y escritorio

- **Modales de FuyiOS** El editor de widgets, la configuración de calendario, reloj mundial y contactos, el conversor, la traducción, la búsqueda web y el selector de motor usan ventanas consistentes con FuyiOS: sin barra de título adicional, controles a la derecha, márgenes generosos y comportamiento claro/oscuro.
- **Selección de archivos** Elegir foto, GIF o audio abre un selector integrado al mismo estilo, con filtros y acceso por teclado.
- **Acceso a widgets** Quitamos la tarjeta «Editar widgets» del escritorio. La biblioteca y los ajustes quedan disponibles desde el menú **Ver** de la barra superior, los accesos rápidos y el menú contextual de cada widget.

### Prueba en máquina virtual

- **Nitidez 1:1** `make probar` detecta la resolución del monitor y abre QEMU sin escalado para evitar una imagen borrosa.


## 0.9.33 · 2026-12-21

### Widgets

- **Diseño renovado** Todas las tarjetas comparten superficies de vidrio con relieve, bisel, sombras suaves y grano fino. Se unifican tipografías, márgenes, iconos vectoriales y acentos en tema claro y oscuro.
- **Reloj, clima y música** El reloj analógico y el mundial ganan esferas más nítidas; Clima muestra un cielo limpio con iconos para sol, nubes, lluvia, nieve, niebla y tormenta; Música presenta portada, progreso y controles rediseñados.
- **Calculadora, notas y agenda** La calculadora adopta teclas oscuras con operadores ámbar; Nota parece papel con renglones y margen; Agenda y Contactos ordenan sus datos con etiquetas y avatares.
- **Juegos y consultas** Mosaico y Buscaminas renuevan fichas y pies; Google, Traductor, Bolsa, Vuelos, Diccionarios, Web y Conversor pulen campos, tarjetas y estados vacíos. **Buscar aplicaciones** ahora muestra su campo con lupa y atajo.
- **GIF y foto** El GIF vacío presenta un icono de reproducción adaptable a 1 × 1, 2 × 2 y 4 × 4, y las fotos a pantalla completa conservan su color sin velos.
- **Clima estable** Cambiar de buscador o de tema ya no reinicia los datos del clima.

## 0.9.32 · 2026-12-21

### Widgets

- **Relieve y textura** Las tarjetas renuevan sus brillos, bisel, sombras y grano para darles más profundidad en tema claro y oscuro.
- **Tamaño por widget** Hacé clic derecho sobre una tarjeta y elegí **Tamaño** para usar Pequeño, Mediano o Grande sin afectar al resto. **Restablecer tamaños** vuelve a la medida original.
- **GIF en bucle** Ocupa toda la tarjeta y ofrece los tamaños 1 × 1, 2 × 2 y 4 × 4. Pulsala para cambiar el archivo.
- **Buscador** Pulsá el logo de Google para elegir entre Google, Bing, DuckDuckGo, Brave, Ecosia y Startpage, con logos oficiales. La consulta usa el motor seleccionado.

## 0.9.31 · 2026-12-21

### Widgets

- **Consultas integradas** Traductor, Bolsa y Vuelos muestran resultados en el escritorio. Google, Web, Diccionarios y los horarios de vuelos se abren en una vista web temporal dentro del widget.
- **GIF en bucle** Elegí un GIF local y reproducilo en el escritorio. Renovamos el diseño de Calculadora, Calendario y Clima, con máximas para cinco días.

## 0.9.30 · 2026-12-21

### Widgets

- **Escritorio** Sumamos reloj mundial con dos ciudades, contactos locales, Mosaico y Buscaminas. Renovamos la calculadora, el calendario, las notas, el conversor, Música y Clima.
- **Consultas web** Diccionarios, Google, Traductor, Web, Bolsa y Seguimiento de vuelos abren la consulta en el navegador al confirmar.

## 0.9.29 · 2026-12-21

### Harbour

- **Menú del dock** Con clic derecho podés fijar una app abierta, quitar su acceso o pedirle que cierre sus ventanas.
- **Orden** Arrastrá los íconos o usá las opciones del menú para moverlos. Harbour conserva los accesos fijos y su orden en la configuración de la sesión.

## 0.9.28 · 2026-12-21

### Harbour y búsqueda

- **Harbour** Un punto identifica las apps abiertas. Al elegir una app, vuelve al frente su ventana. Las apps sin acceso fijo aparecen junto a la Papelera hasta que se cierran.
- **Buscar aplicaciones** Usá la barra debajo del reloj, la lupa o Super + Espacio. Elegí con las flechas, abrí con Enter y cerrá con Esc. La grilla sigue en el primer ícono de Harbour.

## 0.9.27 · 2026-12-21

### Búsqueda y navegación

- **Apps Lib** Combiná nombre, categoría e identificador Flatpak en cualquier orden. El catálogo prepara el índice de búsqueda una sola vez.
- **Aplicaciones** Buscá también por categoría en las apps vinculadas al catálogo. Las flechas pasan de página y los íconos recientes se reutilizan al escribir.

## 0.9.26 · 2026-12-20

### Apps Lib

- **Catálogo** Sumamos 21 aplicaciones: 16 de ArtCraft en la colección homónima bajo Creatividad, Sober, Vinegar y Lutris en Juegos, Bottles en Utilidades y OBS Studio en Edición de video.
- **Flatpak OCI** Las fichas de ArtCraft indican su origen y se instalan desde el repositorio oficial del proyecto; el resto de las apps nuevas usan Flathub.
- **Tema oscuro** El panel lateral, las tarjetas y los botones de Apps Lib siguen los colores del tema, con la selección azul y texto e iconos blancos.

### Fuyiscript experimental

- **Catálogo** Los archivos `.fyscript` describen apps con bloques para datos, instalación, ícono, capturas y requisitos.
- **Recursos** `compilar` y `descargar` automatizan la normalización de íconos y capturas y la descarga desde HTTPS, Git o GitHub.
- **Seguridad** La validación previa, los límites de tamaño y la reversión de escrituras evitan dejar cambios parciales o contenido fuera de destino.

## 0.9.25 · 2026-12-20

### Harbour y Vista rápida

- **Harbour** Al pasar el puntero, el ícono central y sus vecinos se elevan sobre el dock.
- **Vista rápida** En Archivos, seleccioná una imagen o un texto y pulsá Espacio. Cerrá con Esc o Espacio.
- **Imágenes** Podés limitar las dimensiones al convertir y guardar una copia más liviana en WebP o JPEG.
- **Inicio** La barra y Harbour cargan versiones del logo preparadas al compilar. Se conserva el original de alta resolución.

## 0.9.24 · 2026-12-20

### Identidad de FuyiOS

- **Logo** La barra superior y los accesos a Creator en Harbour, Aplicaciones y Archivos usan el nuevo monte con el sol rojo.

## 0.9.23 · 2026-12-20

### Escritorio

- **Harbour** Los íconos se amplían suavemente al pasar el puntero y responden al abrir una app. El Editor tiene una ilustración de reserva.
- **Aplicaciones** La grilla entra y sale con una transición breve y admite nombres de dos líneas. Ambos movimientos respetan los efectos reducidos.

## 0.9.22 · 2026-12-19

### Apps Lib

- **Descubrir** Ahora podés explorar categorías desde seis tarjetas con íconos y cantidades de apps. Elegí **Ver todas** para recorrer el índice completo.
- **Categorías** Reemplazamos el selector de perfiles por un índice que se actualiza con el catálogo. La flecha de regreso, **Esc** y **Alt + Izquierda** permiten volver a la sección anterior.
- **Catálogo** Agregamos 31 opciones, entre ellas LMMS, Steam, Slack, PowerShell, Discord, Telegram, Blender, Spotify, LibreOffice, Shotcut y ediciones de Visual Studio Code y JetBrains. MusicGen, ACE-Step y JetBrains Toolbox se consultan en sus proyectos.
- **Portadas** Los destacados usan las capturas de sus fichas. Cuando falta el logo, el marco muestra «no icon».

### Escritorio

- **Aplicaciones** Abrí la grilla de pantalla completa desde Harbour o con **Super + Espacio**. Buscá, recorré las páginas y usá **Enter** para abrir una app.
- **Fondos** Corregimos la lectura de la galería y sumamos fotografías de Iguazú, Tatón, Junín y Jaaukanigás con licencia CC0.
- **Máquina virtual** QEMU solicita 2560 × 1440 de manera predeterminada. Podés cambiar el tamaño de la pantalla virtual al iniciar.

## 0.9.21 · 2026-12-19

### Apps Lib

- **Correo y calendarios** Sumamos Geary, Evolution, Claws Mail, Betterbird, Mailspring, Fastmail, Tuta Mail y Proton Mail. Las fichas incluyen capturas y valoraciones públicas. Encontrá la colección en Descubrir.

### Escritorio y Archivos

- **Comprimir…** Creá archivos ZIP, 7z, TAR.GZ o GZ con el clic derecho. ZIP y 7z admiten contraseña. RAR se descarga desde el repositorio de paquetes con tu confirmación y también admite contraseña.
- **Convertir imagen…** Guardá una copia en PNG, JPEG, WebP, TIFF o BMP. Podés ajustar la calidad en JPEG y WebP.
- **Escritorio** Los archivos que guardes en el escritorio aparecen desde el primer arranque. Los accesos del sistema siguen ocultos.

## 0.9.20 · 2026-12-19

### Apps Lib

- **Legibilidad** La tienda conserva un fondo sólido en todas las secciones de la sesión Live, incluso cuando otra ventana recibe el foco.

## 0.9.19 · 2026-12-19

### Apps Lib

- **Fichas** Abrí una aplicación desde la portada o el catálogo para ver su descripción, capturas y valoraciones disponibles. Las reseñas personales se guardan en la sesión.
- **Instalación** Apps Lib ofrece paquetes del sistema y aplicaciones de Flathub. Los proyectos sin paquete integrado conservan su enlace de consulta.
- **Ventanas** La tienda tiene un fondo sólido, controles integrados y más espacio en la barra lateral.

## 0.9.18 · 2026-12-19

### Apps Lib

- **Descubrir** reúne portadas y selecciones de aplicaciones. El catálogo organiza las categorías por actividad.
- **Empezá a configurar** permite elegir las aplicaciones predeterminadas de la sesión y los accesos de Internet y Editor de Harbour.
- **Actualizaciones** muestra los cambios del sistema antes de aplicarlos. Los proyectos externos se abren en el navegador.

## 0.9.17 · 2026-12-19

### Archivos

- **Navegación** La ruta, el historial, las vistas y la búsqueda comparten una cabecera compacta. La vista de lista muestra nombres y fechas de modificación. El panel lateral agrupa accesos a las carpetas personales.
- **Vista previa** Seleccioná un archivo para consultar sus datos y ver la miniatura de imágenes compatibles. El botón del ojo permite ocultar el panel.

## 0.9.16 · 2026-12-19

### Escritorio y Archivos

- **Barra superior** Los menús y los indicadores se mantienen en su lugar al abrir ventanas. Usá Alt + Tab para cambiar entre aplicaciones.
- **Archivos** La navegación lateral conserva un fondo sólido y el área de archivos integra el paisaje del escritorio. Las ventanas compatibles de GTK 3 comparten los controles de FuyiOS.

## 0.9.15 · 2026-12-19

### Ventanas

- **Apariencia** Las aplicaciones de FuyiOS integran el paisaje difuminado en la cabecera y el contenido. El contraste se adapta al tema del escritorio.
- **Navegación** Novedades y Tienda mantienen las versiones y categorías en un panel lateral sólido con la selección visible.

## 0.9.14 · 2026-12-19

### Terminal

- **Vidrio esmerilado** La cabecera y la consola comparten una vista difuminada del paisaje que acompaña el movimiento de la ventana. El texto conserva su nitidez.

## 0.9.13 · 2026-12-18

### Terminal

- **Ventana** La cabecera y la consola comparten el fondo oscuro. Los controles de la derecha mantienen el orden del escritorio y se atenúan al perder el foco.
- **Lectura** Las pestañas se integran en la ventana y el historial sigue disponible con la rueda o Mayús + Re Pág.

## 0.9.12 · 2026-12-18

### Ventanas, menús y Terminal

- **Ventanas** Los títulos recuperan el contraste en ambos temas y los bordes ofrecen más espacio para redimensionar.
- **Menús** El clic derecho sobre un widget da acceso a fondos y preferencias. Los menús de GTK comparten el resaltado y los separadores.
- **Terminal** Abrila desde Harbour, Archivo o Super + T. El perfil oscuro distingue el directorio, la selección y el cursor.

## 0.9.11 · 2026-12-18

### Corrección de widgets

- **Escritorio** Las tarjetas recuperan los bordes continuos y el contenido completo. La zona de clic y arrastre sigue el mismo contorno que la vista previa.

## 0.9.10 · 2026-12-18

### Aplicaciones nativas

- **Escritorio** Los widgets y su biblioteca ahora comparten un ejecutable nativo con las aplicaciones de FuyiOS. La hora se dibuja al cambiar el minuto.
- **Aplicaciones** Se conserva el formato de los grupos de Creator y las preferencias de widgets. Las consultas de paquetes y del clima se ejecutan en segundo plano.

## 0.9.9 · 2026-12-18

### Barra superior y aplicaciones

- **Accesos rápidos** Cambiá el tema y los efectos junto al reloj. Abrí Widgets, Fondos, Pantallas o Sonido desde el mismo panel.
- **Escritorio** La barra mide el texto para agrupar los menús cuando falta espacio. Los widgets pueden seguir el tema del sistema.
- **Aplicaciones** Usá Ctrl+F en Creator, Tienda y Novedades para buscar. Escape limpia la búsqueda. El centro de control adapta sus columnas al ancho disponible.

## 0.9.8 · 2026-12-18

### Ventanas y edición de widgets

- **Ventanas** La cápsula agrupa minimizar, maximizar o restaurar y cerrar, en ese orden.
- **Widgets** La búsqueda reconoce nombres sin tildes. Al editar una nota, la agenda, una foto o el clima, el escritorio enfoca el ajuste correspondiente.

## 0.9.7 · 2026-12-18

### Escritorio y biblioteca

- **Escritorio** El reloj deja más aire bajo la barra. Las tarjetas se alinean al acercarlas y se pueden quitar con el botón derecho.
- **Biblioteca** Buscá por nombre, seleccioná la vista previa para agregar o quitar y personalizá el contenido en Ajustes.

## 0.9.6 · 2026-12-18

### Biblioteca de widgets

- **Escritorio** Arrastrá cada tarjeta por separado. El escritorio recuerda la ubicación durante la sesión y ajusta las posiciones al tamaño de pantalla.
- **Biblioteca** Elegí widgets con vistas previas, consultá el clima y reproducí música local sin salir del escritorio.

## 0.9.5 · 2026-12-18

### Escritorio adaptativo

- **Reloj** La hora y la fecha toman el tono del fondo y ajustan el contraste al cambiar de paisaje.
- **Widgets** Elegí el lado y el tamaño del grupo, combiná una foto y una nota con el calendario, el reloj analógico y el uso de recursos.

## 0.9.4 · 2026-12-18

### Iconos del escritorio y catálogo

- **Escritorio** Harbour y la Tienda comparten los diseños de las aplicaciones. La barra y los ajustes usan símbolos vectoriales.
- **Tienda** El catálogo queda en 16 aplicaciones. Se retiraron los tres juegos y el perfil de juegos.

## 0.9.3 · 2026-12-18

### Iconos en preparación

- **Icono provisional** Las aplicaciones y accesos de FuyiOS que todavía no tienen diseño muestran un cuadrado blanco de esquinas redondeadas. En Harbour, dejá el puntero sobre cada acceso para ver su nombre.

## 0.9.2 · 2026-12-18

### Una sesión Live más liviana

- **Menos programas de inicio** Notas se abre cuando la necesitás. Los accesos duplicados de archivos, navegador y terminal dejan lugar a las aplicaciones reales.
- **Software a elección** El navegador, el editor y los visores básicos siguen disponibles sin conexión. Writer se puede instalar desde la Tienda.
- **Base reducida** Retiramos el instalador genérico, la suite de oficina, gestores de paquetes gráficos adicionales y herramientas de impresión, escaneo, grabación de discos y compilación.

## 0.9.1 · 2026-12-18

### Controles flotantes

- **Ventanas de FuyiOS** Arrastrá desde el espacio superior. La cápsula reúne cerrar, minimizar y maximizar. Al maximizar, los dos cuadrados permiten restaurar el tamaño anterior.
- **Movimiento** Las ventanas propias aparecen y se desvanecen suavemente. Elegí efectos reducidos en Personalizar para omitir las animaciones.
- **Aplicaciones externas** El tema de FuyiOS alinea los controles en el mismo orden en las ventanas que administra.

## 0.9.0 · 2026-12-18

### Actualizaciones y estabilidad

- **Actualizaciones del sistema** Desde Ayuda o el Centro de control podés comparar las versiones y confirmar los cambios de esta sesión Live. Si ya hay una instalación en curso, el sistema te avisa para que vuelvas a intentarlo al terminar.
- **Pantallas** El reloj y Harbour ajustan su tamaño al espacio disponible. En pantallas angostas, los seis menús se agrupan en uno. Las aplicaciones limitan su tamaño inicial al área de trabajo.
- **Rendimiento** La galería carga las miniaturas ya recortadas. El Centro de control pausa los indicadores al ocultarse y el reloj agrupa los cambios de resolución seguidos.

## 0.8.0 · 2026-12-18

### Prepará tu espacio de trabajo

- **Arranque** Corregimos el registro de la barra superior para que el escritorio reconozca sus menús sin pedirte eliminar el complemento.
- **Perfiles en la Tienda** Elegí diseño, video y sonido, programación, estudio y oficina o juegos para ver una selección de aplicaciones. Podés combinar el perfil con las categorías y la búsqueda.
- **Disponibilidad** La Tienda indica cuántas aplicaciones de la selección ya están instaladas. Cambiar de perfil no descarga nada.

## 0.7.3 · 2026-12-18

### El paisaje detrás de la hora

- **Reloj de escritorio** Los números translúcidos tienen un borde luminoso y una sombra fina. La fecha se lee directamente sobre el paisaje. Con efectos reducidos, las cifras se vuelven sólidas y conservan el contorno.
- **Barra superior** Los menús de FuyiOS dan acceso a las carpetas y acciones del escritorio. La búsqueda y el centro de control quedan a un clic.

## 0.7.2 · 2026-12-18

### Argentina en tu escritorio

- **Galería de fondos** Elegí entre cuatro fotografías argentinas y tres ilustraciones. La galería incluye vistas previas y créditos sin conexión.
- **Reloj de vidrio** La hora y la fecha se leen sobre una superficie translúcida con reflejos del paisaje elegido. Con efectos reducidos, el fondo del reloj se vuelve opaco.

## 0.7.1 · 2026-12-18

### Hora local en la sesión Live

- **Zona horaria** El reloj del escritorio y el panel usan la hora de Buenos Aires al iniciar, incluso cuando ya cambió el día en Argentina.

## 0.7.0 · 2026-12-18

### Creator y el escritorio de FuyiOS

- **Automatizaciones** Programá grupos de aplicaciones para abrirlos una vez o repetirlos durante la sesión. Podés detenerlos desde Creator.
- **Acceso desde Archivos** Hacé clic derecho sobre una carpeta o un archivo y elegí un grupo de Creator.
- **Reloj del escritorio** La hora y la fecha aparecen sobre el fondo. Podés ocultarlas desde Personalizar.
- **Ventanas** Los controles vuelven a la derecha, agrupados en una cápsula. La tipografía del escritorio es Inter.

## 0.6.0 · 2026-12-18

### Tienda y accesos rápidos

- **Tienda** Buscá entre 19 programas por nombre o tarea. El catálogo funciona sin conexión y pide confirmación antes de descargar.
- **Escritorio** Los controles de las ventanas del sistema pasan a la izquierda. Desde Harbour podés abrir la tienda y usar Super + Espacio para buscar aplicaciones.
- **Arranque** La imagen ya incluye el formato regional argentino y el fondo inicial. El menú espera dos segundos antes de iniciar la sesión.

## 0.5.0 · 2026-12-18

### Centro de control y novedades

- **Ajustes rápidos** Desde el centro de control podés silenciar el sonido, activar No molestar y abrir los ajustes de red, pantalla y apariencia.
- **Notificaciones** La campana del panel superior reúne los avisos de la sesión. En la configuración de notificaciones podés elegir qué aplicaciones pueden interrumpirte.
- **Recursos del equipo** El gráfico del panel muestra la actividad del procesador. En el centro de control también podés ver cuánta memoria y espacio de la sesión estás usando.
- **Historial sin conexión** Novedades permite consultar versiones anteriores y buscar qué cambió en una función, incluso sin internet.

## 0.4.0 · 2026-12-18

### Ventanas y apariencia

- **Controles de ventana** Las ventanas que usan el marco del sistema agrupan los botones de minimizar, maximizar y cerrar a la derecha.
- **Efectos ajustables** Las sombras separan las ventanas superpuestas. Al moverlas, la transparencia deja ver lo que hay detrás. Podés reducir estos efectos desde Personalizar.
- **Preferencias del escritorio** Podés elegir entre apariencia clara y oscura y cambiar el tamaño de Harbour. El fondo Anochecer también se usa cuando el sistema no reconoce el nombre del monitor.

## 0.3.0 · 2026-12-18

### Un escritorio más despejado

- **Harbour** La barra inferior reúne diez accesos con iconos propios. Desde ahí podés abrir Notas, cambiar el fondo o recuperar archivos de la papelera.
- **Archivos del escritorio** Los accesos predeterminados dejaron de cubrir el fondo. Tus archivos siguen disponibles en la carpeta Escritorio del gestor de archivos.

## 0.2.1 · 2026-12-18

### Primera imagen de arranque

- **Sesión Live** Ya podés iniciar FuyiOS desde una imagen Live sin instalarlo en el disco. Los cambios de la sesión se pierden al apagar.
- **Modo gráfico seguro** Si la pantalla queda en negro durante el arranque, podés probar esta opción desde el menú inicial.

## 0.2.0 · 2026-12-18

### Vista previa de Harbour

- **Accesos rápidos** El prototipo de escritorio incorporó un buscador de aplicaciones y una barra inferior para abrir programas.
- **Personalización** La vista previa permitió probar tres paisajes, un reloj, una nota rápida y medidores de recursos. Cada elemento podía ocultarse por separado.

## 0.1.0 · 2026-12-18

### Primeras herramientas

- **Selección de programas** La pantalla de bienvenida agrupó las aplicaciones por edición, desarrollo y juegos para facilitar la elección.
- **Creator** El primer prototipo permitió guardar un grupo de aplicaciones y abrirlas juntas para empezar una tarea.
