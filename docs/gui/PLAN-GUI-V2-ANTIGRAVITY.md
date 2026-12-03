# PLAN GUI V2 — IDE nativo de OpenXTalk-Beyond en Haiku OS (Antigravity, 2026-12-03)

> **Versión 2** de `gui/PLAN-ANTIGRAVITY.md` (conservando la v1 intacta como histórico). Actualizado a `19-EXPECTATIVAS-PRODUCTO-Y-PYTHON.md` y `18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`: **paridad funcional con Buildbox 3 + Bullet 3.17 en el motor + Python IDE + edición/producción de video con `ffmpeg`**, usando **100 % widgets nativos de Haiku** en el IDE (cero Skia, cero Qt en el marco del IDE; Qt3D vive exclusivamente en el proceso aparte `oxt-3d-worker` que alimenta el rectángulo del visor 3D). Equipo activo: **Antigravity + Lisa** (sin esperar a Claude). Todo lo no medido se marca `supuesto`.

---

## 1. Principios de arquitectura (IDE + Player sin duplicación)

1. **Un solo marco nativo Haiku (`libbe.so`):** la aplicación principal corre sobre `BApplication` + `BWindow` + `BLayoutBuilder` (`BGroupLayout`/`BSplitView` del Layout Kit de Haiku) y enlaza **0 bytes de Qt**. Cumple R1 y R15 de `19-EXPECTATIVAS`.
2. **Aislamiento de procesos pesados:**
   - **`oxt-3d-worker`** (proceso opcional bajo demanda): único dueño de `Qt3D 6.10.3` + puente G2 (~15 funciones `extern "C"`, sin `PySide6` ni tocar `llvm17_clang-17.0.6-3`).
   - **`ffmpeg`** (paquete del sistema, proceso hijo): render de video y mezcla de pistas.
   - **`python3` (3.14.7 nativo, venv por proyecto)**: ejecución de scripts Python del usuario, `moviepy`, `trimesh`, `numpy`/`scipy`, `gnuplot`.
   - **Bullet 3.17**: dentro del motor C++ (R4), cargado bajo demanda vía `dlopen` (`MCSLibraryCreateWithNativePath`) para respetar R15 (quien no usa física no carga Bullet).
3. **IDE y Player comparten el mismo núcleo de vista:** el modo **Player** (exportación `.hpkg` de R13) instancia únicamente `OxtViewportView` + controles nativos del proyecto + runtime/Bullet, sin cargar los paneles de edición (A, E, F, G).

---

## 2. Diseño de la ventana del IDE — 7 zonas (100 % widgets nativos de Haiku)

Layout raíz con `BSplitView` (vertical y horizontal) para redimensionado fluido y guardado de geometría en atributos BFS:

| Zona | Clase C++ propuesta | Widgets nativos de Haiku | Responsabilidad exacta |
|---|---|---|---|
| **A · Árbol** | `OxtSceneTreeView` | `BOutlineListView` + `BScrollView` | Jerarquía en vivo: Mundo → Escenas → Cámara / Luces / Cuerpos Bullet / Objetos 3D-2D / UI / Pistas de Video. Selección sincronizada por `id` inmutable (no por nombre). Menú contextual (`BPopUpMenu`) para añadir/duplicar/borrar. |
| **B · Proyectos** | `OxtMenuAndHeader` | `BMenuBar` + `BStringView` + `BMenuField` + `BFilePanel` | Menús `Archivo / Edición / Ver / Escena / Física / Video / Ejecutar / Ayuda`, selector de escena activa, abrir/guardar proyecto (`.oxtproj` + `escena.json`), escritura automática de atributos BFS (`OXT:tipo`, `OXT:escenas`, `OXT:energia_ok`) y miniatura `Default.png`. |
| **C · Botonera** | `OxtToolBar` | `BToolBar` + `BButton` | `[▶ Ejecutar]`, `[⏸ Pausa]`, **`[⏭ Paso a paso]`** (invoca `physicsStep` de 5 ms fijo, refresca visor, telemetría e inspector), `[↺ Reiniciar]`, `[📷 Snapshot]`, `[📦 Exportar Haiku]`, conmutador `[Mostrar Debug Bullet]` (`btIDebugDraw`). |
| **D · Área central** | `OxtCenterTabs` | `BTabView` con 6 pestañas | Contiene: **[1] Mapa mental** (`OxtNodeGraphView`), **[2] Escena 3D** (`OxtViewportView`), **[3] Lógica** (`OxtNodeGraphView` reutilizado en modo Brainbox/reglas), **[4] Timeline expandido**, **[5] Video** (`OxtVideoWorkspaceView`), **[6] Python** (`OxtPythonWorkspaceView`). |
| **E · Timeline** | `OxtTimelineView` | `BView` personalizado (`StrokeLine`, `FillRect`, `DrawString`) + `BScrollBar` | Compartido entre **keyframes de escena** (cámara, transformaciones, física) y **pistas de video** (imagen, audio, subtítulos). Regla de tiempo en segundos/cuadros, cabezal arrastrable, zoom temporal, clic para añadir/mover keyframes o recortar clips. |
| **F · Inspector** | `OxtInspectorView` | `BScrollView` + `BTextControl`, `BSlider`, `BCheckBox`, `BColorControl`, `BPopUpMenu` | Propiedades contextuales del nodo seleccionado (`pos/rot/escala`, `masa`, `fricción`, `rebote`, `usa física`, *bookmarks* de cámara, acción de *hot spot*, propiedades de clip de video) + sección de historial Deshacer/Rehacer (`BListView`). |
| **G · Consola / Telemetría** | `OxtConsoleView` | `BTabView` compacto (`Consola` / `Telemetría` / `Errores`) + `BTextView` solo lectura + `BButton` | Salida de `oxt-server`, `python3` y `ffmpeg`; línea en vivo de física (`t`, `y`, `v`, `Ec`, `Ep`, `Etotal`, momento); botón **[Graficar con `gnuplot`]** que abre `grafica.png` generada desde el CSV; clic en error de línea salta al editor Python. |

---

## 3. Integración del visor 3D por memoria compartida (`OxtViewportView` ↔ `oxt-3d-worker`)

Resuelve el transporte de fotogramas y `btIDebugDraw` sin copias IPC y sin mezclar Qt en el IDE:

```text
OxtViewportView (BView en BWindow)                  oxt-3d-worker (Qt3D 6.10.3 + G2)
  1. create_area("oxt_shm_<pid>", 8 MB) ──area_id──► 2. clone_area() mapea la misma RAM
  3. Escribe bloque transforms[N] (28 B/cuerpo)
     + bloque debug_lines[M] (28 B/línea)
  4. Envía JSON por stdin: {"op":"frame","gen":42,"cam":[...],"dirty":[x,y,w,h]}
                                                     5. Qt3D renderiza sobre FBO/offscreen
                                                        y escribe B_RGBA32 en slot (gen%2)
  6. Recibe JSON: {"ok":true,"gen":42,"ms":14.2} ◄──
  7. LockLooperWithTimeout(50000) -> BView::DrawBitmap(fBitmap, dirtyRect, dirtyRect) -> Flush()
```

- **Evidencia de coste (`P4-BLIT.md`, VM Haiku `1280×720`, 120 iteraciones):**
  - Blit completo `1280×720` (`3,69 MB`): **12,571 ms mediana (72,5 FPS)**.
  - Blit región sucia `200×100`: **0,312 ms mediana (3.169 FPS)**.
  - `LockLooper + UnlockLooper` cross-thread: **0,001 ms mediana**.
  - Doble búfer (`slot 0 / slot 1` por `gen % 2`) evita *tearing* mientras el worker pinta el cuadro siguiente.
- **Interacción en el visor:** clics/arrastres de ratón en `OxtViewportView` se envían por JSON (`{"op":"pick","x":...,"y":...}` u órbita de cámara); para física o picking independiente del render, el motor consulta `btCollisionWorld::rayTest`.
- **Etiquetas 3D/2D y *overlays*:** el worker devuelve las coordenadas proyectadas 2D `(u, v)` de los *hot spots* y `OxtViewportView::Draw()` dibuja las etiquetas con `BView::DrawString()` nativo de Haiku (tipografía del sistema, nitidez perfecta, UTF-8 garantizado).
- **Plan B transparente:** si en la P53 (`F0b`) Qt3D falla el contexto GL o baja de `< 15 FPS`, se sustituye únicamente el interior de `oxt-3d-worker` por `BGLView` + `assimp 6.0.5` manteniendo idéntico `OxtViewportView` y el protocolo `area_id`.

---

## 4. Espacio de trabajo de VIDEO (pestaña `[Video]` en zona D + zona E)

Permite **editar y producir video** dentro de OpenXTalk-Beyond sin embeber `libav*` ni cargar librerías pesadas:

- **Modelo de proyecto de video (`video.json`, editable por humano o agente Hermes):**
  - `resolucion` (`1280x720` / `1920x1080`), `fps` (`30`), `pistas`:
    - `video[]`: clips `.mp4`/`.png` o secuencias grabadas directamente desde `[Escena 3D]` (`oxt-3d-worker --record` → pipe `rawvideo` RGBA a `ffmpeg`).
    - `audio[]`: narración de voz (`.mp3`/`.wav`, TTS) y música con volumen/fade.
    - `subtitulos[]`: pistas `.srt` (editables en panel de texto o generadas vía `whisper.cpp` en Haiku / Whisper en red local, `19-EXPECTATIVAS §6`).
- **Interfaz nativa (`OxtVideoWorkspaceView`):**
  - Mitad superior: reproductor/visor de fotograma (`BView` + `BBitmap` extraído con `ffmpeg` al mover el cabezal de la zona E) + controles `▶ / ⏸ / ⏮ / ⏭` y botón **`[Renderizar MP4]`**.
  - Mitad inferior: **reutiliza `OxtTimelineView` (zona E)** mostrando 3 carriles (`Video`, `Audio`, `Subtítulos`) con bloques de clip arrastrables/recortables.
  - Panel derecho (`OxtInspectorView`, zona F): inicio, duración, volumen, estilo de subtítulo quemado y filtro (fade/escala/texto).
- **Motor de render:** Python (`oxt_video.py`, apoyado en `ffmpeg` del sistema y opcionalmente `moviepy`) compila `video.json` a un comando `ffmpeg -filter_complex ...` reproducible, reporta progreso (`frame=`, `time=`) en la zona G (`OxtConsoleView`) y devuelve `EXIT=0` + ruta del `.mp4` final.

---

## 5. Espacio de trabajo de PYTHON (pestaña `[Python]` en zona D)

Convierte a OpenXTalk-Beyond en un **IDE de Python nativo en Haiku** (cumpliendo R11, R12 y criterios P1–P4 de `11-PYTHON-GUI-E-IDE-PYTHON.md`):

- **Componentes nativos (`OxtPythonWorkspaceView`):**
  - Barra superior: selector de `venv` del proyecto (`BMenuField`), archivo `.py` activo, botones `[▶ Ejecutar .py]`, `[⏹ Detener]`, `[📦 Paquetes del venv]`.
  - Editor: `BTextView` monoespaciado con barra lateral de números de línea (`OxtLineNumberView : BView`), tabulación a 4 espacios y atajos estándar (`Cmd/Alt+S`, `Cmd/Alt+R`).
  - Integración con librerías científicas/3D: ejecuta el script en un subproceso `python3` dentro del `venv` seleccionado (`numpy`, `scipy`, `matplotlib`, `trimesh`, `moviepy`, `oxt-py`), transmite `stdout`/`stderr` en tiempo real a la zona G (`OxtConsoleView`), y detecta automáticamente archivos generados (`.png`, `.csv`, `.obj`, `.mp4`) para mostrarlos en el visor o en el árbol (zona A).
  - Errores de sintaxis/ejecución: parser de *tracebacks* de Python (`File "...", line N`) que resalta la línea exacta en el editor (criterio P3).

---

## 6. Orden de construcción concreto y pruebas por paso (Antigravity + Lisa)

En paralelo con `F0a`/`F0b` (Bullet en VM hoy; Qt3D en P53), el IDE nativo se construye en 8 incrementos verificables:

| Paso | Archivos / clases a crear | Qué entrega | Prueba verificable (con `EXIT` y evidencia) |
|---|---|---|---|
| **1** | `engine/src/hk-ide-app.cpp`, `hk-ide-window.h/.cpp` | `OxtIdeApp : BApplication`, `OxtIdeWindow : BWindow` con `BMenuBar`, `BToolBar` y `BSplitView` vacío (zonas A–G). | Ventana abre en Haiku, título correcto, cierra sin zombie (`ps`), `EXIT=0` (**G1**). |
| **2** | `engine/src/hk-ide-tree.cpp`, `hk-ide-inspector.cpp`, `hk-ide-console.cpp` | Zonas A (`BOutlineListView`), F (`BTextControl`/`BSlider`/`BCheckBox`) y G (`BTextView` + `BFilePanel` abrir/guardar `escena.json` + atributos BFS). | Abrir `escena.json`, seleccionar cuerpo `"bola"`, cambiar `masa` de `1.0` a `2.5`, guardar y confirmar JSON + `listattr` BFS (**G4 parcial**). |
| **3** | `engine/src/hk-ide-python.cpp` + `/boot/home/oxt-cli/oxt_py_runner.py` | Pestaña `[Python]` (editor + números de línea + selector `venv` + ejecución en vivo + salto a error). | Criterios **P1–P4** de `11-PYTHON-GUI`: ejecutar `.py` con `math.factorial(6)` → `720` en consola; error de sintaxis marca línea exacta; archivo creado aparece con ruta y tamaño. |
| **4** | `engine/src/libphysics.lcb`, `mc-physics-bullet.cpp`, `module-physics.cpp` | Bullet 3.17 cargado vía `dlopen`, paso fijo `5 ms`, telemetría CSV, botón `[⏭ Paso a paso]` y `[Graficar con gnuplot]`. | Caída libre 10.000 pasos → CSV con `Etotal ±1 %`, gráfica PNG de `gnuplot` visible en el IDE, `oxt-cli check` `EXIT=0` (**F1**). |
| **5** | `engine/src/hk-ide-viewport.cpp` + `/boot/home/oxt-3d/oxt_3d_worker.cpp` | Pestaña `[Escena 3D]` (`OxtViewportView`) + memoria compartida `area_id` + puente G2 (`~15` funciones) + `btIDebugDraw` + *hot spots* y etiquetas. | Escena JSON con `.obj`, esfera cayendo en vivo con vectores `btIDebugDraw`, clic en *hot spot* dispara acción y cambia etiqueta (**F2 / G2–G3**). |
| **6** | `engine/src/hk-ide-timeline.cpp` | Zona E (`OxtTimelineView : BView` personalizado: regla, pistas, cabezal, keyframes arrastrables). | Crear 2 keyframes de cámara en `t=0 s` y `t=4 s`, arrastrar cabezal y verificar interpolación en visor 3D. |
| **7** | `engine/src/hk-ide-video.cpp` + `/boot/home/oxt-cli/oxt_video.py` | Pestaña `[Video]` (pistas imagen/audio/subtítulos sobre `OxtTimelineView` + render `ffmpeg` + grabación desde `oxt-3d-worker`). | Montar 1 clip de escena 3D + 1 audio MP3 + 1 `.srt` → produce `salida.mp4` verificable con `ffprobe` (`EXIT=0`). |
| **8** | `engine/src/hk-ide-nodegraph.cpp` | Pestañas `[Mapa mental]` y `[Lógica]` (`OxtNodeGraphView : BView` con cajas, puertos y curvas `StrokeBezier`) + empaquetado `.hpkg` (Player). | Crear flujo de 3 escenas + 2 reglas tipo Brainbox, guardar, verificar con `oxt-cli` y ejecutar 10 min continuos (**G5 / F4–F5**). |

---

## 7. Estimación de esfuerzo por zona y cuello de botella

| Zona / módulo | Líneas C++/Py est. (`supuesto`) | Esfuerzo est. (días agente) | Riesgo principal |
|---|---:|---:|---|
| Marco `BWindow` + Zonas B/C (Menús, Proyectos, Botonera, BFS) | ~600 lín. | 2,5 días | Bajo (API estándar Interface Kit) |
| Zona A (`BOutlineListView`) + Zona F (Inspector) + Zona G (Consola/`gnuplot`) | ~1.200 lín. | 4,0 días | Bajo–Medio (sincronización bidireccional con JSON) |
| Zona D — Pestaña `[Python]` (IDE Python + runner + errores) | ~700 lín. | 2,5 días | Bajo (Python 3.14.7 ya nativo y probado) |
| Módulo Física Bullet (`dlopen` + paso fijo + telemetría + `btIDebugDraw`) | ~900 lín. | 4,0 días | Medio (`BT_USE_DOUBLE_PRECISION` en `bullet 3.17`) |
| Zona D — Pestaña `[Escena 3D]` (`OxtViewportView` + `oxt-3d-worker` G2 + `area_id`) | ~1.000 lín. | 5,0 días | **Alto hasta F0b en P53** (contexto GL y FPS de Qt3D) |
| Zona D — Pestaña `[Video]` + `oxt_video.py` (`ffmpeg`) | ~700 lín. | 3,5 días | Medio (sincronía de vista previa de fotogramas) |
| **Zona E — `OxtTimelineView` (cuello de botella UI #1)** | **~1.200 lín.** | **5,0 días** | **Alto** (interacción fina: zoom, arrastre, recorte, doble uso animación+video) |
| **Zona D — `OxtNodeGraphView` Mapa mental + Lógica (cuello de botella UI #2)** | **~1.300 lín.** | **5,5 días** | **Alto** (pan/zoom, hit-testing de puertos y curvas Bézier en `BView` propio) |
| **Total estimado (IDE nativo completo + 3D + Física + Video + Python)** | **~7.600 lín.** | **32,0 días** | *(con valor vendible ya en día 10–15: Física + Python + Tours)* |

**Cuellos de botella reales:**
1. **Técnico (bloqueo externo):** `F0b` en la ThinkPad P53 (confirmar contexto GL y FPS de Qt3D). Por eso los pasos 1–4 (marco IDE, Python IDE, Bullet + `gnuplot`) avanzan **antes** sin quedar bloqueados.
2. **De desarrollo UI:** **Zona E (`OxtTimelineView`)** y **`OxtNodeGraphView`** (`Mapa mental` + `Lógica`) son las dos únicas piezas que el Interface Kit de Haiku no trae prefabricadas. Unificarlas (un solo timeline para animación+video, un solo grafo para mapa mental+lógica) recorta casi a la mitad el código personalizado necesario.
