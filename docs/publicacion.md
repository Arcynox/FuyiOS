# Publicar una versión de FuyiOS

[Documentación](README.md) · [Historial](../CHANGELOG.md) · [Plan hacia la 1.0](../TODO.md)

Esta guía está dirigida a quienes mantienen el proyecto. Las etiquetas identifican el código fuente de una versión. El comando `make publicar` sube la rama y la etiqueta. La distribución de imágenes es un paso separado.

## Preparar el cambio

- [ ] Revisar `git status -sb`, `git remote -v`, `git log -3 --oneline` y `git tag --sort=-version:refname`. Confirmar que main está al día con origin.
- [ ] Para una entrega de código, actualizar el contenido de [VERSION](../VERSION) sin sustituir el enlace simbólico. Agregar la entrada fechada al comienzo del [historial](../CHANGELOG.md). Novedades lee ese formato.
- [ ] Revisar recursos y licencias, estado del instalador y documentación afectada. Excluir claves, capturas privadas, imágenes ISO y PDF de referencia de terceros.

Ejemplo de estructura del historial con valores a reemplazar.

```markdown
## X.Y.Z · AAAA-MM-DD

### Título de la versión

- **Componente** Cambio observable para quien usa el sistema.
```

## Validar la candidata

1. Ejecutar `git diff --check` y las [pruebas de integración](pruebas.md#ejecutar-las-pruebas).
2. Para una entrega de ISO, ejecutar `make iso`, `make verificar` y `make probar` en ese orden. Probar el arranque que se vaya a anunciar.
3. Documentar el entorno, el SHA-256, las pruebas, los fallos y los límites en `docs/pruebas-X.Y.Z.md`. Si cambia el contenido de la imagen, repetir las comprobaciones con la nueva candidata.
4. Actualizar el [índice de pruebas](pruebas.md), la [galería](galeria.md) y la portada cuando corresponda. Guardar capturas nuevas en `docs/estado/X.Y.Z/`, sin reemplazar imágenes de informes históricos.

## Protección de las versiones

En el repositorio oficial, la creación de etiquetas de versión como `v0.9.81` está reservada al responsable de Arcynox. Antes de publicar, confirmá que las [reglas de GitHub](https://github.com/Arcynox/FuyiOS/rules) estén activas. Su disponibilidad puede cambiar con la visibilidad del repositorio. Ninguna cuenta debe mover o borrar una etiqueta `v*` publicada. Si una versión publicada contiene un error, prepará una corrección con un número nuevo. La regla protege la referencia de Git. Los archivos adjuntos de una publicación se gestionan por separado.

Antes de autorizar pruebas de un fork revisá los cambios en los flujos, el Makefile y los scripts que se ejecutarán. El trabajo obligatorio se llama `verificar`. Si cambia de nombre, actualizá también la regla de main para que los aportes no queden esperando una prueba inexistente.

## Publicar y verificar

Con los cambios confirmados en main y el árbol limpio, verificar que la etiqueta esté libre en local y en origin. Si ya existe, detener la publicación y revisar la versión. Nunca reemplazar una etiqueta publicada.

```sh
tag="v$(cat VERSION)"
git tag --list "$tag"
git ls-remote origin "refs/tags/$tag"
```

Con autorización de publicación y ambas consultas sin coincidencias, ejecutar `make publicar`. El [Makefile](../Makefile) vuelve a ejecutar las pruebas, crea la etiqueta anotada y envía ambos cambios de forma atómica. Comprobar los identificadores resultantes.

```sh
git rev-parse HEAD "$tag"
git ls-remote origin refs/heads/main "refs/tags/$tag" "refs/tags/$tag^{}"
```

El commit de main y el commit al que apunta la etiqueta deben coincidir con HEAD en el momento de publicar. Si la conexión se interrumpe, revisar primero el estado remoto. Si la etiqueta local es correcta y falta en origin, se puede reintentar el envío con `git push --atomic origin main "refs/tags/$tag"`.

Antes de anunciar una descarga, comprobar desde otra sesión que el archivo publicado, la suma y las instrucciones corresponden a la misma imagen probada. Los archivos automáticos de código fuente de GitHub no son imágenes de arranque.
