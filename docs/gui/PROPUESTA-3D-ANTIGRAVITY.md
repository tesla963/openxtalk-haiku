# Propuesta 3D — Antigravity — 2026-12-02

> **Propuesta a ciegas** (sin leer propuestas de terceros). Sin código de implementación; alcance estricto **Haiku-only**, respetando `13-PIVOTE-NATIVO.md` (widgets nativos de Haiku en el IDE; Qt opcional y fuera del binario principal) y los hechos verificados en `15-QT3D-EN-HAIKU.md` y `17-BRIEF-3D-ANTIGRAVITY-CLAUDE.md` §3.

---

## 1. Resumen (máximo 10 líneas)

1. El motor 3D debe correr **en un proceso aparte (`oxt-3d-worker`)** controlado mediante una **goma propia mínima (G2 dentro de G3)** de ~15 operaciones, nunca enlazado dentro del binario de OpenXTalk-Beyond.
2. Esto evita el doble bucle (`QGuiApplication` + `BApplication`), mantiene **0 bytes de Qt** en quien no usa 3D, y sortea el choque verificado de `pyside6_python3.14` con `llvm17_clang-17.0.6-3` sin tocar el compilador.
3. En el lado de OpenXTalk-Beyond se añade un widget `view3d` copiando el patrón ya existente de `browser.lcb` (531 lín.) + `module-browser.cpp` (88 lín.), recibiendo fotogramas RGBA por memoria compartida de Haiku (`create_area`/`clone_area`) y volcándolos con `BView::DrawBitmap` (`12,57 ms` completo / `0,312 ms` sucio medidos en `P4-BLIT.md`).
4. El editor del estudio de escenas se construye con **widgets nativos de Haiku** (respetando `13-PIVOTE-NATIVO.md`), dejando Qt3D estrictamente confinado al proceso de render.
5. La escena y la lógica visual (equivalente abierto a Brainboxes) se describen en **JSON declarativo** (evento → condición → acción), verificable por agentes Hermes con `oxt-cli` y `oxt-build test`.
6. **Puerta obligatoria antes de invertir semanas:** medir en la ThinkPad P53 (Haiku nativo) si `QOpenGLContext` arranca y entrega **≥ 30 FPS** (50 cubos, `1280×720`) o **≥ 15 FPS** (maquetas); si falla o cae de `< 10 FPS`, se descarta Qt3D y se pasa a Plan B (`BGLView` + cargador ligero o ruta A pre-renderizada).
7. Prototipar el formato JSON y el visor en macOS con PySide6 es útil **solo** si se congela el contrato de 15 funciones de G2 y se prohíbe escribir el editor en `QtWidgets`.

---

## 2. Arquitectura propuesta

```text
+-----------------------------------------------------------------------------+
| Proceso 1: OpenXTalk-Beyond (Haiku nativo — BApplication + widgets nativos) |
|  IDE / Player (0 dependencias de Qt6)                                       |
|  - Editor de escenas: BWindow, BOutlineListView, BTextControl, BFilePanel   |
|  - Widget view3d: extensions/widgets/view3d/view3d.lcb                      |
|  - Puente C++ ligero: engine/src/module-gl3d.cpp + mc-gl3d-haiku.cpp        |
|    * mapea area_id compartida (clone_area) -> BBitmap -> BView::DrawBitmap  |
+-----------------------------+--------------------------^--------------------+
                              | stdin/stdout JSON-RPC    | area_id (B_RGBA32)
                              | (comandos + rect sucio)  | (0 copias en IPC)
+-----------------------------v--------------------------+--------------------+
| Proceso 2 (opcional, bajo demanda): oxt-3d-worker                           |
|  - Goma Python/C++ (G2, ~300-400 lín.) exponiendo ~15 funciones             |
|  - Motor 3D: Qt3D (QGuiApplication, libqoffscreen.so / libqhaiku.so)        |
|    [Plan B si falla Qt3D en P53: worker GL puro con BGLView / OSMesa]       |
+-----------------------------------------------------------------------------+
```

- **Qué corre en cada proceso y por qué:**
  - **Proceso 1 (OpenXTalk-Beyond):** interfaz nativa de Haiku, scripts xTalk, árbol de objetos y `oxt-cli`/`oxt-mcp`. **No enlaza `-lQt6*`**. Si el usuario no abre un control `view3d`, el proceso 2 nunca se lanza.
  - **Proceso 2 (`oxt-3d-worker`):** único dueño de `QGuiApplication`, `Qt3DCore`/`Qt3DRender` y el contexto OpenGL/Mesa. Si Qt3D o Mesa `Software Pipe` se cuelgan o fallan en un modelo corrupto, el IDE sigue vivo y muestra un aviso en el widget `view3d`.
  - **Por qué no `BGLView` hijo dentro de OXT-B como primera opción (respuesta a pregunta 2 del brief):**
    - *Coste de proceso aparte + memoria compartida:* el volcado `BView::DrawBitmap` a `1280×720` está medido en `P4-BLIT.md`: **12,571 ms mediana (72,5 FPS)** completo y **0,312 ms (3.169 FPS)** por región sucia `200×100`. Usando `create_area`/`clone_area` de Haiku no hay copia por tubería (solo un mensaje de control de ~32 bytes); si se usara tubería `pipe` para 3,69 MB/cuadro añadiría un coste extra de copia (`supuesto`: 2–5 ms/cuadro, a medir en la P53).
    - *Coste de `BGLView` hijo directo:* ahorra esos ~12,57 ms de `DrawBitmap` (`BGLView::SwapBuffers()` vuelca directo, `3D_on_the_BeOS.txt:176-183`), pero **no permite usar Qt3D** sin mezclar dos bucles de eventos, y en OpenGL puro obliga a programar grafo de escena, materiales, luces, cargadores `.obj/.gltf` y *picking* desde cero (`3D_on_the_BeOS.txt:212-224`). Se reserva como **Plan B** solo si Qt3D falla en la P53.

---

## 3. Goma entre OXT-B y el motor 3D

- **Elección (respuesta a pregunta 1 del brief):** **G2 (puente C++ propio mínimo) dentro de G3 (proceso aparte `oxt-3d-worker`)**. Se descarta **G1 (PySide6)** en Haiku.
- **Justificación con números y hechos verificados:**
  - `pyside6_python3.14-6.10.3-3` está bloqueado en Haiku por exigir `lib:libclang>=21.1.8` y pedir desinstalar `llvm17_clang-17.0.6-3` (`15-QT3D-EN-HAIKU.md:102-108`). Romper o reemplazar el compilador del entorno de build es un riesgo inaceptable.
  - En contraste, `qt6_3d-6.10.3-2` y `qt6_3d_devel` **ya compilan y enlazan** con `g++ 15.3.0` (`qt3d_smoke`, 7.760 B, `EXIT_COMPILE=0`, `EXIT_RUN=0`, `15-QT3D-EN-HAIKU.md:29-30`).
  - **Cómo se evita el choque con `llvm17_clang`:** no instalando `pyside6` en absoluto. Se compila un binario/librería C++ propio (`oxt-3d-worker` + `liboxt3d_bridge.so`, ~300–400 líneas C++ con `g++ 15.3.0`) que enlaza `-lQt63DCore -lQt63DRender -lQt63DExtras -lQt6Gui -lQt6Core` y expone ~15 funciones C (`extern "C"`) consumibles desde Python vía `ctypes` (stdlib de Python 3.14.7, **0 dependencias nuevas**, ni siquiera `pybind11` es obligatorio).
  - **Superficie exacta de la goma (~15 operaciones):** `init(w, h, area_id)`, `shutdown()`, `load_scene_json(path)`, `add_entity(id, mesh, tex, pos, rot, scale)`, `remove_entity(id)`, `set_transform(id, pos, rot, scale)`, `set_camera(pos, target, fov)`, `set_light(id, type, dir, color)`, `render_frame()`, `pick(x, y) -> entity_id`, `get_stats() -> fps, ms, tris`, `resize(w, h)`, `set_property(id, k, v)`, `step_animation(dt)`, `last_error()`.

---

## 4. Visor 3D dentro del motor

Siguiendo el patrón real verificado en `/boot/home/oxt-beyond` (`engine/src/browser.lcb` 531 lín., `engine/src/module-browser.cpp` 88 lín., `extensions/widgets/browser/browser.lcb` 884 lín.), pero **sin enlazar Qt6 en `engine.gyp`**:

| # | Archivo a crear / editar | Tamaño est. | Responsabilidad |
|---|---|---:|---|
| 1 | `engine/src/libgl3d.lcb` | ~220 lín. | API LCB `com.oxt.extensions.libgl3d`: tipos opacos `MCGL3DRef`, crear/destruir visor, `loadScene`, `setCamera`, `setTransform`, `pick`, `resize`, `render`. |
| 2 | `engine/src/module-gl3d.cpp` | ~90 lín. | Copia estructural de `engine/src/module-browser.cpp:32-87`: inicialización/cierre del módulo y registro de `MCEngineAddRunloopAction` para drenar respuestas del worker sin bloquear el motor. |
| 3 | `engine/src/mc-gl3d-haiku.cpp` | ~350 lín. | Cliente IPC en Haiku (C++ + `libbe`/`libroot` solamente, **cero Qt**): lanza `oxt-3d-worker`, crea `area_id` (`create_area`), envía JSON-RPC por tubería, lee el búfer `B_RGBA32` y lo vuelca en el `BView` del widget. |
| 4 | `extensions/widgets/view3d/view3d.lcb` | ~300 lín. | Widget `com.oxt.widget.view3d` (patrón `extensions/widgets/browser/browser.lcb`): propiedades `scene`, `camera`, `fps`, `selectedObject`, mensajes `objectClicked pId`, `frameRendered pMs`. |
| 5 | `engine/engine.gyp` y `engine/engine-sources.gypi` | ~15 lín. | Condicional `OS == "haiku"` que añade los 3 archivos C++/LCB anteriores **sin** `-lQt6*` (solo `-lbe`, ya presente en GUI). |
| 6 | `/boot/home/oxt-3d/oxt_3d_worker.cpp` *(paquete separado)* | ~400 lín. | Binario independiente `oxt-3d-worker` enlazado con `-lQt63DCore -lQt63DRender -lQt63DExtras -lQt6Gui -lQt6Core` (instalable como paquete opcional). |

---

## 5. Formato de escena y lógica (respuesta a pregunta 4 del brief)

Formato abierto JSON (`version: 1`) separado en **escena** (`mundo`) y **lógica declarativa** (`reglas`, equivalente abierto a Brainboxes sin JavaScript embebido ni binario `.bbdoc`), validable por esquema y testeable por agentes Hermes:

```json
{
  "version": 1,
  "mundo": {
    "camara": { "pos": [0, 2, 8], "mira": [0, 0, 0], "fov": 60 },
    "luces": [ { "id": "sol", "tipo": "direccional", "dir": [-1, -2, -1], "color": "#ffffff" } ],
    "objetos": [
      { "id": "corazon", "malla": "mallas/corazon.obj", "pos": [0, 0, 0], "rot": [0, 0, 0], "escala": 1.0, "etiquetas": ["organo"] },
      { "id": "etiqueta1", "malla": "mallas/pin.obj", "pos": [0.4, 0.8, 0.2], "rot": [0, 0, 0], "escala": 0.2 }
    ]
  },
  "variables": { "girando": false, "seleccion": "" },
  "reglas": [
    {
      "id": "r_click_corazon",
      "cuando": { "evento": "onClick", "objetivo": "corazon" },
      "si": { "var": "girando", "op": "==", "valor": false },
      "hacer": [
        { "accion": "setVar", "var": "girando", "valor": true },
        { "accion": "setVar", "var": "seleccion", "valor": "corazon" },
        { "accion": "emit", "mensaje": "mostrarFicha", "datos": { "id": "corazon" } }
      ]
    },
    {
      "id": "r_tick_giro",
      "cuando": { "evento": "onTick" },
      "si": { "var": "girando", "op": "==", "valor": true },
      "hacer": [
        { "accion": "rotar", "objetivo": "corazon", "delta": [0, 30, 0], "porSegundo": true }
      ]
    }
  ],
  "pruebas": [
    { "eventos": [ { "evento": "onClick", "objetivo": "corazon" } ], "esperarVar": { "girando": true, "seleccion": "corazon" } }
  ]
}
```

- **Cómo lo escribe y verifica un agente Hermes:**
  1. Un agente escribe o modifica `escena.json` con herramientas de texto/JSON y lo valida contra un JSON Schema (`oxt-3d check escena.json`).
  2. El evaluador de `reglas` es una función pura en Python (~120 líneas) que **no requiere ventana ni GPU**: ejecuta `pruebas[]` simulando eventos (`onClick`, `onTick`, `onCollide`) y verifica `esperarVar` y `emit` con `EXIT=0` o diff unificado (mismo patrón ya verificado en `oxt-build test`, `PYTHON-AB.md`).
  3. El agente puede además pedir un render headless (`oxt-3d snapshot escena.json --out frame.png`) y verificar visualmente o por dimensiones/checksum que la escena renderizó sin errores.

---

## 6. Estudio de escenas al estilo Buildbox (respuesta a preguntas 3 y 6 del brief)

- **Toolkit del editor (pregunta 3):** **widgets nativos de Haiku** (`BWindow`, `BOutlineListView` para árbol de escena, `BTextControl`/`BSlider` para inspector de propiedades, `BMenuBar`, `BFilePanel`), **NO** Qt Widgets ni Qt Quick/QML. Respeta `13-PIVOTE-NATIVO.md` y `17-BRIEF §4`; Qt queda aislado al proceso `oxt-3d-worker` que alimenta el lienzo del visor.
- **Qué piezas sí y cuáles no:**
  - **SÍ:** visor 3D con órbita/zoom, árbol de escena, inspector de transformaciones/materiales, cargador `.obj`/`.gltf`, editor de reglas declarativas (`reglas[]`), vista previa y empaquetado a programa Haiku (`.hpkg` / carpeta con `oxt-3d-worker`).
  - **NO:** exportación a Android/iOS/Web/macOS/Windows/Linux, publicación en tiendas, compatibilidad con `.bbdoc`, JavaScript embebido ni física 3D completa en la primera versión (solo colisión AABB simple si hace falta).
- **Estimación por etapas con criterio de corte:**

| Etapa | Alcance | Esfuerzo est. | Criterio de corte (medible) |
|---|---|---:|---|
| **E0 · Sonda P53** | Medir `glteapot`, `qt3d_fps_v2`, contexto GL y `area_id` en Haiku nativo (P53) | 1–2 días | Si `< 10 FPS` (50 cubos) o sin contexto GL → **cortar Qt3D** y pasar a Plan B. |
| **E1 · Worker + G2** | `oxt-3d-worker` (~400 lín.) + 15 funciones + `escena.json` + snapshot PNG | 2 semanas | Abrir JSON con `.obj`, mover cámara, medir FPS y `EXIT=0` en pruebas. |
| **E2 · Widget `view3d`** | `libgl3d.lcb`, `module-gl3d.cpp`, `mc-gl3d-haiku.cpp`, `view3d.lcb` | 2–3 semanas | Pila OXT-B en Haiku muestra cubo girando y dispara `objectClicked`. |
| **E3 · Motor de reglas** | Evaluador de `reglas[]` + pruebas headless + integración `oxt-cli`/`oxt-mcp` | 2–3 semanas | 100 % de `pruebas[]` ejecutables por Hermes sin ratón ni ventana. |
| **E4 · Editor nativo Haiku** | Árbol (`BOutlineListView`), inspector, `BFilePanel`, guardar/abrir | 6–8 semanas | Crear una maqueta de 5 objetos, añadir 2 reglas, guardar y ejecutar. |

- **¿Prototipar primero en macOS con PySide6? (pregunta 6):**
  - **Respuesta:** **SÍ, pero acotado estrictamente a E1/E3 (esquema `escena.json`, motor de reglas y visor)**, nunca al editor.
  - **Ventajas:** entrega valor inmediato en macOS (tours/maquetas/anatomía) en 2 semanas sin esperar a la P53, y valida el esquema JSON con escenas reales.
  - **Trampas:** (1) macOS tiene GPU acelerada y ocultará la lentitud de `Software Pipe` en Haiku; (2) PySide6 tienta a escribir el editor en `QtWidgets`, lo que tiraría a la basura el esfuerzo al pasar a widgets nativos de Haiku; (3) OpenGL Core Profile 4.1 de macOS difiere de Mesa 22.0.5 en Haiku (`supuesto` a validar en E0). **Regla de defensa:** el código compartido solo habla con la interfaz de 15 funciones de G2 y nunca importa `PySide6.QtWidgets`.

---

## 7. Mediciones que propongo hacer en la P53 (respuesta a pregunta 5 del brief)

Antes de escribir código de E1/E2, correr 4 mediciones en **Haiku nativo sobre la ThinkPad P53** (sin QEMU):

1. **`glteapot` (base OpenGL del sistema):** registrar FPS sostenidos durante 30 s y `glGetString(GL_VENDOR / GL_RENDERER / GL_VERSION)` para confirmar si corre por `Software Pipe` o aceleración.
2. **Diagnóstico de contexto GL en Qt6 (`libqhaiku.so` y `libqoffscreen.so`):** sonda mínima de 40 líneas que crea `QOpenGLContext`, imprime `isValid()`, versión GL y hace `glClear` + `glReadPixels` de 1 píxel. Separa de raíz el fallo de contexto GL del fallo de velocidad (`15-QT3D-EN-HAIKU.md:50-56`).
3. **Sonda `qt3d_fps_v2` a `1280×720`:** medir mediana, p95 y uso de CPU para **10, 50 y 200 cubos** (mínimo 60 cuadros tras 10 de calentamiento) tanto con `libqhaiku` como con `libqoffscreen`.
4. **Sonda IPC de frame `1280×720` (`3,69 MB`):** medir ms/cuadro de `oxt-3d-worker` → `area_id` compartida → `BView::DrawBitmap` frente a `pipe` → `BView::DrawBitmap`.

| Métrica en P53 (`1280×720`) | Criterio de aceptación (Go) | Criterio de rechazo (No-Go a Qt3D) |
|---|---|---|
| Contexto GL Qt6 (`libqhaiku` o `libqoffscreen`) | `QOpenGLContext::isValid() == true` y primer cuadro capturado en `< 2 s` | Falla en ambos plugins tras probar perfil Compatibility y Core |
| FPS Qt3D con 50 cubos | **≥ 30 FPS** (interactivo/tours) o **≥ 15 FPS** (solo visor de maquetas/anatomía) | **< 10 FPS** con 50 cubos |
| Transferencia `area_id` + `BView::DrawBitmap` | **≤ 16 ms** mediana (`≥ 60 FPS` de techo de transporte) | **> 33 ms** mediana (`< 30 FPS`) |

Si se dispara el criterio de rechazo de Qt3D pero `glteapot` supera 30 FPS: activar **Plan B** (`oxt-3d-worker` con OpenGL directo + `tinyobjloader`/`cgltf`, ~1.500 líneas C++). Si `glteapot` también cae de 15 FPS: quedarse en **Ruta A** (pre-renderizado desde Blender a PNG/ortofotos en el stack, `14-3D-Y-RENDERIZADO.md:35`).

---

## 8. Riesgos, con su mitigación

| # | Riesgo | Estado | Mitigación concreta |
|---|---|---|---|
| **1** | Qt3D no consigue contexto GL válido con `libqhaiku.so` ni `libqoffscreen.so` (observado sin causa aislada en `15-QT3D-EN-HAIKU.md:48-54`). | Sin verificar en hardware real | Sonda #2 en E0 (P53) antes de E1; si falla, Plan B (`BGLView`/GL puro en el mismo protocolo de worker). |
| **2** | Rendimiento insuficiente de Mesa `Software Pipe` en CPU para escenas reales. | Sin medir en P53 | Sonda #3 en E0 con 10/50/200 cubos y criterio duro `< 10 FPS` = rechazo; activar render bajo demanda (solo repintar cuando cambia cámara o escena, no a 60 Hz fijos). |
| **3** | Acoplamiento accidental a Qt en el IDE si se prototipa en macOS con PySide6. | Riesgo de proceso | Congelar las 15 funciones de G2 y el esquema `escena.json`; prohibir `QtWidgets` en código compartido. |
| **4** | Fuga o desincronización de `area_id` compartida al redimensionar `view3d`. | Supuesto técnico | Doble búfer con número de generación (`gen_id`) en el mensaje JSON-RPC y recreación atómica del área al cambiar `(w, h)`. |
| **5** | Retraso de la GUI nativa de OXT-B (aún en fase de mesa). | En curso | E1 y E3 corren de forma independiente vía `oxt-cli`/`oxt-mcp` y snapshot PNG, sin bloquearse por G1–G5. |

---

## 9. Lo que NO haría, y por qué

1. **No enlazar `-lQt63D*` dentro de `engine.gyp` de OpenXTalk-Beyond:** contradice `17-BRIEF §4` (peso opcional) y mezcla `QGuiApplication` con `BApplication` en un solo proceso (`15-QT3D-EN-HAIKU.md:62-78`).
2. **No instalar `pyside6_python3.14` en la VM de Haiku:** desinstala `llvm17_clang-17.0.6-3` (`15-QT3D-EN-HAIKU.md:102-108`) y rompe el entorno de compilación.
3. **No escribir un clon de Buildbox ni importar `.bbdoc`:** el motor propietario de Buildbox no existe en Haiku y `.bbdoc` es zona gris legal (`15-QT3D-EN-HAIKU.md:194-200`); nuestro formato JSON abierto es más simple y legible para agentes Hermes.
4. **No usar `QtWidgets`/`QML` para el editor del estudio de escenas:** violaría el pivote nativo decidido por Jorge (`13-PIVOTE-NATIVO.md`).
5. **No reimplementar un 3D Kit desde cero en software:** incluso BeOS lo depreció a favor de OpenGL (`16-3D-AVANCE-INVESTIGACION.md:36`) y `14-3D-Y-RENDERIZADO.md:36-37` muestra que consume semanas-meses antes de tener cargadores o materiales.

---

## 10. Fuentes y mediciones propias

- **Documentos de la mesa leídos:** `gui/16-3D-AVANCE-INVESTIGACION.md`, `gui/15-QT3D-EN-HAIKU.md`, `gui/14-3D-Y-RENDERIZADO.md`, `gui/13-PIVOTE-NATIVO.md`, `gui/11-PYTHON-GUI-E-IDE-PYTHON.md`, `gui/17-BRIEF-3D-ANTIGRAVITY-CLAUDE.md`.
- **Fuentes primarias históricas de BeOS:** `gui/material/be/3D_on_the_BeOS.txt` (`L109-122`, `L156-183`, `L212-224`: `GLView`/`GLScreen`, software-only en DR9, `LockGL()`/`SwapBuffers()`, complejidad de GL sin modelo de mundo) y `gui/material/be/Be_Newsletters_Volume_1_1995_1996.txt` (`L19-32`, `L129-147`: razón del 3D Kit frente a OpenGL).
- **Árbol real `/boot/home/oxt-beyond` (verificado por lectura directa):** `engine/src/browser.lcb` (531 lín.), `engine/src/module-browser.cpp` (88 lín., `MCEngineBrowserLibrarySetupRunloop` en `L32-62`), `extensions/widgets/browser/browser.lcb` (884 lín.).
- **Mediciones propias en Haiku OS:** `gui/P4-BLIT.md` (`BView::DrawBitmap + Sync` en `1280×720`: `12,571 ms` mediana / `72,5 FPS` completo, `0,312 ms` / `3.169 FPS` sucio `200×100`, `0,001 ms` `LockLooper`) y `PYTHON-AB.md` (patrón de pruebas declarativas con `oxt-build test` + `oxt-cli`).
