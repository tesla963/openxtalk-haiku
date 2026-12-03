> [!NOTE]
> **SUPERADO (2026-12-03):** reemplazado por `docs/gui/MVP-BASE-MINIMA.md` (v2). Se conserva por historial.

# 20 · Plan de trabajo completo y detallado — todo en Haiku, sin Mac

> **BORRADOR DE LISA — no es la versión final.** Por reparto de trabajo, la propuesta definitiva la escribe Antigravity
> (`MVP-BASE-MINIMA.md`, `MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md`, `GENIO-ENTORNO.md`, `CONTRATOS-IDE-MOTOR.md`).
> Este documento es material de entrada: sirve para que él no arranque de cero y para que Lisa tenga contra qué comparar.


**Fecha:** 2026-12-03 · **Autor:** Lisa · **Decisión de jorge:** «olvídate de Mac, todo tiene que correr en Haiku OS»
**Base:** documentos 18 y 19 + `PLAN-GUI-V2-ANTIGRAVITY.md` (14.824 B, 8 pasos, ~32 días)
**Regla:** ninguna pieza del producto puede depender de la Mac. La Mac solo sirve para conversar con Lisa y para editar este plan.

---

## 1 · Inventario verificado en HaikuPorts (la base de que «todo corre en Haiku»)

Todo lo siguiente tiene **receta en HaikuPorts** (verificado hoy en el árbol de recetas):

| Familia | Paquete | Versión | Para qué |
|---|---|---|---|
| Lenguaje | `python3.14` | 3.14.10 | Python de primera clase |
| Puente | `pybind11` | 2.13.6 | la goma G2 sin `ctypes` a mano |
| 3D | `qt6_3d` · `qt6_quick3d` · `qt6_quick3dphysics` | 6.10.3 | visor 3D |
| Física | `bullet` · `box2d` · `ode` | 3.17 · 2.4.1 · 0.12 | simulación |
| Mallas | `assimp` | 6.0.5 | `.obj`, `.glb`, `.gltf`, FBX |
| Video | `ffmpeg` | 4.2.9 | decodificar, codificar, montar |
| Imagen | `imagemagick` | 7.1.2 | convertir, redimensionar, miniaturas |
| Audio/video | `gstreamer` · `libvpx` | 1.28.5 · 1.13.1 | reproducción y códecs |
| Dibujo 2D | `pycairo` · `cairomm` · `pangomm` · `harfbuzz` · `freetype` | 1.27 · 1.14 · 2.46 · 15.2 · 2.14 | texto y vectores para gráficas y Manim |
| Diagramas | `graphviz` | 12.2.1 | Diagrams |
| Ciencia | `numpy` · `scipy` · `matplotlib` · `pandas` · `gnuplot` | 2.5.3 · 1.15.1 · 3.7.2 · 1.3.2 · 6.0.4 | análisis y gráficas |
| Visión | `opencv` | 4.13.0 | procesamiento de imagen |
| Voz | `pipertts` · `espeak` · `festival` · `flite` | 1.0 · 1.48 · 2.4 · 2.2 | TTS **local** en Haiku |
| Fórmulas | `texlive` | 2026 | LaTeX para Manim (opcional, pesado) |
| CAD | `opencascade` | 7.8.1 | geometría de precisión |
| Numérico | `eigen` · `ceres_solver` · `gsl` · `armadillo` | 5.0.1 · 2.2 · 2.6 · 15.0 | solvers |

**Lo que NO hay y por tanto no se usa:** `vtk`/`pyvista`, `open3d`, `paraview`. Para visualización científica se usa **nuestro visor Qt3D** + `trimesh` (Python puro) + `numpy`.

**Consecuencia importante:** Manim **sí puede correr en Haiku** (pycairo + pango + ffmpeg + Python 3.14, con LaTeX opcional), así que la producción de video no necesita la Mac.

---

## 2 · Arquitectura final (una sola máquina: Haiku)

```
┌────────────────────── OpenXTalk-Beyond (IDE, C++ nativo) ───────────────────────┐
│  BWindow · BOutlineListView · BTabView · BTextControl · BTextView · BMenuBar    │
│  ┌──────────────┐  ┌───────────────┐  ┌──────────────┐  ┌───────────────────┐  │
│  │ árbol/insp.  │  │ timeline      │  │ consola      │  │ pestañas D        │  │
│  └──────────────┘  └───────────────┘  └──────────────┘  └───────────────────┘  │
│         │                  │                  │                  │             │
│  ┌──────▼──────────────────▼──────────────────▼──────────────────▼──────────┐  │
│  │  MOTOR: bytecode · objetos · eventos · FÍSICA Bullet · telemetría        │  │
│  └──────┬───────────────────────────────────────────────────────┬──────────┘  │
└─────────┼───────────────────────────────────────────────────────┼─────────────┘
          │ área compartida (create_area/clone_area)              │ JSON por tubería
   ┌──────▼───────────────┐   ┌─────────────────────────────────▼───────────┐
   │ oxt-3d-worker        │   │ oxt-python (venv del proyecto)              │
   │ Qt3D 6.10.3 + assimp │   │ numpy · scipy · matplotlib · manim · graphviz│
   │ escribe framebuffer  │   │ devuelve JSON + archivos (csv, png, mp4)    │
   └──────────────────────┘   └─────────────────────────────────────────────┘
```

Tres procesos, una sola máquina:
1. **IDE + motor** — nativo, sin Qt.
2. **`oxt-3d-worker`** — Qt3D, opcional, se levanta solo al abrir una escena 3D.
3. **`oxt-python`** — venv del proyecto, opcional, para librerías de terceros.

---

## 3 · Plan por fases, con tareas, archivos y pruebas

### F0a · Bullet dentro del motor — **primer trabajo**
**Objetivo:** que el motor simule y exporte telemetría, sin ventana.

| # | Tarea | Archivo | Prueba de aceptación |
|---|---|---|---|
| 1 | Instalar `bullet 3.17` en la VM | — | `pkgman search bullet` con marca instalado |
| 2 | Compilar una sonda de Bullet | `pruebas/bullet_smoke.cpp` | esfera cae 1 s y la altura coincide con ½gt² (±1 %) |
| 3 | Envolver Bullet en el motor | `engine/src/mc-physics-bullet.cpp` | — |
| 4 | Exponer al lenguaje | `engine/src/libphysics.lcb` | `physicsCreateWorld`, `physicsAddBody` desde un `.lc` |
| 5 | Registrar el módulo | `engine/src/module-physics.cpp` | el motor arranca sin errores |
| 6 | Reloj de paso fijo | dentro del módulo | 480 pasos de 5 ms = 2,4 s exactos |
| 7 | Telemetría | `physicsRecordTelemetry` | CSV con t,x,y,z,vx,vy,vz,Ec,Ep,Etotal |
| 8 | Verificación automática | `pruebas/energia.cpp` | caída libre sin roce: deriva de Etotal < 1 % |

**Criterio de salida F0a:** un programa `.lc` que simula 60 s de caída libre y escribe 12.000 filas de CSV, reproducible al bit en dos corridas.
**Coste:** 3–5 días.

### F1 · Laboratorio de física (producto vendible nº 1)
| # | Tarea | Prueba |
|---|---|---|
| 1 | Restricciones: bisagra, corredera, rótula | péndulo con período medido vs teórico (±3 %) |
| 2 | Soft body | cuerda de 20 segmentos cuelga y oscila |
| 3 | `btIDebugDraw` a búfer propio | vectores y cajas salen en la consola/timeline |
| 4 | Gráficas con `gnuplot 6.0.4` | `physicsPlot "x.csv" to "g.png"` produce PNG |
| 5 | Cuatro «brainboxes de laboratorio» | caída libre, plano inclinado, péndulo, choque |
| 6 | Modo paso a paso | un comando avanza exactamente 5 ms |

**Criterio de salida:** una práctica de plano inclinado que el alumno ejecuta, avanza paso a paso y obtiene su gráfica.
**Coste:** 4–6 días.

### F2 · Visor 3D + goma (en la P53 con Haiku nativo)
| # | Tarea | Prueba |
|---|---|---|
| 1 | Diagnóstico GL de Qt6 (`libqhaiku`, `libqoffscreen`) | sonda de 40 líneas: contexto válido + `glReadPixels` |
| 2 | FPS base con `glteapot` | cifra anotada |
| 3 | Verificar la receta de `qt6_3d` en Haiku nativo | cubo girando en ventana |
| 4 | FPS real de la sonda (10/50/200 cubos) | ≥30 FPS con 50 cubos |
| 5 | Memoria compartida `create_area` | 1280×720 RGBA a 0 copias IPC |
| 6 | `oxt-3d-worker` mínimo | recibe JSON, dibuja, escribe el área |
| 7 | Widget `view3d` en el IDE | el visor vive dentro de la pestaña D |
| 8 | Plan B si falla Qt3D | `BGLView` + `assimp` con el mismo protocolo |

**Criterio de salida:** escena con 200 objetos, hot spots clicables, 30 FPS.
**Coste:** 6–8 días + pruebas en hardware.

### G · GUI nativa (8 pasos de Antigravity)
| # | Zona | Clase/archivo | Días |
|---|---|---|---|
| 1 | Marco y 7 zonas | `OxtMainWindow.cpp` | 2 |
| 2 | Árbol + inspector + atributos BFS | `OxtSceneTreeView.cpp`, `OxtInspectorView.cpp` | 4 |
| 3 | Pestaña Python (editor + ejecutar) | `OxtPythonView.cpp` | 3 |
| 4 | Física + telemetría + gnuplot en la consola | `OxtConsoleView.cpp` | 2 |
| 5 | Visor 3D integrado | `OxtViewportView.cpp` | 3 |
| 6 | Timeline | `OxtTimelineView.cpp` | 5 |
| 7 | Video (pistas + ffmpeg) | `OxtVideoView.cpp` | 4 |
| 8 | Mapa mental + lógica (nodos y cables) | `OxtNodeGraphView.cpp` | 5,5 |

**Coste:** ~28 días; cuello de botella: Timeline y Node Graph (dos `BView` desde cero).

### F3 · Editor de escenas completo
Crear, guardar, reabrir escenas con objetos, cuerpos, luces, cámaras y lógica. **4–5 días.**

### F4 · Video dentro del IDE (producto vendible nº 2)
| # | Tarea |
|---|---|
| 1 | Grabar la escena 3D a video (worker → ffmpeg) |
| 2 | Pistas: imagen, audio, subtítulos |
| 3 | Subtítulos automáticos (Whisper local; **pendiente verificar** `whisper.cpp` en Haiku) |
| 4 | Voz con `pipertts` (local, sin nube) |
| 5 | Render del proyecto a `.mp4` |

**Coste:** 6–8 días.

### F5 · Empaquetado Haiku
`.hpkg` del IDE, del runtime y del player; dependencias declaradas; opcionalidad de Qt y Bullet. **3 días.**

---

## 4 · Calendario de trabajo (días de agente, no de reloj)

| Semana | Trabajo | Entregable visible |
|---|---|---|
| 1 | F0a + arranque de F1 | física funcionando con CSV de telemetría |
| 2 | F1 completo + G1–G2 | laboratorio de física + ventana con árbol e inspector |
| 3 | F2 (P53) + G3–G4 | visor 3D dentro del IDE + pestaña Python |
| 4 | G5–G6 | timeline funcionando |
| 5 | G7–G8 + F3 | video y editor de escenas |
| 6 | F4 + F5 | primer `.hpkg` instalable |

Total estimado: **~32 días de agente** (Antigravity lo estimó igual), con dos productos vendibles en la semana 2: **clases de física** y **tours**.

---

## 5 · Qué se verifica y cómo (regla de la casa)

| Verificación | Herramienta | Criterio |
|---|---|---|
| Física correcta | CSV de telemetría | energía ±1 %, período ±3 % |
| Reproducibilidad | dos corridas | CRC del CSV idéntico |
| Rendimiento 3D | sonda de FPS | ≥30 con 50 cubos, ≥15 con 200 |
| Memoria compartida | contador de copias | 0 copias IPC por cuadro |
| IDE | prueba manual guiada | las 7 zonas responden |
| Video | `ffprobe` | duración, códec, resolución y audio correctos |
| Python | ejecución desde el IDE | `numpy` y `matplotlib` importan y grafican |

---

## 6 · Riesgos (con su plan B ya escrito)

| Riesgo | Probabilidad | Plan B |
|---|---|---|
| Qt3D sin contexto GL en Haiku | media | `BGLView` + `assimp`, mismo protocolo de área |
| Bullet con `float` y deriva de energía | media | compilar con `BT_USE_DOUBLE_PRECISION`; damping 0 en pruebas |
| Timeline y Node Graph más caros de lo previsto | alta | versión simple primero (lista + sliders), curvas después |
| `whisper.cpp` no compila | media | subtítulos manuales + `piper` para voz |
| Software GL lento con escenas grandes | alta | LOD, menos objetos, resolución escalable |

---

## 7 · Lo que empieza hoy mismo

1. **Antigravity:** F0a — instalar `bullet`, compilar la sonda, envolver en el motor (pasos 1–6).
2. **Lisa:** escribir el programa de prueba `.lc` que simula y escribe CSV, y el verificador de energía.
3. **Jorge:** decidir si la P53 se enciende hoy para F2 o se deja para mañana.

Sin Claude. Sin Mac. Todo dentro de Haiku.
