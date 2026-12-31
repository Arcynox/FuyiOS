# FuyiOS · Prioridades hacia la 1.0

Revisión del 31 de diciembre de 2026 sobre la versión 0.9.85. El objetivo es que una persona sin experiencia en Linux pueda instalar FuyiOS, usar sus aplicaciones y recuperar su trabajo sin recurrir a la terminal.

Propongo empezar por ejecutar **01** en modo Live, registrar los problemas de **02** y probar **03** en una máquina virtual. En paralelo se puede preparar **15**, sin anunciar todavía una versión estable.

Las prioridades son una propuesta de trabajo. Cada número identifica una tarea. Marcala al terminar y agregá el enlace a la prueba, cambio o publicación que la verifica. Si aparece un fallo que impide arrancar o pone datos en riesgo, pasa a P0.

## Punto de partida

- [x] Instalación sin red en discos virtuales vacíos con [BIOS en 0.9.74](docs/pruebas-0.9.74.md) y [UEFI en 0.9.81](docs/pruebas-0.9.81.md). La [0.9.80](docs/pruebas-0.9.80.md) también comprobó el acceso y la persistencia de archivos.
- [x] [README](README.md), [licencia MIT para el aporte propio](LICENSE), [créditos](CREDITOS.md), [guía de uso](docs/guia.md), [historial](CHANGELOG.md) y [pruebas automáticas](.github/workflows/pruebas.yml) disponibles.
- [x] Creator, Apps Lib, Centro de control, Harbour, barra de tareas, Mosaico y Buscaminas ya tienen una primera implementación. Ver la [guía](docs/guia.md).

## P0 · Seguridad de los datos y funcionamiento básico

- [ ] **01. Compatibilidad física.** Preparar una tabla por modelo, CPU, GPU, versión y resolución. Arrancar primero en Live sin escribir en el disco. Probar Wi-Fi, Bluetooth, audio, micrófono, cámara, USB, teclado, panel táctil, monitor externo y suspensión. Publicar resultados y límites conocidos.
- [ ] **02. Puntero y recuperación de pantalla.** Reproducir la desaparición del cursor al arrastrar, cambiar de escala, conectar otra pantalla y reanudar. Registrar controlador y pasos. Comprobar que el puntero y los controles de ventana sigan accesibles.
- [ ] **03. Instalador y primer inicio.** La [prueba de recuperación por cuenta](tests/instalacion.py) cubre el corte simulado y las asociaciones de archivos. Falta probar en discos virtuales descartables la selección con descargas, el corte de red, la cancelación antes de escribir y la recuperación al iniciar sesión. Verificar cuenta, idioma, aplicaciones predeterminadas y archivos tras dos reinicios.
- [ ] **04. Alcance de instalación.** Definir qué se admite para BIOS, UEFI, Secure Boot, cifrado, particionado manual y arranque dual. Probar cada opción admitida con discos de prueba y comprobar que se preserve el disco no seleccionado. Señalar las opciones experimentales antes de confirmar.
- [ ] **05. Instalación en equipo físico de prueba.** Tras 01–04, usar únicamente un equipo autorizado con disco descartable. Retirar el medio, iniciar sesión, actualizar y reiniciar. Registrar cómo recuperar el sistema si falla el arranque.
- [ ] **06. Actualización y recuperación.** Probar actualización desde la versión anterior, falta de espacio, descarga interrumpida y reintento. Verificar integridad, conservación de documentos y preferencias, y un recorrido de recuperación documentado.
- [ ] **07. Apagado y reinicio.** Investigar el bloqueo intermitente de mpris-proxy con Bluetooth real. El límite de cuatro segundos se verificó en VM. Repetir con audio activo y tras suspender, medir varios ciclos y revisar los registros de cierre.

## P1 · Experiencia cotidiana

- [ ] **08. Aplicaciones de terceros.** Comparar Firefox, Thunar, LibreOffice y una app Flatpak en claro y oscuro. Revisar fuentes, escala, selectores de archivos, foco y controles duplicados. Documentar qué respeta cada tecnología de interfaz.
- [ ] **09. Notificaciones.** Unificar jerarquía, íconos y acciones. Probar avisos largos y repetidos, historial, cierre por teclado, modo No molestar y vuelta a la aplicación de origen.
- [ ] **10. Arrastrar archivos e imágenes.** Comprobar escritorio y Archivos con datos de Firefox y Chromium mediante casos de prueba reutilizables. Cubrir enlaces, imágenes, varios archivos, nombres repetidos, cancelación y errores de red. Verificar que nunca se sobrescriba el original sin confirmación.
- [ ] **11. Ventanas y gestos.** Probar mover, ajustar a los bordes, redimensionar, minimizar y restaurar entre monitores y escalas. Revisar Alt + Tab, foco tras cerrar un diálogo y reducción de movimiento. Medir la respuesta durante el arrastre.
- [ ] **12. Controladores y juegos.** Probar los recorridos automático y manual, instalación de Steam, aceleración gráfica, sonido y mandos en equipos compatibles. Explicar qué se va a instalar, si hace falta reiniciar y cómo revertir el cambio.
- [ ] **13. Apps Lib.** Ampliar el catálogo con Debian, Flathub y proveedores oficiales. Mostrar origen, licencia y tamaño. Para cada aplicación comprobar instalación, actualización, desinstalación y falla sin conexión. Revisar las fuentes antes de automatizar instalaciones externas.
- [ ] **14. Pruebas con usuarios.** Observar a personas no técnicas conectarse a Wi-Fi, instalar una app, guardar una imagen, recuperar un archivo y crear o borrar un flujo de Creator. Anotar dónde necesitan ayuda y repetir tras corregir. Incluir teclado, contraste, tamaños de texto y lector de pantalla.

## P1 · Proyecto abierto y presencia pública

- [x] **15. README y repositorio.** La [portada](README.md) ya separa prueba, instalación y contribuciones e incluye [capturas de la 0.9.84](docs/galeria.md). La ficha pública enlaza la documentación y tiene temas, formularios y [revisión de main](.github/CODEOWNERS).
- [ ] **16. Licencias y procedencia.** Se mantiene la MIT para el código propio con [crédito a Arcynox](docs/atribucion.md). Inventariar dependencias, firmware, fuentes, fondos, íconos, marcas y juegos con autor, origen, licencia y condiciones de redistribución. Revisar qué viaja en cada ISO y qué se descarga aparte.
- [ ] **17. Colaboración.** Ya están la [guía de colaboración](CONTRIBUTING.md), las [pautas de convivencia](CODE_OF_CONDUCT.md), las plantillas y el [procedimiento de publicación](docs/publicacion.md). Los [reportes privados de seguridad](SECURITY.md) están habilitados. Falta probar el recorrido con un primer aporte externo.
- [ ] **18. Documentación.** Ya están el [índice por tareas](docs/README.md), el [mapa técnico](docs/arquitectura.md) y el [diagnóstico de arranque](docs/construccion.md#si-algo-falla). Completar recuperación, ayuda sin conexión y ejemplos de widgets verificados desde un clon limpio.
- [ ] **19. Sitio web oficial.** Preparar portada, capturas reales, requisitos, compatibilidad, descarga, ayuda y enlaces al código y licencias. Mostrar versión, estado experimental y SHA-256 junto a la descarga. Revisar accesibilidad, móvil, enlaces y privacidad antes de publicar.
- [ ] **20. Distribución y mantenimiento.** Definir alojamiento de imágenes, firma y verificación de versiones, canales de prueba y estable, política de soporte y responsables de publicación. Ensayar el proceso desde una etiqueta hasta la descarga verificada en otra máquina.

## P2 · Aplicaciones y juegos planificados

Alcance inicial propuesto. Decidir qué se incluye de fábrica y qué se ofrece desde Apps Lib según peso, uso sin conexión y mantenimiento. Estos juegos todavía no tienen una versión de entrega asignada.

- [ ] **21. Ajedrez.** Partida local de dos personas, movimientos legales, jaque, mate, tablas, promoción, enroque y captura al paso. Guardar y continuar una partida. Evaluar después rival de computadora y dificultad.
- [ ] **22. Pinball.** Mesa original con lanzador, paletas, rebotes, puntaje y pausa. Probar teclado y mando, resolución compacta y estabilidad de la física a distintas frecuencias de pantalla.
- [ ] **23. Biblioteca de juegos.** Reunir los accesos de Ajedrez y Pinball con Mosaico y Buscaminas. Revisar controles, ayuda, guardado local, audio y licencias de recursos antes de incluirlos.
- [ ] **24. Aplicaciones base y extensiones.** Contrastar el inventario con el objetivo de producto, en especial gestión de fuentes, registros y ayuda. Identificar funciones faltantes y documentar cómo crear aplicaciones y widgets con las herramientas de FuyiOS.

## Decisión de publicar la 1.0

- [ ] **25. Candidata de lanzamiento.** Revisar P0 y decidir qué tareas P1 son imprescindibles. Publicar la lista de pendientes aceptados y las configuraciones compatibles. Repetir las pruebas críticas sobre la misma ISO que se distribuirá, registrar su SHA-256 y enlazar los informes desde la página de descarga. Mantener el aviso experimental mientras falte validar la instalación anunciada.
