> [!IMPORTANT]
> **VIGENTE PARCIAL (2026-12-03):** sus requisitos **R1–R16** siguen mandando; el resto del documento es contexto histórico de diseño.

# 19 · Expectativas del producto y arquitectura Python — plan consolidado de Lisa

> **BORRADOR DE LISA — no es la versión final.** Por reparto de trabajo, la propuesta definitiva la escribe Antigravity
> (`MVP-BASE-MINIMA.md`, `MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md`, `GENIO-ENTORNO.md`, `CONTRATOS-IDE-MOTOR.md`).
> Este documento es material de entrada: sirve para que él no arranque de cero y para que Lisa tenga contra qué comparar.


**Fecha:** 2026-12-03 · **Autor:** Lisa · **Aprobación:** jorge · **Complementa:** `18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md` y `OPINION-PLAN-BUILDBOX-ANTIGRAVITY.md`
**Estado:** plan actualizado con todo lo hablado la noche del 2 y la mañana del 3. Sustituye los esbozos de GUI de los documentos 12 y 13.

---

## 1 · Lo que jorge pidió (literal, para no desviarse)

> «Quiero hacer todo lo que hace Buildbox.»
> «Si necesitamos física: vamos a hacer simulaciones para enseñar física. No limites mi interés.»
> «Python tiene muchas librerías de gráficos 3D que se pueden integrar a OpenXTalk-Beyond. También hay librerías para hacer videos. OpenXTalk-Beyond debe poder editar y hacer videos.»
> «Vamos a comenzar a trabajar sin Claude.»

Traducido a requisitos, sin recortes.

---

## 2 · Requisitos del producto final

| # | Requisito | Estado técnico |
|---|---|---|
| R1 | IDE con ventanas nativas de Haiku | widgets del Interface Kit |
| R2 | Escenas 2D (sprites, atlas, animación por cuadros) | propio |
| R3 | Escenas 3D (cámara, luces, materiales, mallas `.obj`/`.glb`/`.gltf`) | Qt3D + assimp |
| R4 | **Física en el motor**: rígidos, restricciones, soft body | Bullet 3.17 |
| R5 | **Simulaciones didácticas** con telemetría y gráficas | Bullet + gnuplot/scipy |
| R6 | Lógica visual tipo Brainbox, en formato abierto | propio (JSON) |
| R7 | Timeline y animación por keyframes | propio |
| R8 | Audio, texto, tipografías, idiomas | Media Kit, FreeType |
| R9 | Multi-escena, transiciones, guardado de proyecto | propio |
| R10 | **Editar y producir video** dentro del IDE | ffmpeg + moviepy + TTS + Whisper |
| R11 | **Python como lenguaje de primera clase** (escribir, ejecutar, ver resultados) | intérprete nativo 3.14 |
| R12 | **Librerías de Python de terceros** invocables desde el IDE (3D, ciencia, gráficas) | venv + API de ejecución |
| R13 | Exportar el proyecto como programa Haiku | empaquetado `.hpkg` |
| R14 | Que un agente Hermes pueda crear, ejecutar y verificar proyectos | CLI + MCP |
| R15 | Instalación opcional por peso: sin 3D no se carga Qt; sin física no se carga Bullet | módulos bajo demanda |
| R16 | **Arquitectura de plugins de terceros** (decisión de jorge, 2026-12-03): poder añadir funcionalidad que no previmos, o sacar a plugin lo que no debe pesar en el núcleo — como hacen Hermes Desktop, Obsidian y Brave | manifiesto + API estable + registro; **la arquitectura se decide ahora aunque se implemente después** |

---

## 3 · Cómo espero que se vea el GUI

Ventana única con seis zonas, al estilo de los IDE de Haiku (Genio como referencia) pero con widgets nativos:

```
┌──────────────────────────────────────────────────────────────────────────┐
│ menú: Archivo  Edición  Ver  Escena  Física  Video  Ejecutar  Ayuda       │
├──────────────────────────────────────────────────────────────────────────┤
│ barra de proyectos: [proyecto] [escena ▾] [▶ Ejecutar] [⏸ Pausa] [⏭ Paso]│
├────────────────┬──────────────────────────────────────┬──────────────────┤
│ A · ÁRBOL      │  D · ÁREA CENTRAL (pestañas)         │ F · INSPECTOR    │
│ (BOutlineList) │                                      │ (BTextControl,   │
│  mundo         │   [Mapa mental] [Escena 3D] [Lógica] │  BSlider, ...)   │
│   escena1      │   [Timeline]    [Video]  [Python]    │                  │
│    cámara      │                                      │  posición   x y z│
│    luz         │   ┌──────────────────────────────┐   │  masa       1,0  │
│    cuerpos     │   │                              │   │  fricción   0,4  │
│     bola       │   │      VISOR 3D / LIENZO       │   │  rebote     0,8  │
│     plano      │   │                              │   │  [✓] usa física  │
│     brazo      │   │                              │   │                  │
│   ui           │   └──────────────────────────────┘   │  ── historial ── │
│   video        │                                      │  deshacer / rehacer│
├────────────────┴──────────────────────────────────────┴──────────────────┤
│ E · LÍNEA DE TIEMPO  0     2s     4s     6s     8s   10s  ▸ 12 cuadros   │
├──────────────────────────────────────────────────────────────────────────┤
│ G · CONSOLA / TELEMETRÍA   t=2,400 s  y=1,82 m  v=4,71 m/s  E=9,32 J     │
└──────────────────────────────────────────────────────────────────────────┘
```

| Zona | Widget de Haiku | Qué hace |
|---|---|---|
| **A · Árbol** | `BOutlineListView` | escena, cámara, luces, cuerpos, objetos, UI |
| **B · Proyectos** | `BMenuBar` + `BStringView` | abrir/guardar, cambiar de escena |
| **C · Botonera** | `BButton` + `BToolBar` | ejecutar, pausar, **paso a paso**, reiniciar |
| **D · Área central** | `BTabView` + `BView` propio | mapa mental, visor 3D, lógica, timeline, video, Python |
| **E · Timeline** | `BView` propio | pistas y keyframes (el más caro: ~800–1.500 líneas) |
| **F · Inspector** | `BTextControl`, `BSlider`, `BCheckBox`, `BColorControl` | propiedades del objeto seleccionado |
| **G · Consola** | `BTextView` (solo lectura) | salida del programa, telemetría en vivo, errores |

**Lo que se verá «muy Haiku»**: tipografía del sistema, controles con el estilo `libqhaikustyle` no hace falta (todo nativo), menús en la barra del escritorio (`BMenuBar` en la ventana + Deskbar), arrastrar y soltar con el sistema, atributos BFS en los archivos de escena (para que Tracker y `query` los encuentren).

**Lo que no se verá**: ninguna ventana dibujada por Skia, ningún marco Qt en el IDE. Qt aparece **solo dentro del rectángulo del visor 3D**.

---

## 4 · La goma: cómo se conecta Python con Qt3D y con el motor

```
┌──────────────────────────── OpenXTalk-Beyond (C++, GPLv3) ───────────────────────────┐
│  IDE nativo (BWindow/BView)                                                          │
│                                                                                      │
│  ┌──────────── máquina del lenguaje ────────────┐   ┌──── módulo de FÍSICA ────┐      │
│  │ bytecode · objetos · eventos · temporizadores│   │ Bullet · paso fijo       │      │
│  └──────────────────────────────────────────────┘   └──────────────────────────┘      │
│                    │                                        │                        │
│                    │ comandos                               │ estado (28 B/cuerpo)   │
└────────────────────┼────────────────────────────────────────┼────────────────────────┘
                     │                                        │
      ┌──────────────▼──────────────┐          ┌──────────────▼──────────────┐
      │  PUENTE G2 (C, ~15 funciones│          │  memoria compartida Haiku    │
      │  extern "C", ctypes/JSON)   │          │  create_area / clone_area    │
      └──────────────┬──────────────┘          └──────────────┬──────────────┘
                     │                                        │
      ┌──────────────▼────────────────────────────────────────▼──────────────┐
      │  oxt-3d-worker (proceso aparte)                                       │
      │  Python 3.14  +  Qt3D 6.10.3 (vía ctypes o PySide6 6.10.3 si entra)   │
      │  · recibe la escena JSON     · renderiza                              │
      │  · escribe el framebuffer en el área compartida (0 copias IPC)        │
      └───────────────────────────────────────────────────────────────────────┘
```

### Decisiones de la goma

| Decisión | Elección | Motivo |
|---|---|---|
| ¿PySide6 o puente propio? | **Puente G2** (coincide con Antigravity) | no toca `llvm17_clang`, ~300–400 líneas, `ctypes` sin dependencias |
| ¿Dónde corre Qt3D? | **proceso aparte** (`oxt-3d-worker`) | si Qt3D cae, el IDE sigue vivo |
| ¿Cómo se pasan los cuadros? | **área de memoria compartida** de Haiku | 3,69 MB a 1280×720 sin copias; el volcado medido es 12,57 ms completo |
| ¿Cómo se pasan los comandos? | JSON por tubería + bloque binario en el área | verificable por un agente y sin ambigüedad |
| ¿Cómo entra Python de terceros? | venv por proyecto + ejecutor que devuelve JSON | `numpy`, `scipy`, `matplotlib`, `manim`, etc. |

### El protocolo, en concreto

```
OXT → worker:   {"op":"loadScene","file":"escena.json"}
OXT → worker:   {"op":"frame","camera":[0,1.7,6],"transforms":<bloque>}
OXT ← worker:   {"ok":true,"frames":1,"ms":23.4,"area":"oxt_fb_1"}
OXT → python:   {"op":"run","venv":"fisica","script":"caida.py","args":{...}}
OXT ← python:   {"ok":true,"stdout":"...","datos":"caida.csv"}
```

---

## 5 · Librerías de Python que ya te interesan (de tu historial)

Buscadas en sesiones pasadas (`session_search`), con su estado real:

| Librería | Para qué te sirve | Versión/perfil verificado | Estado |
|---|---|---|---|
| **Manim** | animaciones matemáticas explicativas | 0.21.0 · MIT · Python ≥3.11 | ✅ tienes skill propio `manim-video` |
| **Marimo** | notebook reactivo → app, slides, WASM | 0.25.1 · Apache-2.0 | ✅ en tu lista |
| **Gradio** | interfaz web para modelos y demos | 6.29.1 · Apache-2.0 | ✅ ya corrió en tu Mac (VibeVoice) |
| **Diagrams** | diagramas de arquitectura desde código | 0.25.1 · MIT | ✅ requiere Graphviz |
| **Faker** | datos falsos realistas para demos | 40.40.0 · MIT | ✅ |
| **moviepy / ffmpeg** | montaje, mezcla, subtítulos quemados | — | ✅ ffmpeg ya instalado |
| **manim-slides** | Manim como presentación | — | ⏳ propuesto |
| **pyvista / VTK** | 3D científico (anatomía, campos, mallas) | — | ⏳ a evaluar |
| **geopandas / cartopy** | mapas para geopolítica (Manim no hace mapas) | — | ⏳ a evaluar |
| **plotly / pygal / d3blocks** | gráficas animadas sin escribir animación | — | ⏳ a evaluar |

### Para simulaciones 3D educativas (nuevas, a evaluar en Haiku)

| Librería | Aporta | Realidad en Haiku |
|---|---|---|
| **pyvista** (sobre VTK) | mallas, campos, cortes, isosuperficies | ⚠️ VTK es una bestia; habría que portarlo |
| **vedo** | envoltorio ligero de VTK para ciencia | ⚠️ igual dependencia |
| **trimesh** | geometría y mallas, sin render | ✅ Python puro + numpy |
| **open3d** | nubes de puntos, registro, mallas | ⚠️ dependencias grandes |
| **moderngl / PyOpenGL** | OpenGL directo desde Python | ✅ posible con Mesa |
| **panda3d / ursina** | motores de juego en Python | ⚠️ necesitan ventana y GL propios |

**Regla que propongo:** en Haiku corre lo que ya está empaquetado (`numpy`, `scipy`, `matplotlib`, `trimesh`, `MoviePy`); lo pesado (VTK/pyvista, open3d) se queda en la Mac como **estación de contenido** y el resultado entra al proyecto como malla o video.

---

## 6 · Video: OpenXTalk-Beyond debe editar y producir video

Esto amplía el alcance y encaja con lo que ya haces (HyperFrames, Manim, TTS, Whisper):

| Capacidad | Pieza | Dónde corre |
|---|---|---|
| Grabar la escena 3D a video | worker → ffmpeg por cuadros | Haiku |
| Cortar, unir, mezclar pistas | **ffmpeg** + **moviepy** | Haiku |
| Subtítulos automáticos | **Whisper local** (mlx en Mac, whisper.cpp en Haiku) | ambos |
| Voz en off | **TTS** (Camila es-PE) | Haiku vía red o local |
| Animaciones explicativas | **Manim** | Mac (estación) |
| Diapositivas / interactivos | **Marimo** export HTML/WASM | Mac |
| HTML → video | **HyperFrames** | Mac |
| Timeline de video en el IDE | `BView` propio + ffmpeg bajo el capó | Haiku |

**Espacio de trabajo «Video»** dentro del IDE (pestaña D): pistas de imagen, audio y subtítulos, con el mismo timeline del espacio de escenas. El render lo hace ffmpeg; el IDE solo escribe el guion de filtros.

---

## 7 · Fases actualizadas

| Fase | Entrega | Producto vendible |
|---|---|---|
| **F0a** | Bullet compila y simula en la VM + validación numérica | — |
| **F0b** | Qt3D en la P53: contexto GL, FPS, memoria compartida | — |
| **F1** | Física en el motor + telemetría + `gnuplot` | **Clases de física** |
| **F2** | Visor 3D + `view3d` + hot spots + video en escena | **Tours virtuales** |
| **G1–G4** | GUI: árbol, inspector, timeline, node map | IDE usable |
| **F3** | Editor de escenas completo | herramienta propia |
| **F4** | Lógica visual + multi-escena + **espacio de video** | juegos, cursos, videos |
| **F5** | Exportar programa Haiku (`.hpkg`) | KN+ genera aplicaciones |

Nota: F1 va **antes** que la GUI a propósito — la física se puede verificar sin ventana y da un producto vendible esta semana.

---

## 8 · Lo que sigue pendiente de decidir

| Tema | Opciones | Mi recomendación |
|---|---|---|
| PySide6 6.10.3 | intentar `llvm21_clang` o ir directo a G2 | **G2**, y probar PySide6 después sin prisa |
| Editor de timeline | nativo `BView` o Qt | **nativo** (coherencia Haiku) |
| Librerías pesadas (VTK/open3d) | portar o dejar en la Mac | **dejar en la Mac** por ahora |
| Video: ¿ffmpeg del sistema o embebido? | sistema (paquete) o biblioteca | **paquete del sistema**, menos peso |
| Whisper en Haiku | whisper.cpp o llamar a la Mac | **whisper.cpp** si compila; si no, red local |
