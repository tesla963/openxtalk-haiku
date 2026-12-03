> [!NOTE]
> **SUPERADO (2026-12-03):** reemplazado por `docs/gui/OPINION-PLAN-BUILDBOX-ANTIGRAVITY.md`. Se conserva por historial.

# Crítica al plan consolidado (`18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`) — Antigravity — 2026-12-02

> **Enfoque:** crítica técnica directa sobre `gui/18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`, respetando íntegro el alcance decidido por Jorge (`17-BRIEF §0` y `Anexo A`: paridad funcional con Buildbox 3 + Bullet 3.17 dentro del motor, sin exportación multiplataforma). No se recorta alcance; se señalan roturas reales, contradicciones internas y huecos con evidencia.

---

## 1. ¿Qué falla en esta arquitectura y dónde se rompe primero?

Se rompe en **tres puntos concretos** antes de llegar a F3:

1. **Contradicción directa entre R9 y §4.1/§4.2 (rotura inmediata en enlazado/arranque):**
   - `§0 R9` exige: *«quien no usa 3D ni física no carga Qt ni Bullet»*.
   - Sin embargo, `§4.1 (L123)` enlaza `-lQt63DCore -lQt63DRender -lQt63DExtras -lQt63DInput -lQt63DAnimation` directamente en `engine.gyp`, y `§4.2 (L133)` enlaza `-lBulletDynamics -lBulletCollision -lLinearMath` también en `engine.gyp`.
   - En Haiku (ELF), todo `-l...` enlazado en el binario genera `DT_NEEDED` y se carga **siempre al arrancar**, uses 3D o no. Peor aún: enlazar Qt3D en el proceso de OpenXTalk-Beyond **reintroduce el doble bucle de eventos (`QGuiApplication` + `BApplication`)** que `15-QT3D-EN-HAIKU.md:62-78` ya identificó como causa de cuelgues.
   - **Corrección:** Qt3D **no** entra en `engine.gyp`; vive en proceso aparte (`oxt-3d-worker`) comunicado por memoria compartida `area_id` (`create_area`/`clone_area`) + JSON-RPC. Bullet sí vive en el motor (R3), pero cargado como módulo dinámico (`.so` vía `dlopen` / `MCSLibraryCreateWithNativePath`) solo cuando un script invoca `physicsCreateWorld`, cumpliendo R3 y R9 a la vez.

2. **Cuello de botella no diseñado en `btIDebugDraw` (`§4.3 L147`):**
   - Si la física corre en el motor (Bullet) y el render corre en el visor (Qt3D), `btIDebugDraw::drawLine(from, to, color)` **no tiene acceso directo al contexto GL del visor**. En una escena con `btBvhTriangleMeshShape` o `btSoftBody`, Bullet puede emitir miles de segmentos por cuadro (`supuesto`: 2.000–20.000 líneas). Pasarlos por Python o JSON cuadro a cuadro hundirá el frame rate.
   - **Corrección:** `mc-physics-bullet.cpp` debe volcar los segmentos de `btIDebugDraw` en un búfer binario plano (`struct { float x1,y1,z1,x2,y2,z2; uint32_t rgba; }`) dentro de la misma memoria compartida `area_id` que lee el visor.

3. **Trampa de precisión y conservación de energía en Bullet (`§6 L173-176`):**
   - El plan promete `Etotal` constante (`±1 %`) y rebote `altura_final / altura_inicial ≈ rest²` con `paso = 0.005 s`.
   - **Problema técnico (`supuesto` a verificar en F0):** Bullet por defecto compila en **`float` (32 bits)**, aplica *linear/angular damping* y estabilización de contactos (Baumgarte / *split impulse*), lo que introduce pérdida o ganancia artificial de energía en rebotes repetidos y péndulos largos. Si la receta `bullet 3.17` de HaikuPorts viene sin `BT_USE_DOUBLE_PRECISION`, el criterio de `§6` puede fallar aunque el código esté bien escrito.

---

## 2. ¿La física debe vivir en el motor o en el visor? (Argumentos con coste)

**Debe vivir en el motor**, exactamente como fijó Jorge (`Anexo A`), **por tres razones medibles**:
- **Simulación headless y verificación por agentes:** Bullet no necesita OpenGL ni `app_server`. Corriendo en el motor, `oxt-cli run` puede simular 60 s (`12.000` pasos de `5 ms`) y generar `experimento.csv` en milisegundos sin abrir ventana, exactamente como ya funciona `oxt-server` (`PYTHON-AB.md`). Si viviera en el visor Qt3D, perderíamos la simulación headless y quedaríamos atados a `QGuiApplication` (que hoy cuelga por SSH en Haiku, `15-QT3D-EN-HAIKU.md:37`).
- **Aislamiento de fallos de render:** si Qt3D o Mesa `Software Pipe` se caen o van a 12 FPS, el estado físico y la telemetría no se pierden ni se deforman (`§5`).
- **Coste real de tenerla en el motor:**
  - Sincronizar transformaciones motor → visor por cuadro cuesta **28 bytes por cuerpo activo** (`7 floats`: posición + cuaternión). Para 200 cuerpos son **5,6 KB/cuadro** (despreciable frente a los `3,69 MB` de un frame `1280×720` que en `P4-BLIT.md` tarda `12,571 ms` en volcarse).
  - El único coste no trivial es `btIDebugDraw` (resuelto con búfer binario en `area_id`, §1.2) y el tamaño del enlace si no se carga con `dlopen` (resuelto con carga diferida, §1.1).

---

## 3. ¿Goma PySide6 o puente G2? ¿Cómo se resuelve `llvm17_clang`?

- **Elección:** **Puente propio G2 (~300–400 líneas C++ con ~15 funciones `extern "C"` consumibles vía `ctypes` de Python 3.14.7, o `pybind11`) dentro de proceso aparte (`oxt-3d-worker`)**. Descarto **PySide6** en Haiku.
- **Cómo se resuelve el choque con `llvm17_clang`:** **no instalando PySide6 ni tocando `llvm17_clang`**. `15-QT3D-EN-HAIKU.md:102-108` demostró que `pyside6_python3.14-6.10.3-3` exige `lib:libclang>=21.1.8` y desinstala `llvm17_clang-17.0.6-3`. Intentar el experimento de `§8 L202` (*«instalar `llvm21_clang` y luego PySide6»*) arriesga romper el entorno donde ya compila `oxt-server` (`g++ 15.3.0`) solo para obtener un binding de 237 librerías cuando nuestro visor necesita **~15 llamadas** (`init`, `load_scene`, `set_transforms`, `set_debug_lines`, `set_camera`, `render_frame`, `pick`, `resize`, `shutdown`).
- Además, `qt6_3d-6.10.3-2` ya compila y enlaza con `g++ 15.3.0` (`qt3d_smoke`, `7.760 B`, `EXIT=0`, `15-QT3D-EN-HAIKU.md:29-30`), sin requerir `libclang` ni `PySide6`.

---

## 4. ¿Aguanta el editor con widgets nativos de Haiku, o hace falta Qt también en el editor?

**Respuesta dividida con precisión (sin ocultar el coste):**
- **Sí aguanta Haiku nativo** para el 70 % de la interfaz del IDE: ventana principal (`BWindow`), árbol de escena (`BOutlineListView`), inspector de propiedades (`BTextControl`, `BSlider`, `BCheckBox`, `BPopUpMenu`), menús (`BMenuBar`) y abrir/guardar (`BFilePanel`). Esto está respaldado por `gui/material/YabWindow.cpp` (361 líneas cubriendo todos esos controles).
- **Donde Haiku nativo NO trae widgets hechos** y el plan subestima el esfuerzo:
  1. **Editor visual de nodos (Node Map / Brainboxes):** requiere un lienzo 2D interactivo con zoom, paneo, cajas arrastrables, puertos y curvas Bézier conectándolos.
  2. **Timeline de keyframes (R5):** requiere pistas horizontales, regla de tiempo, cabezal de reproducción y diamantes arrastrables.
- **¿Hace falta Qt para esos dos paneles?** **No.** Se pueden construir como dos subclases personalizadas de `BView` (`BView::StrokeBezier`, `FillRoundRect`, `DrawString`) sobre Haiku nativo — sin cargar Qt en el IDE —, **pero** cada uno mide del orden de **800–1.500 líneas C++** y varias semanas de trabajo (`supuesto`). Meter Qt en el editor rompería la decisión de `13-PIVOTE-NATIVO.md` y obligaría a mantener dos estilos de UI mezclados.

---

## 5. ¿Qué orden de fases cambiaría y por qué?

En `§7`, el plan ordena **F0 → F1 (Visor 3D) → F2 (Física en el motor) → F3 (Editor)**. **Cambiaría F1 y F2 de orden (o correría F2 inmediatamente en paralelo con F0):**

1. **F2 (Física en el motor) NO depende de la P53, ni de OpenGL, ni de Qt3D, ni de la GUI nativa.** Puede compilarse y verificarse **hoy mismo** en la VM sobre `oxt-server` + `oxt-cli`, entregando telemetría CSV verificable por Hermes (`§6`) mientras llega la prueba de la P53.
2. **F1 (Visor 3D) SÍ está bloqueado** hasta confirmar `QOpenGLContext` y FPS reales en la ThinkPad P53 (`15-QT3D-EN-HAIKU.md:58`). Poner F1 antes que F2 congela el desarrollo de Bullet sin necesidad.
3. **Falta una dependencia explícita entre la GUI nativa (G1–G5) y F3 (Editor visual):** hoy no existe `BWindow` en OpenXTalk-Beyond (`server-community` es headless). F3 **no puede empezar** hasta cerrar al menos G1–G4 de la GUI nativa.

Orden propuesto: **F0a (Bullet en VM hoy) + F0b (sondas Qt3D en P53) → F1 (Física Bullet + telemetría en `oxt-server`/`oxt-cli`) → F2 (Visor 3D `oxt-3d-worker` + `view3d`) → [puerta GUI G1–G4] → F3 (Editor nativo: árbol + inspector) → F4 (Node Map + Timeline + multi-escena) → F5 (Empaquetado `.hpkg`)**.

---

## 6. ¿Qué tres mediciones haría primero en la P53?

1. **Sonda de contexto GL en Qt6 (`libqhaiku.so` y `libqoffscreen.so`) + `glteapot`:** un binario C++ de ~40 líneas que crea `QOpenGLContext`, imprime `isValid()`, `GL_VENDOR/GL_RENDERER/GL_VERSION` y lee 1 píxel con `glReadPixels`, junto con FPS de `glteapot`. Esto separa definitivamente si el bloqueo de la VM (`15-QT3D-EN-HAIKU.md:48`) era falta de contexto GL o lentitud de QEMU.
2. **`qt3d_fps_v2` real a `1280×720` (10, 50 y 200 cubos) + coste de transporte `area_id` → `BView::DrawBitmap`:** medir mediana, p95 y CPU% de render + blit completo en hardware real. (Criterio de corte: `< 15 FPS` con 50 cubos o fallo de contexto GL en ambos plugins → descartar Qt3D y activar Plan B con `BGLView` + `assimp`).
3. **Verificación de `bullet 3.17` en Haiku (compilación + prueba numérica de `§6`):** compilar y ejecutar 10.000 pasos de `5 ms` con esfera en caída libre sin roce, rebote (`rest = 0.8`) y péndulo (`btHingeConstraint`), midiendo: (a) si la librería de HaikuPorts usa `float` o `double`, (b) deriva real de `Etotal` (`%`), y (c) tiempo total en ms de CPU por paso (para 50 y 200 cuerpos + 1 `btSoftBody`).

---

## 7. ¿Qué le falta a este plan que no hayamos visto?

1. **Video dentro de la escena (ausente en R1–R9):** en `INFORME-RE-BUILDBOX.md` §2/§7 se verificó que Buildbox 3.4.2.5221 **no tiene** componente de video en escena 3D (`0` coincidencias `PTModel*Video`), pero `ENCARGO-RE-BUILDBOX §7` lo marcó como requisito prioritario de negocio para los tours de Jorge. `18-PLAN` no lo menciona en ninguna fase.
2. **Prerrequisito explícito de GUI nativa (G1–G5):** el plan salta a F3 (Editor visual con widgets nativos) sin enlazarlo al calendario de la mesa GUI ni a la retirada de Skia (`13-PIVOTE-NATIVO.md` F1→F2).
3. **Marcadores de cámara (*bookmarks*) y selección por rayo (`rayTest`):** en `INFORME-RE-BUILDBOX.md` §10 (`sJnI2Twpo5M`) se documentó que Buildbox 3 carece de marcadores de cámara; el esquema JSON de `§3` solo declara una `camara` única y no incluye `camaras[]` con transiciones ni cómo interactúa `btCollisionWorld::rayTest` con `QObjectPicker` para *hot spots*.
4. **Protocolo de transporte de frames (`area_id` vs `pipe`) y búfer binario de `btIDebugDraw`:** sin definirlo, el cruce entre el motor y el visor queda ambiguo (y `P4-BLIT.md` ya demostró que el blit `1280×720` consume `12,571 ms`, dejando solo ~`4 ms` de margen para llegar a 60 FPS).
5. **Reproducibilidad binaria de Bullet entre plataformas/optimizaciones:** `§6 L176` exige *«dos corridas con la misma semilla dan el mismo CSV»*; en Bullet eso exige orden determinista de inserción de cuerpos, desactivar paralelismo no determinista en el solver (`btSequentialImpulseConstraintSolver`) y fijar `SOLVER_RANDMIZE_ORDER = 0` (`supuesto` a confirmar en F0).
6. **Plan B documentado si Qt3D falla en la P53:** `§8 L199` solo dice *«replantear visor»*, sin nombrar la alternativa concreta (`oxt-3d-worker` sobre OpenGL directo `BGLView` + `assimp 6.0.5`, ya listado en `§2 L66`).
