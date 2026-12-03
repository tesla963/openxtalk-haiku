# LISA — INVESTIGACIÓN PROPIA DE BUILDBOX 3.4.2 (cierre de huecos)

**Fecha:** jueves 3 de diciembre de 2026, arranque 5:01 a. m. EST · cierre 5:2x a. m.
**Autor:** Lisa (Hermes), sobre la copia `~/.hermes/work/haiku-kn/buildbox/Buildbox.app`.
**Reglas respetadas:** no se borró nada, no se modificó `/Applications`, no se descompiló código (solo lectura de recursos, símbolos y datos), todo lo no comprobado va marcado **no determinado**.

**Base de partida (dada por jorge, ya verificada, no se repite):** informe de Antigravity (216 líneas) y sus conteos de símbolos. Aquí solo se construye encima.

---

## 0. Lo nuevo en una ojeada

1. **La sesión gráfica estaba bloqueada** a las 5:01 (pantalla de login, `CGSSessionScreenIsLocked = true`). No era TCC de Grabación de Pantalla: `screencapture` **sí** funciona hoy. La GUI no se pudo recorrer con clic; se sustituyó por los **datos declarativos de la propia interfaz** (recursos Qt del bundle) y por **observación en runtime** de la app viva.
2. **Catálogo del Panel de Nodos capturado: 70 nodos en 6 categorías** (Content, Controls, Movement, Actions, Advanced, Monetization), con el texto descriptivo que la propia app muestra.
3. **Biblioteca de Componentes ("brainboxes") capturada: 45 componentes** (19 en 3D; 26 en 2D repartidos en Movement/Physics/Other/Events), con sus archivos `.bbgroup`.
4. **El viewport del editor es Qt3D de verdad**, y se demostró **en ejecución**: `sample` del proceso con el proyecto abierto muestra `Qt3DCore::QAspectManager::processFrame → Qt3DRender::QRenderAspect::jobsToExecute` y `Qt3DInput::QInputAspect::jobsToExecute` cada fotograma.
5. **Buildbox sí guarda los cables por `id` numérico**, no por nombre: la afirmación "enlaza por nombre (frágil)" solo es cierta en las **plantillas** `.bbgroup`, no en el proyecto guardado.
6. **La mayoría de los nodos del panel no son C++: son nodos declarativos** (`{name, attributes[], script}`) con JavaScript embebido — encontré **42 definiciones** con sus puertos tipados. Eso abarata mucho nuestro clon: el "catálogo de brainboxes" es, en la práctica, una librería de scripts sobre un núcleo pequeño.

---

## 1. Estado del entorno y por qué no hubo capturas de clic

Comandos y salidas literales:

```
$ date "+%Y-%m-%d %I:%M %p %Z"
2026-12-03 05:01 AM EST

$ stat -f "console_owner=%Su" /dev/console
console_owner=tesla369

$ ioreg -n Root -d1 -a | grep -A1 CGSSessionScreenIsLocked
        <key>CGSSessionScreenIsLocked</key>
        <true/>

$ screencapture -x prueba-tcc.png ; sips -g pixelWidth -g pixelHeight prueba-tcc.png
  pixelWidth: 3840
  pixelHeight: 2160
```

La captura **sale** (151.527 B, 3840×2160) pero con la pantalla negra primero y con la **pantalla de login** después de despertar el monitor (`caffeinate -u -t 4`): fondo negro, «Thu Dec 3», reloj 5:02, avatar de Jorge Matsufuji y campo «Enter Password». Es decir: **la sesión está cerrada con contraseña**, no es un problema de permisos.

Consecuencia medida (misma prueba sobre dos apps distintas, para descartar que fuera Buildbox):

```
$ python3 ax_dump.py windows Buildbox
RC 0
                       <- sin ventanas

$ python3 ax_dump.py windows Finder
RC 0
                       <- sin ventanas
```

`Finder` tampoco expone ventanas → el árbol de accesibilidad está vacío **por el bloqueo**, no por la app. No se intentó ninguna credencial (regla: nunca teclear contraseñas).

**Lo que sí se pudo leer en vivo (menús, sin ventana visible):** los menús de la app son accesibles por `System Events` aunque la sesión esté cerrada — pero la app informa **0 ventanas**:

```
$ python3 ax_menus.py win Buildbox
ventanas: (0, '0', '')
titulos:  (0, '', '')

$ python3 ax_menus.py menus Buildbox
menus: Apple, Buildbox, File, Edit, Run, View, Tools, Adbox, Help, Account
  [File] New, Open..., Open Recent, Open Backup, Save, Save As..., Project Settings, Export
  [Edit] Undo, Redo, Align Scenes, Randomize Scenes, AutoFill, Start Dictation…, Emoji & Symbols
  [Run]  Preview, Preview Selected Scene
  [View] Animation Bar, Tooltips, Zoom In, Zoom Out, Camera Mode, Local Axes,
         Hide Collision Shapes, Show Collision Shapes, 2D Mode, Snap mode, Scene View
  [Tools] Font Editor, Atlases, Remove Unused Sound Objects, Select, Move, Rotate, Scale, Multitool
  [Adbox] Profile, Project Settings, Connect Hyperwallet
  [Help] Report An Issue, Request A Feature, Keyboard Shortcuts, Buildbox Documentation,
         JS API Reference, Check For Updates, Get Logs, Interactive Tutorial, Home Screen Tutorial
  [Account] Sign Out (jorge@okimatsu.com)
```

Dos hallazgos laterales útiles: existe un **menú `Adbox`** (monetización, «Connect Hyperwallet» — el mismo que falla en el log) y una **«JS API Reference»** dentro de Help, que es documentación de la API de scripts que la app trae embebida.

**Sustituto usado (y por qué es legítimo):** Buildbox embebe su interfaz como recursos Qt (`qrc`). Se extrajeron **sin descompilar**: 2.349 flujos zlib dentro del binario, de los que 151 son recursos de interfaz legibles (79 JSON, 40 QML, 31 XML, 1 JS):

```
$ python3 extraer_qrc.py
extraidos: 151
Counter({'json': 79, 'qml': 40, 'xml': 31, 'js': 1})
1.5M	qrc-dumps
```

Entre ellos están: el **catálogo del Panel de Nodos**, los **catálogos de la Biblioteca de Componentes** (`:/resources/componentLibrary/components.json` y `.../2d/components.json`), y la **base de datos de ayuda contextual de 620 entradas indexada por ruta de widget** (`Main Window/Component Editor/Library/...`). Eso es interfaz declarada por la app, no código de ingeniería.

---

## 2. (a) Catálogo desde la interfaz: paneles, nodos y componentes

### 2.1 Mapa de la interfaz (620 entradas de ayuda, indexadas por widget)

```
$ python3 -c "import json;d=json.load(open('qrc-dumps/json_026610999.txt'),strict=False);print(len(d))"
620
```

Jerarquía de primer y segundo nivel, con el número de entradas:

| Zona | Entradas | Qué es (texto de la app) |
|---|---:|---|
| `Main Window/Component Editor` | 292 | Editor de nodos de un asset (Node Map) |
| `Main Window/3D World Editor` | 96 | Editor de escena 3D |
| `Main Window/Interface Editor` | 89 | Editor 2D de pantallas/HUD |
| `Main Window/Settings Window` | 41 | Ajustes del proyecto |
| `Main Window/Mind Map Editor` | 29 | Mapa mental de mundos/escenas |
| `Main Window/Font Window` | 18 | Editor de fuentes |
| `Main Window/Sprite Editor` | 11 | Editor de sprites |
| `Main Window/Atlas Window` | 5 | Atlas de sprites |
| `Main Window/Toolbar` | 6 | Preview, Preview Selected Scene, Font, Settings |

Subpaneles confirmados dentro del editor (mismos datos): `Library`, `Outliner`, `Attributes`, `Animation Editor`, `Tools` (Move/Select/Rotate/Scale/Camera/Local Axes/Collision Shapes), `Sections`, `menuFile`.

### 2.2 Panel de Nodos: 6 categorías, 70 nodos

Categorías declaradas por la app (`Main Window/Component Editor/Library/<Categoría>`):

```
$ python3 gen_tablas.py
panel de nodos: 70 filas, 6 categorias

Content      -> Content Nodes: "Nodes that allow you to define the shape of the selected object or character"
Controls     -> Control Nodes: "Nodes that allow you to attach a variety of controls to your asset"
Movement     -> Movement Nodes: "Nodes that apply different types of movement or motion to an asset"
Actions      -> Action Nodes: "Nodes that are used to make assets perform specific functionalities"
Advanced     -> Advance Nodes: "Nodes that add advanced functionality and logic to an asset"
Monetization -> Monetization: "These nodes specify when ad videos or banners are displayed..."
```

Tabla completa (nombre visible + descripción literal de la app):

| Categoria | Nodo (etiqueta de la interfaz) | Que hace (texto de la propia app) |
|---|---|---|
| Content | **3D Model** | Defines a 3D mesh that provides a shape to a character or object. |
| Content | **Animation** | Creates a 2D plane that plays a PNG sequence or displays an image. |
| Content | **8 Side Animation** | Allows you to set an animation for your character and object in different angles. |
| Content | **Sound** | Plays an MP3 file. |
| Content | **Label** | Allows you to display text inside an asset. |
| Content | **Trail** | Creates a trail that traces the asset’s movement path in a scene. |
| Controls | **Touch** | Enables connected nodes when the screen is activated by the touch or release of a finger, or the click or release of the mouse. |
| Controls | **Touch Move** | Allows the player to change the position of the asset by dragging it across the screen with either a finger or mouse. |
| Controls | **Touch Rotate** | Allows the player to change the rotation of the asset by dragging it across the screen with either a finger or mouse. |
| Controls | **Keyboard Button** | Assigns a button on the keyboard to activate any connected nodes. |
| Controls | **Keyboard Move** | Allows the player to move a kinematic asset by pressing the W, A, S, D keys. |
| Controls | **Touch Path** | Allows the asset to be moved from side to side by dragging left or right across the screen using a finger or mouse. |
| Controls | **Joystick** | This node sends a Vec2 signal when the screen region specified by the LeftBottom and RightTop attributes is touched. |
| Controls | **4 Way Swipe** | Allows the player to drag the screen in 4 directions, up, down, left, and right. |
| Controls | **Mouse Move** | This node sends a vec2 signal with new mouse position. |
| Controls | **Mouse Scroll** | This node sends a vec2 signal with scroll (mouse wheel) displacement. |
| Controls | **UI Button** | Allows the player to click or tap a specified area on the screen to activate any connected nodes. |
| Controls | **Mouse Button** | Assigns a Mouse Button that will activate any connected nodes. |
| Controls | **Is Touched** | Activates immediately as the player clicks the screen with a mouse or touches it with a finger. |
| Movement | **Jump** | Launches a Dynamic asset into a direction specified in the axis values |
| Movement | **Move** | Allows the asset to travel in the direction specified in the axis values. |
| Movement | **Float** | Allows the player to keep an asset afloat before and prevent it from falling to ground level. |
| Movement | **Rotate** | Allows the asset to rotate along the specified axis. |
| Movement | **Bounce** | Makes an asset bounce from a starting point to the specified height. |
| Movement | **Path Move** | Allows the asset to move forward on a continuous path in the direction of the End Point. |
| Movement | **Path Jump** | This node will allow you to jump on a path. |
| Movement | **Wave** | Applies a continuous wave motion to the asset. |
| Movement | **Motor** | Propels a hinge linker object forward. |
| Movement | **Set Scene Speed** | Sets the default path speed in the scene. To make the asset follow the scene path, use the Touch Move node or Path Move node. The Path Move node's spe... |
| Actions | **If Collide** | Creates a Collision Shape that triggers a reaction when a physics-based object makes contact. |
| Actions | **Switch** | Alternates between two different outputs when activated. When output A is activated, output B will be the next output to be activated. |
| Actions | **Event Observer** | Creates an Event within a World that can take a user to a different World or UI screen. |
| Actions | **Spawn** | Creates a specified asset in the scene at the current asset's location. |
| Actions | **Defeat** | Removes the asset from the world while activating any attached nodes. |
| Actions | **Set Color** | Applies a color overlay to any 3D model or image in the asset. |
| Actions | **Scale Animation** | Changes the asset size over time. Amount specified in the axis fields. |
| Actions | **Position Animation** | Changes the asset's position over time to the length and direction specified in the axis fields. |
| Actions | **Wake Up** | Activates any connected nodes when a character comes within the specified distance. |
| Actions | **Add Point** | Increases the point score type by a specified amount. |
| Actions | **Rotation Animation** | Rotates an asset over time. Amount specified in the axis' fields. |
| Actions | **Timer** | Enables a number of seconds to be counted down before the Timeout output can activate another node. |
| Actions | **Level Selector** | Advances to the next scene after the World restarts if the Next input as been activated. |
| Actions | **Play Animation** | Plays the scene animation of the asset. |
| Actions | **Health** | Gives the asset hit points, or a health amount that determines when an asset is defeated, damaged, and healed. |
| Actions | **Damage** | Applies damage to this asset or one it collides with by subtracting from a Health amount specified by a Health Node. |
| Actions | **Set Random Color** | Applies a random color as an overlay to an asset that has a 3D Model node or an Animation Node. |
| Actions | **Set Background Color** | Changes the color of the world background. |
| Actions | **Position Limiter** | Keeps the asset position contained within a boundary specified by the minimum and maximum axis values. |
| Actions | **Random** | Activates one of its outputs at random based on a 0-1 decimal value. |
| Actions | **Random 5** | Activates one of five connected nodes at random. |
| Actions | **Set Physics** | Changes the physics settings on an asset. This will override the physics settings on the start node. |
| Actions | **Send** | Creates a special kind of event that activates a Receive node containing the same event name. |
| Actions | **Receive** | Receives a special kind of event from a Send node and activates all connected nodes. Event to receive specified in the specified by the Event Name att... |
| Actions | **Camera Shake** | Applies a continuous shake to the camera. |
| Actions | **Camera Position** | Moves the camera in the direction specified by the axis values over time. |
| Actions | **Camera Rotation** | Rotates the camera in the direction specified by the axis values over time. |
| Actions | **Camera FOV** | Changes the camera's field of view over time. |
| Actions | **Camera Position Animation** | Moves the camera in a direction specified by the axis values over time. |
| Actions | **Camera Rotation Animation** | Rotates the camera in a direction specified by the axis values.  |
| Advanced | **State Machine** | This node keeps only one input active at a time. Each input and output row represents a single state. When the input of one state is active, the other... |
| Advanced | **Remove** | Removes the asset from the World during gameplay. |
| Advanced | **Script** | Allows you to create a custom node in JavaScript. |
| Advanced | **Delay** | Delays the activation of the next node by the number of seconds specified. |
| Advanced | **Global Counter** | Creates a counter that increases when this node activates. |
| Advanced | **Texture Scroller** | Applies continuous movement to the textures on the surface of all 3D Models attached to the asset. |
| Advanced | **Printer** | Creates a log entry that could be found in the Script Logs Panel inside the Preview Window. |
| Advanced | **Shop Item Placeholder** | Allows the asset to be replaced by one purchased by the player using a Coin Shop Button. |
| Monetization | **Rewarded Video** | Allows an integrated ad network from the SDKs tab in the Project Settings to play a full screen rewarded video ad. |
| Monetization | **Interstitial** | Allows an integrated ad network from the SDKs tab in the Project Settings to play a full-screen interstitial ad. |
| Monetization | **Purchase** | Processes a purchase using a bundle ID. Once the purchase is successful, any nodes connected to the “End” output will be activated. |

**Terminología (corrección de vocabulario):** en Buildbox 3.4.2 la interfaz **no** llama «Brainboxes» a los nodos: los nodos son *nodes* y viven en el **Node Panel**; «brainbox» sobrevive en (a) la **Component Library**, cuyos elementos son *componentes* empaquetados (`.bbgroup`), y (b) algunos nombres comerciales («Idle State Brainbox», «AI Advanced Brainbox»). Prueba de que el término casi no aparece en la UI: `grep -ci brainbox strings-buildbox.txt` → **5** coincidencias en 176 MB de binario, y ninguna es una etiqueta de menú.

### 2.3 Biblioteca de Componentes (los "brainboxes" empaquetados): 45

```
$ python3 gen_tablas.py
Componentes 3D (catalogo `components.json` de 3D) 19 componentes
Componentes 2D - Movement / Physics / Other 16 componentes
Componentes 2D - Events (estados de personaje) 10 componentes
```

**Componentes 3D (catalogo `components.json` de 3D)**

| Categoria | Componente | Descripcion (de la app) | Archivo |
|---|---|---|---|
| Advanced Platformer | **Animated Platformer** |  | AnimatedPlatformer.bbgroup |
| Advanced Platformer | **Keyboard Controls** |  | PlatformerKeyboardControls.bbgroup |
| Advanced Platformer | **Mobile Controls** |  | PlatformerMobileControls.bbgroup |
| Advanced Platformer | **Keyboard Camera Controls** |  | PlatformerCameraControls.bbgroup |
| Movement | **Wave** |  | Wave.bbgroup |
| Movement | **Move** |  | Move.bbgroup |
| Movement | **Advanced Move** |  | AdvancedMove.bbgroup |
| Movement | **Switch Roto Move** |  | SwitchRotoMove.bbgroup |
| Movement | **Step Roto Move** |  | StepRotoMove.bbgroup |
| Movement | **Rotate** |  | Rotate.bbgroup |
| Movement | **Side Move** |  | SideMove.bbgroup |
| Physics | **Platformer** |  | Platformer.bbgroup |
| Physics | **Friction** |  | Friction.bbgroup |
| Physics | **Bounce** |  | Bounce.bbgroup |
| Physics | **Jump** |  | Jump.bbgroup |
| Other | **Damage** |  | Damage.bbgroup |
| Other | **Health** |  | Health.bbgroup |
| Other | **Path Move** |  | PathMove.bbgroup |
| Other | **Trail** |  | Trail.bbgroup |

**Componentes 2D - Movement / Physics / Other**

| Categoria | Componente | Descripcion (de la app) | Archivo |
|---|---|---|---|
| Movement | **Wave** |  | Wave.bbgroup |
| Movement | **Move** |  | Move.bbgroup |
| Movement | **Rotate** |  | Rotate.bbgroup |
| Movement | **Advanced Move** |  | AdvancedMove.bbgroup |
| Movement | **Switch Roto Move** |  | SwitchRotoMove.bbgroup |
| Movement | **Step Roto Move** |  | StepRotoMove.bbgroup |
| Movement | **Side Move** |  | SideMove.bbgroup |
| Physics | **Platformer** |  | Platformer.bbgroup |
| Physics | **Friction** |  | Friction.bbgroup |
| Physics | **Bounce** |  | Bounce.bbgroup |
| Physics | **Jump** |  | Jump.bbgroup |
| Other | **Parallax** |  | Parallax.bbgroup |
| Other | **Damage** |  | Damage.bbgroup |
| Other | **Health** |  | Defeat.bbgroup |
| Other | **Path Move** |  | PathMove.bbgroup |
| Other | **Trail** |  | Trail.bbgroup |

**Componentes 2D - Events (estados de personaje)**

| Categoria | Componente | Descripcion (de la app) | Archivo |
|---|---|---|---|
| Events | **AI Simple** | Simple AI for 2D Platformers | AISimple.bbgroup |
| Events | **AI Advanced** | Advanced AI for 2D Platformers | AIAdvanced.bbgroup |
| Events | **Idle** | Idle state brainbox for 2D characters | IdleEvent.bbgroup |
| Events | **Run** | Run state brainbox for 2D characters | RunEvent.bbgroup |
| Events | **Jump** | Jump state brainbox for 2D characters | JumpEvent.bbgroup |
| Events | **Fall** | Fall state brainbox for 2D characters | FallEvent.bbgroup |
| Events | **Land** | Land state brainbox for 2D characters | LandEvent.bbgroup |
| Events | **Attack** | Attack state brainbox for 2D characters | AttackEvent.bbgroup |
| Events | **Damage** | Damage state brainbox for 2D characters | DamageEvent.bbgroup |
| Events | **Death** | Death state brainbox for 2D characters | DeathEvent.bbgroup |

Cada entrada apunta a un `.bbgroup` (JSON con `name`, `nodes`, `connections`, y `attributes` promovidos). Ejemplo real extraído del binario (`qrc-dumps/json_083987201.txt`, el componente «AI Advanced Brainbox»):

```json
{
  "name" : "AI Advanced Brainbox",
  "nodeNamesVisible": false,
  "nodes" : [
    { "name" : "AI Advanced", "script" : 0, "position" : [ 0.0, 0.0 ] },
    { "name" : "If Collide (Vision)", "type" : "PTModelComponentCollision", "position" : [ 0.0, 120.0 ] },
    { "name" : "If Collide (Obstacles)", "type" : "PTModelComponentCollision", "position" : [ 0.0, 200.0 ] }
  ],
  "connections" : [
    [ "BBStart", "AI Advanced.Enabled" ],
    [ "If Collide (Obstacles).Collide", "AI Advanced.Obstacle" ],
    [ "If Collide (Vision).Collide", "AI Advanced.Vision" ]
  ]
}
```

Observa dos cosas: (1) los componentes agrupan nodos y ocultan sus nombres al usuario; (2) **en la plantilla las conexiones van por nombre** (`"If Collide (Vision).Collide"`).

### 2.4 Tipos internos ↔ etiquetas (muestra verificada)

Los nodos se etiquetan en la UI con nombre corto y se serializan con clase `PTModel*`. Pares comprobados en la base de ayuda y en el binario:

| Etiqueta en la UI | Clase serializada |
|---|---|
| 3D Model | `PTModelComponentAnimation3D` |
| Animation | `PTModelComponentAnimation` |
| Start | `PTModelComponentPhysics3D` |
| Script | `PTModelComponentScript` |
| State Machine | `PTModelComponentState` |
| Touch | `PTModelComponentTouch` |
| Touch Move / Touch Rotate / Touch Path | **nodos JS**, no clase C++: existen definiciones declarativas `Touch Move` (9 puertos), `Touch Rotate` (7) y `Touch Path` (9), todas con `script` |
| Keyboard Button / Keyboard Move | `PTModelComponentKeyButton` / `PTModelComponentKeyMove` |
| If Collide | `PTModelComponentCollision` |
| Event Observer | `PTModelObjectEventObserver` |
| Label | `PTModelObjectLabel` / `PTModelComponentLabel` |
| Sound | `PTModelSound` |
| Billboard Icon | `PTModelComponentBillboardIcon` |

(Las filas marcadas *no determinado* son las que no pude cerrar con el proyecto actual; las demás están confirmadas por el `.bbdoc` decodificado y por los nombres de clase del binario.)

---

## 3. (b) Modelo de datos de los `.pack`: un nodo con su JavaScript, exacto

Método: `msgpack` 1.1.2 en el venv `~/.hermes/cache/scratch/venv-msgpack`. **Hallazgo de formato:** cada `.pack` **no** es un único objeto MessagePack, sino una **secuencia de mapas** (uno por atributo o por nodo). Un `unpackb` normal falla con `ExtraData`; hay que usar `Unpacker`.

```
$ python -c "...Unpacker..."   (decode_packs3.py)
ARCHIVO: PTModelComponentScript.0.attributes.pack -> 16 mapas msgpack
```

Ese fichero contiene **16 nodos Script** (el proyecto tiene 16 gizmos/scripts del editor). El fichero cacheado de preferencias contiene **27**:

```
nodos script: 27
0 'PTModelComponentScript' | js 0 bytes |
1 'PTModelComponentScript' | js 0 bytes |
...
```

### 3.1 Campos de un nodo (12 claves, resueltas con `Keys.pack`)

`Keys.pack` = `{0: {nombre: id}}` con **275** cadenas internadas. Resolución de un nodo Script real (`GridGizmo`, id 1249):

```
{'attributes': list, 'linkedFilePath': '', 'script': <JS 1292 B>,
 'NodeType': dict, 'NodeColor': dict, 'NodePos': dict, 'Collapsed': dict,
 'Name': 'GridGizmo', 'Class Name': 'PTModelComponentScript', 'id': 1249,
 'PointsChanged': dict, 'Self': dict}
```

Estructura exacta:

| Clave | Tipo | Contenido |
|---|---|---|
| `Class Name` | string | clase real (`PTModelComponentScript`, `PTModelCamera`, …) |
| `Name` | {value,…} o string | nombre visible del nodo |
| `id` | int | identificador **inmutable** usado por los cables |
| `NodeType` | {5: 'Custom'} | 'Custom' para Script; otros tipos usan su categoría |
| `NodePos` | {5: [x, y]} | posición en el Node Map |
| `NodeColor` | {5: [r,g,b,a]} | color del nodo (Script: `[53,123,79,255]`) |
| `Collapsed` | {5: bool} | plegado en el mapa |
| `attributes` | lista | **puertos y parámetros** declarados |
| `script` | string | **código JavaScript en texto plano** |
| `linkedFilePath` | string | ruta externa opcional (`.js` fuera del pack) |
| `Self` / nombre-de-puerto | {4:[rgba]} | metadatos visuales por puerto |

Cada atributo declarado (`Current/Total`, `Amount`, `Reset`, `Enabled`, `Local/Global`…) aparece además como **clave propia** con su valor y banderas:

```
Current/Total: {5: 'kCurrent', 4: [96.0,96.0,96.0,255.0], 3: False, 2: False}
Amount:        {9: False, 5: 10, 4: [...], 8: 10, 3: False, 2: False}
```

(`5` = valor, `8` = valor por defecto, `4` = color, `2/3/9` = banderas de oculto/bloqueado/animable.)

Sobre `connectionType` (medido en el template cacheado): **1 = puerto conector** (`Enabled`, `Reset` → `connectionType=1, editable=false`) y **0 = parámetro editable** (`Amount`, `Local/Global`, `Current/Total`). La **dirección** (entrada/salida) no va en este campo: aparece como `"connection": "Input" | "Output"` en los descriptores de la biblioteca de componentes (`Dialogue Controller`). Ojo: los ids de `Keys.pack` son **por proyecto** (en `preuba_buildbox` «attributes» es 170; en el template cacheado es 204), así que hay que resolverlos siempre con el `Keys.pack` del propio proyecto.

### 3.2 Metadatos de puerto (`attributes[]`)

```
{"name": "PointsChanged",
 "className": "PTAttribute",
 "connectionType": 1,          <- 1 = puerto conector; 0 = parámetro editable (ver abajo)
 "editable": true, "overidden": false, "essential": false,
 "listItems": [], "hasVariance": false, "hasEmpty": true,
 "isSlider": true,
 "sliderMin": 4.203895392974451e-45,   <- basura: entero reinterpretado como float
 "sliderMax": 7.720300830663902e-30,
 "stepSize": 4.203895392974451e-45,
 "defaultValue": 7.720090182076235e-30,
 "ticksEnabled": true}
```

Detalle técnico aprovechable: `sliderMin/Max/defaultValue` están **mal tipados** en el formato (un `int` leído como `float32`); si copiáramos el esquema tal cual, arrastraríamos el error. En nuestro `escena.json` esos campos van como números explícitos.

### 3.3 El JavaScript de un nodo (extracto literal)

```js
// GridGizmo
var _gizmo = null;

function init(){
	_gizmo = this.tool().createGizmo();
	_gizmo.setCustomMesh();
	_gizmo.setCustomMeshPrimitiveType('kLines');
	_gizmo.setColor(255.0, 127.5, 0.0);

	this.generateGrid = generateGrid.bind( this );
	this.generateGrid();

	this.tool().gridGizmo = this;
}

function start() { }

function signal(name, value, sender){
	switch (name){
		case "On Resize":
			this.generateGrid();
	}
}

function convertToWorldSpace(mat, point){
	return Mat4.transformPoint(mat, point);
}

function generateGrid(){
	let transf = this.tool().selectionHead().parent().worldTransformMatrix();
	let layer  = this.tool().selectionHead();
	...
```

Y un script de juego (del template cacheado), que muestra la API de alto nivel:

```js
function init() {
	let lg = this.attribute('Local/Global');
	callNameAdd = 'addScore' + 'Point';
	arg = (this.attribute('Current/Total') != 'kCurrent');
	amount = this.attribute('Amount');
}
function update(dt){ }
function signal(name, value){
	if(name == 'Enabled' && value){ this.scene()[callNameAdd](amount); }
	else if(name == 'Reset' && value){ this.scene()[callNameReset](arg); }
}
```

**API del nodo (verificada):** ciclo de vida `init()`, `start()`, `update(dt)`, `signal(name, value, sender)`; acceso a parámetros `this.attribute('Nombre')`; servicios `this.scene()` (métodos del juego, p. ej. `addScorePoint`), `this.tool()` (solo en el editor: `createGizmo`, `selectionHead`, `gridGizmo`); matemáticas `Mat4`, `Vec2/Vec3`, `Color4F` con sabor cocos2d. Los puertos del nodo se declaran en `attributes[]` y se despachan por `signal()`.

### 3.4 Cables (`connections.pack`): por `id`, no por nombre

```
$ python decode_packs4.py PTModelComponentScript.0.connections.pack
=== atributo 2 (3 claves)
  GetPoints:      {186: ['Points', 'Points'], 185: [1256, 1255]}
  PointsChanged:  {186: ['PointsChanged', 'PointsChanged'], 185: [1256, 1255]}
  id: 1254
```

Con `Keys.pack`: `185 = connectedModels` (ids numéricos), `186 = connectedAttributes` (nombres de puerto). Jerarquía y referencias también por id (`{'children': [199,200,201,617]}`, `{'Asset': {5: 814}}`).

**Matiz importante para el cotejo:** el proyecto guardado enlaza por `id`; las **plantillas** `.bbgroup` enlazan por nombre (`"If Collide (Vision).Collide"`), y ese es el punto frágil real (si renombras un nodo dentro de una plantilla, el cable se rompe). Nuestro formato no debe usar ninguno de los dos a ciegas: ids inmutables + validación al cargar.

---

### 3.5 El esquema declarativo del nodo (`.node` / `.bbgroup`) — 42 nodos JS

Además del volcado msgpack, el bundle trae **definiciones declarativas de nodo** en JSON: `{name, self:{visible}, attributes:[…], script:"…"}`. Encontré **42** con puertos tipados:

```
$ python3 -c "...recorrer qrc-dumps..."
tipos de puerto: {'Boolean': 115, 'Number': 78, 'Dropdown': 25, 'Vector2D': 22,
 'Animation': 14, 'Vector3D': 11, 'Asset': 9, 'Text': 3, 'Mesh': 2,
 'ConnectedComponents': 2, 'Rich Text': 1, 'AvailableComponents': 1,
 'Texture': 1, 'Color': 1, 'Font': 1, 'Slider': 1}
conexiones: {'None': 200, 'Input': 55, 'Output': 32}
```

Es decir, el vocabulario de puertos es pequeño y cerrado (16 tipos), con `connection` ∈ {Input, Output, None} y `editable` booleano. Un ejemplo completo, el nodo **Speech Text** (texto con efecto de máquina de escribir y burbuja):

```json
{
  "name" : "Speech Text",
  "self": { "visible": true },
  "attributes": [
    { "name": "Text", "type": "Rich Text", "connection": "None", "editable": true },
    { "name": "Text Speed", "type": "Dropdown", "connection": "None", "editable": true,
      "value": { "default": "kMedium", "ordered": true,
                 "options": [{"Slowest":"kSlowest"}, {"Slow":"kSlow"}, {"Medium":"kMedium"},
                             {"Fast":"kFast"}, {"Fastest":"kFastest"}] } },
    { "name": "Speech Bubble", "type": "AvailableComponents", "connection": "None", "editable": true,
      "value": { "searchName": "Speech Bubble", "displayAttribute": "Bubble Name" } }
  ],
  "script": ""
}
```

| Nodo declarativo | Puertos | ¿Script JS? |
|---|---:|---|
| Joystick | 7 | sí |
| Speech Text | 3 | no |
| Signal Coin Threshold | 7 | sí |
| Wake Up | 4 | sí |
| Stick To Edge | 3 | sí |
| Camera Shake | 8 | sí |
| Rotate Towards | 4 | sí |
| Timer | 9 | sí |
| Move in Direction | 9 | sí |
| Camera Zoom Animation | 7 | sí |
| Set Checkpoint | 3 | sí |
| Set Physics | 5 | sí |
| Bubble Generator | 8 | sí |
| Rewarded Video | 4 | sí |
| Health | 6 | sí |
| 4 Way Swipe | 7 | sí |
| Random 5 | 7 | sí |
| Touch Rotate | 7 | sí |
| Trail 3D | 7 | sí |
| Sling Shot | 13 | sí |
| Move | 6 | sí |
| Spawn | 7 | sí |
| Interval & Threshold | 7 | sí |
| 8 Side Animation | 10 | sí |
| Variable Save | 3 | sí |
| Touch Move | 9 | sí |
| Touch Path | 9 | sí |
| Explode Parts | 6 | sí |
| Float | 7 | sí |
| Health Bar | 5 | sí |
| Dialogue Controller | 10 | sí |
| Attract | 5 | sí |
| Circular Move | 7 | sí |
| Debris Explosion | 10 | sí |
| General Settings | 17 | sí |
| Ghost Jump | 11 | sí |
| Forced Movement | 4 | sí |
| Action Controller | 4 | sí |
| Transform | 7 | sí |
| Advanced Move | 6 | sí |
| Movement | 3 | sí |
| Number Variable Clamped | 6 | sí |

Consecuencia para nuestro diseño: el patrón de Buildbox es **núcleo C++ pequeño + nodos JS declarativos**. Es el mismo patrón que nos conviene (y el que ya usa OXT-B): un intérprete de reglas con puertos tipados y scripts por nodo, no 70 clases compiladas.

---

## 4. (c) ¿El viewport del editor usa Qt3D de verdad?

Sí. Cadena de evidencia, estática y **en ejecución**.

**(1) Enlazado (otool -L):**

```
@rpath/Qt3DExtras.framework/Versions/5/Qt3DExtras      (5.14.2)
@rpath/Qt3DInput.framework/Versions/5/Qt3DInput        (5.14.2)
@rpath/Qt3DLogic.framework/Versions/5/Qt3DLogic        (5.14.2)
@rpath/Qt3DAnimation.framework/Versions/5/Qt3DAnimation (5.14.2)
@rpath/Qt3DRender.framework/Versions/5/Qt3DRender      (5.14.2)
@rpath/Qt3DCore.framework/Versions/5/Qt3DCore          (5.14.2)
```

**(2) Símbolos importados (nm -u):** 359 símbolos Qt3D, no decorativos. Los decisivos:

```
Qt3DCore::QAspectEngine::registerAspect / setRootEntity / processFrame
Qt3DRender::QRenderAspect::QRenderAspect
Qt3DRender::QRenderSurfaceSelector::setSurface
Qt3DRender::QRenderSettings::setActiveFrameGraph
Qt3DRender::QViewport::setNormalizedRect
Qt3DRender::QMesh::setSource
Qt3DRender::QCamera::lens / projectionMatrix / fieldOfView
Qt3DInput::QInputSettings::setEventSource
Qt3DLogic::QFrameAction::triggered
```

`QRenderSurfaceSelector::setSurface` es la firma del patrón «Qt3D dentro de un widget/ventana propia» (no usan `Qt3DWindow`, que por eso da **0** coincidencias en `strings`). Y `QMesh::setSource` es lo que consume los plugins de geometría.

**(3) Plugins que solo Qt3D usa:**

```
PlugIns/geometryloaders: libdefaultgeometryloader.dylib  libgltfgeometryloader.dylib
PlugIns/sceneparsers:    libassimpsceneimport.dylib  libgltfsceneimport.dylib  libgltfsceneexport.dylib
```

(El renderer OpenGL de Qt3D viene compilado dentro de `Qt3DRender`: el binario contiene `Qt3DRender::Render::OpenGLVertexArrayObject`, y no hay carpeta `renderers/`.)

**(4) Runtime — la prueba que faltaba.** Se abrió el proyecto en la app viva (`open -a Buildbox.app proyecto/preuba_buildbox.bbdoc`; el log lo confirma con los avisos de los slots `on_rectTool_selected`, `on_rotateTool_selected`, `on_scaleTool_selected`, `on_cameraMode_selected`…). Después:

```
$ lsof -p 32126 | grep Qt3D
Qt3DAnimation.framework  Qt3DCore.framework  Qt3DExtras.framework
Qt3DInput.framework      Qt3DLogic.framework Qt3DRender.framework
```

y el perfilado (`sample 32126 2 1`) captura el bucle de fotograma:

```
QTimerInfoList::activateTimers()
  QApplication::notify()
    QAnimationDriver::advance()
      QAbstractAnimation::setCurrentTime()
        Qt3DCore::QAspectManager::processFrame()
          Qt3DRender::QRenderAspect::jobsToExecute()   (55 muestras)
          Qt3DInput::QInputAspect::jobsToExecute()     (1 muestra)
```

Es decir: un `QAbstractAnimation` en el hilo principal empuja `processFrame()` y el **aspecto de render de Qt3D dibuja** (con espera de GPU dentro de `jobsToExecute`), mientras el **aspecto de entrada** procesa eventos de la escena. Eso es un viewport interactivo, no una miniatura.

**(5) ¿Y cocos2d?** Está dentro, pero no dibuja el viewport del editor:
`nm Buildbox | grep -ci cocos2d` → **7650** símbolos definidos; existen `cocos2d::Director::mainLoop`, `Director::setOpenGLView`, `GLView`, y los shaders propios `Resources/shaders/PTGeneric.{vsh,fsh}`, `PTTextureGround.*`, `PTLight.inc.fsh`. En el `sample` con el editor abierto y en reposo: **0 muestras en cocos2d**. Su papel, con la evidencia disponible, es el **runtime del juego** (Preview/export, 2D y físicas) y los tipos de datos que impregnan el modelo de atributos (`PTAttributeVector3D<cocos2d::Vec3>`, `PTAttributePoint<cocos2d::Vec2>`, `Color4F`). La parte de «Preview corre cocos2d en proceso» queda como **inferida, no determinada** (haría falta lanzar el Preview).

**Veredicto (c):** el viewport del Scene Editor **es Qt3D 5.14.2** con frame graph propio sobre una superficie embebida; cocos2d-x 3.14 convive en el mismo binario como motor del juego. Confirmado en ejecución.

---

## 5. Veredicto de viabilidad Python + Qt3D, pieza por pieza

Criterio: **SÍ** = hay camino claro con lo que existe; **NO** = no con Qt3D/Python en Haiku; **NO DETERMINADO** = falta una prueba concreta que solo se puede hacer en la P53.

| Pieza | Veredicto | Esfuerzo | Qué falta probar (y criterio de pase) |
|---|---|---|---|
| **Visor 3D** (`.obj`/`.gltf`, luces, cámara orbital) | **SÍ** (con reserva de rendimiento) | 2 semanas | Que Qt6 Qt3D renderice en Haiku con `QOpenGLContext` ≥ 3.3 y ≥ 30 fps con 500 k triángulos. Si solo hay llvmpipe, el veredicto baja a "SÍ, pero con presupuesto de escena". |
| **Escenas y navegación** (cambio de escena, transición) | **SÍ** | 1 semana | Carga/descarga de `escena.json` sin fugas y transición de cámara < 300 ms. |
| **Hot spots** (picking sobre malla/icono) | **SÍ** | 1 semana | `QObjectPicker`/raycast con 200 hotspots: latencia clic→acción < 100 ms. |
| **Etiquetas** (3D billboard y 2D overlay) | **SÍ** | 1–2 semanas | Texto UTF-8 nítido a 1080p y anclaje 3D→2D sin temblor al orbitar. |
| **Video en escena** | **NO DETERMINADO** (arquitectura sí; coste no) | 2–3 semanas | Decodificar H.264 1080p30 y subir frames a textura: ≥ 25 fps con CPU < 70 %. |
| **Texto enriquecido y voz** | **SÍ** (independiente de Qt3D: Media Kit + TTS) | 1 semana | Audio sin bloquear el hilo de UI y sincronía con la escena. |
| **Editor visual** (árbol + inspector + mapa de nodos) | **SÍ** (widgets nativos Haiku) | 6–8 semanas | Prototipo de árbol+inspector con 500 nodos sin lag. |
| **Motor de nodos** (intérprete de reglas con puertos tipados + scripts) | **SÍ** | 3–4 semanas | Portar 10 nodos reales (Move, Timer, If Collide, Set Color, Touch Move, Dialogue Controller, Spawn, Health, Camera Shake, Random 5) y que un proyecto de prueba se comporte igual. |
| **Export a Haiku** (carpeta o `.hpkg` con player) | **SÍ** (empaquetado) / **NO DETERMINADO** (`.hpkg` con Qt6) | 1 semana | Arrancar el player en Haiku limpio sin Qt instalado (dependencias empaquetadas). |
| **Python + Qt3D en Haiku** (bindings) | **NO DETERMINADO — riesgo principal** | ? | **No existen wheels de PySide6/PyQt6 con Qt3D para Haiku**: hay que compilar. Si no compila, el visor va en C++ (OXT-B worker) y Python solo orquesta. |

**Ventaja competitiva (verificada, con matices):**

| Capacidad | Buildbox 3.4.2 | Evidencia | Nuestro diferencial |
|---|---|---|---|
| Video dentro de la escena | **No** | 0 tipos `PTAttributeWidgetVideo`; `QMediaPlayer` sin `QVideoWidget`/`QVideoSurface` (0 y 0); el nodo Animation es **secuencia PNG**; los `.mp4` del binario son metadatos XMP de un skybox de ejemplo | Plano texturizado con video = sí |
| Bookmarks de cámara | **No** | `grep -ci bookmark` → 3, todas de fuentes/libros; 0 «hotspot» | Bookmarks + transición suave |
| Enlace de nodos | **Por `id`** en el proyecto; **por nombre en plantillas** | `connectedModels:[ids]` vs `.bbgroup` `"Nodo.Puerto"` | Ids inmutables + validación |
| Hot spots / anclajes | **Parcial** | `PTModelComponentBillboardIcon` («Billboard Icon»), 21 símbolos billboard; no hay concepto de hotspot con ficha | Hot spot con contenido asociado |

---

## 6. Cotejo con Antigravity: dónde coincide, dónde se queda corto, dónde se equivoca

### 6.1 Coincide (verificado por mí, con el mismo resultado)

- **Conteo de atributos por tipo**: GeneralSettings 53, Scene 36, Camera 29, LightSun 18, EntityAsset 15, Animation3D 29, Physics3D 25, ScreenStart 23, Font 16, ObjectImage 17. Los reproduje uno a uno con msgpack: **todos exactos**.
- **Anatomía del `.bbdoc`**: ZIP deflate, 68 archivos, 47 `.pack` (20 `PTModel*.attributes` + 3 `QModel*.attributes`), `Keys.pack` con 275 claves, `settings.xml` plist, meshes `.obj` (7), atlas cocos2d, fuentes BMFont. Exacto.
- **27 nodos Script** en el proyecto cacheado de preferencias: confirmado (`nodos script: 27`).
- **Destinos de export** (BBWorld, iOS, Android, Windows, Windows EXE) y runtime cocos2d-x 3.14 + Bullet + SpiderMonkey: coherente con lo que veo (7.650 símbolos cocos2d, `libfbxsdk`, scripts JSB).
- **`scripts/init.js`** con `JSVec/JSAABB/JSOBB/JSRay/JSRect/Settings`: confirmado (23.653 B).
- **No video en escena** y **no bookmarks de cámara**: confirmado.
- Su **veredicto global** (visor/hotspots/etiquetas viables; editor costoso; video el punto caro) se sostiene.

### 6.2 Se queda corto

- **Catálogo de nodos**: lo dejó «parcialmente no determinado» (§6, nota final). Ahora está **cerrado: 70 nodos, 6 categorías, con descripciones**, más **45 componentes empaquetados** con sus `.bbgroup`.
- **El JavaScript del nodo**: describe `scripts/init.js` (runtime) pero no la **API del nodo** (`init/start/update/signal`, `this.attribute()`, `this.scene()`, `this.tool()`). Sin eso no se puede diseñar el intérprete de reglas.
- **Formato de los `.pack`**: dice «secuencia de mapas», pero no advierte que un `unpackb` directo falla con `ExtraData` ni documenta los 12 campos fijos del nodo ni el *bit-punning* de `sliderMin`.
- **Qt3D**: lo deduce de `otool`/`strings`. No lo probó **en ejecución**; yo lo tengo en `sample()` con `QRenderAspect::jobsToExecute` corriendo.
- **Componentes como «cajas negras»**: no vio que ocultan nombres (`nodeNamesVisible:false`) y que **sus cables van por nombre**.

### 6.3 Se equivoca o exagera

- **«Buildbox enlaza por nombre (frágil)»**: falso para el proyecto guardado. El `.bbdoc` usa `id` numéricos (`{186:['Points','Points'], 185:[1256,1255]}`). El nombre solo se usa en las **plantillas** `.bbgroup` (y ahí sí es frágil). La conclusión práctica (usar ids) es correcta; el motivo estaba mal atribuido.
- **«Capturas bloqueadas por TCC de Grabación de Pantalla»**: el 2 de diciembre quizá sí; hoy `screencapture` funciona. El bloqueo real de esta madrugada es la **sesión cerrada con contraseña** (`CGSSessionScreenIsLocked=true`), que además vacía el árbol de accesibilidad de *todas* las apps (Finder incluido). Confundir ambos bloqueos habría llevado a pedir un permiso inútil.
- **Matiz sobre `Label` y billboard**: afirma «Billboard None/Point/Plane en `Label`». Existe una etiqueta de atributo «Billboard Mode» con valores `kPlane` en la UI embebida, pero **no pude verificarlo sobre un nodo `Label` real** (el proyecto no tiene ninguno): queda **no determinado**, no confirmado.
- Detalle menor: habla de «86 clases `PTModelComponent*`» sin listarlas; el panel real tiene 70 nodos visibles y, de ellos, **42 son definiciones declarativas con JS** (no clases compiladas), así que «86 clases» sobreestima el núcleo C++ y subestima la librería de scripts.

---

## 7. Tres pruebas concretas en la ThinkPad P53 con Haiku nativo (antes de autorizar la etapa 1)

1. **Puerta Qt3D real.** Compilar/instalar Qt6 con Qt3D en Haiku y correr un visor mínimo (`.gltf` de ~500 k triángulos, una textura 2K, cámara orbital). Medir: versión de `QOpenGLContext`, backend (llvmpipe frente a driver NVIDIA), y FPS sostenidos. **Pase:** ≥ 30 fps a 1080p con escena de tour típica (≤ 300 k triángulos) y sin caídas al orbitar.
2. **Puerta de interacción.** Sobre el mismo visor: 200 hot spots con `QObjectPicker` + 200 etiquetas ancladas. **Pase:** clic→acción < 100 ms, texto legible a 1080p, etiquetas sin temblor al mover cámara, y CPU < 40 % en reposo.
3. **Puerta de video en escena.** Decodificar H.264 1080p30 (ffmpeg o Media Kit) y subir los cuadros a una textura Qt3D con audio sincronizado. **Pase:** ≥ 25 fps con CPU < 70 % y desfase audio/video < 80 ms durante 2 minutos.

Si la puerta 1 falla por falta de OpenGL acelerado, la etapa 1 se replanea: visor en C++ sobre OXT-B con render propio o se degrada a 2.5D; **no se autoriza** construir el editor encima de una base que no dibuja.

---

## 8. Anexos: artefactos generados en esta sesión

| Archivo | Qué es |
|---|---|
| `qrc-dumps/` (151) | Recursos de interfaz extraídos del binario (`json/qml/xml/js`) |
| `qrc-dumps/_indice.tsv` | Índice tipo/tamaño/primera línea |
| `tabla-panel-nodos.md` | 70 nodos × categoría × descripción |
| `tabla-biblioteca-componentes.md` | 45 componentes (3D y 2D) |
| `salida-script-pack.txt`, `salida-script-nombres.txt` | Volcados msgpack del nodo Script |
| `etiquetas-nodos.txt` | Pares etiqueta↔clase detectados |
| `jerarquia-ui.txt` | Árbol de la interfaz (620 entradas) |
| `catalogos.py`, `gen_tablas.py`, `decode_packs*.py`, `extraer_qrc.py`, `scan_zlib.py`, `ax_dump.py` | Herramientas reproducibles |
| `strings-buildbox.txt` (22 MB) | Volcado de cadenas del binario (solo lectura) |

**Límites declarados:** no hubo captura visual del editor (sesión bloqueada); no se ejecutó el Preview (habría requerido GUI); el rol exacto de cocos2d en el Preview está inferido; el binding Python↔Qt3D en Haiku no está probado.
