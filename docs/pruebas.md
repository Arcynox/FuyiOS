# Pruebas y compatibilidad

[Documentación](README.md) · [Construcción](construccion.md) · [Plan de trabajo](../TODO.md)

Los resultados corresponden a las versiones y entornos indicados. **El instalador sigue siendo experimental.** El arranque en una VM no garantiza compatibilidad con los equipos físicos.

## Qué se comprobó

| Recorrido | Entorno y resultado | Evidencia |
| --- | --- | --- |
| Sesión Live | Escritorio y aplicaciones de la 0.9.84 en QEMU sin disco de destino | [Galería](galeria.md) |
| Recuperación de aplicaciones | 0.9.85, corte simulado, reintento en GTK y asociaciones reales de GIO en una cuenta de prueba simulada | [Instalador](../tests/instalacion.py) · [Bienvenida](../tests/tienda.cpp) |
| Instalación BIOS | 0.9.74, disco virtual vacío, sin red | [Informe BIOS](pruebas-0.9.74.md) |
| Instalación UEFI | 0.9.81, KVM y OVMF, disco VirtIO de 32 GiB, reinicio sin ISO | [Informe UEFI y tiempos](pruebas-0.9.81.md) |
| Cuenta y archivos | 0.9.80, contraseña, manejo de errores y persistencia tras reiniciar | [Primer inicio](pruebas-0.9.80.md) |
| Escritorio compacto | 0.9.79, 800 × 600 y tema oscuro | [Recorrido](pruebas-0.9.79.md) |
| Equipo físico, cifrado, Secure Boot y arranque dual | Validación pendiente | [Tareas 01–07](../TODO.md) |

También se conservan los informes de [rendimiento inicial](pruebas-0.9.65.md) y [primer uso](pruebas-0.9.72.md). Compará tiempos únicamente entre pruebas equivalentes.

## Ejecutar las pruebas

Desde la raíz, con las [dependencias](guia.md#probar-la-iso) instaladas, usá `make test`. Para incluir la interfaz y las pruebas de audio en una sesión virtual, repetí el comando del [flujo de GitHub Actions](../.github/workflows/pruebas.yml).

```sh
xvfb-run -a dbus-run-session --config-file=tests/sesion.conf -- \
  env NO_AT_BRIDGE=1 GSETTINGS_BACKEND=memory FUYI_REQUIRE_GUI=1 FUYI_TEST_AUDIO=1 make test
```

Las pruebas de código no arrancan el instalador. Si modificaste el sistema, [reconstruí la ISO y verificala](construccion.md). Para medir el buscador y el lanzador, seguí la [prueba de fluidez](interfaz.md#fluidez-de-buscar-y-aplicaciones).

## Registrar una prueba manual

Anotá versión, commit, SHA-256 de la imagen, firmware, CPU, GPU, memoria, resolución, escala, red y si usaste Live o un disco virtual. Indicá los pasos y separá los resultados observados de los casos pendientes. Para comprobar persistencia, apagá, desconectá la ISO y arrancá desde el mismo disco virtual.

Para informar un error, [creá un reporte](https://github.com/Arcynox/FuyiOS/issues/new/choose) sin datos personales. Si tiene impacto en la seguridad, consultá [SECURITY.md](../SECURITY.md).
