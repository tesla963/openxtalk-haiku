# INFORME DE INGENIERÍA INVERSA — Buildbox 3.4.2.5221 (y referencia Buildbox 2)

- **Fecha:** 2026-12-02 · **Autor:** Antigravity · **Encargo:** `buildbox/ENCARGO-RE-BUILDBOX-ANTIGRAVITY.md`
- **Objeto analizado:** copia local `buildbox/Buildbox.app` (v3.4.2.5221, 412 MB, Intel/Rosetta 2) y copia `buildbox/proyecto/preuba_buildbox.bbdoc` (2.022.155 B). `/Applications/Buildbox.app` no fue modificado; no se descompiló ni parcheó ningún binario; no se copiaron assets.
- **Prioridad de diseño:** tours virtuales de bienes raíces, maquetas y anatomía (**hot spots, etiquetas, navegación entre escenas, video dentro de la escena, texto y voz**) en **Haiku OS** con **OpenXTalk-Beyond + Python + Qt3D**.

---

## 1. Resumen ejecutivo

1. **Veredicto:** **sí es viable** construir un *estudio de escenas* equivalente en lo que Jorge necesita con **Python + Qt3D** sobre Haiku, y resulta **más simple y mejor adaptado** que Buildbox porque Buildbox está diseñado para videojuegos móviles con física y monetización publicitaria, no para tours ni anatomía.
2. **Corrección arquitectónica clave:** aunque Buildbox 3.4.2.5221 empaqueta **33 frameworks de Qt 5.14.2** (incluidos `Qt3D*`, `QtQuick`, `QtWebEngine`, `QtMultimedia`), su motor interno de escenas/runtime es **`cocos2d-x-3.14` + Bullet Physics (`btRigidBody`) + SpiderMonkey (JSB) + `libfbxsdk.dylib`**, con shaders GLSL propios (`PTGeneric`, `PTLight`).
3. **Anatomía `.bbdoc` resuelta al 100 %:** es un **ZIP estándar** con `settings.xml` (plist), mallas `.obj`, sprites PNG, atlas Cocos2d (`.plist`+`.png`), fuentes BMFont (`.fnt`+`.png`) y archivos `.pack` en **MessagePack estándar sin cifrar** con diccionario de claves en `Keys.pack` (275 claves).
4. **Lógica visual:** cada Brainbox/nodo es un registro `PTModelComponentScript` con atributos tipados, puertos de entrada/salida (`*.connections.pack`) y código JavaScript en la clave `script`.
5. **Hueco crítico de Buildbox para el negocio de Jorge:** en 3.4.2.5221 **no existe un componente nativo de video dentro de la escena 3D** (`0` coincidencias `PTModel*Video`), ni marcadores de cámara ni TTS/voz; sí tiene `Label` (con modo 3D Billboard) y `Sound` (MP3).
6. **Hot spots y navegación:** el patrón `Menu Jump` de Buildbox 2 y `Event Observer` + `Touch` de Buildbox 3 demuestran que un *hot spot* es simplemente un trigger con colisión/raycast conectado a un destino de escena o ficha.
7. **Exportación:** Buildbox 3.4.2 exporta a 5 destinos (`Buildbox World`, `iOS`, `Android`, `Windows`, `Windows EXE`), ninguno de los cuales es Haiku ni nos hace falta.
8. **Límite honesto de esta sesión:** `screencapture` fue bloqueado por permiso TCC de Grabación de Pantalla en macOS (`could not create image from display`), por lo que `capturas/` queda vacío; el modelo observable se obtuvo de la app abierta vía `System Events` y de la decodificación directa de `.bbdoc`.
9. **Puerta pendiente:** medir FPS reales de Qt3D en Haiku nativo sobre la ThinkPad P53 (`E0`) antes de construir el editor completo.
10. **Recomendación:** construir en 3 etapas (E1 visor + esquema JSON + hot spots/etiquetas/audio; E2 video-textura + voz + navegación entre escenas; E3 editor nativo Haiku), sin intentar paridad con videojuegos de acción ni física Bullet.

---

## 2. Inventario técnico del bundle

Verificado sobre `/Applications/Buildbox.app` (solo lectura) y la copia local `buildbox/Buildbox.app`:

| Elemento | Dato verificado |
|---|---|
| Tamaño total / Binario | `412M` · `Contents/MacOS/Buildbox`: Mach-O 64-bit `x86_64`, `176.812.320 B` (28-jul-2021, Rosetta 2) |
| Bundle ID / Versión | `com.eightcell.buildbox` · `3.4.2.5221` |
| Extensiones declaradas (`Info.plist`) | `.bbdoc` (Buildbox Document), `.bbasset` (Buildbox Asset), `.bbnode` (Buildbox Node) · URL schemes: `buildbox://`, `buildbox3login://` |
| Frameworks Qt (`Contents/Frameworks/`) | **33 frameworks Qt 5.14.2**: `Qt3DCore`, `Qt3DRender`, `Qt3DExtras`, `Qt3DAnimation`, `Qt3DInput`, `Qt3DLogic`, `QtOpenGL`, `QtWidgets`, `QtQuick`, `QtQuickWidgets`, `QtQuickControls2`, `QtQml`, `QtMultimedia`, `QtMultimediaWidgets`, `QtWebEngine`, `QtWebEngineCore`, `QtGamepad`, `QtSvg`, `QtNetwork`, `QtWebSockets`, etc. |
| Dependencias nativas (`otool -L` / `MacOS/`) | `libfbxsdk.dylib` (`10,0 MB`, importación FBX), `OpenAL.framework` (audio), `libcurl.4.dylib`, `libz.1.2.11.dylib`, `crashpad_handler` |
| PlugIns 3D (`Contents/PlugIns/`) | `geometryloaders/{libdefaultgeometryloader,libgltfgeometryloader}.dylib`, `sceneparsers/{libassimpsceneimport (6,6 MB),libgltfsceneimport,libgltfsceneexport}.dylib` |
| Recursos (`Contents/Resources/`) | `shaders/` (11 archivos GLSL: `PTGeneric.{vsh,fsh}`, `PTLight.inc.fsh`, `PTTextureGround.{vsh,fsh}`, `PTTextureGaussianBlur.fsh`, `PTTextureSimpleEffects.fsh`, `PTColorOnTop/Overlay`), `scripts/` (`init.js` 23.653 B, `Event.js` 918 B), `particles/`, `qml/` |
| Indicios del motor interno (`strings`) | **`cocos2d-x-3.14`** (`cocos2d.x.3d.*`, `cocos2d::AABB`, `cocos2d::Vec3`), **Bullet Physics** (`btRigidBodyFloatData`), **SpiderMonkey JSB** (`JSContext`, `JS::Value`, `jsbPTEntityCc_addBrainEventCallback`), AWS Cognito (`PTAuthenticationManager::CognitoAuthenticated`), LaunchDarkly |
| Preferencias (`~/Library/Preferences/com.eightcell.buildbox3/`) | Logs `debuglog_YYYY.MM.DD.txt`, `crashpad_db/`, `previews_cache/`, `tmp_archives/` y carpeta de proyecto cacheado (`19344f6b-...` con 88 archivos) |

---

## 3. Modelo conceptual del manual

Recorrido sobre el manual oficial (`https://www.buildbox.com/help/buildbox-3-manual/`):

| Concepto | Rol en Buildbox 3 | Fuente (URL base `buildbox.com/help/buildbox-3-manual/`) |
|---|---|---|
| **Mind Map** | Grafo visual de alto nivel que conecta el nodo `Start`, los `World` (mundos/niveles) y las pantallas `UI Screen`. Es la vista inicial del proyecto. | `mind-map` / `general-workspace-overview` |
| **World & Scene** | Doble clic en un `World` abre el *World Workspace*, dividido en escenas (`Scene Editor` + `Scene Selector`) donde se colocan entidades en 3D (X, Y, Z) o `2D Mode`. | `general-workspace-overview` |
| **Scene Tree** | Jerarquía de objetos dentro de la escena activa (cámara, luces, suelo, entidades instanciadas). | `general-workspace-overview` |
| **Asset & Smart Asset** | Plantillas reutilizables en el *Asset Panel* (modelos 3D, formas, caracteres, texto). Un *Smart Asset* ya incluye nodos y lógica preconfigurada. | `general-workspace-overview` |
| **Node Map & Node** | Grafo interno de cada Asset donde se conectan entradas (`Touch`, `Key`), lógica (`Timer`, `Switch`, `Event Observer`) y acciones (`Move`, `Rotate`, `Sound`, `Label`). Soporta Custom Nodes en JavaScript. | `nodes` / `touch-node` / `event-observer-node` |
| **Brainbox** | Paquete pre-armado de nodos (agrupado en una caja negra dentro del Node Map) que añade un comportamiento completo en 1–2 clics (Movement, Physics, Advanced Platformer, Other). | `brainboxes` |
| **Options Panel** | Inspector contextual a la derecha que muestra atributos editables del elemento seleccionado (Mind Map, World, Scene, Asset o Node) con soporte de *overrides* por instancia. | `options-panel` |
| **UI Screen Workspace** | Editor 2D para menús, HUDs, botones, imágenes, etiquetas de texto y configuración de anuncios. | `ui-screen-workspace` |
| **Animation Editor & Atlas** | Editor de fotogramas clave / secuencias de animación y gestor de hojas de sprites (`Tools > Atlases`, formato Cocos2d `.plist` + `.png`). | `general-workspace-overview` / `atlas-editor` |
| **Export & Project Settings** | Configuración global (`File > Project Settings`: nombre, tamaño de diseño, orientación, controles) y exportación a plataformas (`File > Export`). | `exporting` |

---

## 4. Modelo de datos observable

> **Nota sobre capturas (`capturas/`):** Buildbox 3.4.2 se abrió en vivo (`Welcome to Buildbox` y luego `preuba_buildbox`, ventana `205, 80, 1340x893`), pero `screencapture` fue denegado por permiso TCC de Grabación de Pantalla de macOS (`could not create image from display`). No se eludió el permiso. Todos los campos siguientes fueron verificados directamente desde la app abierta (menús vía `System Events`) y desde los registros MessagePack decodificados del `.bbdoc`.

### 4.1. Menús reales de la interfaz (verificados en vivo)
- **File:** New, Open..., Open Recent, Open Backup, Save, Save As..., Project Settings, Export (`Buildbox World`, `iOS`, `Android`, `Windows`, `Windows EXE`).
- **Edit:** Undo, Redo, Align Scenes, Randomize Scenes, AutoFill.
- **Run:** Preview, Preview Selected Scene.
- **View:** Animation Bar, Tooltips, Zoom In/Out, Camera Mode, Local Axes, Hide/Show Collision Shapes, 2D Mode, Snap mode, Scene View.
- **Tools:** Font Editor, Atlases, Remove Unused Sound Objects, Select, Move, Rotate, Scale, Multitool.

### 4.2. Esquema exacto de atributos por tipo de objeto (extraído de `preuba_buildbox.bbdoc`)

| Clase `PTModel*` | # campos | Campos observables clave |
|---|---:|---|
| **`PTModelGeneralSettings`** | 53 | `Application Name`, `Design Size` (`[640, 1136]`), `Fullscreen`, `Orientation`, `Screen Adjustment`, `Editor Near/Far Plane`, `Import FBX/OBJ Auto Scale`, `Import FBX/OBJ Scale`, `Use Encryption`, `Game ID`, `IB Version` (`3.4.2`), teclas por defecto (`Jump/Move/Rotate/Shoot`). |
| **`PTModelScene` (World)** | 36 | `Name` (`3D World`), `2D Mode`, `Background Color` (RGBA), `Camera Projection` (`kPerspective`/`kOrthogonal`), `Camera Orbit`, `Camera Distance To Center`, `Camera World Position`, `Fog`, `Fog Start/End Distance`, `Gravity` (`[0, -9.8, 0]`), `Grid Size`, `Speed`, `Time Warp`, `NodePos`, puertos `Load` y `UI`. |
| **`PTModelCamera`** | 29 | `Projection`, `Field Of View` (`60.0`), `Near Render Distance` (`1.0`), `Render Distance` (`4000.0`), `Orthographic Scale`, `Position`, `Rotation`, `Scale`, `Follow Force/Offset/Threshold`, `Position Follow`, `Rotation Follow`, `Hidden`, `Locked`. |
| **`PTModelLightSun`** | 18 | `Light Color`, `Ambient Color`, `Intensity`, `Position`, `Rotation`, `Shadow Distance` (`2500.0`), `Shadow Intensity` (`0.65`), `Hidden`, `Locked`. |
| **`PTModelEntityAsset`** | 15 | `id`, `Asset` (referencia a plantilla), `Name`, `Position`, `Rotation`, `Scale`, `Hidden`, `Locked`, `overrides[]` (propiedades sobrescritas en esta instancia). |
| **`PTModelComponentAnimation3D`** (*3D Model*) | 29 | `Mesh`, `Texture`, `Assigned Texture Name`, `Color`, `Material`, `2 Sided`, `Alpha Test`, `Alpha Test Threshold`, `Blending`, `Cast Shadow`, `Receive Shadow`, `Incandescence`, `Specular Hardness/Intensity`, `Texture Offset/Scale`, `Position/Rotation/Scale`, `NodePos`, `NodeColor`. |
| **`PTModelComponentPhysics3D`** (*Start*) | 25 | `Object Type` (`kDynamic`/`kStatic`/`kKinematic`), `Collision Shape` (`kCubeShape`, etc.), `Collision Mesh`, `Mass`, `Friction`, `Restitution`, `Collide`, `Always Active`, `Position/Rotation Factor`, `Shape Always Visible`. |
| **`PTModelScreenStart`** (*UI Screen*) | 23 | `Name`, `Background Scene`, `Music`, `Loop Music`, `Muted`, `Open/Idle/Close Animation Frames`, `Idle Animation Loop`, `NodePos`, puerto `Load`, flags de anuncios (`Banner/Interstitial`). |
| **`PTModelFont`** | 16 | `Font name`, `Font size`, `Canvas size`, `Main/Gradient/Shadow/Stroke Color`, `Shadow Offset`, `Stroke Width`, `Padding`. |
| **`PTModelObjectImage`** | 17 | `Image`, `Position`, `Rotation`, `Scale`, `Opacity`, `Z Depth`, `Stick To Edge`, `Additive Blending`, `Autohide`, `Hidden`, `Locked`. |

---

## 5. Anatomía del proyecto `.bbdoc`

Verificado sobre la copia `buildbox/proyecto/preuba_buildbox.bbdoc` (`2.022.155 B` comprimido / `2.337.876 B` descomprimido, **68 archivos**):

- **Contenedor:** archivo **ZIP estándar** (método `deflate`).
- **Raíz del ZIP:**
  - `settings.xml`: plist XML (`IB_Version`, `PTP_Scores`, `PPT_Checkpoints`, `PTP_LockStates`).
  - `Keys.pack`: mapa **MessagePack** (`{0: {nombre_clave: id_entero}}`) con **275 cadenas internadas** que actúan como tabla de símbolos para todos los demás `.pack`.
  - `PTModel<Tipo>.0.attributes.pack` (20 archivos) y `QModel<Tipo>.0.attributes.pack` (3 archivos): secuencia de mapas MessagePack con los atributos de cada instancia, referenciando claves por su ID entero de `Keys.pack`. Cada atributo editable envuelve `{value, connectionColor, overridden, silentOverride}`.
  - `PTModel<Tipo>.0.connections.pack`: grafo dirigido por IDs numéricos (`{'children': [199, 200, 201, 617], 'id': 198}` para jerarquía World → Camera/Light/Objects; `{'Asset': {'value': 814}, 'id': 820}` para instancia → plantilla; `{'PointsChanged': {'connectedAttributes': [...], 'connectedModels': [1249]}, 'id': 1251}` para cables entre nodos).
  - `Default.png`: miniatura del proyecto.
- **Subcarpetas de assets:**
  - `meshes/PTModelMesh_ID*.obj`: mallas 3D en formato **Wavefront `.obj`** plano (7 mallas en la copia).
  - `images/` y `effects/`: texturas y sprites en PNG.
  - `atlases/atlas_ID*.{plist,png}`: hoja de sprites en formato Cocos2d (`format=2`, `2048x2048`).
  - `fonts/PTModelFont_ID*.{fnt,png}`: fuente bitmap BMFont.
- **Dónde vive el JavaScript:** dentro de `PTModelComponentScript.0.attributes.pack`, en la clave `script` (texto plano JS) junto a `attributes[]` (puertos y parámetros expuestos al Options Panel). El runtime JS incluye `Contents/Resources/scripts/init.js` (`Vec2`, `Vec3`, `Plane`, `AABB`, `OBB`, `Ray`, `Rect`, `Settings`) y `Event.js` (bus de eventos `addListener`/`fire`).

---

## 6. Catálogo de Brainboxes y nodos

Extraído de la interfaz/manual, del proyecto cacheado en preferencias (`27` nodos `PTModelComponentScript`) y del inventario de clases `PTModelComponent*` y `.bbnode` (solo lectura):

| Categoría | Nodos / Brainboxes verificados | Para qué sirve | Campos clave observables |
|---|---|---|---|
| **Entrada / Interacción** | `Touch`, `TouchMove`, `MouseButton`, `MouseMove`, `MouseScroll`, `KeyButton`, `KeyMove`, `UIButton`, `Joystick`, `ThumbstickFirstPersonMove` | Detectar clic/toque/tecla/rueda sobre pantalla o entidad (base para *hot spots* y cámara orbital). | `Button`, `Key`, `Enabled`, puertos `Pressed`/`Released`/`Move`. |
| **Navegación / Flujo** | `Event`, `GotoEvent`, `BrainEvent`, `TriggerBrainEvent`, `SubScene`, `ScreenJump` (`ObjectAssetScreenJump`), `Switch`, `SignalPassthrough`, `Delay`, `Timer`, `WakeUp` | Cambiar de escena/mundo/pantalla UI, disparar temporizadores, enrutar señales entre nodos. | `Event Type`, `Target`, `Delay (s)`, `Enabled`, puertos `In`/`Out`. |
| **Presentación 3D / 2D** | `Animation3D` (*3D Model*), `Animation` (2D), `KeyframeAnimation`, `AnimationCurve`, `Label` (`PTModelComponentLabel`), `BillboardIcon`, `Particles`, `Trail`, `SimpleEffects`, `GaussianBlurEffect`, `PostEffects`, `SetOpacity` | Mostrar mallas, texto 2D/3D (con **Billboard None/Point/Plane** en `Label`), iconos flotantes y animaciones. | `Mesh`, `Texture`, `Color`, `Text`, `Font`, `Billboard`, `Opacity`, `Scale`. |
| **Audio** | `Sound` (`PTModelComponentSound`) | Reproducir pistas de audio MP3 (narración/voz o efectos). | Archivo MP3, `Volume (0–1)`, `Loop`, `Overlap/Stop others`. |
| **Movimiento / Cámara** | `Move`, `Move3D`, `MoveInDirection`, `Rotate`, `PositionAnimation`, `RotationAnimation`, `Follow`, `Wave`, `Motor`, `Slide`, `LevelPath` | Mover/rotar objetos o cámara por trayectoria o animación. | `Speed`, `Axis`, `Duration`, `Easing`, `Target`. |
| **Física / Juegos** *(no prioritario)* | `Physics3D`, `Collision`, `Health`, `Damage`, `Defeat`, `AddPoint`, `AddCoin`, `Score`, `Spawner`, `Remove`, `Attraction`, `Friction`, `IsoJump` | Colisiones Bullet, gravedad, puntuación, vida y enemigos de videojuegos. | `Mass`, `Friction`, `Collision Shape`, `Points`, `Health`. |
| **Brainboxes empaquetados** | `Idle State Brainbox`, `Mobile Controls Brainbox`, más categorías del manual (*Movement*, *Physics*, *Advanced Platformer*, *Other*). *(Catálogo completo de UI no capturado por bloqueo TCC: marcado parcialmente «no determinado»).* | Agrupan varios nodos en una caja negra dentro del Node Map. | Exponen atributos promovidos al Options Panel. |

---

## 7. Requisitos funcionales para nuestro clon (priorizados para el negocio de Jorge)

| Requisito | Prioridad | Complejidad | ¿Qt3D lo cubre? | Notas para Haiku + OXT-B |
|---|---|---|---|---|
| **Hot spots 3D/2D clicables** (raycast / picking sobre malla o icono) | **Imprescindible** | Media | **Sí** (`QObjectPicker` o picking por color/rayo) | Reemplaza `Menu Jump` + `Touch`; dispara evento a ficha o escena. |
| **Etiquetas 3D/2D (billboard y overlay)** | **Imprescindible** | Baja–Media | **Parcial** (textura 2D sobre plano billboard o overlay en `BView`) | Pintar texto UTF-8/FreeType en textura RGBA o sobre el `BView` nativo. |
| **Navegación entre escenas y marcadores de cámara** | **Imprescindible** | Baja | **Sí** (cambio de `escena.json` + interpolación de `QCamera`) | Mejora a Buildbox 3 añadiendo *bookmarks* de cámara con transición suave. |
| **Video dentro de la escena** (plano 3D o panel integrado) | **Imprescindible** | Media–Alta | **No directo** (Buildbox 3.4.2 tampoco lo tiene) | Decodificar cuadros vía `ffmpeg`/Media Kit de Haiku a textura dinámica RGBA en Qt3D o panel nativo. |
| **Texto enriquecido y voz (audio MP3/OGG + TTS)** | **Imprescindible** | Baja | **No** (es audio/UI) | Audio vía Media Kit de Haiku / OpenAL; texto en `BTextView` nativo; voz pregrabada o Piper/TTS local. |
| **Cargador `.obj` / `.gltf` + luces + cámara orbital** | **Imprescindible** | Baja | **Sí** (`Qt3DRender` + `assimp` / `gltf`) | Ya incluido en `qt6_3d-6.10.3` instalado en Haiku. |
| **Lógica declarativa verificable por Hermes** | **Imprescindible** | Media | **No** (capa Python nuestra) | Reglas JSON `cuando → si → hacer` + pruebas headless (`oxt-build test`). |
| **Timeline / animación por keyframes** | Deseable | Media | **Sí** (`Qt3DAnimation` o interpolador propio) | Útil para recorridos guiados de cámara y cortes anatómicos. |
| **Editor visual nativo (árbol + inspector)** | Deseable (E3) | Alta | **No** (widgets nativos Haiku) | `BWindow`, `BOutlineListView`, `BTextControl`, `BFilePanel` (`13-PIVOTE-NATIVO.md`). |
| **Física 3D completa (Bullet), partículas, anuncios, tiendas** | **Prescindible** | Alta | No | Fuera de alcance para tours, maquetas y anatomía. |

---

## 8. Exportación

- **Destinos verificados en vivo (`File > Export` en 3.4.2.5221):** `Buildbox World`, `iOS`, `Android`, `Windows`, `Windows EXE`. (Otras fuentes mencionan Steam/macOS/Web en versiones distintas; en 3.4.2.5221 solo aparecen esos 5).
- **Qué produce (`strings` `PTExporter*`):** proyectos nativos que empaquetan los datos del `.bbdoc` (`.pack`, `meshes/`, `images/`, `atlases/`, `fonts/`) junto a un runtime compilado basado en **`cocos2d-x-3.14` + Bullet + SpiderMonkey JSB** (para iOS genera proyecto Xcode/Makefile; para Android proyecto Gradle con SDKs de anuncios/analítica; para Windows proyecto Visual Studio o `.exe`).
- **Implicación para nosotros:** no nos sirve ninguno de sus exportadores. En Haiku, «exportar» es simplemente empaquetar `escena.json` + `mallas/` + `media/` + lanzador OXT-B Player + `oxt-3d-worker` en una carpeta o `.hpkg`.

---

## 9. Buildbox 2 (2D)

- **Qué aporta distinto:** era **100 % 2D**, estrictamente *no-code* (sin JavaScript ni Node Map por asset), con flujo lineal de pantallas y escenas y controles por deslizadores simples.
- **Qué conviene aprender de él:**
  1. **Simplicidad del *Menu Jump* (`4hrt3F_dckA`):** arrastrar un objeto invisible de salto a la escena crea automáticamente un puerto de salida en el mapa de navegación para enlazar a otra escena o pantalla. Es el modelo mental más limpio para nuestros **hot spots de tours virtuales**.
  2. **Inmediatez en 2D:** para planos de planta, mapas interactivos y láminas de anatomía 2D, no hace falta obligar al usuario a configurar cámaras 3D ni gravedad.

---

## 10. Hallazgos de YouTube

Subtítulos descargados con `yt-dlp 2026.10.26` y guardados en `buildbox/videos/` (`.vtt` + `.txt`):

| Video (URL) | Versión | Qué se vio | Hallazgo que NO está en el manual |
|---|---|---|---|
| `https://www.youtube.com/watch?v=4hrt3F_dckA` (`4hrt3F_dckA.en.txt`) | BB2 | Tutorial *Menu Jump* (1:44) | Confirma que `Menu Jump` es invisible en ejecución y exige superponer un icono/decoración para que el usuario vea el punto clicable (patrón exacto de *hot spot*). |
| `https://www.youtube.com/watch?v=OKDU799LaeQ` (`OKDU799LaeQ.en.txt`) | BB2 | *Menu Jump Logic* (2:34) | Muestra fricción comercial real: la versión gratuita bloqueaba añadir un segundo `World` en el mapa. |
| `https://www.youtube.com/watch?v=sJnI2Twpo5M` (`sJnI2Twpo5M.en.txt`) | BB3 | *Playing with Camera Angles* (4:23) | Advierte guardar el proyecto antes de probar ángulos de cámara porque BB3 no ofrece *bookmarks* rápidos de cámara para alternar vistas (imprescindible en tours virtuales). |
| `https://www.youtube.com/watch?v=JgujbbK2xEw` (`JgujbbK2xEw.en.txt`) | BB3 | *How to use the Motor Node* (5:14) | Revela que el enlace entre objetos (`Motor`/`Link`) depende de **coincidencia exacta por nombre de cadena** (frágil al renombrar); nuestro formato debe enlazar por `id` inmutable. |
| `https://www.youtube.com/watch?v=y1eG19lvX_4` (`y1eG19lvX_4.en.txt`) | BB3 | *Brainbox Tutorial Part 01* (16:03) | Muestra el flujo real con animaciones FBX externas (Mixamo) combinadas con Brainboxes, evidenciando el peso del flujo de videojuegos frente a maquetas interactivas. |

*(Nota: `paUkZXYhf9E` no tenía subtítulos descargables en `en`/`es` vía `yt-dlp`; se conservan los 5 transcripts completos en `buildbox/videos/`).*

---

## 11. Riesgos y límites legales

- **Legítimo:** estudiar el comportamiento observable, la ergonomía (*World → Scene → Hot Spot → Regla*), la estructura general de inspector/árbol y diseñar un formato abierto propio (`escena.json`) + motor propio en GPLv3.
- **Prohibido (respetado al 100 %):** copiar código fuente, descompilar/parchear el binario, redistribuir `.bbasset`/`.bbnode`/iconos/shaders de Buildbox o clonar el formato propietario `.bbdoc`/`.pack` para interoperar sin licencia.
- **Riesgo técnico principal:** rendimiento de Qt3D sobre Mesa `Software Pipe` en Haiku (aún sin FPS reales en la ThinkPad P53).

---

## 12. Veredicto de viabilidad con Python + Qt3D (para el negocio de Jorge)

| Pieza | Viabilidad en Haiku (Python + Qt3D + OXT-B) | Esfuerzo est. | Qué falta probar |
|---|---|---|---|
| **Visor 3D (`.obj`/`.gltf`, cámara orbital, luces)** | Alta (si pasa puerta P53) | 2 semanas | FPS reales de `qt3d_fps_v2` y `QOpenGLContext` en ThinkPad P53 (`E0`). |
| **Hot spots + navegación entre escenas + marcadores de cámara** | **Alta** (picking + reglas JSON + interpolación cámara) | 2 semanas | Latencia de picking + cambio de escena en `oxt-3d-worker`. |
| **Etiquetas 3D/2D + texto enriquecido** | **Alta** (overlay nativo `BView` / `BTextView` o billboard RGBA) | 1–2 semanas | Legibilidad y posicionamiento proyectado 3D→2D. |
| **Audio / voz (MP3/OGG + narración)** | **Alta** (Media Kit Haiku / OpenAL, independiente de Qt3D) | 1 semana | Reproducción sin bloquear el hilo de interfaz. |
| **Video dentro de la escena** | **Media** (decodificador `ffmpeg` → textura dinámica o vista nativa) | 2–3 semanas | Coste CPU de subir frames 720p a textura en Mesa `Software Pipe`. |
| **Editor visual nativo Haiku** | **Alta** (widgets nativos `BOutlineListView`, `BTextControl`, `BFilePanel`) | 6–8 semanas | Depende de cerrar G1–G4 de la GUI nativa de OXT-B. |

---

## 13. Plan de tres etapas para nuestro estudio de escenas

1. **Etapa 1 — Visor, esquema abierto y tours básicos (4 semanas, tras puerta E0 en P53):**
   - `oxt-3d-worker` (goma C++ G2 en proceso aparte G3, ~15 funciones) + `escena.json` v1.
   - Soporte de `.obj`/`.gltf`, **marcadores de cámara**, **hot spots clicables**, **etiquetas**, **navegación entre escenas** y **audio/voz**.
   - Validación 100 % headless de reglas por Hermes (`oxt-3d check` + snapshot PNG).
2. **Etapa 2 — Video en escena e integración en OpenXTalk-Beyond (4 semanas):**
   - Widget `view3d` en OXT-B (patrón `browser.lcb` + `area_id` compartida → `BView::DrawBitmap`).
   - Reproducción de **video dentro de la escena** (plano texturizado o panel acoplado) y paneles de **texto + voz** nativos para tours de bienes raíces y anatomía.
   - Empaquetado a programa Haiku autónomo (carpeta / `.hpkg`).
3. **Etapa 3 — Editor visual nativo de Haiku (6–8 semanas):**
   - Árbol de escena (`BOutlineListView`), inspector de propiedades (`BTextControl`/`BSlider`), editor visual de hot spots y reglas declarativas, `BFilePanel` y vista previa inmediata.

---

## 14. Fuentes

- **App y copias locales:** `/Applications/Buildbox.app` (solo lectura), `~/.hermes/work/haiku-kn/buildbox/Buildbox.app`, `~/.hermes/work/haiku-kn/buildbox/proyecto/preuba_buildbox.bbdoc`, `~/Library/Preferences/com.eightcell.buildbox3/{debuglog_2026.12.02.txt,19344f6b-3111-4954-883a-a298e7ebb86a/}`.
- **Comandos ejecutados:** `du -sh`, `file`, `plutil -p`, `otool -L`, `ls -la`, `strings` (selectivo), `unzip -l`/`unzip`, decodificador MessagePack en Python 3 sobre `unpacked/*.pack`, `open -a`, `osascript` (`System Events`), `screencapture` (bloqueado por TCC), `yt-dlp 2026.10.26`.
- **URLs consultadas:** `https://www.buildbox.com/help/buildbox-3-manual/` (secciones Mind Map, General Workspace Overview, Brainboxes, UI Screen, Sound/Label/Touch/Event Observer Nodes, Exporting) y 5 videos de YouTube (`4hrt3F_dckA`, `OKDU799LaeQ`, `sJnI2Twpo5M`, `JgujbbK2xEw`, `y1eG19lvX_4`) con subtítulos en `buildbox/videos/`.
- **Documentos internos citados:** `gui/13-PIVOTE-NATIVO.md`, `gui/15-QT3D-EN-HAIKU.md`, `gui/16-3D-AVANCE-INVESTIGACION.md`, `gui/P4-BLIT.md`, `PYTHON-AB.md`.
