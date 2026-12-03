# SPEC — OpenXTalk (engine/server) compilando en Haiku OS

## Objetivo
Dejar OpenXTalk compilando y **ejecutando** en la VM de Haiku, empezando por el **server engine** (sin GUI), e instalarlo allí como `oxt-server`. Esta es la fase 1 del port; la GUI nativa (BWindow) queda **fuera** de este encargo.

## Entorno real medido hoy (no supongas otro)
- VM Haiku `R1~beta6 hrev59866+79`, x86_64. Acceso desde la Mac:
  `ssh -i ~/.hermes/ssh/haiku_vm -p 2223 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null user@127.0.0.1`
- `/boot`: 40 GiB totales, **33.1 GiB libres** (bfs).
- Toolchain: **gcc/g++ 15.3.0**, make, git, curl, pkg-config. **Python 3.14.7**.
- **NO existe Python 2.7** (ni el paquete `python27` está en HaikuDepot).
- Instalado ya por Lisa: `curl_devel 8.23.0`. `openssl_devel` presente (headers en `/system/develop/headers/openssl`). `cmake` **no** está instalado (el paquete existe en el depósito).
- Fuente: clon `--depth 1` de `tesla963/OpenXTalk-Beyond` (GPLv3, ~436 MB) en `/boot/home/oxt-beyond`. **Verifica que el clon terminó** antes de usarlo; si está incompleto, reclónalo.
- Copia completa de referencia en la Mac: `~/Documents/github/OpenXTalk-Beyond` (mismo proyecto).

## Muros ya identificados
1. El sistema de build usa **Python 2.7** (`config.py`, `build-*.sh`). `BUILDING.md` lo reconoce y dice que migrar a herramientas actuales está "planned but not done". En Haiku no hay Python 2.7.
2. **No hay plataforma Haiku** en `engine/src` (grep de "haiku" vacío). Solo platform-player/window/surface con backends GTK/X11, Mac y Windows.
3. La GUI depende de GTK/X11 → **fuera de alcance**: solo server engine.

## Entrega 1 (esta sesión, escrita a archivo)
`/Users/tesla369/.hermes/work/haiku-kn/PROPUESTA-oxt-haiku.md` con:
1. **Inventario real de dependencias**: lee `build-*.sh`, `config.py`, `config-*.py` y `engine/Makefile.in`; lista las librerías externas concretas (libcurl, openssl, libxml2, ICU, zlib, libjpeg, libpng, freetype, fontconfig…) con el paquete de HaikuDepot que las provee, o la nota de que no existe.
2. **Tres rutas** con coste, riesgo y verificación:
   - A) migrar `config*.py` a Python 3 + config de plataforma `haiku` server-only.
   - B) build mínimo propio (CMake o Makefile) solo del server engine.
   - C) cross-compile desde macOS con las buildtools de Haiku.
3. **Recomendación** y el criterio medible que la hará verificable.
4. **Plan paso a paso**, con el primer paso que puedas ejecutar hoy.

## Entrega 2 (si el tiempo alcanza)
Empezar la ruta recomendada y dejar constancia de **hasta dónde llegó**, con la salida literal de los comandos.

## Criterio de aceptación (no negociable)
- El binario resultante ejecuta un script `.lc` con `put 6*7` e imprime `42`. Un eco no puede falsificarlo.
- Si no se alcanza, se entrega igual el inventario + propuesta, con los **errores literales** de compilación.

## Reglas que no puedes romper
- **Licencia**: el proyecto es GPLv3. No toques ni un archivo de licencia, no copies código propietario.
- No toques `main` ni hagas push. Trabaja en el clon dentro de la VM, en branch local si hace falta.
- No toques Debian ni la P53. **Solo la VM Haiku.**
- No instales nada en la Mac. En la VM, instala solo paquetes de HaikuDepot que declares antes.
- Nada de force-push ni de borrar directorios.
- **No inventes**: lo que no mediste va como "no verificado".

## Cómo reportar
En el mismo `.md`: archivos tocados con líneas por archivo, la salida **literal** de cada verificación, y qué decidiste por tu cuenta y por qué.

## Anexo A — hechos medidos por Lisa (2-dic, 13:45)

**Clon terminado:** `/boot/home/oxt-beyond`, **611 MB**, `--depth 1` de `tesla963/OpenXTalk-Beyond`. Ya se puede usar.

**Preflight del propio agente Hermes dentro de la VM (dato verificado):**
- gcc/g++ 15.3.0, make, git, `pkg-config`, Python 3.14.7.
- `curl_devel 8.23.0` **instalado por Lisa**. Headers de OpenSSL 3.5 presentes.
- **`png.h` y `jpeglib.h` YA existen** en `/system/develop/headers/` — no busques paquetes para eso.
- Libre en /boot: **33.1 GiB**.
- Corrección del agente: `query -c` no es un `df` en Haiku (opción inválida). Usa `df -h /boot`.

**Problema real de zlib (bloqueante, con causa encontrada):**
- No hay `zlib.h` ni `zlib.pc`; `pkg-config zlib` no encuentra nada.
- El paquete **`/boot/system/packages/zlib_devel-1.3.2-1-x86_64.hpkg` está corrupto**: 34 850 bytes pero sus primeros 4 bytes son `\0\0\0\0` en vez de la firma `hpkg`. El mismo archivo bajado del mirror tiene **el mismo tamaño** y firma correcta.
- Consecuencia: la transacción falla con *«Failed to move file … File or Directory already exists»* y arrastra a **libxml2_devel, sqlite_devel y freetype_devel**, que no llegaron a activarse.
- **Acción pendiente de autorización de jorge**: mover ese hpkg corrupto y reinstalar los cuatro paquetes. **Tú no muevas ni borres nada de `/boot/system/packages`.**
- Mientras se autoriza: continúa con la Entrega 1 y con todo lo que no requiera compilar ni enlazar contra zlib.

## Anexo B — zlib REPARADO y verificado por Lisa (2-dic, 14:05)

Jorge autorizó el hpkg corrupto. Hecho:
1. `zlib_devel-1.3.2-1-x86_64.hpkg` (34 850 bytes con cabecera en ceros) movido a
   `/boot/home/.hermes/work/zlib_devel-CORRUPTO.hpkg`. Ya **no** está en `/boot/system/packages`.
2. `pkgman install -y zlib_devel libxml2_devel sqlite_devel freetype_devel` → **«Changes applied … Done»**.
3. Verificación real (no autoinforme):
   - `/system/develop/headers/zlib.h` existe.
   - `pkg-config --modversion`: **zlib 1.3.2**, **libxml-2.0 2.15.3**, **sqlite3 3.54.1**, **freetype2 26.6.20**.
   - Prueba funcional compilada y ejecutada en la VM: `compress2()` + `uncompress()` sobre la cadena
     `"hola haiku zlib"` → `compress_rc=0`, `uncompress_rc=0`, resultado idéntico, `EXIT=0`.

**Consecuencia:** zlib del sistema está disponible. Puedes usar `use_system_libz=1` o el vendoreado,
como prefieras; ya no es un muro.

**Autorizado explícitamente por jorge:** instala tú `icu74_devel` (y `libpcre_devel`, `giflib_devel`,
`harfbuzz_devel` si decides usarlos del sistema en vez de `thirdparty/`). Declara cada paquete en el
informe antes de instalarlo. Sigue sin tocar nada de `/boot/system/packages` a mano.

**Corrección al SPEC, que es tuya y la acepto:** el build **no** usa `config-*.py` ni `Makefile.in`;
usa **GYP**, y `config.py` corre en Python 3.14 con solo un `SyntaxWarning`. El muro real son los
**14 archivos de `gyp/pylib` con `SyntaxError` en 3.14** (5 críticos para el generador `make`).
Documenta esa corrección en la propuesta como hallazgo propio.
