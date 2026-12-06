# Historia del proyecto — de cero al motor corriendo en Haiku

Registro cronológico con fechas, decisiones y evidencia. Sirve para que cualquier agente nuevo entienda **cómo llegamos aquí** sin repetir el camino.

---

## 2026-11-30 · La decisión: Haiku, no Linux ni Windows

| Hecho | Evidencia |
|---|---|
| Se elige **Haiku OS** como plataforma objetivo, en lugar de portar a Linux o Windows | decisión del dueño del proyecto |
| Se trabaja sobre el **fork propio** `tesla963/OpenXTalk-Beyond` (GPLv3), nunca sobre el upstream | `git remote -v` |
| Revisión de la licencia: `LICENSE-EXCEPTION.md` cubre **solo** ATL (Windows) y OpenSSL, **no** un permiso general | lectura del archivo en el fork |
| `BUILDING.md` reconoce que la cadena de herramientas es legacy (Python 2.7, Cygwin) y que migrarla «está planeado pero no hecho» | cita literal |
| **No existe plataforma Haiku en el árbol del motor** | búsqueda en `engine/src` |

**Consecuencia:** el trabajo no era «instalar» sino **portar**. Toda la planificación posterior nace de ahí.

---

## 2026-12-02 · El día del port: de cero a `42`

### Investigaciones previas que ahorraron trabajo

| Frente | Resultado |
|---|---|
| ArtCraft (editor Rust, `egui`+`wgpu`+`winit`) | ❌ `wgpu` no tiene backend Haiku y `winit` tampoco. La GUI no es portable; el CLI sí |
| Cambiar la licencia a MIT | ❌ imposible: el copyright no es la licencia; GPLv3 es irrevocable (95 años / vida+70) |
| 3D en Haiku | Existe OpenGL (`BGLView` + Mesa + GLUT). **No** existe el 3D Kit de BeOS |

### Muros derribados, en orden

| # | Muro | Solución | Evidencia |
|---|---|---|---|
| 1 | `zlib_devel` corrupto (hpkg con cabecera en ceros) | se movió a cuarentena (no se borró) y se reinstaló | `compress2`/`uncompress` con «hola haiku zlib» → `EXIT=0` |
| 2 | GYP no corría en Python 3.14 | Antigravity parcheó `gyp/pylib/gyp/generator/make.py` (5 archivos críticos) | `make -n server` → `EXIT=0`, 10.876 líneas |
| 3 | `expandtabs(8)` global rompió los `\t` de las plantillas | restaurado y parcheado quirúrgicamente | `od -c` en la línea 131: TAB real |
| 4 | `cyfront.c` es C K&R y GCC 15 lo rechaza | `-std=gnu89 -Wno-implicit-int -Wno-implicit-function-declaration` | `cyfront.o` 1.115.680 B |
| 5 | POSIX vs Haiku en `libFoundation` (`dladdr1`, `dlinfo`, asserts, iconv) | ramas `_HAIKU` + `-liconv -lnetwork -lbsd` | `libFoundation.a` 15.629.954 B |
| 6 | `#error Unknown compiler` y `#error Unknown pixel format` | ramas Haiku en `sysdefs.h` y `graphics.h` | compilación limpia |
| 7 | Skia: 12 variantes SIMD | `libskia` + `libGraphics` compiladas | 1.361 objetos, 34 bibliotecas `.a` |

### Hito: el motor corre en Haiku

```
server-community  224.073.472 B (ELF 64-bit PIE)
oxt-server        instalado en /boot/home/config/non-packaged/bin/
prueba:  <?lc put 6*7 ?>   →   42   (EXIT=0)
```

**Commit:** `2c3c77d1` — «Port OpenXTalk-Beyond server engine to Haiku OS x86_64», **47 archivos, +1.008/−211**, rama `haiku-server-port`, `origin/main` intacto.

### Estudios de GUI de ese día

- **P0 (Antigravity):** la capa de plataforma tiene dos generaciones. La legada (`MCScreenDC`) exige **115 métodos virtuales**; la moderna (`MCPlatform*`, la de macOS) solo **16 + 8**. → **decisión: imitar macOS**, no Linux ni Windows.
- **P4:** volcado de bitmap medido en **12,57 ms** para 1280×720.
- **Pivote de jorge:** el IDE usará **widgets nativos de Haiku**; Skia sale en la fase F2.
- **Genio 6.0.2-3** instalado como IDE de desarrollo.
- **CLI + MCP:** expediente entregado; `oxt-cli` implementado con `run`, `new`, `eval`, `check`, `objects` y `--json`.

---

## 2026-12-03 · El día de los planos

### 3D: qué hay de verdad en Haiku

| Hecho | Evidencia |
|---|---|
| BeOS tuvo **dos** caminos de 3D: el **3D Kit** propio (objetos *lens/light/look*, tetera de 3.136 triángulos «más rápida que OpenGL») y **OpenGL** licenciado de SGI con `GLView`/`GLScreen` | transcripción de la conferencia de Be y boletines 1995-96 |
| Haiku conservó **solo OpenGL**; del 3D Kit no queda nada | búsqueda en el árbol: 0 archivos |
| `qt6_3d 6.10.3` **instalado y enlazado** | sonda `qt3d_smoke`: `EXIT_COMPILE=0`, «Qt3D enlazado y objeto creado: OK», `EXIT_RUN=0` |
| La sonda de render **no entregó ni un cuadro** en la VM | registro `result.txt`: llega a «ventana mostrada» y no avanza |
| `pyside6_python3.14` existe pero **no se instala**: exige `libclang>=21.1.8` y desinstalaría `llvm17_clang` | error literal de `pkgman` |

**Decisión:** la goma entre el motor y Qt3D será un **puente propio (G2)** expuesto con `pybind11`/`ctypes`, nunca PySide6 si rompe el compilador.

### Ingeniería inversa de Buildbox

- Buildbox **3.4.2.5221**, bundle `com.eightcell.buildbox`, 412 MB, binario de 176 MB de julio 2021 (Intel/Rosetta), **33 frameworks Qt**.
- **El editor usa Qt3D; el runtime del juego es cocos2d-x 3.14 + Bullet + SpiderMonkey.** Verificado contando símbolos: `cocos2d-x-3.14`=1, `btRigidBody`=2, `SpiderMonkey`=16, `JSContext`=7, `PTExporter`=24.
- **`.bbdoc`**: ZIP con **68 archivos y 47 `.pack`**; `Keys.pack` decodifica como **MessagePack con 275 claves** internadas; el JavaScript de cada nodo vive en texto plano en `PTModelComponentScript`.
- Vista previa de su API interna: `init/start/update(dt)/signal`, `this.attribute()`, `this.scene()`, `this.tool()`.

### Decisiones de alcance tomadas ese día

1. **Paridad funcional con Buildbox**, salvo exportación a móviles/web/tiendas.
2. **La física va dentro del motor** con **Bullet** (requisito firme): rígidos, restricciones, soft body, dibujante de depuración.
3. **Plugins de terceros** entran en el plan (R16), como Hermes Desktop, Obsidian o Brave.
4. **Todo se ejecuta en Haiku**; la Mac solo sirve para conversar y editar documentos.
5. **El trabajo lo hace Antigravity; Lisa verifica, aporta y actualiza el plan.**

### Planos escritos

| Documento | Qué fija |
|---|---|
| `MVP-BASE-MINIMA.md` | **v2:** 16 funciones, 10 exclusiones, 4 zonas (`BGroupView`+`BButton`, sin `BToolBar`), mapa completo de atajos 100 % teclado, autoguardado 60 s, 2 proyectos `.oxp`, 9 criterios (`MVP-1..MVP-9`), 10,5 días |
| `MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md` | catálogo completo de lo que hará el IDE, con widget y fase por función |
| `CONTRATOS-IDE-MOTOR.md` | B1 motor↔IDE (`oxt_ide_bridge.h`), B2 worker 3D, B3 Python, B4 esquema `.oxp` |
| `ARQUITECTURA-PLUGINS.md` | manifiesto, permisos, puntos de extensión, aislamiento, impacto en el MVP |
| `GENIO-ENTORNO.md` | C1–C7 medidos: compila `BWindow` en 6,955 s, clangd 207 ms, gdb 17.2, plantillas |
| `F0A-BULLET-SONDA.md` | Bullet 3.17 verificado: **0,0307 ms/paso**, error de altura 0,628 % |

### El error que corregimos a tiempo

Se detectó que los planos describían **un editor de escenas**, no el IDE de OpenXTalk: `CONTRATOS-IDE-MOTOR.md` no mencionaba ni una vez la capa gráfica del motor (`MCPlatform`, `MCScreenDC`, `server-community`). Sin **backend gráfico de Haiku**, un programa de OpenXTalk no puede abrir una ventana. Queda registrado como la pieza que debe entrar al alcance antes de construir.

Y este repositorio existe por otra omisión nuestra: **no propusimos a tiempo versionar el proyecto**. El dueño tuvo que pedirlo.

---

## 2026-12-05 · Cambio de equipo: sale Claude, entra Grok Build

| Hecho | Evidencia |
|---|---|
| jorge retira a **Claude** del plan de agentes: figuraba como «Implementación B, aún no incorporado» y nunca operó | `plan/AGENTES.md` (antes del cambio) |
| Entra **Grok Build** (`xai-org/grok-build`, Apache-2.0, 28.132 ★) como agente de **Orca**, no como implementador principal | `plan/AGENTES.md`, `plan/docs/DECISIONES.md` D18 |
| La decisión se apoya en el **harness** (skills `SKILL.md`, hooks, subagentes, checkpoints, ACP), no en el benchmark | sesión del 2026-12-05 19:35; Terminal-Bench 4.0: Grok 4.7 28,79 % vs Claude 65,15 % |
| Se conserva el *xTalk MCP Bridge* del producto, que sí permite a Claude trabajar sobre stacks | `ide/Extensions/org.openxtalk.plugin.mcpbridge/` sin cambios |
