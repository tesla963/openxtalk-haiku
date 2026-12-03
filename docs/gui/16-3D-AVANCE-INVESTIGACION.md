# 16 · Avance de investigación — Cómo maneja el 3D Haiku, y qué se puede construir encima

**Fecha:** 2026-12-02 · **Autor:** Lisa · **Destinatarios:** jorge (dirección), Antigravity y Claude (implementación)
**Estado:** investigación cerrada en lo documental y en la verificación de instalación; **abierta** en medición de rendimiento.

---

## 0 · Resumen ejecutivo

1. **BeOS tuvo dos caminos de 3D, no uno**: el **3D Kit** propio (orientado a objetos, rápido, para juegos y visualización) y **OpenGL** licenciado de Silicon Graphics. jorge lo recordaba bien.
2. **Haiku conservó solo uno**: OpenGL (`BGLView` + Mesa). Del 3D Kit **no queda una sola línea** en el árbol de Haiku (verificado: 0 archivos `3DKit`/`B3DView`/`lib3d`).
3. **Qt3D está disponible, instalado y funcionando a nivel de compilación y arranque** en Haiku (verificado hoy, con evidencia literal).
4. **Falta el número**: no hay FPS medidos en hardware real. En QEMU no es medible (emulación + sin GPU).
5. **Sobre clonar Buildbox**: el 80 % del valor (visor, escena, editor, lógica) es alcanzable con Python + Qt3D; el 20 % que Buildbox cobra caro (exportar a 7 plataformas y publicar en tiendas) es justo lo que el proyecto decidió **no necesitar**.

---

## 1 · Lo que BeOS tenía (documentado, con fuente)

### 1.1 El 3D Kit — el camino propio

Del boletín de Be (*Be Newsletters, Volume 1: 1995–1996*, anuncio de los nuevos kits):

> «The new kits are: The Game Kit … **The 3D Kit, an "in-box" solution for designing, rendering, and interacting with three-dimensional figures and settings**.»
> «If you want to read more (much more) about the 3D Kit, visit the Be world-wide web site, where you'll find a new **3D Kit white paper**.»

Y la razón de su existencia, en palabras de Be:

> «most of the available 3D libraries (including OpenGL®, Renderman, and QuickDraw 3D) are huge and complex… The two main goals of the BeOS have always been—will always be—efficiency and simplicity. But is it possible to present a 3D solution that's both general and simple? Frankly, no.»

Es decir: el 3D Kit no competía con OpenGL en calidad fotorrealista, competía en **simplicidad y velocidad de cuadro** para juegos y visualización.

Del *white paper* «Welcome to the 3D World» (resumen recuperado, **fuente secundaria**: el original vivía en be.com, hoy fuera de línea):

> «The Be 3D Kit (`lib3d.so`). The document detailed Be's proprietary, object-oriented C++ 3D API. Unlike OpenGL … the 3D Kit was engineered specifically for **real-time, interactive performance** … where frame rate and speed mattered more than photorealistic quality.»
> «Be eventually **deprecated the proprietary 3D Kit** in later releases (around BeOS R4/R5) to focus resources on standard OpenGL and hardware acceleration support.»

> ⚠️ Este párrafo proviene de un resumen de buscador, no del documento original. Se marca como **no verificado en fuente primaria**; lo que sí está verificado es que **Haiku no tiene el 3D Kit**.

### 1.2 OpenGL — el camino licenciado

De la conferencia de desarrolladores (*3D on the BeOS*, George Hoffman):

> «We are going to talk about OpenGL® on the BeOS … we support it initially in **DR9**.»
> «The **GLView** and **GLScreen** glue objects, this is the Be specific … way of managing the GL context. GL does not actually provide any way of creating a GL context and associating it with a window … GLX library does that under the X Window System, and our way of doing it is, of course, **two nice C++ classes**.»
> «In the Advanced Access CD and in the final version of DR9, we are supporting **software only rendering**. At the moment … there is **no hardware acceleration** at this point.»
> «You must always **lock context** before drawing» · `LockGL()` · `SwapBuffers()`

**Esto importa mucho para nosotros**: en 1996 el 3D de BeOS ya era **software-only** y ya se dibujaba dentro de un objeto tipo vista (`GLView`), con bloqueo de contexto y doble búfer. Es exactamente el modelo que Haiku heredó como `BGLView`.

### 1.3 El detalle del 3D Kit que casi nadie recuerda

En la misma conferencia, al explicar los dos niveles:

> «The 3D pipeline — geometry, rendering, lighting — and the glue to go from your rendering to drawing primitives is naturally backed by **the 3D Kit** that I use. I try to use completely object oriented: you will find a **lens** object, which is doing geometry, a **light** object, which holds the lighting, a **look** object, which is doing all the glue … and you just need to create one of each.»
> «Here I have my teapot. It's a **3136 triangles** teapot … And it's reasonably fast. **George thinks it's actually faster than OpenGL®**.»

O sea: había una tetera en 3D Kit que le ganaba a la de OpenGL. Ese es el antecedente exacto de la tetera de Haiku.

---

## 2 · Lo que Haiku tiene hoy (verificado en la máquina)

| Componente | Estado |
|---|---|
| 3D Kit (`B3dView`, `lib3d`) | ❌ **no existe** en el árbol de Haiku |
| OpenGL | ✅ `BGLView` + Mesa 22.0.5 + GLUT; demo `glteapot` en el árbol |
| Driver de GPU | ⚠️ solo Nvidia, experimental (Turing+) |
| Render por defecto | **`Software Pipe`** (CPU) — verificado: único add-on en `/boot/system/add-ons/opengl/` |
| Qt6 | ✅ 237 librerías |
| **Qt3D** | ✅ instalado: `qt6_3d-6.10.3-2` + `qt6_3d_devel` |
| Plugins Qt | ✅ `libqhaiku.so`, `libqoffscreen.so`, `libqminimal.so`, `libqhaikustyle.so` |
| Python | ✅ 3.14.7 nativo |
| PySide6 | ⚠️ existe (`pyside6_python3.14`) pero **no instalable**: exige `libclang>=21.1.8` y desinstalaría `llvm17_clang` |

### Pruebas ejecutadas hoy

| Prueba | Resultado |
|---|---|
| `qt3d_smoke` (enlazar y crear `QEntity`) | ✅ `EXIT_COMPILE=0` · «Qt3D enlazado y objeto creado: OK» · `EXIT_RUN=0` |
| `qt3d_fps_v2` (50 cubos, captura de 10 cuadros) por SSH | ❌ cuelga dentro de `QGuiApplication` (sin enlace al `app_server`) |
| mismo programa lanzado con `open` (sesión gráfica) | ⚠️ arranca (`plataforma=haiku`, ventana creada, escena creada) y **no entrega el primer cuadro** |

**Conclusión honesta:** Qt3D llega hasta «escena creada»; no sabemos aún si el fallo es de contexto GL, de velocidad o de la emulación. **QEMU no sirve para medir**: ~31× más lento y sin GPU. La medición válida exige Haiku nativo en la P53.

---

## 3 · Las dos arquitecturas posibles para 3D en OpenXTalk-Beyond

| Camino | Qué es | Ventaja | Coste |
|---|---|---|---|
| **A · GL puro con `BGLView`** | Un `BGLView` hijo dentro de la ventana de OXT; dibujamos nosotros | Es lo nativo; sin dependencias nuevas; sin Qt | Medio. Hay que escribir cargadores de malla, cámara, luces, materiales |
| **B · Qt3D con goma de Python** | Qt3D renderiza; Python hace de intermediario; OXT recibe imagen y escena JSON | Trae gratis grafo de escena, luces, materiales, animación, cargadores `.obj/.gltf`, *picking* | Alto en acoplamiento; requiere resolver el binding |

### El enchufe ya existe en el motor (esto es clave para los implementadores)

`engine/src/browser.lcb` (531 líneas) + `engine/src/module-browser.cpp` (88 líneas) + `extensions/widgets/browser/browser.lcb` demuestran que **OpenXTalk-Beyond ya sabe alojar un motor gráfico ajeno y exponerlo como control del lenguaje**. El 3D se hace copiando ese patrón:

| # | Archivo nuevo | Contenido |
|---|---|---|
| 1 | `engine/src/libgl3d.lcb` | API hacia el lenguaje: crear superficie, cargar escena, dibujar cuadro, redimensionar |
| 2 | `engine/src/mc-gl3d-haiku.cpp` | El corazón: Qt3D o GL puro; crea la superficie y dibuja |
| 3 | `engine/src/module-gl3d.cpp` | Registro en el motor — copia del de `browser` |
| 4 | `extensions/widgets/view3d/view3d.lcb` | Widget `com.lisa.widget.view3d` con propiedades `scene`, `camera`, `mesh`, `fps` |
| 5 | `engine.gyp` | Añadir los archivos y enlazar `-lQt63DCore -lQt63DRender -lQt63DExtras -lQt63DInput -lQt63DAnimation` |

### Las tres variantes de «goma» (decisión pendiente)

| Variante | Cómo | Estado |
|---|---|---|
| G1 · PySide6 directo | Python importa `PySide6.Qt3DCore` y maneja Qt3D | ❌ bloqueado en la VM por `llvm17_clang` |
| **G2 · Puente propio mínimo** | `.so` en C++ con ~15 funciones expuesto con `pybind11` | ✅ recomendado (~300 líneas) |
| G3 · Qt3D en proceso aparte | Qt3D recibe órdenes por tubería y devuelve cuadros | ✅ envoltorio recomendado |

**Recomendación: G2 dentro de G3** — goma propia y corta, aislada en su propio proceso para que un fallo de Qt3D no tumbe el IDE.

---

## 4 · La pregunta central: ¿se puede clonar Buildbox con Python + Qt3D?

### 4.1 Qué es Buildbox, medido en la Mac de jorge

| Dato | Valor |
|---|---|
| Versión | **3.4.2.5221** |
| Bundle | `com.eightcell.buildbox` |
| Tamaño | 412 MB · binario 176 MB |
| Compilado | julio de 2021, **Intel** (corre por Rosetta 2) |
| Frameworks | **33 de Qt**, entre ellos `Qt3DCore`, `Qt3DRender`, `Qt3DExtras`, `Qt3DAnimation`, `Qt3DInput`, `Qt3DLogic`, `QtOpenGL` |
| Modelo de datos | proyecto `.bbdoc`; prefs con packs `PTModel*` y **JavaScript embebido** |
| Conceptos | World → Scene → Scene Tree · Smart Assets · **Brainboxes** (lógica pre-hecha) · Node Map · Timeline |
| Salida | 7 plataformas: Mac, Windows, Linux, Android, iOS, Web, Server |

**Hallazgo (corregido el 2026-12-02 tras verificar el binario con `strings`)**: Qt3D está en el **editor** de Buildbox (viewport); el **motor que ejecuta el juego** es otro: **cocos2d-x 3.14 + Bullet Physics (`btRigidBody`) + SpiderMonkey (JSB)**, con shaders GLSL propios. Conteos literales en el binario de 176 MB: `cocos2d-x-3.14` = 1 · `btRigidBody` = 2 · `SpiderMonkey` = 16 · `JSContext` = 7 · `PTExporter` = 24.

Es decir: mi frase anterior «el 3D de Buildbox es Qt3D» era cierta **solo para el estudio**, no para el runtime. La consecuencia práctica es buena para nosotros: el *editor* sí usa el mismo stack que vamos a usar (Qt3D), y el runtime de ellos (cocos2d-x) no lo necesitamos porque no vamos a exportar sus juegos.

### 4.2 Descomposición: qué se puede y qué no

| Pieza de Buildbox | ¿Python + Qt3D? | Comentario |
|---|---|---|
| Visor 2D con sprites | ✅ | `QGraphicsScene` / Qt Quick |
| Visor 3D con cámara y luces | ✅ | Qt3D; falta medir FPS |
| Editor: árbol de escena y propiedades | ✅ | Qt Widgets/Quick; es «solo» interfaz |
| Arrastrar y soltar assets | ✅ | maduro en Qt |
| Cargadores `.obj` / `.gltf` | ✅ | assimp dentro de Qt3D |
| **Node map / Brainboxes** (lógica visual) | ✅ pero **hay que diseñarlo entero** | el trabajo intelectual real |
| Timeline / animación por keyframes | ✅ | `Qt3DAnimation` o propio |
| Física (gravedad, choques) | ⚠️ no viene | `Box2D` (2D) o `Bullet` (3D), ambos libres |
| **Exportar a Android/iOS/Web** | ❌ | y **no lo necesitamos**: decisión de jorge |
| Publicación en App Store | ❌ | ajeno al proyecto |
| IA generativa de arte (StoryGames AI) | ⚠️ factible | depende de modelos, no de Qt |

### 4.3 Respuesta corta

**Sí, se puede construir un «Buildbox de Haiku», pero no conviene llamarlo clon.** Lo que se puede hacer con Python + Qt3D es un **estudio de escenas**: editor + visor + lógica visual + salida a Haiku. Eso cubre el 80 % del uso real de Buildbox en manos de alguien como jorge (tours, maquetas, novelas visuales, juegos sencillos) y **deja fuera precisamente la parte cara**: exportar a siete plataformas y publicar en tiendas, que es lo que el proyecto decidió no necesitar.

### 4.4 Esfuerzo estimado (con agentes trabajando)

| Etapa | Alcance | Estimación |
|---|---|---|
| P1 · Visor + escena JSON | Abrir un JSON, mostrar objetos 3D, mover cámara | 2–3 semanas |
| P2 · Lógica mínima | «al tocar → hacer», «si choca → reiniciar», variables | 3–4 semanas |
| P3 · Editor visual | Árbol, propiedades, arrastrar, guardar | 2–3 meses |
| P4 · Salida a Haiku | Empaquetar la escena como programa Haiku | 3–4 semanas |
| «Paridad Buildbox» | Todo lo anterior + export multiplataforma + tiendas | **años — descartado** |

### 4.5 La jugada inteligente (mi recomendación)

Qt3D es **la misma API en macOS, Linux y Haiku**. Eso permite algo que ahorra meses:

> **Prototipar el estudio de escenas en la Mac con Python + PySide6 + Qt3D** (donde PySide6 funciona sin conflictos), y **llevarlo a Haiku después**, cambiando únicamente el pegamento (G2 en vez de PySide6).

Se escribe una vez y se estrena dos veces. Y mientras tanto el prototipo ya sirve en la Mac para lo que jorge vende hoy: **tours virtuales, maquetas y anatomía**.

---

## 5 · Riesgos y límites

| Riesgo | Estado |
|---|---|
| FPS insuficientes con render por CPU en Haiku | **no medido** — puerta de la fase 1 |
| Qt3D sin contexto GL válido con `libqhaiku` | **no determinado** — el programa no entregó el primer cuadro |
| PySide6 vs `llvm17_clang` | **verificado**: choque de dependencias |
| Licencias | Sin conflicto: Qt6 (LGPLv3/GPLv3) ↔ OXT-B (GPLv3) |
| Legalidad del «clon» | Copiar **idea y experiencia**: legítimo. Copiar `.bbdoc`, código o assets: no |
| Complejidad del editor visual | Es el mayor coste real, no el 3D |

---

## 6 · Preguntas que deben responder Antigravity y Claude (a ciegas, sin ver las respuestas del otro)

1. ¿La goma debe ser **G2 (puente propio)** o **G1 (PySide6)**? ¿Cómo se resuelve el choque con `llvm17_clang` sin romper el compilador?
2. ¿El visor 3D debe ir **dentro de la ventana de OXT** (`BGLView` hijo) o **en proceso aparte** devolviendo imágenes? Coste real de cada uno, con números.
3. Para el estudio de escenas: ¿**Qt Widgets**, **Qt Quick/QML** o **widgets nativos de Haiku** para el editor? Recordar la decisión de jorge: nativo en el IDE, Qt solo dentro del visor 3D si hace falta.
4. ¿Cómo se describe la lógica visual (equivalente a Brainboxes) en un formato abierto y verificable por un agente Hermes?
5. ¿Qué se mide exactamente en la P53 para autorizar la fase siguiente, y con qué criterio de rechazo?
6. ¿Se prototipa primero en la Mac con PySide6? Ventajas y trampas de esa ruta.

---

## 7 · Fuentes

| Fuente | Uso |
|---|---|
| `3D on the BeOS.pdf` — transcripción, Be Developer Conference (George Hoffman) | GLView/GLScreen, software-only en DR9, tetera de 3136 triángulos del 3D Kit |
| `Be Newsletters - Volume 1: 1995–1996.pdf` | anuncio del 3D Kit y del Game Kit; licencia de OpenGL de SGI; filosofía eficiencia/simplicidad |
| `BeOSUsersGuide.pdf` (353.440 caracteres extraídos) | guía de usuario del sistema; contexto de la época |
| `Beos white pater Welcome to the 3D World - Google Search.pdf` | resumen del white paper; `lib3d.so`; decadencia en R4/R5 — **fuente secundaria** |
| Verificación en la VM de Haiku | paquetes, librerías, cabeceras, plugins, compilación y ejecución |
| Verificación en la Mac de jorge | Buildbox 3.4.2.5221, frameworks Qt y Qt3D |
| Documento `15-QT3D-EN-HAIKU.md` | evidencia detallada de instalación y pruebas |

Los textos extraídos de los PDF quedaron en `gui/material/be/` para que los tres agentes los lean en su forma original.
