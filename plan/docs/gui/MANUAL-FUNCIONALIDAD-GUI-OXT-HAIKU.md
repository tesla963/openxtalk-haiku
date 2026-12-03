# Manual Técnico de Funcionalidad — GUI Nativo de OpenXTalk-Beyond en Haiku OS

- **Fecha:** 2026-12-03 · **Autor:** Antigravity · **Destino:** Haiku OS `x86_64` (100 % en Haiku, sin Mac)
- **Documentos base:** `gui/PLAN-GUI-V2-ANTIGRAVITY.md`, `gui/19-EXPECTATIVAS-PRODUCTO-Y-PYTHON.md`, `gui/20-PLAN-TRABAJO-HAIKU-ONLY.md`, `gui/material/be/{3D_on_the_BeOS.txt, Be_Newsletters_Volume_1_1995_1996.txt, Beos_white_pater_Welcome_to_the_3D_World_Google_Search.txt}`
- **Convenciones de estado:** `existe hoy` (verificado en VM Haiku) · `en construcción` (fases activas F0a–F1) · `futuro` (fases F2–F5 / G1–G8) · `pendiente de decisión` (no cerrado aún).

---

## 1. Propósito y alcance del manual

Este manual especifica la **superficie funcional completa** del IDE nativo de OpenXTalk-Beyond para Haiku OS y su conexión directa con los widgets del Interface Kit (`libbe.so`). Cubre:
- Edición de escenas **2D y 3D**, lógica visual declarativa, animación por keyframes, **simulación física determinista** (Bullet 3.17), **edición y producción de video** (`ffmpeg` + `pipertts`) y **IDE de Python 3.14** integrado.
- Empaquetado de aplicaciones ejecutables para Haiku (`.hpkg`) en modo **Player** (mismo motor y visor sin paneles de edición).
- **Exclusión explícita:** exportación a Android, iOS, macOS, Windows, Linux, Web y tiendas; no se usa Skia en la interfaz del IDE ni ventanas Qt fuera del rectángulo del visor 3D (`oxt-3d-worker`).

---

## 2. Glosario: concepto de OpenXTalk-Beyond ↔ widget nativo de Haiku

| Concepto OXT-B | Widget / clase Haiku (`libbe.so`) | Rol técnico |
|---|---|---|
| Ventana principal / Player | `BWindow` | Ventana nativa con su propio `BLooper`; gestiona título, cierre (`QuitRequested`) y menús. |
| Árbol de escena y proyecto | `BOutlineListView` | Jerarquía desplegable (Mundo → Escenas → Cámara, Luces, Cuerpos, Objetos, UI, Pistas). |
| Selector de espacios de trabajo | `BTabView` | Contenedor de las 6 pestañas del área central y pestañas de la consola. |
| Campo numérico / de texto corto | `BTextControl` | Edición de `id`, `pos/rot/escala`, `masa`, `fov`, rutas y etiquetas en el Inspector. |
| Control continuo (rango) | `BSlider` | Ajuste interactivo de `fricción`, `rebote`, `opacidad`, `intensidad`, `volumen`. |
| Propiedad booleana | `BCheckBox` | Conmutadores: `usa física`, `visible`, `bloqueado`, `proyecta sombra`, `bucle`. |
| Selector de color | `BColorControl` | Color de luz, fondo de escena, material difuso y estilo de subtítulos. |
| Barra de menús | `BMenuBar` (+ `BMenu`, `BMenuItem`) | Menús globales de la ventana (`Archivo..Ayuda`) y menús contextuales (`BPopUpMenu`). |
| Diálogo abrir / guardar | `BFilePanel` | Selección nativa de proyectos `.oxtproj`, `escena.json`, mallas `.obj/.glb`, `.py`, `.mp4`. |
| Editor de código y consola | `BTextView` | Editor editable en `[Python]` y visor solo lectura en Consola / Telemetría / Errores. |
| Progreso de render / carga | `BStatusBar` | Barra de progreso en vivo para render `ffmpeg`, carga de mallas y simulación larga. |
| Divisiones redimensionables | `BSplitView` | Separa zonas A/D/F horizontalmente y D/E/G verticalmente guardando proporciones. |
| Desplazamiento de paneles | `BScrollView` | Envoltorio con barras de scroll para Árbol, Inspector, Editor Python y Consola. |
| Lienzo 3D / Timeline / Grafo | `BView` personalizado | `OxtViewportView` (blit `BBitmap` de `area_id`), `OxtTimelineView` y `OxtNodeGraphView`. |

---

## 3. Arquitectura de la ventana (7 zonas)

| Zona | Clase C++ | Widget raíz Haiku | Fase |
|---|---|---|---|
| **A · Árbol** | `OxtSceneTreeView` | `BScrollView` + `BOutlineListView` | G2 |
| **B · Proyectos** | `OxtMenuAndHeader` | `BMenuBar` + `BStringView` + `BMenuField` | G1 / G2 |
| **C · Botonera** | `OxtToolBar` | `BToolBar` + `BButton` + `BStatusBar` | G1 / G4 |
| **D · Área central** | `OxtCenterTabs` | `BTabView` (6 pestañas) | G1 / G3 / G5 / G7 / G8 |
| **E · Timeline** | `OxtTimelineView` | `BView` propio + `BScrollBar` | G6 |
| **F · Inspector** | `OxtInspectorView` | `BScrollView` + `BTextControl`/`BSlider`/`BCheckBox`/`BColorControl` | G2 |
| **G · Consola / Telemetría** | `OxtConsoleView` | `BTabView` + `BTextView` + `BButton` | G4 |

---

## 4. Funcionalidad por menú (46 comandos)

### 4.1. Menú `Archivo`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 1 | Nuevo proyecto | Crea carpeta, `escena.json`, `app.json`, `venv` opcional y atributos BFS | `Alt+N` | `BFilePanel` (guardar) | futuro (G2) *(CLI `oxt-cli new` existe hoy)* |
| 2 | Abrir proyecto… | Abre `.oxtproj` o `escena.json` y carga el árbol | `Alt+O` | `BFilePanel` (abrir) | futuro (G2) |
| 3 | Proyectos recientes | Lista últimos proyectos vía consulta BFS (`query`) | — | `BMenu` dinámico | futuro (G2) |
| 4 | Guardar | Guarda JSON, `.py` y actualiza atributos BFS + `Default.png` | `Alt+S` | `BWindow` + BFS | futuro (G2) |
| 5 | Guardar como… | Guarda copia en nueva ruta | `Shift+Alt+S` | `BFilePanel` | futuro (G2) |
| 6 | Importar malla 3D… | Añade `.obj`/`.glb`/`.gltf` al proyecto (`assimp`) | `Alt+I` | `BFilePanel` → Zona A | futuro (F2) |
| 7 | Importar audio / video… | Añade `.mp3`/`.wav`/`.mp4`/`.srt` a `media/` | — | `BFilePanel` → `[Video]` | futuro (F4) |
| 8 | Exportar paquete Haiku (`.hpkg`) | Genera paquete ejecutable en modo Player | `Alt+E` | `BFilePanel` + `BStatusBar` | futuro (F5) |
| 9 | Salir | Dispara `closeStackRequest` y cierra sin procesos zombi | `Alt+Q` | `BWindow::QuitRequested` | futuro (G1) |

### 4.2. Menú `Edición`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 10 | Deshacer | Revierte última edición en escena/inspector/timeline | `Alt+Z` | Pila Undo + Zona F | futuro (F3) |
| 11 | Rehacer | Reaplica operación deshecha | `Shift+Alt+Z` | Pila Redo + Zona F | futuro (F3) |
| 12 | Cortar | Corta selección al portapapeles (`be_clipboard`) | `Alt+X` | `BClipboard` | futuro (G2) |
| 13 | Copiar | Copia texto, nodo u objeto seleccionado | `Alt+C` | `BClipboard` | futuro (G2) |
| 14 | Pegar | Pega desde `be_clipboard` | `Alt+V` | `BClipboard` | futuro (G2) |
| 15 | Duplicar objeto | Clona objeto en escena con nuevo `id` único | `Alt+D` | Zona A / D | futuro (F3) |
| 16 | Eliminar selección | Borra objeto/regla/clip (con Undo) | `Delete` | Zona A / D / E | futuro (F3) |
| 17 | Preferencias… | Rutas `ffmpeg`, `gnuplot`, `pipertts`, paso físico por defecto | `Alt+,` | `BWindow` modal | pendiente de decisión (F3) |

### 4.3. Menú `Ver`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 18 | Mostrar/ocultar Árbol (A) | Colapsa o expande panel izquierdo | `Alt+1` | `BSplitView` | futuro (G1) |
| 19 | Mostrar/ocultar Inspector (F) | Colapsa o expande panel derecho | `Alt+2` | `BSplitView` | futuro (G1) |
| 20 | Mostrar/ocultar Timeline (E) | Colapsa o expande línea de tiempo | `Alt+3` | `BSplitView` | futuro (G6) |
| 21 | Mostrar/ocultar Consola (G) | Colapsa o expande consola/telemetría | `Alt+4` | `BSplitView` | futuro (G4) |
| 22 | Modo Cámara (Perspectiva / Ortogonal) | Conmuta proyección de cámara en `[Escena 3D]` | `5` (num) | `OxtViewportView` | futuro (F2) |
| 23 | Guardar marcador de cámara | Crea *bookmark* de posición/objetivo de cámara | `Alt+B` | `OxtViewportView` → JSON | futuro (F2) |
| 24 | Mostrar depuración física (`btIDebugDraw`) | Superpone cajas, contactos y vectores de fuerza | `F9` | `OxtViewportView` + `area_id` | futuro (F1/F2) |

### 4.4. Menú `Escena`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 25 | Nueva escena | Añade escena vacía al mundo (`escena.json`) | `Shift+Alt+N` | Zona A + Zona B | futuro (F3) |
| 26 | Añadir objeto 3D / primitiva | Inserta cubo, esfera, plano o malla importada | — | Zona A + `[Escena 3D]` | futuro (F2/F3) |
| 27 | Añadir luz (Sol / Puntual / Foco) | Añade fuente luminosa editable en Inspector | — | Zona A + Zona F | futuro (F2/F3) |
| 28 | Añadir cámara / marcador | Añade punto de vista nombrado para tours | — | Zona A + Zona F | futuro (F2/F3) |
| 29 | Añadir Hot Spot + Etiqueta | Crea trigger clicable 3D/2D con texto y acción | — | Zona A + `[Escena 3D]` | futuro (F2) |
| 30 | Capturar Snapshot PNG | Genera miniatura PNG desde `oxt-3d-worker` | `F12` | `oxt-3d-worker` | futuro (F2) |

### 4.5. Menú `Física`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 31 | Añadir cuerpo rígido | Asocia `btRigidBody` (caja/esfera/cilindro/malla) al objeto | — | Zona F + Bullet | en construcción (F0a/F1) |
| 32 | Añadir restricción | Crea bisagra, corredera, rótula o cono entre dos `id` | — | Zona A + Zona F | futuro (F1) |
| 33 | Añadir cuerpo blando (`SoftBody`) | Inserta cuerda/tela/muelle deformable | — | Zona A + Zona F | futuro (F1) |
| 34 | Insertar Brainbox de laboratorio | Carga plantilla: Caída libre, Plano inclinado, Péndulo o Choque | — | `BMenu` → Zona A | futuro (F1) |
| 35 | Configurar telemetría CSV | Define ruta CSV, columnas y frecuencia por paso | — | `BWindow` modal | en construcción (F0a) |
| 36 | Graficar telemetría (`gnuplot`) | Ejecuta `physicsPlot` y abre gráfica PNG en el IDE | `F10` | Zona G + `gnuplot 6.0.4` | futuro (F1) |

### 4.6. Menú `Video`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 37 | Grabar escena 3D a clip | Captura cuadros RGBA de `oxt-3d-worker` → `ffmpeg` | `Alt+Shift+R` | `[Video]` + `BStatusBar` | futuro (F4) |
| 38 | Generar voz en off (`pipertts`) | Sintetiza texto a `.wav` local sin nube y lo añade a pista Audio | — | `BWindow` + `pipertts` | futuro (F4) |
| 39 | Generar / editar subtítulos (`.srt`) | Transcribe con `whisper.cpp` (pendiente verificar) o edita manual | — | `[Video]` + `BTextView` | pendiente de decisión (F4) |
| 40 | Renderizar video `.mp4` | Compila `video.json` a `ffmpeg -filter_complex` | `Alt+Shift+E` | `[Video]` + `BStatusBar` | futuro (F4) |

### 4.7. Menú `Ejecutar`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 41 | Ejecutar proyecto / simulación | Arranca motor en tiempo real (`physicsRun` + escena) | `F5` | Zona C + Zona D | futuro (G4/F1) |
| 42 | Pausar / Reanudar | Congela el reloj de simulación | `F6` | Zona C | futuro (F1/G4) |
| 43 | **Paso a paso** | Avanza exactamente 1 paso fijo (`dt = 5 ms`) y refresca telemetría | `F7` | Zona C + Zona G | futuro (F1/G4) |
| 44 | Reiniciar simulación | Restaura posiciones, velocidades y `t = 0` iniciales | `F8` | Zona C | futuro (F1/G4) |
| 45 | Ejecutar script Python activo | Corre el `.py` de la pestaña `[Python]` en el `venv` | `Alt+R` | `[Python]` + Zona G | futuro (G3) *(CLI `oxt-py` existe hoy)* |

### 4.8. Menú `Ayuda`
| # | Comando | Qué hace | Atajo | Widget / panel | Estado (Fase) |
|---:|---|---|---|---|---|
| 46 | Referencia de comandos y atajos | Abre guía local de lenguaje, física, Python y atajos | `F1` | `BWindow` + `BTextView` | futuro (G4) |

---

## 5. Funcionalidad por zona (A a G)

- **Zona A (`OxtSceneTreeView` — `BOutlineListView`):** muestra el árbol completo del proyecto; acepta selección simple, doble clic (enfoca cámara en el objeto o abre su script), arrastrar para reordenar jerarquía y menú contextual (`BPopUpMenu`).
- **Zona B (`OxtMenuAndHeader` — `BMenuBar` + `BStringView` + `BMenuField`):** muestra nombre del proyecto, estado modificado (`*`) y desplegable de escena activa; acepta cambio inmediato de escena y acciones de menú.
- **Zona C (`OxtToolBar` — `BToolBar` + `BButton` + `BStatusBar`):** botones de transporte (`Ejecutar`, `Pausa`, `Paso a paso`, `Reiniciar`), conmutador `Debug Bullet`, `Snapshot` y barra de progreso (`BStatusBar`) para `ffmpeg`/exportación.
- **Zona D (`OxtCenterTabs` — `BTabView`):** aloja los 6 espacios de trabajo (sección 6); conserva el estado de cámara/cursor al cambiar de pestaña.
- **Zona E (`OxtTimelineView` — `BView` propio):** muestra carriles de keyframes (en `[Escena 3D]`) o pistas de clips (en `[Video]`), regla temporal y cabezal rojo; acepta clic para posicionar tiempo, arrastre para mover/recortar y rueda+`Alt` para zoom horizontal.
- **Zona F (`OxtInspectorView` — `BScrollView`):** reconstruye dinámicamente sus controles según el tipo seleccionado en Zona A/D/E; acepta edición directa con validación de rango y actualización en vivo del JSON y del visor; incluye historial `Deshacer/Rehacer` al pie.
- **Zona G (`OxtConsoleView` — `BTabView` + `BTextView`):** muestra tres sub-pestañas (`Consola`, `Telemetría` con `t, y, v, Ec, Ep, Etotal`, `Errores`); acepta filtrado, copia de texto, botón `Graficar con gnuplot` y doble clic en error de Python para saltar a la línea.

---

## 6. Espacios de trabajo (6 pestañas de la Zona D)

| Espacio | Qué se puede hacer | Cómo se opera | Qué NO se puede | Fase |
|---|---|---|---|---|
| **1. Mapa mental** (`OxtNodeGraphView`) | Ver y conectar escenas, pantallas UI y saltos de *hot spots* en grafo 2D. | Arrastrar cajas, conectar puertos con curvas `StrokeBezier`, doble clic abre la escena. | No edita geometría 3D ni código línea a línea. | G8 |
| **2. Escena 3D** (`OxtViewportView`) | Visualizar mallas `.obj/.glb/.gltf`, orbitar/panear/zoom, seleccionar objetos/hot spots, ver `btIDebugDraw` y etiquetas nativas. | Ratón: arrastrar derecho = órbita, medio = pan, rueda = zoom, clic izquierdo = pick (`QObjectPicker`/`rayTest`). | No es modelador de vértices/escultura (usar Blender para crear mallas). | G5 / F2 |
| **3. Lógica** (`OxtNodeGraphView`) | Armar reglas declarativas `cuando → si → hacer` y Brainboxes (tours y física) sin código. | Arrastrar bloque, elegir evento/condición/acción en Inspector, validar con `oxt-cli`. | No ejecuta JavaScript propietario de Buildbox ni edita bytecode interno. | G8 / F4 |
| **4. Timeline** (vista expandida de Zona E) | Editar curvas/keyframes de cámara, objetos y variables con mayor altura vertical. | Añadir/mover/borrar keyframes, reproducir, ajustar interpolación lineal/suave. | Sin edición de curvas Bézier complejas de cine en v1 (`pendiente de decisión`). | G6 |
| **5. Video** (`OxtVideoWorkspaceView`) | Montar clips grabados de 3D, imágenes, audio/voz (`pipertts`) y subtítulos `.srt`; previsualizar y renderizar `.mp4`. | Arrastrar medios a carriles de Zona E, recortar bordes, ajustar en Inspector y pulsar `Renderizar MP4`. | No es editor de efectos de composición tipo After Effects ni códecs propietarios. | G7 / F4 |
| **6. Python** (`OxtPythonWorkspaceView`) | Escribir/editar `.py`, elegir `venv`, ejecutar código, ver resultados/gráficas y depurar errores por línea. | Escribir en `BTextView`, `Alt+R` para ejecutar, ver `stdout`/PNG en Zona G/D. | No incluye depurador paso a paso PDB gráfico en v1 (usar `Debugger`/`gdb` o `print`). | G3 |

---

## 7. Catálogo de objetos y propiedades

| Objeto | Propiedad | Tipo | Widget de edición (Zona F) | Rango / valores | Por defecto | Fase |
|---|---|---|---|---|---|---|
| **Escena** | `id`, `nombre` | string | `BTextControl` | único, no vacío | `"escena1"` | G2 |
| **Escena** | `fondo` | RGBA | `BColorControl` | `#000000`–`#FFFFFF` | `#252525` | F2 |
| **Escena** | `gravedad` | vec3 (m/s²) | 3 × `BTextControl` | `-100..100` | `[0, -9.81, 0]` | F0a |
| **Escena** | `pasoFijo` | float (s) | `BTextControl` | `0.001..0.05` | `0.005` | F0a |
| **Objeto 3D** | `pos`, `rot`, `escala` | vec3 | 3 × `BTextControl` | `ℝ³` / grados / `>0` | `[0,0,0]`, `[0,0,0]`, `[1,1,1]` | G2 |
| **Objeto 3D** | `malla`, `textura` | ruta | `BTextControl` + `BFilePanel` | `.obj/.glb/.gltf`, `.png` | `""` | F2 |
| **Objeto 3D** | `color`, `visible`, `bloqueado` | RGBA / bool | `BColorControl`, `BCheckBox` | RGBA / `true,false` | `#FFFFFF`, `true`, `false` | G2 |
| **Objeto 3D** | `fisicaDe` | ref `id` | `BMenuField` | `""` o `id` de cuerpo | `""` | F1 |
| **Cámara** | `proyeccion`, `fov` | enum / float | `BMenuField`, `BSlider` | `Perspectiva\|Ortogonal`, `15..120°` | `Perspectiva`, `60` | F2 |
| **Cámara** | `pos`, `mira`, `near`, `far` | vec3 / float | `BTextControl` | `near>0.01`, `far>near` | `[0,1.7,6]`, `[0,1,0]`, `0.1`, `1000` | F2 |
| **Luz** | `tipo`, `intensidad`, `color` | enum / float / RGBA | `BMenuField`, `BSlider`, `BColorControl` | `Sol\|Puntual\|Foco`, `0..10` | `Sol`, `1.0`, `#FFFFFF` | F2 |
| **Hot Spot** | `etiqueta`, `icono`, `accion`, `destino` | string / enum | `BTextControl`, `BMenuField` | `irEscena\|mostrarFicha\|audio\|camara` | `""`, `mostrarFicha` | F2 |
| **Cuerpo Bullet** | `forma`, `masa`, `fric`, `rest` | enum / float | `BMenuField`, `BTextControl`, `BSlider` | `caja\|esfera\|cilindro\|malla`, `masa≥0`, `0..2`, `0..1` | `esfera`, `1.0`, `0.4`, `0.8` | F0a/F1 |
| **Cuerpo Bullet** | `vel`, `damping`, `estatico` | vec3 / float / bool | `BTextControl`, `BSlider`, `BCheckBox` | `ℝ³`, `0..1`, `true/false` | `[0,0,0]`, `0.0`, `false` | F0a/F1 |
| **Clip Video** | `origen`, `inicio`, `duracion`, `volumen` | ruta / float / float | `BFilePanel`, `BTextControl`, `BSlider` | `≥0 s`, `>0 s`, `0..200 %` | `0`, auto, `100 %` | F4 |

---

## 8. Física (Bullet 3.17 dentro del motor)

Todos los comandos se exponen desde `engine/src/libphysics.lcb` + `mc-physics-bullet.cpp` (cargado vía `dlopen` para cumplir R15) y son invocables desde scripts `.lc`, desde el IDE y desde `oxt-cli`:

| Capacidad | Detalle Bullet 3.17 | Comando del lenguaje | Fase |
|---|---|---|---|
| **Mundo y reloj fijo** | `btDiscreteDynamicsWorld` / `btSoftRigidDynamicsWorld`, acumulador de paso fijo (`dt`) | `physicsCreateWorld with gravity 9.81 and step 0.005` | F0a |
| **Cuerpos rígidos y formas** | `btRigidBody`: `box`, `sphere`, `cylinder`, `capsule`, `convexHull`, `bvhMesh` (`btBvhTriangleMeshShape`) | `physicsAddBody "bola" shape sphere radius 0.1 mass 1 restitution 0.8 friction 0.4` | F0a / F1 |
| **Fuerzas y velocidades** | `applyCentralForce`, `applyImpulse`, `setLinearVelocity`, `setDamping` | `physicsApplyForce "bola" 0,-9.81,0` · `physicsSetVelocity "bola" 5,0,0` | F0a |
| **Restricciones (4 tipos)** | `btHingeConstraint` (bisagra), `btSliderConstraint` (corredera), `btPoint2PointConstraint` (rótula), `btConeTwistConstraint` (cono) | `physicsAddConstraint "bisagra" type hinge between "brazo","base" axis 0,0,1` | F1 |
| **Soft body** | `btSoftBody` (cuerdas, telas, muelles deformables; `-lBulletSoftBody`) | `physicsAddSoftRope "cuerda" from 0,3,0 to 0,1,0 segments 20 mass 0.5` | F1 |
| **Consultas por rayo** | `btCollisionWorld::rayTest` (picking independiente del render) | `physicsRayCast from 0,1.7,6 to 0,0,0` | F1 |
| **Modo paso a paso y tiempo real** | Avance determinista de 1 paso (`dt`) o bucle continuo | `physicsStep` · `physicsRun` · `physicsPause` · `physicsReset` | F0a / F1 |
| **Telemetría y estado** | CSV por paso: `t,id,x,y,z,vx,vy,vz,ax,ay,az,Ec,Ep,Etotal,px,py,pz` | `physicsStateOf "bola"` · `physicsRecordTelemetry to file "exp.csv"` · `physicsPlot "exp.csv" to "g.png"` | F0a / F1 |
| **Dibujante de depuración** | `btIDebugDraw` volcado a búfer binario en `area_id` (cajas, contactos, vectores) | `physicsShowDebug on` / `off` | F1 / F2 |
| **Eventos de colisión** | Callback de contactos nuevos al motor xTalk | `on physicsCollision pBodyA, pBodyB, pImpulse` | F1 |

---

## 9. Python dentro del IDE

- **Motor base:** Python `3.14.7` nativo en Haiku (verificado; `oxt-py` y `oxt_py_lib.lc` **existen hoy**).
- **Editor y ejecución (`OxtPythonWorkspaceView`, fase G3):** `BTextView` monoespaciado + `OxtLineNumberView`, selector de `venv` por proyecto (`BMenuField`), botón `[▶ Ejecutar .py]` (`Alt+R`) y captura de *tracebacks* con salto directo a la línea.
- **Librerías disponibles en HaikuPorts (`20-PLAN §1`):** `numpy 2.5.3`, `scipy 1.15.1`, `matplotlib 3.7.2`, `pandas 1.3.2`, `gnuplot 6.0.4`, `trimesh` (Python puro), `graphviz 12.2.1`, `pycairo 1.27` + `pangomm` + `ffmpeg` (permiten ejecutar **Manim** localmente en Haiku), `opencv 4.13.0`. *(No disponibles: `vtk`/`pyvista`, `open3d`).*
- **Cómo se muestran los resultados:**
  1. Texto y tablas → Zona G (`Consola`).
  2. Imágenes/gráficas (`.png` de `matplotlib`/`gnuplot`/`graphviz`) → panel de vista previa integrado en Zona D (`BBitmap` en `BView`).
  3. Mallas (`.obj` generadas por `trimesh`) → recarga inmediata en `[Escena 3D]`.
  4. Videos (`.mp4` de `manim`/`moviepy`) → añadibles directamente a la pista Video de `[Video]`.

---

## 10. Video dentro del IDE

- **Arquitectura:** 100 % en Haiku usando **`ffmpeg 4.2.9`** (paquete del sistema, sin embeber `libav*`), `pipertts 1.0` para voz local y `OxtTimelineView` (Zona E) compartido.
- **Pistas soportadas en `video.json`:**
  1. **Video / Imagen:** clips `.mp4`/`.mkv`, imágenes `.png`/`.jpg`, o grabación directa cuadro a cuadro desde `oxt-3d-worker` (`rawvideo` RGBA → pipe a `ffmpeg`).
  2. **Audio / Voz:** pistas `.wav`/`.mp3`/`.ogg` con volumen, *fade-in/out* y síntesis de voz local con **`pipertts`** (sin nube).
  3. **Subtítulos:** pistas `.srt` editables en `BTextView` y quemables en el render (`subtitles=...` en `ffmpeg`). Generación automática con `whisper.cpp` marcada `pendiente de decisión` (sujeta a verificar compilación en Haiku).
- **Operaciones de edición:** corte (`trim` inicio/fin), orden/concatenación, superposición de texto/imagen, mezcla de audio (`amix`) y vista previa del fotograma en el cabezal (`ffmpeg -ss`).
- **Formatos de salida:** `.mp4` (H.264 / `libx264` o `mpeg4` + AAC), `.webm` (`libvpx` 1.13.1 + Opus/Vorbis) y secuencia PNG.

---

## 11. El 3D Kit de BeOS (referencia histórica del white paper)

Según la transcripción de Pierre Raynaud-Richard y George Hoffman (`3D_on_the_BeOS.txt:251-540`), el boletín *Be Newsletters Vol. 1* (`L19-32, L129-147`) y el resumen del white paper *Welcome to the 3D World* (`Beos_white_pater...txt`, fuente secundaria):

- **Qué hacía el 3D Kit (`lib3d.so`, 1996):**
  - Arquitectura orientada a objetos en 5 niveles (`B3dThing`, `B3dUniverse` con `Lock()/Unlock()`, `B3dWorld`, `B3dBody`, `B3dBarrier`, `B3dFakeBody`, `B3dView`).
  - Pipeline modular con tres objetos clave: **`lens`** (geometría/proyección), **`light`** (iluminación) y **`look`** (materiales/texturas y pegamento).
  - Pensado para **tiempo real interactivo en CPU** (sin GPU): su tetera de **3.136 triángulos** corría más rápido que la de OpenGL en software (`3D_on_the_BeOS.txt:431-433`).
  - Incluía **LOD automático por tamaño en píxeles** (`< 60 px` → 100 caras, `< 15 px` → 20 caras, `L388-397`), **interacción directa por clic en coordenadas del modelo** (`demo 4`, `L403-418`), **cinemática declarativa por enlaces** (`B3dLink`, `L348-379`) y **canales gráficos activos** (`3dmov` y espejos con cámara offscreen, `L456-472`).
  - Be lo depreció en BeOS R4/R5 en favor de OpenGL; en Haiku hay **0 archivos** del 3D Kit.
- **Qué TOMAMOS de esa filosofía en OpenXTalk-Beyond:**
  1. `B3dView` integrado como `BView` nativo → nuestro `OxtViewportView` (con `area_id` compartida).
  2. `B3dFakeBody` (elementos visuales sin colisión pegados a objetos) → nuestras **etiquetas 3D/hot spots**.
  3. `B3dLink` (relaciones declarativas entre objetos y tiempo) → nuestras **reglas declarativas y keyframes**.
  4. **LOD por píxeles** y **canales activos** → degradación de detalle si `Software Pipe` va lento y **video mapeado en plano 3D**.
  5. **Concurrencia sin congelar la UI** → `oxt-3d-worker` y `oxt-python` en procesos separados del `BLooper` de la ventana.
- **Qué NO tomamos (y por qué):**
  - No escribimos un rasterizador software propietario ni matrices 3D ad-hoc: hoy **Qt3D 6.10.3 + `assimp 6.0.5`** ya proveen grafo de escena, materiales y cargadores `.obj/.glb/.gltf`, y **Bullet 3.17** provee física rigurosa imposible de replicar desde cero en semanas.

---

## 12. Atajos de teclado completos

| Atajo | Acción | Contexto |
|---|---|---|
| `Alt+N` / `Shift+Alt+N` | Nuevo proyecto / Nueva escena | Global |
| `Alt+O` / `Alt+S` / `Shift+Alt+S` | Abrir / Guardar / Guardar como | Global |
| `Alt+I` / `Alt+E` / `Alt+Q` | Importar malla 3D / Exportar `.hpkg` / Salir | Global |
| `Alt+Z` / `Shift+Alt+Z` | Deshacer / Rehacer | Global |
| `Alt+X` / `Alt+C` / `Alt+V` / `Alt+D` / `Delete` | Cortar / Copiar / Pegar / Duplicar / Eliminar | Global |
| `Alt+1` / `Alt+2` / `Alt+3` / `Alt+4` | Mostrar/ocultar Árbol / Inspector / Timeline / Consola | Global |
| `F5` / `F6` / `F7` / `F8` | Ejecutar / Pausa / **Paso a paso** / Reiniciar simulación | Global |
| `F9` / `F10` / `F12` / `F1` | Debug Bullet / Graficar `gnuplot` / Snapshot PNG / Ayuda | Global |
| `Alt+B` / `5` (num) | Guardar marcador de cámara / Alternar Perspectiva–Ortogonal | `[Escena 3D]` |
| `Alt+R` | Ejecutar script Python activo | `[Python]` |
| `Espacio` | Reproducir / Pausar cabezal | `[Timeline]` / `[Video]` |
| `Alt+Shift+R` / `Alt+Shift+E` | Grabar escena 3D / Renderizar `.mp4` | `[Video]` |

*(En Haiku la tecla modificadora estándar de menús es `Alt`, configurable como `Ctrl` en Preferencias del sistema).*

---

## 13. API para Hermes (CLI y MCP)

- **Qué PUEDE hacer un agente Hermes hoy (`existe hoy`, verificado en `CLI-MCP.md` y `PYTHON-AB.md`):**
  - Ejecutar, validar e inspeccionar scripts `.lc`: `oxt-cli run/eval/check/objects/new --json` y `oxt-mcp` (5 herramientas JSON-RPC 2.0).
  - Llamar funciones de Python desde xTalk (`oxt-py` + `oxt_py_lib.lc`) y generar/probar proyectos desde `app.json` (`oxt-build init/generate/test/run`).
- **Qué PODRÁ hacer un agente en fases F0a–F5 (sin tocar el ratón):**
  - Crear y editar `escena.json` y `video.json` y validarlos por esquema (`oxt-cli check`).
  - Ejecutar simulaciones Bullet en *headless*, generar `experimento.csv`, verificar conservación de energía (`±1 %`) y producir gráficas PNG con `gnuplot` (F0a–F1).
  - Pedir miniaturas PNG (`oxt-3d-worker --snapshot`) y renderizar videos `.mp4` vía `oxt_video.py` + `ffmpeg` (F2, F4).
  - Empaquetar `.hpkg` y consultar proyectos por atributos BFS (`query`) (F5).
- **Qué NO puede hacer un agente por CLI/MCP:**
  - Conducir clics/arrastres manuales dentro de una sesión abierta del IDE (no hay socket de control de UI en esta etapa; `pendiente de decisión` para una ronda posterior) ni sustituir la inspección visual subjetiva de estética 3D.

---

## 14. Matriz de trazabilidad (`19-EXPECTATIVAS §2` R1–R15)

| Req. | Descripción (`19-EXPECTATIVAS §2`) | Funcionalidad del manual | Widget(s) Haiku | Fase |
|---|---|---|---|---|
| **R1** | IDE con ventanas nativas de Haiku | Ventana 7 zonas A–G (§3–§5) | `BWindow`, `BSplitView`, `BMenuBar`, `BToolBar` | G1–G8 |
| **R2** | Escenas 2D (sprites, atlas, cuadros) | Pestaña `[Escena 3D]` modo 2D + `[Timeline]` (§6) | `OxtViewportView`, `OxtTimelineView` | F2 / G6 |
| **R3** | Escenas 3D (`.obj`/`.glb`/`.gltf`, cámara, luces) | Menú `Escena` + `[Escena 3D]` + `oxt-3d-worker` (§4.4, §6) | `OxtViewportView` (`BView` + `area_id`) | F2 / G5 |
| **R4** | Física en el motor (Bullet 3.17) | Menú `Física` + 10 grupos de comandos (§8) | `BToolBar` (`Paso a paso`), Zona F | F0a / F1 |
| **R5** | Simulaciones didácticas + telemetría + gráficas | CSV por paso + `physicsPlot` (`gnuplot`) (§8) | Zona G (`BTextView` + vista PNG) | F0a / F1 / G4 |
| **R6** | Lógica visual tipo Brainbox (JSON abierto) | Pestaña `[Lógica]` + Brainboxes laboratorio/tours (§6) | `OxtNodeGraphView` (`BView` propio) | F1 / G8 / F4 |
| **R7** | Timeline y animación por keyframes | Zona E + pestaña `[Timeline]` (§5, §6) | `OxtTimelineView` (`BView` propio) | G6 |
| **R8** | Audio, texto, tipografías, idiomas | `Media Kit`/OpenAL, `BTextView`, FreeType UTF-8 (§2, §7) | `BTextView`, `BView::DrawString` | G2 / F2 |
| **R9** | Multi-escena, transiciones, guardado | Menú `Archivo`/`Escena`, `[Mapa mental]`, BFS (§4.1, §6) | `BFilePanel`, `BOutlineListView`, `OxtNodeGraphView` | G2 / F3 / G8 |
| **R10** | Editar y producir video en el IDE | Menú `Video` + pestaña `[Video]` (`ffmpeg` + `pipertts`) (§10) | `OxtVideoWorkspaceView`, `OxtTimelineView`, `BStatusBar` | G7 / F4 |
| **R11** | Python como lenguaje de primera clase | Pestaña `[Python]` + `oxt-py` (§9) | `OxtPythonWorkspaceView` (`BTextView` + `BMenuField`) | G3 *(CLI hoy)* |
| **R12** | Librerías Python de terceros (3D, ciencia) | `venv` por proyecto + salida en Zona G/D (§9) | `BMenuField`, `BTextView`, `BView` | G3 |
| **R13** | Exportar programa Haiku | Menú `Archivo > Exportar .hpkg` + modo Player (§4.1) | `BFilePanel`, `BStatusBar` | F5 |
| **R14** | Control por agente Hermes (CLI + MCP) | `oxt-cli`, `oxt-mcp`, `oxt-build`, JSON + BFS (§13) | Sin UI (CLI/stdio) | **existe hoy** + F0a–F5 |
| **R15** | Peso opcional (sin 3D no Qt; sin física no Bullet) | `oxt-3d-worker` aparte + Bullet por `dlopen` (§1, §3) | Procesos/módulos bajo demanda | F0a / F2 / F5 |

---

## 15. Lo que el GUI NO tendrá (y por qué)

1. **Exportación a Android, iOS, macOS, Windows, Linux, Web o tiendas:** descartado explícitamente por Jorge; el producto es 100 % Haiku OS (`20-PLAN`).
2. **Renderizado del IDE con Skia:** sustituido por widgets nativos del Interface Kit (`13-PIVOTE-NATIVO.md`); ahorra ~264 MB y garantiza aspecto, tipografía e IME nativos de Haiku.
3. **Ventanas o controles Qt fuera del rectángulo del visor 3D:** evita doble bucle de eventos (`QGuiApplication` + `BApplication`) y mantiene 0 bytes de Qt cuando no se usa 3D (`15-QT3D-EN-HAIKU.md:62-78`).
4. **Plugins binarios de terceros sin firma o de fuentes no verificadas:** riesgo de estabilidad y seguridad; las extensiones entran por scripts `.lc`, Python en `venv` del proyecto o paquetes de HaikuPorts.
5. **Compatibilidad con formato propietario `.bbdoc` ni SDK de FBX de Autodesk:** restricción legal y licencia propietaria (`INFORME-RE-BUILDBOX.md` §11); se usa formato JSON abierto + `assimp 6.0.5`.

---

## 16. Estado actual y estimación (días de agente)

| Bloque del manual | Estado hoy | Funcionalidades listadas | Ya construidas hoy | Días est. (`supuesto`) |
|---|---|---:|---:|---:|
| Motor `oxt-server` + `oxt-cli` + `oxt-mcp` + `oxt-py` + `oxt-build` | **existe hoy** | 12 | **12** | 0 (hecho) |
| Física Bullet (`F0a` + `F1`: formas, restricciones, soft body, telemetría, `gnuplot`) | **en construcción** | 10 | 0 | 7–11 días |
| Marco IDE nativo + Zonas A, B, C, F, G (`G1`, `G2`, `G4`) | futuro | 24 | 0 | 8 días |
| Espacio `[Python]` (`G3`) | futuro | 6 | 0 | 3 días |
| Visor `[Escena 3D]` + `oxt-3d-worker` + `area_id` + Hot Spots (`F2`, `G5`) | futuro | 14 | 0 | 9 días |
| `OxtTimelineView` (`G6`) | futuro | 6 | 0 | 5 días |
| Espacio `[Video]` + `ffmpeg` + `pipertts` (`G7`, `F4`) | futuro | 8 | 0 | 6–8 días |
| `[Mapa mental]` + `[Lógica]` (`G8`, `F3`) + Empaquetado `.hpkg` (`F5`) | futuro | 10 | 0 | 9–10 días |
| **Total** | | **90** | **12** | **~32–40 días** *(en paralelo F0a–F5 / G1–G8)* |
