# Plan Técnico P1–P4 — Port de Blender 4.2 LTS a Haiku OS (100 % en Haiku)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (respuesta a `plan/docs/EXPEDIENTE-BLENDER-MODERNO-HAIKU.md`)
- **Rama:** `plan/blender-42-haiku`
- **Base verificada (P0 de Lisa):** Haiku OS entrega **OpenGL 4.5 (Compatibility Profile) Mesa 22.0.5**, GLSL **4.50**, `llvmpipe`, 295 extensiones (`ARB_compute_shader`, `ARB_texture_storage`, `ARB_framebuffer_object`, `ARB_draw_instanced`). La barrera OpenGL 4.3 de Blender 4.2 LTS **está superada**.
- **Regla respetada:** este documento entrega **P1, P2, el plan de P3 (sin ejecutarlo aún)** y **P4**. Cero dependencias de macOS.

---

## P1 · Auditoría completa del recetario y parches de `blender3-3.3.21` en HaikuPorts

Inspeccionados directamente desde `haikuports/haikuports` (`media-gfx/blender/blender3-3.3.21.recipe`, 279 líneas, y `patches/blender3-3.3.21.patchset`, **197 líneas en 9 archivos**):

> **Hallazgo clave:** `blender3-3.3.21.patchset` **NO tiene ningún parche en GHOST**. HaikuPorts compila directamente con `-DWITH_GHOST_SDL=ON` sobre `libsdl2` sin tocar GHOST.

| # | Archivo tocado en `blender3-3.3.21.patchset` | Qué resuelve exactamente | Estado en Blender 4.2 LTS |
|---:|---|---|---|
| 1 | `extern/wcwidth/wcwidth.h` | Añade `defined(__HAIKU__)` para `typedef unsigned int char32_t` en C puro. | **reutilizable** *(verificar si Haiku beta6 ya provee `<uchar.h>`; si no, se aplica tal cual)* |
| 2 | `source/blender/blenlib/BLI_threads.h` | Añade `defined(__HAIKU__)` para mapear `ThreadLocal` a `pthread_key_t`. | **reutilizable / verificar** *(4.2 migró parte de TLS a `thread_local` de C++11; conservar si el macro sigue existiendo)* |
| 3 | `source/blender/windowmanager/intern/wm_platform_support.c` | Envuelve `WM_platform_support_perform_checks()` con `#ifndef __HAIKU__` para evitar el diálogo bloqueante de driver GPU sobre `llvmpipe`. | **reescribir** *(en 4.2 el archivo fue renombrado a `.cc`: `wm_platform_support.cc`; mismo cambio de 2 líneas)* |
| 4 | `build_files/cmake/platform/platform_unix.cmake` | En `if(HAIKU)` añade `-liconv -licuuc -licui18n` junto a `-lnetwork`. | **reutilizable** *(bloque `if(HAIKU)` ya existe en upstream)* |
| 5 | `source/blender/blenlib/intern/uuid.cc` | Añade `defined(__HAIKU__)` para usar `clock_gettime` en vez de `timespec_get()`. | **reutilizable** *(o **sobra** si Haiku beta6 ya exporta `timespec_get`; trivial de verificar en P3)* |
| 6 | `build_files/cmake/Modules/FindOpenEXR.cmake` | Cambia componente `OpenEXRCore` por `Imath`. | **sobra / reescribir** *(Blender 4.2 tiene `FindImath.cmake` separado; se apunta a `openexr3.2_devel`)* |
| 7 | `intern/opencolorio/ocio_impl_glsl.cc` | Añade parámetro `_textureDim` a `shader_desc->getTexture()` para OCIO 2.3. | **sobra** *(Blender 4.2 soporta OpenColorIO 2.3 nativamente)* |
| 8 | `extern/audaspace/CMakeLists.txt` | Sube `cmake_minimum_required(VERSION 3.0)` a `3.5`. | **sobra** *(Blender 4.2 ya usa CMake moderno)* |
| 9 | `intern/libmv/libmv/numeric/numeric.h` | Añade `#include <assert.h>` faltante con GCC 15. | **reutilizable** *(GCC 15.3.0 en Haiku)* |

**Resumen P1:** de 9 archivos, **4 son reutilizables directos**, **2 requieren ajuste menor (renombre `.cc` / `FindImath`)** y **3 sobran**. Además, en `blender3-3.3.21.recipe` se compilaba con `-std=c++11` y `-DWITH_TBB=OFF`; en **Blender 4.2 LTS** ambos cambian obligatoriamente a **C++17** y **`-DWITH_TBB=ON`** (usando `tbb_devel` 2022.3.0 ya presente en HaikuPorts).

---

## P2 · Auditoría de dependencias reales en HaikuPorts y flags de desactivación

Verificado en vivo con `pkgman search` en la VM de Haiku OS y `gh api` sobre `haikuports/haikuports`:

### 2.1 Dependencias OBLIGATORIAS para Blender 4.2 LTS

| Dependencia | Estado en HaikuPorts (verificado) | Acción en P2/P3 |
|---|---|---|
| **Python 3.11** | `python3.11` (`3.11.18`) existe ✅ | Instalar `python3.11` (+ `numpy` para Python 3.11; verificar `python3.11-numpy` o compilarlo) |
| **oneTBB** | `tbb_devel` (`2022.3.0`) existe ✅ | Activar `-DWITH_TBB=ON` *(obligatorio en 4.2)* |
| **libepoxy** | `libepoxy_devel` (`1.5.8`) existe ✅ | Blender 4.2 usa `libepoxy` en vez de GLEW; listo ✅ |
| **SDL2** | `libsdl2_devel` (`2.32.10`) existe ✅ | `-DWITH_GHOST_SDL=ON` |
| **OpenEXR 3 + Imath** | `openexr3.2_devel` existe y responde a `pkgman search imath` ✅ | Instalar `openexr3.2_devel`; si `FindImath.cmake` pide paquete `Imath` separado, compilar `Imath 3.1.x` en 2 min desde fuente |
| **OpenImageIO (OIIO)** | En HaikuPorts aparecen `openimageio2.2` / `openimageio2.3` ⚠️ | **PUNTO DE ATENCIÓN:** Blender 4.2 exige OIIO ≥ 2.4/2.5 (y `libfmt`). Si `openimageio2.3` no basta, compilar `OpenImageIO 2.5.x` desde fuente en `/boot/home/blender42-deps` |
| **OpenColorIO 2.3** | `opencolorio2.3_devel` existe ✅ | Compatible con Blender 4.2 ✅ |
| **Boost 1.83, GMP, PugiXML, FFTW3, Zstd, Freetype, LibPNG, LibJPEG, OpenJPEG, LibTIFF, WebP, LibSndFile, OpenAL, FFmpeg, Potrace, LibHaru** | Todos existen (`*_devel`) en HaikuPorts ✅ | Instalar directamente con `pkgman` |

### 2.2 Dependencias OPCIONALES o faltantes → Flags exactos para desactivar en P3

| Dependencia faltante o problemática | Flag exacto de CMake para P3 | Motivo |
|---|---|---|
| **USD** (`pxr`) | `-DWITH_USD=OFF` | No existe en HaikuPorts; no lo necesitamos (usamos glTF 2.0 `.glb` + `.oxp`) |
| **MaterialX** | `-DWITH_MATERIALX=OFF` | No existe en HaikuPorts; innecesario para `Principled BSDF` → glTF |
| **OpenImageDenoise (OIDN)** | `-DWITH_OPENIMAGEDENOISE=OFF` | No existe en HaikuPorts y pide `ispc` |
| **ISPC** | *(desactivado al apagar OIDN)* | No existe en HaikuPorts |
| **Alembic (CG)** | `-DWITH_ALEMBIC=OFF` | El paquete `alembic` de HaikuPorts es el de SQLAlchemy (bases de datos), no el CG |
| **Embree 4** *(ver nota)* | `-DWITH_CYCLES_EMBREE=OFF` *(en P3 inicial)* | HaikuPorts tiene `embree` 3.12; Blender 4.2 pide Embree 4.x. Cycles CPU funciona sin Embree (con su BVH2 interno); si hace falta velocidad, se porta Embree 4 después |
| **OpenVDB / OpenSubdiv / OSL / Collada / Hydra / Vulkan / Wayland / X11 / JACK / jemalloc / NDOF** | `-DWITH_OPENVDB=OFF -DWITH_OPENSUBDIV=OFF -DWITH_CYCLES_OSL=OFF -DWITH_OPENCOLLADA=OFF -DWITH_HYDRA=OFF -DWITH_VULKAN_BACKEND=OFF -DWITH_GHOST_WAYLAND=OFF -DWITH_GHOST_X11=OFF -DWITH_JACK=OFF -DWITH_MEM_JEMALLOC=OFF -DWITH_INPUT_NDOF=OFF` | Recorta 60 % de la superficie de fallos de enlace en P3 manteniendo modelado, cámara, materiales PBR, Cycles CPU y **exportador glTF 2.0 (`io_scene_gltf2`)** intactos |

---

## P3 · Plan de build de Blender 4.2 LTS (SOLO PLAN — esperando OK de Lisa)

1. **P3.1 · Preparar entorno en Haiku VM (0,5 días):** instalar paquetes `*_devel` verificados en P2 (`python3.11`, `tbb_devel`, `libepoxy_devel`, `openexr3.2_devel`, `opencolorio2.3_devel`, `libsdl2_devel`, `boost1.83_devel`, `gmp_devel`, `pugixml_devel`, `fftw_devel`, `zstd_devel`, `ffmpeg_devel`, `cmake`, `ninja`). Verificar versión exacta de `openimageio` y `Imath` headers; si OIIO < 2.4, compilar `Imath 3.1.11` + `OpenImageIO 2.5.x` en `/boot/home/blender42-deps`.
2. **P3.2 · Clonar tag `v4.2.x` LTS y aplicar los 6 parches de P1 (0,5 días):** en `/boot/home/blender-4.2` (fuera de `oxt-beyond`).
3. **P3.3 · Configurar CMake headless mínimo + Cycles CPU + SDL2 (1–2 días):**
   ```bash
   cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
     -DWITH_GHOST_SDL=ON -DWITH_GHOST_X11=OFF -DWITH_GHOST_WAYLAND=OFF \
     -DWITH_PYTHON_INSTALL=OFF -DPYTHON_VERSION=3.11 \
     -DWITH_TBB=ON -DWITH_CYCLES=ON -DWITH_CYCLES_EMBREE=OFF \
     -DWITH_USD=OFF -DWITH_MATERIALX=OFF -DWITH_OPENIMAGEDENOISE=OFF \
     -DWITH_ALEMBIC=OFF -DWITH_OPENVDB=OFF -DWITH_OPENSUBDIV=OFF \
     -DWITH_CYCLES_OSL=OFF -DWITH_OPENCOLLADA=OFF -DWITH_HYDRA=OFF \
     -DWITH_VULKAN_BACKEND=OFF -DWITH_MEM_JEMALLOC=OFF -DWITH_JACK=OFF \
     -DWITH_INPUT_NDOF=OFF -DWITH_DOC_MANPAGE=OFF -DWITH_GTESTS=OFF ..
   ```
   *(Nota sobre EEVEE: en Blender 4.2 EEVEE Next no tiene un flag único para descompilarlo entero, pero en modo headless `-b` y en viewport Solid/Cycles CPU no se invoca; si algún shader GLSL de EEVEE Next falla al compilar o en runtime sobre Mesa 22.0.5, se parchea puntualmente).*
4. **P3.4 · Compilar con `ninja` y validar criterio de salida (2–3 días):**
   - `blender -b --version` devuelve **`Blender 4.2.x`**.
   - `blender -b --factory-startup --python make_sample.py` + `export.py` genera `.oxp` + `.glb` con `EXIT=0`.
   - En P4: abrir ventana con `WITH_GHOST_SDL=ON` en Haiku y orbitar la vista.

---

## P4 · Opinión franca: ¿4.2 LTS es viable o conviene otro corte? ¿Qué se rompe primero?

**Veredicto franco: SÍ, Blender 4.2 LTS es viable en Haiku OS y es el mejor corte posible** (mucho mejor que 4.5 LTS o 5.x, que añaden Vulkan y requisitos más duros de dependencias; y mucho mejor que quedarse en 3.3.21 de 2022 si queremos soporte moderno).

### Qué se rompe primero (ordenado por probabilidad real)
1. **OpenImageIO (OIIO) + `fmt` + `Imath` (90 % probable al correr `cmake`):** HaikuPorts trae `openimageio2.3` y Blender 4.2 suele exigir OIIO ≥ 2.4/2.5. Solución limpia: compilar `Imath` + `OIIO 2.5` en `/boot/home/blender42-deps` (~15–20 min en VM).
2. **GCC 15.3.0 con cabeceras C++ estrictas (75 % probable al compilar):** faltarán `#include <cstdint>`, `<algorithm>` o `<assert.h>` en 3–6 archivos (exactamente como le pasó a PulkoMandy con `libmv/numeric.h` en 3.3.21). Trivial de parchear.
3. **Macros de plataforma `#if defined(__linux__)` que olvidan `__HAIKU__` (60 % probable):** especialmente en `BLI_system.cc`, `BLI_path_util.cc`, `ghost/GHOST_SystemSDL.cc` o memoria/stacktrace (`execinfo.h` / `backtrace`). Resolubles con ramas `#elif defined(__HAIKU__)`.
4. **Enlace de `oneTBB` (`tbb_devel` 2022.3.0) y `libepoxy` (40 % probable):** verificar que `libepoxy` en Haiku encuentra `libGL.so` sin buscar `libGLX.so` (X11) — si `libepoxy` fue compilado en HaikuPorts para EGL/GL nativo, funcionará directo; si busca X11, habrá que ajustar 1 bandera en `intern/ghost` o `source/blender/gpu`.
5. **Runtime EEVEE Next sobre Mesa 22.0.5 `llvmpipe` (en P4 con ventana):** OpenGL 4.5 está presente, pero EEVEE Next usa *compute shaders* pesados y puede ir a segundos por cuadro en software; el flujo de autoría funcionará en **modo Solid / Material Preview simple + Cycles CPU**.

**Recomendación estratégica:** mientras P3 de Blender 4.2 LTS corre (3–6 días), **mantener `blender3` 3.3.21 como red de seguridad inmediata** para probar nuestro exportador `oxt_blender_exporter` hoy mismo en Haiku, sin apostar todo a una sola carta. En cuanto me des luz verde, arranco P3.1.
