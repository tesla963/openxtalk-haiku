# PROPUESTA — Port del server engine de OpenXTalk-Beyond a Haiku OS (`oxt-server`)

**Fecha:** 2026-12-02  
**VM objetivo:** `Haiku shredder R1~beta6 hrev59866+79`, `x86_64`, `/boot` con 33.1 GiB libres  
**Fuente en VM:** `/boot/home/oxt-beyond` (clon `--depth 1` de `tesla963/OpenXTalk-Beyond`, 611 MB, commit `63177777`, GPLv3)  
**Alcance:** Fase 1 — únicamente el **server engine** (`engine/engine.gyp:server` -> `server-community` / `oxt-server`, sin GUI/GTK/X11).

---

## 1. Inventario real de dependencias

### 1.1 Sistema de build inspeccionado en `/boot/home/oxt-beyond`
El repositorio **no** usa `engine/Makefile.in` ni `config-*.py`; usa **GYP** (`config.py`, `config.sh`, `common.gypi`, `livecode.gyp`, `config/*.gypi`, `engine/*.gyp`, `prebuilt/*.gyp`, `thirdparty/*/*.gyp`):
- **`config.py`** (893 líneas): ya ejecuta en Python 3.14.7 (`python3 config.py --help` funciona, con solo un `SyntaxWarning` en línea 260).
- **`gyp/pylib/`** (41 archivos `.py`): **14 archivos tienen `SyntaxError` en Python 3.14.7**, incluyendo los 5 necesarios para el generador `make`: `gyp/__init__.py`, `gyp/common.py`, `gyp/input.py`, `gyp/flock_tool.py` y `gyp/generator/make.py`.
- **Toolchain ya instalada en la VM (medida):**
  - `gcc` / `g++` **15.3.0**, `make`, `git`, `pkg-config`, `cmake` **4.5.0**, `perl` **v5.42.2**, `bison`, `flex`, `unzip`, `zip`, Python **3.14.7**.
  - **No existe Python 2.7** en HaikuDepot.
- **Mecanismo interno de librerías:** `config/thirdparty.gypi` define switches `use_system_lib*` (por defecto `0`, compilando desde `thirdparty/`), mientras `prebuilt/lib{icu,openssl,curl}.gyp` esperan librerías precompiladas en `prebuilt/lib/<os>/<arch>/` o librerías del sistema.

### 1.2 Dependencias del server engine (`engine/engine.gyp:server` -> `engine/kernel-server.gyp`)

Componentes internos obligatorios del grafo de `server`:
- `engine/kernel-server.gyp:kernel-server` (~576 `.cpp` en `engine/engine-sources.gypi`, con `src/srvposix.cpp`, `src/srvmain.cpp`, `src/srvcgi.cpp`, `src/mode_server.cpp`, `src/player-srv-stubs.cpp`)
- `libfoundation/libfoundation.gyp:libFoundation`
- `libgraphics/libgraphics.gyp:libGraphics`
- `libscript/libscript.gyp:libScript` + `stdscript`
- `engine/lcb-modules.gyp:engine_lcb_modules` (requiere compilar primero `toolchain/lc-compile` en bootstrap de 3 etapas)
- `engine/engine-common.gyp:quicktime_stubs` + utilidades Perl (`util/encode_version.pl`, `util/decode_prebuilt_version.pl`, `util/weak_stub_maker.pl`)

### 1.3 Librerías externas y estado real en Haiku / HaikuDepot

| Librería | Quién la exige | Versión upstream (`prebuilt/versions` / `thirdparty/`) | Paquete HaikuDepot (`_devel`) | Estado real medido en la VM |
|---|---|---|---|---|
| **libcurl** | `kernel-server` (`prebuilt/libcurl.gyp`) | 8.22.0 | `curl_devel` | **Instalado** (`8.23.0`, `pkg-config libcurl` OK) |
| **OpenSSL** (`libssl`, `libcrypto`) | `kernel-server`, `libcurl` (`prebuilt/libopenssl.gyp`) | 3.5.9 | `openssl3_devel` | **Instalado** (headers en `/system/develop/headers/openssl`, `pkg-config openssl/libssl/libcrypto` OK) |
| **libffi** | `libFoundation`, `libScript`, `lc-compile` | vendoreada en `thirdparty/libffi` | `libffi_devel` | **Instalado** (`pkg-config libffi` OK) |
| **libpng** | `kernel-server`, `libGraphics` | vendoreada en `thirdparty/libpng` | `libpng16_devel` | **Instalado** (`png.h` presente, `pkg-config libpng16` OK) |
| **libjpeg** | `kernel-server`, `libGraphics` | vendoreada en `thirdparty/libjpeg` | `libjpeg_turbo_devel` | **Instalado** (`jpeglib.h` presente, `pkg-config libjpeg` OK) |
| **ICU** (`libicuuc`, `libicui18n`, `libicudata`) | `libFoundation` (`prebuilt/libicu.gyp`) | 78.3 | `icu74_devel` (runtime `icu74` ya instalado) | **Disponible en HaikuDepot** (no instalado aún) |
| **zlib** | `kernel-server`, `libFoundation` | vendoreada en `thirdparty/libz` | `zlib_devel` | **Instalado y verificado** (Anexo B: `zlib_devel` reparado y validado con prueba real `compress2/uncompress`, `EXIT=0`; `use_system_libz=1` en `config/haiku.gypi`). |
| **libpcre** | `kernel-server` | vendoreada en `thirdparty/libpcre` | `libpcre_devel` (runtime `libpcre` instalado) | **Disponible en HaikuDepot** o compilar `thirdparty/libpcre` |
| **giflib** | `kernel-server`, `libGraphics` | vendoreada en `thirdparty/libgif` | `giflib_devel` (runtime `giflib` instalado) | **Disponible en HaikuDepot** o compilar `thirdparty/libgif` |
| **libskia** | `libGraphics` | vendoreada en `thirdparty/libskia` | **No existe en HaikuDepot** | Debe compilarse desde `thirdparty/libskia/` |
| **libcairo** | `kernel-server` solo si `OS == "linux"` | vendoreada en `thirdparty/libcairo` | `cairo_devel` (runtime `cairo` instalado) | Disponible en HaikuDepot (evitable en Haiku server-only si se prescinde de backend X11/GTK) |
| **freetype** | `libGraphics` (Android/Emscripten) / Pango | vendoreada en `thirdparty/libfreetype` | `freetype_devel` | **Instalado** (Anexo B) |
| **fontconfig** | Linux text layout (`lnxflst.cpp`) | headers Linux | `fontconfig_devel` | Disponible en HaikuDepot (no instalado) |
| **harfbuzz** | `libGraphics` (Android/Emscripten) | vendoreada en `thirdparty/libharfbuzz` | `harfbuzz_devel` | Disponible en HaikuDepot o `thirdparty/libharfbuzz` |
| **pango** | Solo macros `PANGO_ENABLE_*` en Linux | headers Linux | `pango_devel` | Disponible en HaikuDepot (GUI/texto Linux; fuera de alcance idealmente) |
| **libxml2 / libxslt** | Externals `revxml` (no `server` core) | vendoreadas en `thirdparty/libxml`, `libxslt` | `libxml2_devel`, `libxslt_devel` | `libxml2_devel` **instalado** (Anexo B); no requerido para el binario mínimo `server` |
| **sqlite3** | External `revdb/dbsqlite` (no `server` core) | vendoreada en `thirdparty/libsqlite` | `sqlite_devel` | **Instalado** (Anexo B); no requerido para `server` |
| **libzip** | External `revzip` (no `server` core) | vendoreada en `thirdparty/libzip` | `libzip_devel` | Disponible en HaikuDepot; no requerido para `server` |
| **expat** | Android/Skia auxiliar | vendoreada en `thirdparty/libexpat` | `expat_devel` | Disponible en HaikuDepot |

---

## 2. Evaluación de las 3 rutas

### Ruta A — Migrar `config.py` + `gyp/pylib` a Python 3 + plataforma `haiku-x86_64` server-only
- **Qué implica:**
  1. Portar a Python 3.14 los 5 archivos de `gyp/pylib` usados por el generador `make` (`__init__.py`, `common.py`, `input.py`, `flock_tool.py`, `generator/make.py`) y ajustar `config.sh` para usar `python3`.
  2. Añadir `haiku-x86_64` a `config.py`, `config/target_os.gypi`, `config/arch.gypi`, creando `config/haiku.gypi` y `config/haiku-settings.gypi` (server-only, usando `curl`/`openssl3`/`libffi`/`libpng`/`libjpeg`/`icu74` del sistema + `thirdparty/libz`, `libpcre`, `libgif`, `libskia` compilados desde fuente).
  3. Adaptar `#ifdef` de C++ en `libFoundation`, `libGraphics`, `libScript`, `lc-compile` y `engine/src` para `__HAIKU__` (`-lnetwork`, `-lbsd`, `dlopen` en `libroot`, sin `-ldl`/`-lrt` de Linux).
  4. Compilar solo `make -C build-haiku-x86_64/livecode server`.
- **Coste:** **Bajo-Medio** para el sistema de build (1–2 h); **Medio** para el port C++ (1–3 días según errores de GCC 15.3.0 y `libskia`).
- **Riesgo:** **Medio.** Reutiliza intacto el grafo de ~1,000 archivos, las 3 etapas bootstrap de `lc-compile` y los scripts Perl. No depende de `zlib_devel` del sistema si usa `thirdparty/libz`.
- **Verificación:**
  1. `python3 config.py --platform haiku-x86_64` termina con `EXIT=0` y genera `build-haiku-x86_64/livecode/Makefile`.
  2. `make -C build-haiku-x86_64/livecode server` produce `server-community`.
  3. `./oxt-server test.lc` (con `<?lc put 6*7 ?>`) imprime `42` y `EXIT=0`.

### Ruta B — Build mínimo propio (CMake o Makefile) solo del server engine
- **Qué implica:** Escribir desde cero `CMakeLists.txt` o `Makefile` para `libFoundation`, `libGraphics` (incluyendo `thirdparty/libskia` con sus flags SIMD), `libScript`, `stdscript`, `lc-compile` (3 etapas bootstrap + `grammar.g`), `engine_lcb_modules.cpp`, `encode_version.pl` y `kernel-server` (~576 `.cpp`).
- **Coste:** **Alto** (3–5 días solo para replicar el grafo de build y las reglas de generación de código, más el mismo esfuerzo de port C++ que Ruta A).
- **Riesgo:** **Alto.** Alta probabilidad de omitir defines/archivos críticos (`MODE_SERVER`, `UCHAR_TYPE=uint16_t`, `engine_lcb_modules.cpp`) y divergencia total frente a upstream.
- **Verificación:** `cmake -B build && cmake --build build --target oxt-server` y ejecutar `put 6*7` -> `42`.

### Ruta C — Cross-compile desde macOS con buildtools de Haiku
- **Qué implica:** Compilar/instalar en macOS ARM64 las `buildtools` de Haiku (binutils + GCC `x86_64-unknown-haiku`), construir un sysroot completo con headers/libs de HaikuPorts y compilar en la Mac para copiar el binario a la VM.
- **Coste:** **Muy alto** (varios días de setup de toolchain + sysroot + mismos cambios de GYP/Python 3 y C++).
- **Riesgo:** **Bloqueado por regla del SPEC** (*«No instales nada en la Mac»*). Además no elimina el port de `config.py`/`gyp` ni los `#ifdef` de C++.
- **Verificación:** No aplicable bajo las restricciones actuales del SPEC.

---

## 3. Recomendación y criterio medible

**Ruta recomendada: Ruta A** (GYP en Python 3 + plataforma `haiku-x86_64` server-only compilando nativamente dentro de la VM Haiku).

**Por qué:**
1. `config.py` ya corre en Python 3.14 y solo 5 archivos de `gyp/pylib` bloquean el generador `make`.
2. Aprovecha todo el grafo real de `engine/kernel-server.gyp`, `lc-compile` (3 etapas) y `thirdparty/libskia` sin reescribir ~1,000 reglas.
3. Permite compilar `thirdparty/libz` en local (`use_system_libz=0`), desacoplándonos del `zlib_devel` corrupto hasta que Jorge autorice repararlo.
4. Cumple todas las reglas del SPEC (nada instalado en la Mac, trabajo en branch local dentro de la VM).

**Criterio medible de aceptación:**
- Hito 1 (build system, sin compilar): `python3 config.py --platform haiku-x86_64` -> `EXIT=0` y generación de `build-haiku-x86_64/livecode/Makefile` con target `server`.
- Hito 2 (compilación): `make -C build-haiku-x86_64/livecode server` -> binario ELF Haiku `server-community` instalado como `oxt-server`.
- Hito 3 (aceptación final): `oxt-server /tmp/test.lc` con `<?lc put 6*7 ?>` imprime exactamente `42` con `EXIT=0`.

---

## 4. Plan paso a paso

1. **[Ejecutable hoy, sin compilar ni tocar `/boot/system/packages`]** Crear rama local `haiku-server-port` en `/boot/home/oxt-beyond`, migrar a Python 3.14 los archivos de `gyp/pylib` requeridos por el generador `make`, añadir plataforma `haiku-x86_64` (`config.py`, `config/target_os.gypi`, `config/arch.gypi`, `config/haiku.gypi`, `config/haiku-settings.gypi`) y verificar que `python3 config.py --platform haiku-x86_64` genere los Makefiles reales.
2. **[Requiere autorización de Jorge para instalar `icu74_devel` — y opcionalmente reparar `zlib_devel`]** Declarar e instalar `icu74_devel` en HaikuDepot (y configurar `prebuilt/libicu.gyp`, `prebuilt/libcurl.gyp`, `prebuilt/libopenssl.gyp` para `OS == "haiku"` usando librerías del sistema).
3. Compilar `thirdparty/libz`, `libpcre`, `libgif`, `libskia` (y `lc-compile` stage1->stage3) en Haiku, resolviendo `#ifdef` de GCC 15.3.0 / `__HAIKU__`.
4. Compilar `libFoundation`, `libGraphics`, `libScript`, `kernel-server` y enlazar `server-community` con `-lnetwork` y `-lbsd`.
5. Instalar el binario como `oxt-server` en `/boot/home/config/non-packaged/bin/oxt-server` y validar `put 6*7` -> `42`.

---

## 5. Entrega 2 — Avance ejecutado hoy (Hito 1 COMPLETADO)

**Rama local en `/boot/home/oxt-beyond`:** `haiku-server-port` (creada desde `63177777`; `main` intacto, sin push, sin instalar paquetes aún).

### 5.1 Archivos tocados y creados (con líneas cambiadas)

Salida literal de `git diff --stat`:
```text
 config.py                            |  20 ++++--
 config/arch.gypi                     |   8 ++-
 config/crosscompile.gypi             |   2 +-
 config/target_os.gypi                |   9 +++
 gyp/pylib/gyp/__init__.py            |  22 +++----
 gyp/pylib/gyp/common.py              |  13 ++--
 gyp/pylib/gyp/flock_tool.py          |   2 +-
 gyp/pylib/gyp/generator/make.py      |  58 ++++++++---------
 gyp/pylib/gyp/input.py               | 119 +++++++++++++++++------------------
 gyp/pylib/gyp/simple_copy.py         |   6 +-
 gyp/pylib/gyp/xcode_emulation.py     |  21 +++----
 livecode.gyp                         |  38 +++++------
 prebuilt/libicu.gyp                  |  10 +++
 prebuilt/thirdparty.gyp              |   6 ++
 thirdparty/libffi/libffi.gyp         |   8 +++
 thirdparty/libopenssl/libopenssl.gyp |   2 +-
 16 files changed, 195 insertions(+), 149 deletions(-)
```

Archivos nuevos creados:
- `config/haiku.gypi` (23 líneas): `output_dir`, herramientas binutils y `use_system_lib{curl,openssl,ffi,png,jpeg,z}=1`.
- `config/haiku-settings.gypi` (57 líneas): sufijos ELF/POSIX, `_HAIKU`, `_SERVER`, `_HAIKU_SERVER`, `TARGET_PLATFORM_POSIX`, `-fPIC -fno-strict-aliasing -fvisibility=hidden`, `-std=c++11 -fno-exceptions -fno-rtti`.

### 5.2 Salida literal de la verificación del Hito 1

Comando ejecutado dentro de la VM Haiku:
```bash
cd /boot/home/oxt-beyond && python3 config.py --platform haiku-x86_64
```

Salida literal:
```text
CC=cc
CXX=c++
AR=ar
LINK=c++
OBJCOPY=objcopy
OBJDUMP=objdump
STRIP=strip
LD=c++
gyp --format make-linux --depth . --generator-output build-haiku-x86_64/livecode -DOS=haiku -Dbuild_edition=community -Duniform_arch=x86_64 -Dtarget_arch=x86_64
EXIT=0
```
*(Con 16 `SyntaxWarning: "\." is an invalid escape sequence` no bloqueantes al evaluar expresiones regulares dentro de `.gypi`.)*

Artefactos generados verificados en `/boot/home/oxt-beyond/build-haiku-x86_64/livecode/`:
- `Makefile` (53 289 bytes), `LiveCode-all.target.mk`, `default.target.mk`
- `engine/server.target.mk`, `engine/kernel-server.target.mk`, `engine/engine_lcb_modules.target.mk`, `engine/engine.Makefile`
- Subdirectorios generados: `engine/`, `libfoundation/`, `libgraphics/`, `libscript/`, `toolchain/`, `thirdparty/`, `prebuilt/`, `util/`.

### 5.3 Decisiones tomadas por cuenta propia y por qué

1. **Portar los 7 archivos de `gyp/pylib/gyp/` usados por `make-linux` a Python 3.14** en vez de instalar `gyp-next` externo: mantiene el build 100% autocontenido dentro del clon sin añadir dependencias en Python.
2. **Hacer `livecode.gyp` server-only para `OS == "haiku"`** (`LiveCode-all` -> solo `engine/engine.gyp:server`) y habilitar el dummy `revsecurity` en `thirdparty/libopenssl/libopenssl.gyp:318`: evita arrastrar `extensions/`, `development`, `standalone`, `installer` y JDK durante la fase 1.
3. **Configurar `thirdparty/libffi/libffi.gyp` para enlazar `-lffi` del sistema en `haiku`**: `libffi_devel` ya está instalado y verificado por `pkg-config`.
4. **Activar `use_system_libz: 1` en `config/haiku.gypi`** tras la confirmación del Anexo B (`zlib_devel` operativo).

### 5.4 Estado actual y siguiente paso exacto (Hito 2)

- **Alcanzado hoy:** Hito 1 completado (`EXIT=0`, Makefiles generados nativamente en Haiku con Python 3.14.7). **No se ha iniciado todavía la compilación C++** (`make server` no ejecutado aún).
- **Paquetes HaikuDepot declarados para instalar en Hito 2:** `icu74_devel` (obligatorio para `libFoundation`) y, opcionalmente si se usan del sistema en lugar de `thirdparty/`, `giflib_devel` y `libpcre_devel`.
- **Siguiente paso:** instalar `icu74_devel`, añadir los bloques `toolset_os == "haiku"` de linkado del sistema en `prebuilt/lib{icu,curl,openssl}.gyp` y `prebuilt/thirdparty.gyp`, y lanzar `make -C build-haiku-x86_64/livecode server` para recoger los primeros errores reales de compilación C++ en Haiku/GCC 15.3.0.
