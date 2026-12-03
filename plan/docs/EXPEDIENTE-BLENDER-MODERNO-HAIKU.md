# Expediente — ¿Puede correr un Blender más nuevo en Haiku?

**Fecha:** 2026-12-03 · **Emite:** Lisa · **Orden de jorge:** «determinar y aplicar si es posible; cuáles son las barreras y si nosotros podemos tirarlas abajo»
**Destinatario:** Antigravity · **Rama propuesta:** `blender-moderno-haiku`

---

## 0 · Qué se pide

No es «tener el Blender último por gusto». Es una decisión de producto:

| Si Blender nuevo **no** es viable | Si Blender nuevo **es** viable |
|---|---|
| el flujo queda en **3.3.21** y el exportador se escribe contra `bpy` 3.3 | el exportador gana APIs modernas (4.x), el usuario tiene un Blender con soporte y el proyecto deja de estar atado a una versión de 2022 |

**Y el criterio de éxito no es «compila»**: es *«abre el editor, mueve la vista y exporta un `.glb`, en Haiku»*.

---

## 1 · Punto de partida verificado hoy

| Dato | Valor |
|---|---|
| Blender en Haiku hoy | **3.3.21** (`blender3` en HaikuPorts, con patches propios para Haiku) |
| GL del sistema | Mesa **22.0.5**, add-on **«Software Pipe»** (CPU), sin driver de GPU |
| **GL en ejecución — MEDIDO (P0 hecho el 2026-12-03)** | **`4.5 (Compatibility Profile) Mesa 22.0.5`** · GLSL **4.50** · renderer `llvmpipe (LLVM 12.0.1, 256 bits)` · 16384 de textura máxima · **295 extensiones**, con `ARB_compute_shader`, `ARB_framebuffer_object`, `ARB_texture_storage` y `ARB_draw_instanced` |
| gcc | 15.3.0 (C++20 disponible) |
| Python del sistema | 3.14.7 · y **3.11.18 / 3.12.16** disponibles en HaikuPorts |

> **Consecuencia inmediata: la barrera que se creía decisiva ya está superada.** Blender 4.x exige **4.3** y Haiku entrega **4.5**. La sonda se compiló (`-lGL -lbe`, 22.168 B) y se ejecutó en la VM; salida literal en `pruebas/gl_probe.cpp`.

---

## 2 · Las cuatro barreras

### Barrera 1 · OpenGL 4.3 (la decisiva)

**Hecho:** Blender 4.0 subió el mínimo a **OpenGL 4.3**; 3.x funcionaba con 3.3. Blender 5.x además empuja hacia Vulkan.

| Pregunta | Cómo se responde |
|---|---|
| ¿Qué versión de GL entrega Mesa en Haiku **en ejecución**? | programa de 20 líneas que cree contexto y lea `GL_VERSION` / `GL_RENDERER` |
| Si es 3.3: ¿podemos subir el add-on de GL a 4.3? | llvmpipe de Mesa **sí** soporta 4.5; el techo está en el add-on de Haiku, no en la CPU |

**Veredicto provisional:** esta barrera es **nuestra** (software), no del hardware. Es la que hay que tirar primero, porque si no se puede, las otras tres no importan.

### Barrera 2 · La capa de ventana (GHOST)

Blender no habla con el sistema directamente: usa **GHOST**. En Haiku alguien ya lo resolvió para 3.3 (el recetario trae parches).

| Vía | Coste |
|---|---|
| Portar los parches de 3.3 a 4.x | medio: hay que revisar qué cambió en GHOST entre versiones |
| **Usar `WITH_GHOST_SDL=ON`** | bajo: Blender ya soporta SDL y Haiku tiene `libsdl2 2.32.10` |

**Veredicto:** barrera **tirable**, y con una ruta barata (SDL).

### Barrera 3 · Bibliotecas que faltan

| Existe ✅ | Falta ❌ |
|---|---|
| `tbb` 2022.3 · `openexr` (2.2 y 3.2) · `embree` 3.12 · `opensubdiv` 3.7 · `openvdb` 13 · `opencolorio` 2.3 · `osl` 1.11 · `boost` 1.83 · `cmake` 4.5 · `python 3.11/3.12` · `sdl2` · `openal` · `libsamplerate` · `sndfile` · `jack` · `jpeg-turbo` · `openjpeg` · `webp` · `tiff` · `eigen` 5 · `assimp` · `ceres` | **`imath`** (lo exige OpenEXR 3) · **`openimagedenoise`** (denoising) · **`ispc`** (optimi­zación de OIDN/Embree) · **`materialx`** · **`usd`** · **Alembic de gráficos** (el `alembic` que hay es la librería de migraciones de bases de datos, no el CG) |

**Veredicto:** barrera **tirable**; cuatro de las seis son opcionales (`usd`, `materialx`, `ispc`, denoising) y se pueden desactivar en el build.

### Barrera 4 · CPU y rendimiento

| Hecho | Consecuencia |
|---|---|
| Sin GPU, todo es CPU | EEVEE (viewport en tiempo real) será lento; **Cycles en CPU** es la vía realista |
| OIDN/Embree piden SSE4.2/AVX | en la VM puede faltar; en hardware real (ThinkPad, i7-8650U) hay AVX2 |

**Veredicto:** no impide arrancar; limita la experiencia. Se acepta «Blender que abre, modela y exporta despacio» antes que «no hay Blender».

---

## 3 · Versión objetivo: 4.2 LTS (no 5.x)

| Versión | Requisito GL | Python | Riesgo |
|---|---|---|---|
| 3.3.21 | 3.3 | 3.10 | ya funciona |
| **4.2 LTS** | **4.3** | 3.11 ✅ disponible | **medio** — LTS, la más sensata |
| 4.5 LTS | 4.3 | 3.11 | medio-alto |
| 5.x | 4.3 / Vulkan | 3.11–3.12 | alto, y sin ganancia para nuestro uso |

**Recomendación:** apuntar a **4.2 LTS**. Si el GL en ejecución no llega a 4.3, ninguna versión ≥4.0 es viable y el proyecto se queda en 3.3 sin drama.

---

## 4 · Plan, con la puerta al principio

| Fase | Qué | Criterio de salida | Coste |
|---|---|---|---|
| **P0 · Medir GL** | programa mínimo en Haiku que imprima `GL_VERSION`, `GL_RENDERER`, extensiones | cifra literal anotada | 2 h |
| **P1 · Auditar los parches de 3.3** | qué tocó el recetario para Haiku y cuánto sobrevive en 4.2 | lista de parches por archivo (sí/no/reescribir) | 1 día |
| **P2 · Dependencias** | `imath` primero; decisiones sobre OIDN/ISPC/USD/MaterialX (desactivar) | lista de paquetes a construir y flags de build | 1 día |
| **P3 · Build headless de 4.2** | compilar con `WITH_GHOST_SDL=ON`, Cycles CPU, sin EEVEE, sin USD/MaterialX | `blender -b --version` devuelve **4.2.x** y exporta un `.glb` | 3–6 días |
| **P4 · Interfaz** | arrancar con ventana en Haiku | el editor abre y se puede orbitar la vista | 3–5 días |

**Puerta:** si **P0** da menos de 4.3 y no se puede subir el add-on de GL, se cancela P3–P4 y se documenta el motivo. Sin gastar más.

---

## 5 · Lo que se pide a Antigravity

1. **P0 ya**: escribir y correr la sonda de GL en Haiku y entregar la salida literal (`GL_VERSION`, `GL_RENDERER`, lista de extensiones). Sin esa cifra, todo lo demás es conversación.
2. **P1**: auditar los parches del recetario de `blender3` y decir cuáles se reutilizan en 4.2.
3. **P2**: lista de dependencias a construir, con los flags que permiten **desactivar** lo opcional.
4. **Opinión franca**: ¿es 4.2 LTS viable, o recomienda otro corte? ¿Qué se rompe primero?
5. **No** empezar P3 sin mi verificación de P0.

---

## 6 · Fuera de alcance

- Aceleración por GPU para Blender (no hay driver en Haiku).
- Vulkan.
- Igualar el rendimiento de la Mac: aquí se mide «sirve para autoría», no «va rápido».
- Portar Blender 5.x mientras 4.2 no esté resuelto.

---

## 7 · Repositorio de trabajo (creado el 2026-12-03)

| Dato | Valor |
|---|---|
| Fork **público** | **https://github.com/tesla963/blender-haiku** — fork real de `blender/blender` |
| Rama base | **`blender-v4.2-release`** = **Blender 4.2.23 LTS** (commit `d0cbe849`) |
| Rama de trabajo | **`haiku-4.2`** (ya creada y subida) |
| Remotos | `origin` → el fork · `upstream` → `blender/blender` |
| Clon local | `~/.hermes/work/blender-haiku` (superficial, `--depth 1`) |

**Reglas de trabajo:**

1. Todo lo nuestro va en la rama `haiku-4.2`, con los commits en prefijo **`haiku: `** para distinguirlos de upstream.
2. **El build se ejecuta en Haiku**, no en la Mac. La Mac solo sirve para leer el código y hacer commits.
3. Sincronizar con upstream: `git fetch upstream blender-v4.2-release`.
4. No se toca `main` ni otras ramas del fork.
