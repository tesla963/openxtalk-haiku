# Plan Maestro — Port de Blender 4.2.23 LTS a Haiku OS (solo planificación)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (solo papel: cero código, cero compilaciones, cero cambios de rama)
- **Fork público:** `https://github.com/tesla963/blender-haiku` · rama base `blender-v4.2-release` (`d0cbe849`, Blender 4.2.23 LTS) · rama de trabajo `haiku-4.2` · prefijo de commits `haiku: `
- **Datos ya medidos por Lisa (base de partida):**
  - OpenGL en Haiku: **4.5 (Compatibility Profile) Mesa 22.0.5 (`llvmpipe`)**, GLSL **4.50**, 295 extensiones, textura máx. 16384 → **barrera OpenGL 4.3 superada**.
  - `blender3` 3.3.21 ya corre headless en Haiku y exporta glTF 2.0 (`0,0298 s`) con `BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent` → **el proyecto ya tiene red de seguridad operativa hoy**.
- **Regla de rigor:** toda afirmación lleva fuente verificada o se marca explícitamente `supuesto` / `no determinado`.

---

## 1. Barreras identificadas (evidencia, gravedad y la pregunta crítica: ¿DÓNDE se compila?)

### 1.1 Barrera #1 (NO de software — CRÍTICA): ¿Dónde se compila Blender 4.2.23?

Medición real en `~/.hermes/work/blender-haiku` (`d0cbe849`): el árbol de Blender 4.2.23 contiene **4.776 unidades de compilación C/C++** (`source/`: 3.544, `intern/`: 465, `extern/`: 767). Incluso recortando subsistemas opcionales (§5), quedan **~2.600–3.000 archivos `.c`/`.cc`/`.cpp`** (`supuesto`, ~60 % del árbol) con templates pesados de C++17 (`Eigen`, `BLI`, `Cycles`, `Geometry Nodes`).

| Opción de máquina de compilación | Realidad medida / estimada | Riesgo de RAM (`ld`) | Veredicto honesto |
|---|---|---|---|
| **A · VM emulada (QEMU x86 sobre ARM, ~31× más lenta)** | ~19–25 horas-núcleo (`supuesto`: ~2.800 TU × 25–32 s CPU/TU) → **10–15 horas de reloj** a `-j2` por cada build limpio. Un error de cabecera en el archivo 1.800 cuesta otro ciclo largo. | **Alto:** enlazar `blender` con `ld` puede pedir 4–8 GB RAM (`no determinado` cuánta RAM/swap tiene la VM hoy; habría que verificar `sysinfo -mem`). | **NO viable para iterar el port completo**; solo sirve para `cmake`, parches puntuales y compilar archivos sueltos con `ninja <objeto.o>`. |
| **B · Hardware Haiku x86_64 nativo (ThinkPad P53)** | Sin emulación (~31× más rápido) y con 6–12 hilos reales: **~25–45 minutos de reloj** por build limpio (`supuesto`) y **< 2 min** por recompilación incremental con `ccache`. | **Bajo** (RAM real de portátil workstation). | **ÚNICA opción realista para completar el build completo y P4 sin quemar semanas.** |
| **C · Cross-compile desde Linux/macOS** | Descartado por regla del proyecto (*«el build se hace en Haiku»*) y por la complejidad de replicar el sysroot completo de HaikuPorts (`boost`, `openexr3.2`, `tbb`, `ffmpeg`, `python3.11`). | — | **Descartado.** |

**La verdad sin adornos:** la VM sirve para **Fase 0 (`cmake`) y Fase 1 (corregir los 6 parches de P1 compilando módulos aislados)**, pero **el build completo de Blender 4.2.23 LTS NO debe hacerse en la VM emulada** si hay acceso a Haiku nativo en la P53. Si solo existiera la VM emulada, el coste en tiempo reloj haría el port prácticamente inviable en iteraciones humanas.

### 1.2 Resto de barreras técnicas (software)

| # | Barrera | Evidencia literal | Gravedad | Mitigación |
|---:|---|---|---|---|
| 2 | **OpenImageIO (OIIO) y `Imath`** | HaikuPorts tiene `openexr3.2_devel` (responde a `pkgman search imath`) y `openimageio2.2`/`2.3`; falta confirmar si Blender 4.2.23 acepta OIIO 2.3 o exige ≥ 2.4/2.5 (`no determinado` hasta correr `cmake`). | **Alta** | Si `cmake` rechaza OIIO 2.3, compilar `Imath 3.1.x` + `OpenImageIO 2.5.x` desde fuente en Haiku (`/boot/home/blender42-deps`, ~15 min en nativo, `supuesto`). |
| 3 | **Dependencias faltantes en HaikuPorts** | Faltan `openimagedenoise`, `ispc`, `materialx`, `usd`, Alembic CG (verificado por Lisa). | **Baja** | Todas son opcionales: se desactivan con flags `WITH_*=OFF` (§5). |
| 4 | **GCC 15.3.0 + macros `#if defined(__linux__)`** | `blender3-3.3.21.patchset` necesitó 6 parches de plataforma (5 reutilizables 1:1 en 4.2 + `wm_platform_support.cc:L96`). GCC 15 es más estricto en `<cstdint>`/`<cassert>`. | **Media** | Parches quirúrgicos en rama `haiku-4.2` con prefijo `haiku: `. |
| 5 | **`libepoxy` sobre Haiku sin X11** | HaikuPorts tiene `libepoxy_devel` 1.5.8 (verificado en VM), pero es `no determinado` si busca `libGLX.so` al enlazar con `WITH_GHOST_SDL=ON`. | **Media** | Se verifica en 10 min en Fase 0 con un test mínimo de enlace `libepoxy` + `SDL2` en la VM. |
| 6 | **EEVEE Next sobre `llvmpipe` (CPU)** | OpenGL 4.5 existe, pero EEVEE Next usa *compute shaders* pesados en CPU. | **Media (solo UX)** | Usar viewport **Solid / Workbench** para modelar y **Cycles CPU** para render; nunca depender de EEVEE Next para autoría ni headless. |

---

## 2. Verificación de la sospecha: ¿CMake 4.5 sirve para Blender 4.2.23?

**Verificado literalmente sobre `~/.hermes/work/blender-haiku` (`d0cbe849`, escaneo completo de todos los `CMakeLists.txt`):**

| Archivo | Línea | Declaración literal | ¿Rompe en CMake 4.5? |
|---|---:|---|---|
| `CMakeLists.txt` *(raíz)* | `28` | `cmake_minimum_required(VERSION 3.10)` | **NO** (CMake 4.x solo bloquea `< 3.5`). |
| `extern/quadriflow/3rd/lemon-1.3.1/CMakeLists.txt` | `1` | `CMAKE_MINIMUM_REQUIRED(VERSION 3.1)` | **SÍ** (único archivo `< 3.5` en los 20.085 archivos del repo). |

**Conclusión verificada:** **CMake 4.5 de HaikuPorts SÍ SIRVE** — **NO** hace falta compilar un CMake más viejo. Basta con:
1. Desactivar Quadriflow (`-DWITH_QUADRIFLOW=OFF`), y
2. Pasar `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` por seguridad defensiva para cualquier subproyecto externo.

*(Queda como único punto `no determinado` hasta correr `cmake` en Haiku si algún módulo `Find*.cmake` de 4.2 usa una política deprecada eliminada en CMake 4.5; se verifica en 2 minutos en la Fase 0 sin compilar nada).*

---

## 3. Estrategia: por dónde empezar y por qué

1. **GHOST: `WITH_GHOST_SDL=ON` (NO portar parches de 3.3 porque NO existen).**
   - Evidencia: `blender3-3.3.21.patchset` (197 líneas, 9 archivos) tiene **0 líneas en `intern/ghost/`**; HaikuPorts ya usa `-DWITH_GHOST_SDL=ON` sobre `libsdl2` (2.32.10). Reutilizamos exactamente esa vía probada.
2. **Orden de arranque: Headless (`-b`) primero → Exportación glTF → Cycles CPU → Ventana SDL2 en modo Solid.**
   - **Por qué headless primero:** desacopla por completo los problemas de enlace/compilación C++ de cualquier fallo de ventana o EEVEE Next. Si `blender -b` arranca y exporta `.glb`, el pipeline de OpenXTalk-Beyond ya gana Blender 4.2 LTS aunque la GUI tarde unos días más.
   - **Cycles CPU sí, Embree opcional:** `build_files/cmake/platform/platform_unix.cmake:L549` pide `find_package(Embree 3.8.0 REQUIRED)` y HaikuPorts tiene `embree` 3.12 (`embree_devel`). En Fase 1 arrancamos con `-DWITH_CYCLES_EMBREE=OFF` para reducir superficie de enlace, y lo activamos en Fase 3 si pasa limpio.
   - **Arranque sin EEVEE:** Blender 4.2 no tiene un interruptor único para excluir EEVEE del binario, pero **en modo `-b` (headless) y en viewport Solid (Workbench) EEVEE Next no se ejecuta**. El criterio de autoría se valida en modo Solid + Cycles CPU.

---

## 4. Fases con criterios de salida medibles (qué hace el binario, no «compila»)

| Fase | Dónde corre | Objetivo | Criterio de salida medible |
|---|---|---|---|
| **F0 · Puerta `cmake` + `libepoxy` + OIIO** | VM Haiku (sin compilar Blender aún) | Verificar `cmake 4.5` con los flags de §5, comprobar `openimageio` / `Imath` y confirmar si `libepoxy` enlaza sin `libGLX`. | `cmake` termina con **`EXIT=0`** generando `build.ninja`, y lista exacta de si OIIO/Imath requieren build previo. |
| **F1 · Parches Haiku + dependencias faltantes** | VM o Haiku nativo | Aplicar los 6 parches verificados en `haiku-4.2` (`haiku: ` commits: `wcwidth.h:L24`, `BLI_threads.h:L181`, `wm_platform_support.cc:L96`, `platform_unix.cmake:L641`, `uuid.cc:L34`, `numeric.h`) + compilar `Imath`/`OIIO` si F0 lo exigió. | `ninja bf_blenlib bf_intern_ghost` termina con **`EXIT=0`** (núcleo + GHOST SDL compilados en Haiku). |
| **F2 · Binario headless funcional (`.glb` + `.oxp`)** | **Haiku nativo (P53)** *(recomendado)* | Build completo con flags de §5 (`WITH_GHOST_SDL=ON`, Cycles CPU). | (1) `blender -b --version` imprime **`Blender 4.2.23`**; (2) `blender -b sample.blend --python export.py` produce `.glb` (magic `glTF` v2) + `.oxp` con **`EXIT=0`** y 0 errores; (3) un render Cycles CPU de prueba a 160×120 genera un `.png` válido. |
| **F3 · Ventana interactiva en Haiku (GUI)** | **Haiku nativo (P53)** | Arrancar el editor gráfico sobre SDL2 + Mesa 22.0.5 en modo Solid. | El editor abre ventana real de Haiku sin crash, muestra el cubo por defecto, permite **orbitar la vista, mover un objeto, guardar `.blend` y exportar `.oxp`** desde el menú `File > Export`. |

---

## 5. Lista cerrada de flags de CMake (`WITH_*=OFF` y obligatorios `ON`)

### Desactivados (`OFF`) para hacer viable el build en Haiku
```cmake
-DWITH_USD=OFF
-DWITH_MATERIALX=OFF
-DWITH_OPENIMAGEDENOISE=OFF
-DWITH_ALEMBIC=OFF
-DWITH_OPENVDB=OFF
-DWITH_OPENSUBDIV=OFF
-DWITH_CYCLES_OSL=OFF
-DWITH_CYCLES_EMBREE=OFF          # activar tras F2 (Haiku tiene embree 3.12 >= 3.8.0)
-DWITH_OPENCOLLADA=OFF
-DWITH_HYDRA=OFF
-DWITH_QUADRIFLOW=OFF             # evita extern/quadriflow/3rd/lemon-1.3.1 (CMake 3.1)
-DWITH_VULKAN_BACKEND=OFF
-DWITH_GHOST_X11=OFF
-DWITH_GHOST_WAYLAND=OFF
-DWITH_MEM_JEMALLOC=OFF
-DWITH_JACK=OFF
-DWITH_INPUT_NDOF=OFF
-DWITH_DOC_MANPAGE=OFF
-DWITH_GTESTS=OFF
-DWITH_PYTHON_INSTALL=OFF
-DWITH_PYTHON_INSTALL_NUMPY=OFF
-DWITH_PYTHON_INSTALL_REQUESTS=OFF
```

### Activados (`ON`) obligatorios
```cmake
-DCMAKE_POLICY_VERSION_MINIMUM=3.5
-DWITH_GHOST_SDL=ON
-DWITH_TBB=ON                     # obligatorio en 4.2; HaikuPorts tiene tbb 2022.3
-DWITH_CYCLES=ON                  # CPU
-DWITH_PYTHON_NUMPY=ON            # requerido por io_scene_gltf2
-DPYTHON_VERSION=3.11             # HaikuPorts tiene python3.11 (3.11.18)
```

---

## 6. Riesgos y criterio explícito de ABANDONO (para no gastar semanas)

Se **aborta el port de Blender 4.2 LTS** y el proyecto se queda oficialmente en **`blender3` 3.3.21** (ya probado y funcionando en Haiku) si se dispara cualquiera de estos **3 criterios objetivos**:

1. **Criterio de abandono 1 (en F0 — primeros 2 días):** `libepoxy` + `SDL2` en Haiku exige reescribir el backend GL de `libepoxy` o parchear Mesa para crear un contexto OpenGL 4.3 Core Profile (nota: la sonda P0 midió **4.5 Compatibility Profile**; hay que confirmar en F0 que Blender 4.2 acepta ese contexto o que `SDL_GL_CONTEXT_PROFILE_CORE` 4.3 funciona en Mesa 22.0.5 de Haiku).
2. **Criterio de abandono 2 (en F1 — primera semana):** cadena de dependencias rotas en cascada (> 3 librerías C++ mayores además de `OIIO`/`Imath` que haya que portar desde cero a Haiku, ej. si `tbb 2022.3` o `boost 1.83` fallan en enlace ABI con GCC 15.3.0).
3. **Criterio de abandono 3 (cómputo / tiempo):** si no hay acceso a Haiku nativo (P53) para F2 y un build parcial en la VM demuestra superar **> 12 horas-reloj** o cae repetidamente por OOM del enlazador `ld` sin solución en 1 intento (`-Wl,--no-keep-memory`).

---

## 7. Estimación honesta en horas de cómputo (no calendario)

Todas las cifras de compilación son `supuesto` derivadas de las **4.776 TU** medidas en `blender-v4.2-release` (~2.800 TU activas tras §5):

| Fase | Horas de cómputo en **Haiku nativo (P53, 8 hilos)** | Horas de cómputo en **VM emulada (x86/ARM, `-j2`)** | Notas |
|---|---:|---:|---|
| **F0 · `cmake` + test `libepoxy`/GL 4.3 Core** | `0,1 h` (6 min) | `0,5 h` (30 min) | Factible en VM hoy |
| **F1 · `Imath` + `OIIO 2.5` (si hace falta) + 6 parches** | `0,3–0,5 h` | `2,5–4,0 h` | Factible en VM si OIIO no se recompila entero |
| **F2 · Build completo Blender 4.2.23 (`~2.800 TU` + enlace)** | **`0,5–0,8 h` reloj** (`~4–6 h-núcleo`) | **`10–15 h` reloj** (`~20–30 h-núcleo`, alto riesgo OOM) | **Hacer en Haiku nativo (P53)** |
| **F2b · Iteración de errores de compilación (3–5 rondas incrementales con `ccache`)** | `0,3–0,5 h` reloj | `2,0–4,0 h` reloj | Incremental mucho más barato |
| **F3 · Arranque GUI SDL2 + pruebas glTF/Cycles** | `0,2 h` | `1,0 h` | Arranque headless medido en 3.3: 23–36 s en VM |
| **Total cómputo acumulado** | **`~1,5–2,5 h` de reloj** (`~10–15 h-núcleo`) | **`~16–25 h` de reloj** (no recomendado) | — |

*(Nota: no incluye horas humanas/de agente diagnosticando errores de compilación o parches de código, solo tiempo puro de CPU/reloj).*
