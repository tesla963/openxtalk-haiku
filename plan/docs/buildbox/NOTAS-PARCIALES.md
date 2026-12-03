# NOTAS PARCIALES — Ingeniería inversa de Buildbox 3.4.2.5221

## [21:44] Tramo 1 — Inventario del bundle `/Applications/Buildbox.app` y preferencias

- **Binario:** Mach-O 64-bit `x86_64` (176.812.320 B, 28-jul-2021, Rosetta 2). Tamaño total del bundle: `412M`.
- **Versión / Bundle ID:** `3.4.2.5221` / `com.eightcell.buildbox`.
- **Extensiones declaradas en `Info.plist`:** `.bbdoc` (Buildbox Document), `.bbasset` (Buildbox Asset), `.bbnode` (Buildbox Node). Esquemas URL: `buildbox://`, `buildbox3login://`.
- **Frameworks en `Contents/Frameworks/`:** **33 frameworks Qt 5.14.2** (`Qt3DCore`, `Qt3DRender`, `Qt3DExtras`, `Qt3DAnimation`, `Qt3DInput`, `Qt3DLogic`, `QtOpenGL`, `QtWidgets`, `QtQuick`, `QtQuickWidgets`, `QtQml`, `QtMultimedia`, `QtWebEngine*`, `QtGamepad`, `QtSvg`, etc.) + `libz.1.dylib`.
- **Dependencias clave (`otool -L` y `Contents/MacOS/`):** `libfbxsdk.dylib` (10 MB, importación FBX), `OpenAL.framework` (audio 3D), `libcurl.4.dylib`, `crashpad_*`.
- **PlugIns Qt relevantes:** `geometryloaders/{libdefaultgeometryloader,libgltfgeometryloader}.dylib`, `sceneparsers/{libassimpsceneimport,libgltfsceneexport,libgltfsceneimport}.dylib`.
- **Hallazgo arquitectónico clave (`strings` selectivo + `Contents/Resources/`):** además de Qt 5.14.2 + Qt3D, el binario integra **`cocos2d-x-3.14`** (`cocos2d.x.3d.*`, `cocos2d::AABB`, `cocos2d::Vec3`), **Bullet Physics** (`btRigidBodyFloatData`), shaders GLSL propios (`Contents/Resources/shaders/PTGeneric.{vsh,fsh}`, `PTLight.inc.fsh`, `PTTextureGround.{vsh,fsh}`) y scripting JavaScript (`Contents/Resources/scripts/{init.js,Event.js}`).
- **Copia de trabajo creada:** `/Users/tesla369/.hermes/work/haiku-kn/buildbox/proyecto/preuba_buildbox.bbdoc` (2.022.155 B): confirmado **archivo ZIP estándar** con 68 archivos (`settings.xml`, `Keys.pack`, `PTModel*.{attributes,connections}.pack`, `QModel*.pack`, `meshes/*.obj`, `images/*.png`, `atlases/*.plist+.png`, `fonts/*.fnt+.png`, `Default.png`).

## [21:46] Tramo 2 y 3 — Anatomía `.bbdoc` (MessagePack) y Manual 3.x / Buildbox 2

- **Formato `.pack` decodificado (100 % verificado):** todos los `.pack` dentro de `.bbdoc` son **MessagePack estándar** (no cifrado). `Keys.pack` contiene la tabla de internado de claves (`275` cadenas → ID entero).
- **Esquema de datos de `.bbdoc` (`preuba_buildbox.bbdoc`, 68 archivos):**
  - `settings.xml`: plist XML con `IB_Version=3.2.0`, `PTP_Scores`, `PPT_Checkpoints`, `PTP_LockStates`.
  - `PTModel*.0.attributes.pack`: instancias por clase (`PTModelGeneralSettings`, `PTModelScene`, `PTModelCamera`, `PTModelLightSun`, `PTModelEntityAsset`, `PTModelEntityGround`, `PTModelLevelSection`, `PTModelLevelPath`, `PTModelLevelBorder`, `PTModelAssetUnitActor`, `PTModelComponentAnimation3D`, `PTModelComponentPhysics3D`, `PTModelComponentScript`, `PTModelMesh`, `PTModelSprite`, `PTModelSpriteContainer`, `PTModelAtlas`, `PTModelFont`, `PTModelObjectImage`, `PTModelScreenStart`, más `QModelAssetFolder`, `QModelAssetTool`, `QModelComponentToolEvents`).
  - `PTModel*.0.connections.pack`: grafo dirigido por IDs (`{'children': [...], 'id': 198}`, `{'Asset': {'value': 814}, 'id': 820}`, `{'PointsChanged': {'connectedAttributes': [...], 'connectedModels': [1249]}, 'id': 1251}`).
  - **Dónde vive el JavaScript:** dentro de `PTModelComponentScript.0.attributes.pack`, clave `'script'` (JS ejecutado sobre **SpiderMonkey** en `cocos2d-x-3.14` vía JSB: `JSContext`, `JS::Value`, `jsbPTEntityCc_addBrainEventCallback`).
  - **Assets:** mallas en Wavefront `.obj` (`meshes/PTModelMesh_ID*.obj`), sprites PNG, atlas Cocos2d (`atlases/atlas_ID1020.plist` + `.png`), fuentes BMFont (`fonts/PTModelFont_ID2.fnt` + `.png`).
- **Manual oficial (`buildbox.com/help/buildbox-3-manual/`):** Mind Map → World Workspace → Scene Editor / Scene Selector → Asset Panel → Node Map / Brainboxes (caja negra agrupando nodos) → Options Panel → UI Screen Workspace → Animation Editor → Atlas Editor → Export. Nodos clave para el negocio de Jorge: **Sound** (MP3, volumen, loop), **Label** (texto en UI o 3D con modo Billboard None/Point/Plane), **UI Screen** (botones/imágenes/labels).
- **Buildbox 2 vs 3:** BB2 era solo 2D, no-code estricto, flujo lineal; BB3 añade 3D, Mind Map modular, Brainboxes/Smart Assets y Custom Nodes con JavaScript.

## [21:48] Tramo 4 — Buildbox abierto en vivo, menús y catálogo de componentes

- **Ejecución en vivo (Rosetta 2):** `Buildbox` (PID 2589) arrancó autenticado vía Cognito (`jorge@okimatsu.com`), abrió la ventana `Welcome to Buildbox` (`205, 80, 1340x893`) y luego abrió nuestra copia `/Users/tesla369/.hermes/work/haiku-kn/buildbox/proyecto/preuba_buildbox.bbdoc`.
- **Muro honesto en capturas:** `screencapture` falló con `could not create image from display` / `could not create image from rect` por permiso TCC de Grabación de Pantalla de macOS en esta terminal; no se elude el permiso, por lo que `capturas/` queda vacío y se documenta como «no determinado / bloqueado por permiso de pantalla». En su lugar se inspeccionó la barra de menús completa vía `System Events`.
- **Menús reales verificados en vivo:** `File` (New, Open, Open Recent, Open Backup, Save, Save As, Project Settings, Export), `Edit` (Undo, Redo, Align/Randomize Scenes, AutoFill), `Run` (Preview, Preview Selected Scene), `View` (Animation Bar, Camera Mode, Local Axes, Collision Shapes, 2D Mode, Snap mode, Scene View), `Tools` (Font Editor, Atlases, Remove Unused Sound Objects, Select/Move/Rotate/Scale/Multitool), `Help` (JS API Reference, Interactive Tutorial).
- **Catálogo interno (`PTModelComponent*` / `PTModelEntity*` / `PTModelObject*`):** 60+ componentes verificados, incluidos `Label`, `Sound`, `Touch`, `MouseButton`, `MouseMove`, `MouseScroll`, `KeyButton`, `UIButton`, `Event`, `GotoEvent`, `BrainEvent`, `TriggerBrainEvent`, `SubScene`, `Animation3D`, `KeyframeAnimation`, `Physics3D`, `Script`, `EntityPointLight`, `EntitySpotLight`, `ObjectAssetScreenJump`, `ObjectAssetCamera`. También se detectaron 27 nodos en caché de preferencias (`Move`, `PositionAnimation`, `RotationAnimation`, `SignalPassthrough`, `Spawn`, `Timer`, `WakeUp`, `Wave`, `AddPoint`, más 16 gizmos de editor).

## [21:52] Tramo 5 — Subtítulos YouTube (`yt-dlp`), menú Export en vivo y cierre

- **Submenú `File > Export` verificado en vivo en 3.4.2.5221:** `Buildbox World`, `iOS`, `Android`, `Windows`, `Windows EXE` (5 destinos).
- **Verificación de Video en escena:** `strings` sobre el binario local confirma **0 componentes `PTModel*Video` / `VideoPlayer` / `QMediaPlayer`** en 3.4.2.5221; el video dentro de una escena 3D no es nativo en esta versión y deberá diseñarse explícitamente en nuestro estudio.
- **Copia local recibida:** `~/.hermes/work/haiku-kn/buildbox/Buildbox.app` y `proyecto-prueba.bbdoc`. Extracción de `init.js` (`Vec2`, `Vec3`, `Plane`, `AABB`, `OBB`, `Ray`, `Rect`, `Settings`, `Event`) y esquema completo de 10 clases `PTModel*` desde la copia decodificada (`53` campos en `GeneralSettings`, `36` en `Scene`, `29` en `Camera`, `18` en `LightSun`, `15` en `EntityAsset`, `29` en `ComponentAnimation3D`, `25` en `ComponentPhysics3D`, `23` en `ScreenStart`, `16` en `Font`, `17` en `ObjectImage`).
- **YouTube (`videos/`):** 5 subtítulos `.vtt` + `.txt` descargados (`sJnI2Twpo5M`, `JgujbbK2xEw`, `y1eG19lvX_4` de BB3; `4hrt3F_dckA`, `OKDU799LaeQ` de BB2). Hallazgos clave: Menu Jump como trigger invisible = patrón directo de *hot spot*; enlace por nombre de cadena en `Motor` (frágil); ausencia de marcadores de cámara en BB3; límite de mundos en capa gratuita de BB2.
- **Paso siguiente:** redactar el informe final de 14 secciones `INFORME-RE-BUILDBOX.md`.
