# Fuyi Application Framework · API local v1

El identificador de una aplicación permanece estable al cambiar su nombre, versión o lenguaje.
Usá un dominio invertido en minúsculas con al menos tres segmentos, por ejemplo
`net.example.reloj`. Las aplicaciones del sistema usan el prefijo reservado `com.arcynox.fuyios.`.
Por ejemplo, Apps Lib usa `com.arcynox.fuyios.appslib` y Creator usa
`com.arcynox.fuyios.creator`. La entrada de escritorio guarda el mismo ID en
`X-Fuyi-Application-ID`. La API sigue aceptando el prefijo anterior `org.fuyios.`
y traduce `org.fuyios.appstore` al identificador actual. Ambos prefijos están
reservados. Los paquetes APT y Flatpak mantienen sus identificadores de origen.

## Probar el ciclo completo

El [manifiesto de ejemplo](../ejemplos/aplicacion.json) ejecuta un temporizador de 60 segundos.
En una sesión de FuyiOS, desde la raíz de este proyecto, probá lo siguiente.

```sh
fuyi-app validate ejemplos/aplicacion.json
fuyi-app register ejemplos/aplicacion.json
fuyi-app start net.example.reloj
fuyi-app info net.example.reloj
fuyi-app stop net.example.reloj
fuyi-app info net.example.reloj
fuyi-app unregister net.example.reloj
```

Esperá a que `info` devuelva `stopped` antes de quitar la inscripción. El comando
`unregister` conserva el programa y sus archivos. La inscripción acepta un archivo
local de hasta 64 KiB, rechaza duplicados y no ejecuta el comando declarado.

## Consultar desde cualquier lenguaje

Invocá `/usr/local/bin/fuyi-app` con argumentos separados. Cada llamada escribe
un documento JSON UTF-8 por salida estándar. El código de salida es cero si tuvo
éxito o uno con un objeto `{"error":"…"}` si falló. Los diagnósticos de archivos
inválidos al enumerar van a la salida de errores.

| Operación | Resultado |
| --- | --- |
| `list` | Lista ordenada por ID de los manifiestos registrados con su estado actual |
| `info com.arcynox.fuyios.files` | Identidad, capacidades, disponibilidad y procesos de Archivos |
| `resolve inode/directory` | Aplicaciones que declaran el tipo MIME exacto |
| `resolve trash` | Aplicaciones que declaran ese esquema de URI, sin los dos puntos |
| `validate ARCHIVO` | Manifiesto de usuario validado sin instalarlo |
| `register ARCHIVO` | Copia el manifiesto al registro del usuario |
| `start ID` | Solicita el inicio y devuelve `startedPid` si creó un proceso |
| `stop ID` | Solicita un cierre normal mediante SIGTERM al proceso administrado |
| `unregister ID` | Quita una inscripción de usuario detenida |

Por ejemplo, para consultar la tienda desde Python se puede usar la biblioteca estándar.

```python
import json
import subprocess

salida = subprocess.check_output(["fuyi-app", "info", "com.arcynox.fuyios.appslib"])
tienda = json.loads(salida)
print(tienda["name"], tienda["version"], tienda["state"])
```

## Contrato de registro

El esquema 1 requiere los campos del ejemplo. `name`, `developer` y `version` son texto.
`command` es una lista de argumentos con una ruta absoluta al ejecutable en la primera posición.
Se invoca directamente sin expansión de shell. Ejemplos de comandos equivalentes:

- Java usa `["/usr/bin/java", "-jar", "/opt/ejemplo/app.jar"]`.
- Python usa `["/usr/bin/python3", "/opt/ejemplo/main.py"]`.
- Rust o C++ usan `["/opt/ejemplo/bin/app"]`.

El ejecutable o intérprete debe estar instalado. El proceso iniciado recibe
`FUYI_APPLICATION_ID` y `FUYI_APPLICATION_PID`. Conservá el proceso principal en primer plano.
El framework desacopla sus canales estándar y no espera a que termine.

Las seis listas de texto `permissions`, `dependencies`, `capabilities`, `protocols`,
`fileAssociations` y `backgroundServices` expresan lo que declara el desarrollador.
El registro no otorga permisos, aísla procesos, instala dependencias, cambia los
predeterminados del escritorio ni inicia servicios por su cuenta. Verificá el origen de un
manifiesto antes de ejecutar su comando.

## Estado de la sesión

- `managed` permite un inicio administrado por ID y el cierre de esa instancia.
  Si ya está activa se devuelve su estado. `stop` verifica la identidad de inicio
  y usa un descriptor de proceso de Linux para dirigir SIGTERM al proceso correcto.
- `launch` permite repetir el comando y deja el cierre a la aplicación. Sirve para
  programas que delegan la ventana a otra instancia, como Terminal.
- `session` reserva el inicio y el cierre para el escritorio. El estado de Harbour refleja
  el proceso anfitrión del panel. No comprueba la salud individual del complemento.

`starting` y `stopping` son respuestas a solicitudes. Volvé a consultar `info`
para obtener una observación de `running` o `stopped`, la lista `pids` y `canStop`.
`available` comprueba el ejecutable, no todas las dependencias. Se observan procesos
del usuario actual. Para las aplicaciones del sistema también se reconocen aperturas
externas por ejecutable y argumentos. Para terceros se sigue el proceso principal
iniciado mediante el framework. Los hijos, reinicios externos o programas que borran
las variables de identidad no se rastrean automáticamente.

## Integración con la imagen

[El catálogo del sistema](../live/framework.py) se materializa en
`/usr/local/share/fuyi/applications/<id>.json` durante la preparación de la imagen.
Los lanzadores propios incluyen `X-Fuyi-Application-ID`. Las aplicaciones de Arcynox
usan la versión de la imagen y las externas consultan su paquete con `dpkg-query`.
Una versión de paquete desconocida aparece como `null`.

El registro personal se guarda en `$XDG_DATA_HOME/fuyi/applications` con el valor
predeterminado `~/.local/share/fuyi/applications`. Los PID y el bloqueo de escrituras
viven en `$XDG_RUNTIME_DIR/fuyi-app`. El registro personal no reemplaza identidades
del sistema. No se necesita un servicio residente adicional.
