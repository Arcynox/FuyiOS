# Seguridad de FuyiOS

FuyiOS está en desarrollo. El instalador es experimental. Todavía no se publicó una política de soporte por versión. Para pruebas de instalación usá una máquina virtual con un disco vacío y descartable.

## Reportar un problema de forma privada

1. Iniciá sesión en GitHub y abrí el [formulario privado de seguridad de FuyiOS](https://github.com/Arcynox/FuyiOS/security/advisories/new).
2. Indicá la versión o commit, el componente, el entorno, el impacto y una forma segura de observar el problema.
3. Eliminá contraseñas, tokens, nombres de usuario y datos de terceros antes de adjuntar registros.

Si no podés acceder al formulario, solicitá un canal privado sin incluir detalles técnicos en público.

Evitá publicar detalles sensibles en issues, pull requests, capturas o enlaces públicos. Los errores de uso sin impacto en la seguridad se reciben en el [formulario de errores](https://github.com/Arcynox/FuyiOS/issues/new/choose).

## Controles del repositorio oficial

- GitHub analiza secretos y bloquea envíos cuando reconoce credenciales compatibles. Si una credencial real quedó expuesta, revocala y reemplazala antes de limpiar el contenido.
- Las alertas de Dependabot cubren las dependencias que GitHub reconoce en el repositorio. Los paquetes de la imagen Debian requieren una revisión propia.
- Las pruebas de aportes externos necesitan autorización. El [flujo de verificación](.github/workflows/pruebas.yml) utiliza permisos de lectura y no guarda las credenciales en la copia de trabajo.

## Verificar una imagen local

Seguí la [guía de construcción](docs/construccion.md). La suma SHA-256 permite detectar cambios frente al archivo de referencia. Para acreditar la procedencia de una descarga hace falta una referencia confiable e independiente. El proceso de firma de imágenes está [pendiente](TODO.md).
