# Criterios de interacción de FuyiOS

Usá estos criterios para diseñar y probar las aplicaciones de FuyiOS.

## Ventanas predecibles

Reservá la esquina superior derecha para minimizar, maximizar o restaurar
y cerrar. Conservá el orden al cambiar de tema o de tamaño. El botón
central puede cambiar de símbolo y de nombre sin desplazar a los demás.
Usá la misma acción para la cruz y el cierre por teclado. Si la ventana
protege una operación en curso, comprobá ambos caminos.

Dejá una franja libre para mover la ventana. El usuario debe reconocer
la ventana activa sin que el reflejo de la cápsula compita con el contenido.

## Edición directa

Al abrir una nota, enfocá el texto. Al abrir el clima, enfocá la ciudad.
La biblioteca sirve para descubrir y elegir widgets. Los ajustes permiten
modificar su contenido. Ofrecé las mismas tareas desde una opción visible
y desde el menú contextual cuando corresponda.

Si hay un botón Guardar, Cancelar debe conservar el estado anterior.
Quitar una tarjeta debe permitir recuperarla con los datos de la sesión.
No asignes una acción destructiva a Intro por defecto.

## Respuesta y accesibilidad

Mostrá el resultado de cada acción donde ocurrió. Por ejemplo, distinguí
una consulta en curso de un fallo de conexión y de una lectura válida.
Conservá nombres accesibles y foco visible. El color y la animación pueden
reforzar el significado de una acción, pero el texto o el símbolo deben
bastar para entenderla.

## Antes de publicar

- Probá con teclado y puntero, con efectos reducidos y una pantalla pequeña.
- Maximizá y restaurá. Revisá que el control central cambie de nombre y que
  la cruz siga al extremo derecho.
- Editá una nota y cancelá. Verificá que conserve el texto anterior.
- Buscá una tarjeta sin escribir tildes y comprobá que se pueda seleccionar.

## Fluidez de Buscar y Aplicaciones

Para comprobar la interacción completa, escribí mientras aparece la lupa, recorré
los resultados y cambiá de consulta sin cerrar la ventana. Buscá `instalar VLC`,
abrí la ficha y volvé con **Esc**. En Aplicaciones, pasá de página mientras
cambiás la dirección del gesto. Verificá que el foco siga visible y que se abra
la app de la página actual. Repetí el recorrido con efectos reducidos.

Para medir por separado el tiempo que lleva actualizar los controles de GTK,
usá un catálogo generado por `make iso` o prepará una capa temporal con las
dependencias de construcción instaladas.

```sh
directorio=$(mktemp -d)
/usr/bin/python3 live/preparar.py "$directorio/root"
bash tests/fluidez.sh "$directorio/root/usr/local/share/fuyi"
```

El programa usa una pantalla virtual de 850 × 540 y las apps que el sistema
anuncia por XDG. Por eso conviene comparar dos versiones con el mismo catálogo,
los mismos lanzadores y la misma carga del equipo. Después de una operación de
calentamiento, toma 100 muestras en cada caso y muestra la mediana y el percentil 95
en microsegundos.

- **Filtro** alterna entre `a` y `aj` en el campo real de Buscar.
- **Página** alterna entre la primera y la segunda si hay suficientes aplicaciones.
- **Borde** intenta retroceder desde la primera página.

La medición termina antes de pintar el cuadro. Para evaluar el tiempo hasta ver
el resultado, la fluidez del compositor o el arranque se necesitan pruebas aparte.

### Referencia local del 29 de diciembre de 2026

Hicimos dos corridas por versión, primero con 0.9.69 y después con 0.9.70,
e invertimos el orden en la segunda vuelta. Usamos el mismo catálogo y el mismo
conjunto de lanzadores en Xvfb. Buscar pasó de 92 a 102 entradas locales por
los nuevos destinos. El equipo también estaba compilando el sistema.

| Operación | Medianas en 0.9.69 | Medianas en 0.9.70 |
| --- | --- | --- |
| Filtrar | 23,73 y 30,05 ms | 1,45 y 1,60 ms |
| Pasar de página | 3,88 y 5,20 ms | 0,06 y 0,12 ms |

Estos valores sirven para identificar regresiones en condiciones parecidas.
No fijan un tiempo de respuesta para otros equipos.
