# Guía de trabajo para FuyiOS

Esta plantilla sirve para preparar un aporte o acompañar una entrega. Adaptá las preferencias personales fuera del repositorio. Las decisiones de publicación corresponden al equipo de mantenimiento.

## Ubicarse en el proyecto

FuyiOS es una distribución de Arcynox basada en Debian y XFCE. El instalador sigue siendo experimental. Separá lo que probaste en la sesión en vivo, en una máquina virtual y en hardware real.

| Área | Punto de partida |
| --- | --- |
| Aplicaciones de escritorio en C++ y GTK 3 | [live/native](live/native/) |
| Preparación de la sesión y del tema | [live/preparar.py](live/preparar.py) y [guía de íconos](iconos/README.md) |
| Paquetes y archivos de la imagen | [config](config/) |
| Comprobaciones | [tests](tests/) y [pruebas.py](pruebas.py) |
| Diseño y uso | [Interacción](docs/interfaz.md) y [guía del sistema](docs/guia.md) |

## Preparar un aporte

Revisá la rama, los remotos y los cambios locales. Conservá el trabajo de otras personas. Antes de confirmar, revisá con `git var GIT_AUTHOR_IDENT` qué nombre y correo quedarán en el historial. Si preferís mantener privado tu correo, usá la dirección de privacidad de GitHub en la configuración local de Git. Para colaborar desde un fork, comprobá que `origin` apunte a tu copia.

```sh
git status -sb
git remote -v
git fetch origin --tags
git log -3 --oneline
git switch -c mejora/selector-de-iconos origin/main
```

Elegí un nombre de rama que describa el cambio. Usá español rioplatense en la interfaz. Probá el teclado, las ventanas compactas y amplias, los temas claro y oscuro y los estados de error. Anotá los pasos para reproducir el resultado.

## Revisar, confirmar y subir una rama

El ejemplo prepara cambios parciales en un archivo. Elegí las rutas de tu aporte y leé el diff completo antes de confirmar.

```sh
make test
git diff --check
git add -p -- live/native/iconos.hpp
git diff --cached --check
git diff --cached
git status -sb
git commit -m "Conserva el tono seleccionado al invertir los íconos"
git push -u origin HEAD
```

Abrí un pull request hacia `main` con el problema, la solución, las pruebas y las limitaciones. Para cambios visuales incluí capturas sin datos personales. Seguí la [guía de contribución](CONTRIBUTING.md) y el [procedimiento de seguridad](SECURITY.md).

## Versionar una entrega oficial

1. Revisá las etiquetas con `git tag --sort=-version:refname`. Elegí un número libre con formato `X.Y.Z`.
2. Escribí el número sin la letra `v` en [VERSION](VERSION). Conservá el enlace simbólico. Al preparar el commit, agregá el archivo de destino con `git add -- "$(readlink VERSION)" CHANGELOG.md`.
3. Agregá una entrada al comienzo de [CHANGELOG.md](CHANGELOG.md). Novedades necesita el título, la fecha y el componente en negrita.

```markdown
## X.Y.Z · AAAA-MM-DD

### Título de la entrega

- **Escritorio** Explicá qué cambia para quien usa el sistema.
```

4. Verificá el diff y ejecutá las [pruebas](docs/pruebas.md). Confirmá solo los archivos de la entrega. Mantené fuera del commit las credenciales, instrucciones privadas, documentos de trabajo, discos virtuales e imágenes ISO.
5. Con autorización de publicación, desde `main` limpio y actualizado, seguí la [lista de publicación](docs/publicacion.md). Comprobá primero que la etiqueta esté libre en ambos repositorios.

```sh
tag="v$(cat VERSION)"
git tag --list "$tag"
git ls-remote origin "refs/tags/$tag"
```

Si ambas consultas terminan correctamente y ninguna devuelve una etiqueta, `make publicar` ejecuta las pruebas, crea la etiqueta anotada y envía rama y etiqueta juntas con `git push --atomic`. Nunca fuerces el envío ni reemplaces una etiqueta. Confirmá que el identificador de `HEAD` coincida con el de la rama remota y el commit de la etiqueta.

```sh
git rev-parse HEAD
git ls-remote origin refs/heads/main "refs/tags/$tag^{}"
```

La [construcción de una ISO](docs/construccion.md) se solicita por separado. Para esa entrega ejecutá `make iso`, `make verificar` y `make probar` en ese orden. Registrá el resultado, la suma SHA-256 y las pruebas que quedaron pendientes.
