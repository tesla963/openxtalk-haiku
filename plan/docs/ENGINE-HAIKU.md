# ENGINE-HAIKU.md — OpenXTalk-Beyond `server-community` en Haiku OS x86_64

- **Fecha:** 2026-12-02
- **Entorno VM:** Haiku OS `R1~beta6 hrev59866+79` (`x86_64`), GCC/G++ `15.3.0`, Python `3.14.7`
- **Repositorio en VM:** `/boot/home/oxt-beyond` (rama local `haiku-server-port`, sin `git push`)
- **Estado:** **CUMPLIDO** — `out/Debug/server-community` enlazado (`EXIT=0`) y ejecutado nativamente en Haiku; `<?lc put 6*7 ?>` imprime `42` con `EXIT=0` (3 ejecuciones consecutivas verificadas).

---

## 1. Paquetes `_devel` del sistema instalados en esta ronda (HaikuDepot)

Declarados e instalados en Haiku OS (autorización del Anexo B):

| Paquete | Versión instalada | Uso |
|---|---|---|
| `giflib_devel` | `5.2.2-1` | `-lgif` en `prebuilt/thirdparty.gyp` |
| `libpcre_devel` | `8.45-3` | `-lpcre` y `-lpcre16` en `prebuilt/thirdparty.gyp` |
| `expat_devel` | `2.11.0-1` | `-lexpat` en `prebuilt/thirdparty.gyp` |

---

## 2. Parches aplicados en esta ronda

### 2.1. Muros iniciales (sysdefs, graphics, fuentes headless)
- **`engine/src/sysdefs.h`**: añadida rama `_HAIKU_SERVER` en detección de compilador/POSIX (junto a `_LINUX_SERVER`) y excluido `_HAIKU_SERVER` de las ramas GDK (líneas 744 y 818).
- **`libgraphics/include/graphics.h`**: añadido `defined(_HAIKU)` al bloque `kMCGPixelFormatRGBA` para definir `kMCGPixelFormatNative`.
- **`engine/src/graphics_util.h`**: añadido `_HAIKU_SERVER` en `MCFontStructToMCGFont`.
- **`engine/src/srvflst.h`** *(nuevo)*: definición headless de `MCFontStruct` y `MCFontlist` para servidor sin X11/GTK/Fontconfig.

### 2.2. Librerías de enlace y Skia en Haiku
- **`prebuilt/libcurl.gyp`**: en `OS == "haiku"`, `-lcurl`.
- **`prebuilt/libopenssl.gyp`**: en `OS == "haiku"`, `-lssl -lcrypto`.
- **`prebuilt/thirdparty.gyp`**: en `OS == "haiku"`, `-lz`, `-lgif`, `-ljpeg`, `-lpng16`, `-lpcre`, `-lpcre16`, `-lexpat`, y dependencia directa a `thirdparty/libskia/libskia.gyp:libskia`.
- **`libfoundation/libfoundation.gyp`**: añadidos `-liconv -lnetwork -lbsd -lfreetype` para Haiku.
- **`thirdparty/libskia/src/core/SkSmallAllocator.h`**: movido `#include <cstddef>` fuera de `namespace { }` (evita ambigüedad `<unnamed>::std` en GCC 15).
- **`thirdparty/libskia/include/core/SkPreConfig.h`**: añadido `|| defined(__HAIKU__)` a la rama `SK_BUILD_FOR_UNIX`.
- **`thirdparty/libskia/libskia.gyp`**: rama `toolset_os == "haiku"` con `/boot/system/develop/headers/freetype2` y exclusión de fuentes fontconfig / `*_none.cpp`.

### 2.3. Motor `kernel-server` y backend POSIX headless para Haiku
- **`engine/engine.gyp`**: añadido `'server_mode': 1` en el target `server`.
- **`engine/engine-sources.gypi`**: excluidos archivos GUI/OpenGL ES/`srvwindows.cpp` en Haiku; habilitado `src/srvposix.cpp` y añadido `src/haiku-server-system.cpp`.
- **`engine/src/haiku-server-system.cpp`** *(nuevo)*:
  - `MCHaikuSystem` (`MCSystemInterface` POSIX completo: `IO_stdin`/`IO_stdout`/`IO_stderr`, `MCHaikuStdioFileHandle` con manejo correcto de EOF en `Read()` y `fflush()` en `Close()`, `FileExists`/`FolderExists`, `ResolvePath`, `ListFolderEntries`, `GetTemporaryFileName`, `GetEnv`/`SetEnv`, `GetCurrentFolder`/`SetCurrentFolder`, `GetCurrentTime`, etc.).
  - `MCHaikuNullRawClipboard` (subclase mínima no-nula de `MCRawClipboard` para evitar desreferencia nula en `MCClipboard::CreateSystemDragboard()`).
  - Stubs headless de servidor para tema (`MCPlatformGetControlThemePropColor/Font`), texto de plataforma (`MCGPlatformInitialize/Finalize`, `MCGContextDrawPlatformText`, `__MCGContextMeasurePlatformText`, `MCGContextMeasurePlatformTextImageBounds`), `SkFontMgr::Factory()` (devuelve `NULL`, activando el fallback oficial `SkEmptyFontMgr` de Skia), `s_factory_list = NULL`, `MCS_getdatetimelocale()` (devuelve `g_basic_locale`) y `curtime`.
- **`engine/src/notify.cpp`**: habilitados pthreads para `_HAIKU_SERVER`.
- **`engine/src/opensslsocket.cpp`**: `socklen_t` nativo en Haiku.
- **`engine/src/foundation-legacy.cpp`**: añadido `_HAIKU_SERVER`.
- **`engine/src/sysspec.cpp`**: añadido `_HAIKU_SERVER` (incluyendo `MCS_getsystemlocale()`).
- **`engine/src/sysunxdate.cpp`**: declaración `extern "C" time_t timegm(struct tm *);` en Haiku.
- **`engine/src/sysunxnetwork.cpp`**: `#include <bsd/ifaddrs.h>` con `_DEFAULT_SOURCE`.
- **`engine/src/socket_resolve.cpp`**: añadido `_HAIKU_SERVER`.
- **`engine/src/srvcgi.cpp`**: evitada redeclaración de `strndup` en Haiku.
- **`engine/src/globals.cpp`**: habilitadas tablas `MCctypetable`/`MClowercasingtable`/`MCuppercasingtable` en `_HAIKU_SERVER`.

### 2.4. Hallazgo crítico en tiempo de ejecución (Haiku `dlopen(NULL)` / `RTLD_DEFAULT`)
- En Haiku (`/boot/system/develop/headers/posix/dlfcn.h:20`), `#define RTLD_DEFAULT ((void*)0)`. Al ejecutar `MCScriptInitialize()` -> `MCSLibraryCreateWithAddress()`, `dlopen(NULL, RTLD_LAZY)` devolvía `RTLD_DEFAULT` (`nullptr`), provocando que `MCScriptInitialize()` devolviera `false` (`EXIT=255`).
- **`libfoundation/src/system-library-linux.hpp`**: en `#if defined(__HAIKU__)`, cuando `dlopen()` devuelve `nullptr` para el ejecutable principal, se asigna el centinela no-nulo `(void*)(intptr_t)-2` (que no llama `dlclose` en el destructor y delega `LookupSymbol()` a `dlsym(RTLD_DEFAULT, ...)`).

---

## 3. Salidas literales por paso

### 3.1. Enlace final de `out/Debug/server-community` (`make -C build-haiku-x86_64/livecode -j2 out/Debug/server-community`)

```text
MAKE_EXIT=0
  CXX(target) out/Debug/obj.target/kernel-server/engine/src/haiku-server-system.o
  AR(target) out/Debug/obj.target/engine/libkernel-server.a
  LINK(target) out/Debug/server-community
make: Leaving directory '/boot/home/oxt-beyond/build-haiku-x86_64/livecode'
```

### 3.2. Artefactos compilados en Haiku

```text
-rw-r--r-- 1 user root 145928776 Dec  2 16:56 build-haiku-x86_64/livecode/out/Debug/obj.target/engine/libkernel-server.a
-rw-r--r-- 1 user root   6568336 Dec  2 16:17 build-haiku-x86_64/livecode/out/Debug/obj.target/libgraphics/libGraphics.a
-rw-r--r-- 1 user root 264795020 Dec  2 16:01 build-haiku-x86_64/livecode/out/Debug/obj.target/thirdparty/libskia/libskia.a
-rwxr-xr-x 1 user root 224073472 Dec  2 16:56 build-haiku-x86_64/livecode/out/Debug/server-community
```

Tipo de binario (`file`):
```text
build-haiku-x86_64/livecode/out/Debug/server-community: ELF 64-bit LSB shared object, x86-64, version 1 (SYSV), dynamically linked, with debug_info, not stripped
```

### 3.3. Prueba de aceptación (`<?lc put 6*7 ?>`) y prueba extendida (`platform` / `version`)

```text
=== TEST 1: put 6*7 (stdout only) ===
42
TEST1_EXIT=0
TEST1_STDERR:
[71750] Graphic object count = 0
=== TEST 2: platform/version (stdout only) ===
42
platform=Linux
version=9.7.1-BeyondEngine
TEST2_EXIT=0
TEST2_STDERR:
[71752] Graphic object count = 0
```

### 3.4. Verificación de reproducibilidad (3 ejecuciones consecutivas)

```text
=== 3x REPRO ===
RUN 1: output=[42] EXIT=0
RUN 2: output=[42] EXIT=0
RUN 3: output=[42] EXIT=0
```

---

## 4. Notas y detalles pendientes (no bloqueantes)

1. **Mensaje de debug en `stderr`:** en build `Debug`, `libGraphics` imprime `[<pid>] Graphic object count = 0` en `stderr` al cerrar el proceso (`stdout` queda limpio con `42`). Un build `Release` (o desactivar el conteo de debug) elimina esa línea de `stderr` y reduce el tamaño del binario (~224 MB con `debug_info` sin strip).
2. **`the platform` reporta `Linux`:** en `TEST 2`, `the platform` devuelve `Linux` porque el target server de Haiku reutiliza la rama POSIX/Linux en `MCPlatform` / `the platform`. Si se desea que devuelva `Haiku`, puede ajustarse en la propiedad `P_PLATFORM` del motor en una ronda posterior.
3. **Estado de Git en la VM:** rama `haiku-server-port`, 43 archivos modificados (`+455/-211`), 4 archivos nuevos (`config/haiku.gypi`, `config/haiku-settings.gypi`, `engine/src/haiku-server-system.cpp`, `engine/src/srvflst.h`), sin `git push` y sin tocar `main`.
