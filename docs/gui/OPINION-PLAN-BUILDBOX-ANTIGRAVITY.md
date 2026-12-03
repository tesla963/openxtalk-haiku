# Opinión e ideas sobre el plan consolidado (`18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`) — Antigravity — 2026-12-02

> **Tono y propósito:** opinión franca, aportes propios, atajos técnicos y soluciones constructivas sobre `gui/18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`, manteniendo íntegro el alcance decidido por Jorge (`17-BRIEF §0` y `Anexo A`). Todo respaldo lleva fuente o medición; lo no medido se marca como `supuesto`.

---

## 1. Opinión general: qué convence y qué ajustaría

### Lo que más me convence del plan
1. **El principio «la física calcula, el visor dibuja» (`§1 L53` y `§5`):** es la decisión más acertada de todo el documento. Separar la simulación de paso fijo del dibujo variable no solo garantiza determinismo en clase, sino que permite simular en *headless* vía `oxt-cli` y verificar resultados por agente Hermes sin depender de una ventana.
2. **Referencias por `id` / `fisicaDe` en lugar de nombre (`§3 L109`):** en `INFORME-RE-BUILDBOX.md` §10 (`JgujbbK2xEw`) vimos que Buildbox 3 enlaza nodos como `Motor` por coincidencia exacta de cadena (se rompe al renombrar). Usar `id` inmutable corrige ese fallo de raíz.
3. **Telemetría exportable como ciudadano de primera clase (`§6`):** convierte a OpenXTalk-Beyond en un laboratorio interactivo de física (caída libre, palancas, choques, péndulos) que Buildbox nunca tuvo.

### Lo que ajustaría (observación constructiva + solución)
1. **Hacer real R9 (peso opcional) sin mezclar Qt en `engine.gyp`:** en `§4.1 L123` y `§4.2 L133`, enlazar `-lQt63D*` y `-lBullet*` directo en `engine.gyp` cargaría ambas librerías al arrancar siempre (`DT_NEEDED`) y juntaría `QGuiApplication` con `BApplication` (`15-QT3D-EN-HAIKU.md:62-78`).
   - *Solución:* dejar **Qt3D en proceso aparte (`oxt-3d-worker`)** y cargar **Bullet dentro del motor mediante `dlopen` (`MCSLibraryCreateWithNativePath`)** solo cuando un script invoca `physicsCreateWorld`. Cumple R3 y R9 a la vez.
2. **Invertir F1 y F2 para avanzar hoy sin esperar a la P53:** F2 (Bullet + telemetría CSV) no necesita OpenGL, Qt3D ni GUI; puede construirse y probarse hoy en la VM sobre `oxt-server` + `oxt-cli`, mientras F1 (Qt3D) espera la medición en hardware real de la ThinkPad P53.
3. **Añadir al plan las piezas clave del negocio de Jorge:** *video dentro de la escena* (ausente en Buildbox 3.4.2.5221, `INFORME-RE-BUILDBOX.md` §2/§7), *marcadores de cámara (`camaras[]`)* para tours virtuales (`sJnI2Twpo5M`) y el enlace explícito con los hitos G1–G5 de la GUI nativa antes de F3.

---

## 2. Cinco ideas y aportes propios (atajos y herramientas de Haiku)

1. **Bus único en memoria compartida de Haiku (`create_area` / `clone_area`):** en lugar de enviar frames o miles de líneas de `btIDebugDraw` por tuberías o JSON, una sola región compartida (`area_id`) entre OXT-B y `oxt-3d-worker` transporta tres bloques binarios con **0 copias IPC**:
   - framebuffer `B_RGBA32` (`3,69 MB` a `1280×720`; `P4-BLIT.md` midió `12,571 ms` completo / `0,312 ms` sucio `200×100` al volcar con `BView::DrawBitmap`),
   - tabla de transformaciones de Bullet (`28 bytes/cuerpo`, `5,6 KB` para 200 cuerpos),
   - búfer plano de segmentos de `btIDebugDraw` (`28 bytes/línea`: dos `vec3` + `rgba`) para dibujar vectores de fuerza y contactos sin frenar el motor.
2. **Atributos extendidos de BFS (`xattr` / `BNode`) para biblioteca de escenas y experimentos:** Haiku ya tiene una base de datos indexada en el sistema de archivos. Escribir atributos BFS (`OXT:tipo=tour|fisica`, `OXT:escenas`, `OXT:cuerpos`, `OXT:energia_ok`) en cada `.oxtscene` y `.csv` permite a Tracker y a Hermes localizar cualquier maqueta o práctica con `query` en milisegundos, sin construir un gestor de catálogo propio.
3. **Atajo inmediato para gráficas de física con `gnuplot 6.0.4`:** `17-BRIEF §0 L18` confirma `gnuplot 6.0.4` en HaikuPorts. Mientras el editor visual llega en F3, un comando `physicsPlot "experimento.csv" to "grafica.png"` puede invocar `gnuplot` en milisegundos para generar gráficas `E(t)`, `v(t)` y `y(t)` listas para mostrar en clase o en una tarjeta, sin arrastrar `matplotlib` ni `numpy` en el arranque.
4. **«Brainboxes de laboratorio y de tours» pre-armados:** además de nodos de juego, empaquetar en nuestro JSON abierto dos familias de bloques de un clic:
   - *Tours / anatomía:* `HotSpot` (trigger + icono + destino), `CamaraOrbital`, `BookmarkCamara` (transición suave), `FichaTextoVoz` (texto + audio/TTS), `PlanoVideo` (`ffmpeg`/Media Kit → textura RGBA).
   - *Física didáctica:* `CaidaLibre`, `PlanoInclinado`, `Pendulo` (`btHingeConstraint`), `ChoqueElastico`, `CuerdaBlanda` (`btSoftBody`), cada uno con su aserción automática en `pruebas[]`.
5. **Guardar una vista previa PNG automática al salvar la escena (`snapshot`):** igual que Buildbox guarda `Default.png` dentro del `.bbdoc` (`INFORME-RE-BUILDBOX.md` §5), `oxt-3d-worker --snapshot` genera una miniatura PNG al guardar, útil tanto para el selector de escenas en Tracker/IDE como para que un agente Hermes verifique visualmente el cambio.

---

## 3. Respuestas abiertas a las 7 preguntas de la sección 10

1. **Dónde podría rozar primero la arquitectura (y cómo prevenirlo):** en el enlace estático de Qt3D/Bullet en `engine.gyp` (solución: proceso aparte para Qt3D + `dlopen` para Bullet), en `btIDebugDraw` cruzando procesos (solución: búfer binario en `area_id`), y en la precisión por defecto de Bullet en `float` 32-bit con *damping*/estabilización Baumgarte que puede desviar `Etotal ±1 %` (`supuesto`; solución: comprobar en F0 si `bullet 3.17` de HaikuPorts trae `BT_USE_DOUBLE_PRECISION` o compilarlo con ese flag y fijar `damping = 0` en pruebas conservativas).
2. **Física en el motor vs. en el visor:** totalmente a favor de **tenerla en el motor**. Permite correr `12.000` pasos (`60 s` a `5 ms`) en *headless* desde `oxt-cli` y verificar conservación de energía sin ventana, con un coste de sincronización mínimo (`5,6 KB/cuadro` para 200 cuerpos frente a `3,69 MB` de imagen).
3. **PySide6 vs. puente G2 y choque con `llvm17_clang`:** **puente propio G2** (~300–400 líneas C++, ~15 funciones `extern "C"` invocables desde Python con `ctypes`, cero dependencias extra) dentro de `oxt-3d-worker`. Así **evitamos por completo** instalar `pyside6_python3.14` y tocar `llvm17_clang-17.0.6-3` (`15-QT3D-EN-HAIKU.md:102-108`), aprovechando que `qt6_3d-6.10.3-2` ya compila y enlaza con `g++ 15.3.0`.
4. **¿Aguanta el editor con widgets nativos de Haiku?** **Sí, sin necesidad de meter Qt en el editor**, con un matiz de esfuerzo: árbol (`BOutlineListView`), inspector (`BTextControl`/`BSlider`/`BCheckBox`), menús (`BMenuBar`) y archivos (`BFilePanel`) salen directos del Interface Kit (`YabWindow.cpp`, 361 lín.); en cambio, el **Node Map** (cajas + curvas Bézier) y el **Timeline** (pistas + keyframes) no existen hechos y requerirán dos `BView` personalizados (`StrokeBezier`/`FillRoundRect`, `supuesto`: ~800–1.500 líneas C++ cada uno). Vale la pena hacerlos nativos para mantener la coherencia visual de Haiku.
5. **Orden de fases sugerido:** **F0a (Bullet en VM hoy) + F0b (Qt3D en P53) → F1 (Física Bullet + telemetría + `gnuplot` sobre `oxt-server`) → F2 (Visor 3D `oxt-3d-worker` + `view3d` + hot spots/video) → [puerta GUI G1–G4] → F3 (Editor nativo: árbol + inspector) → F4 (Node Map + Timeline + multi-escena) → F5 (Empaquetado `.hpkg`)**. Desbloquea resultados vendibles de física desde esta misma semana.
6. **Tres mediciones iniciales en la P53:**
   - **(1) Diagnóstico de contexto GL en Qt6** (`libqhaiku.so` y `libqoffscreen.so`, sonda de ~40 lín. con `QOpenGLContext::isValid()` + `glReadPixels`) + FPS base de `glteapot`.
   - **(2) `qt3d_fps_v2` real (`10`, `50` y `200` cubos a `1280×720`) + transferencia `area_id` → `BView::DrawBitmap`:** confirma si superamos `≥ 30 FPS` (interactivo) o `≥ 15 FPS` (maquetas); si falla, activa Plan B (`BGLView` + `assimp 6.0.5`) manteniendo intacto el protocolo del worker.
   - **(3) Validación numérica de `bullet 3.17`:** 10.000 pasos de `5 ms` (caída libre, rebote `rest=0.8`, péndulo `btHingeConstraint` y 1 `btSoftBody`) midiendo `float` vs `double`, deriva de `Etotal`, reproducibilidad de CSV (fijando `SOLVER_RANDMIZE_ORDER = 0`, `supuesto`) y ms/paso.
7. **Qué sumaría al plan para dejarlo redondo:** (a) **video dentro de la escena** (Media Kit / `ffmpeg` → textura dinámica) para tours; (b) **`camaras[]` con marcadores y transiciones** en el esquema JSON de `§3`; (c) **Plan B concreto** (`BGLView` + `assimp 6.0.5`) si Qt3D falla en la P53; (d) vínculo explícito con el calendario de **G1–G5**; y (e) **atributos BFS** en escenas y telemetría.
