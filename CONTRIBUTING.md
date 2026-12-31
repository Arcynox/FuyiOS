# Cómo contribuir a FuyiOS

[Portada](README.md) · [Guía de trabajo](example-agent.md) · [Prioridades](TODO.md) · [Mapa del código](docs/arquitectura.md) · [Convivencia](CODE_OF_CONDUCT.md) · [Seguridad](SECURITY.md)

Podés ayudar sin programar. Repetí una tarea de la [guía](docs/guia.md) y anotá el primer paso que no pudiste completar sin ayuda. Para informar un error, buscá primero si [ya está registrado](https://github.com/Arcynox/FuyiOS/issues). Si hay un riesgo de seguridad, seguí el [procedimiento privado](SECURITY.md).

## Quién revisa los cambios

Arcynox designa a quien revisa los aportes al proyecto oficial. La regla de [CODEOWNERS](.github/CODEOWNERS) cubre todo el repositorio. Cuando tu pull request hacia main esté listo, sacalo del modo borrador para que GitHub solicite la revisión. Esperá la aprobación antes de integrar el cambio.

### Revisión antes de integrar

1. Si trabajás desde un fork externo, un responsable con permisos de escritura debe autorizar la ejecución de las pruebas. Esa autorización y la aprobación del cambio son decisiones separadas.
2. Mantené la rama al día con main y esperá que pase el trabajo **verificar** de GitHub Actions. Si aparece **Update branch**, podés usarlo para incorporar los últimos cambios. Un nuevo envío al mismo pull request sustituye la ejecución anterior.
3. Resolvé las conversaciones abiertas. Si cambia el contenido después de una aprobación, pedí otra revisión al responsable de Arcynox.

La cuenta responsable puede publicar directamente. Para los demás aportes, respetá este proceso aunque el plan o la visibilidad del repositorio impidan que GitHub lo exija automáticamente. Si la prueba falla, abrí **Checks → verificar** y compartí el primer paso que falla, sin incluir credenciales.

Si mantenés una distribución independiente, consultá la [guía de atribución](docs/atribucion.md). Avisar a Arcynox antes de publicarla es optativo.

## Prepará el cambio

1. Elegí una tarea del [plan](TODO.md) o explicá el problema en una [propuesta](https://github.com/Arcynox/FuyiOS/issues/new/choose). Antes de una reestructuración grande, acordá el alcance con el proyecto.
2. Creá un fork. Cloná tu copia y prepará una rama corta desde la versión actual de main. Reemplazá USUARIO por tu cuenta.

   ```sh
   git clone https://github.com/USUARIO/FuyiOS.git
   cd FuyiOS
   git remote add upstream https://github.com/Arcynox/FuyiOS.git
   git fetch upstream
   git switch -c docs/primer-inicio upstream/main
   ```

3. Revisá el [componente afectado](docs/arquitectura.md). Para una corrección, agregá un caso que reproduzca el error. Para una función nueva, explicá cómo se usa desde la interfaz y qué ocurre si falla.

## Verificá antes de enviar

| Cambio | Comprobación |
| --- | --- |
| Documentación | Abrí los enlaces y las imágenes en la vista previa de Markdown. Indicá la versión de cada captura y quitá datos personales. |
| Aplicaciones o escritorio | Ejecutá la [suite gráfica](docs/pruebas.md). Revisá teclado, foco, tema oscuro, pantallas compactas y amplias, errores y vuelta a la pantalla anterior. |
| Instalación, arranque o paquetes | Seguí el [proceso de construcción](docs/construccion.md). Usá una VM con un disco vacío dedicado y documentá el primer arranque sin la ISO. |
| Recursos de terceros | Registrá autoría, fuente y condiciones de uso en [Créditos](CREDITOS.md). |

Revisá `git status --short` y `git diff --check`. No agregues imágenes de disco, directorios de compilación, credenciales, perfiles de usuario ni PDF de referencia de terceros.

## Commits y revisión

Cada commit debe explicar un cambio que pueda revisarse y revertirse por separado. Usá un título breve con verbo y componente. Si el motivo no es evidente, dejá una línea en blanco y explicá qué fallaba, cómo lo comprobaste y qué queda pendiente.

```sh
git add docs/guia.md
git diff --cached
git diff --cached --check
git commit -m "Aclara cómo retomar una descarga en Bienvenida"
git push -u origin HEAD
```

Abrí un pull request hacia `Arcynox/FuyiOS:main`. Vinculá el problema, describí el resultado observable y detallá qué pruebas ejecutaste. Si alguna quedó pendiente, indicalo. GitHub Actions ejecuta la [suite de integración](.github/workflows/pruebas.yml). Esperá su resultado antes de dar el cambio por verificado.

La [publicación de versiones](docs/publicacion.md) se coordina desde main. Una corrección editorial no requiere una ISO nueva. El aporte original se mantiene bajo la [licencia MIT del proyecto](LICENSE).
