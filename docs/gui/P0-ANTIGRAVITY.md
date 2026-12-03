# P0 — ESTUDIO DEL CONTRATO DE PLATAFORMA (Antigravity, 2026-12-02)

> **Fase P0 (solo estudio):** sin propuesta, sin código, sin cambios en el repo y sin compilar. Alcance estricto: Haiku OS x86_64 (`OpenXTalk-Beyond`). Todas las citas corresponden al árbol real `/boot/home/oxt-beyond` (rama `haiku-server-port`, commit `2c3c77d1`).

---

## 1. Contrato real que un backend de escritorio debe implementar

En el árbol coexisten **dos arquitecturas** de backend GUI:
- **Legada (`MCScreenDC : public MCUIDC`):** usada por Linux (`lnx*.cpp`, 18.256 líneas) y Windows (`w32*.cpp`, 23.170 líneas). Obliga a implementar los **115 métodos `virtual`** de `MCUIDC` (`engine/src/uidc.h`) más `stack`, `ans`, `image`, `menu`, etc.
- **Moderna (`MCPlatform*` + capa genérica `desktop-*.cpp`):** usada por macOS (`mac-*.mm`, 17.633 líneas). El núcleo ya provee **8.424 líneas genéricas** (`engine/src/platform.cpp`, `platform-window.cpp`, `platform-surface.cpp`, `platform-player.cpp`, `platform-recorder.cpp`, `desktop.cpp`, `desktop-dc.cpp`, `desktop-stack.cpp`, `desktop-menu.cpp`, `desktop-ans.cpp`, `desktop-image.cpp`) que implementan `MCCreateScreenDC()` (`desktop-dc.cpp:1242-1245`), `MCUIDC`, gestión de stacks, propiedades de ventana y despacho de menús.

Bajo la arquitectura `MCPlatform*`, lo que un backend **debe implementar** se divide en 5 bloques con ubicación exacta:

### 1.1. Subclase de `MCPlatformWindow` — 16 métodos virtuales puros (`engine/src/platform-internal.h:137-155`)
`platform-window.cpp` (775 líneas) gestiona `Retain/Release`, caché de propiedades, `m_dirty_region` y delega al backend solo:
- Ciclo de vida y sincronización: `DoRealize()` (`L137`), `DoSynchronize()` (`L138`)
- Propiedades nativas: `DoSetProperty(...)` (`L140`), `DoGetProperty(...)` (`L141`)
- Visibilidad/foco/dibujo: `DoShow()` (`L143`), `DoShowAsSheet(parent)` (`L144`), `DoHide()` (`L145`), `DoFocus()` (`L146`), `DoRaise()` (`L147`), `DoUpdate()` (`L148`), `DoIconify()` (`L149`), `DoUniconify()` (`L150`)
- Entrada de texto (IME): `DoConfigureTextInput()` (`L151`), `DoResetTextInput()` (`L152`)
- Geometría marco↔contenido: `DoMapContentRectToFrameRect(...)` (`L154`), `DoMapFrameRectToContentRect(...)` (`L155`)
- Más la fábrica: `MCPlatformCreateWindow(MCPlatformWindowRef&)` (`platform.h:754`), `MCPlatformFlushWindowPendingDraws` (`L760`), `MCPlatformShowWindowAsDrawer` (`L764`), `MCPlatformConfigureBackdrop` (`L915`) y `MCPlatformSwitchFocusToView` (`L1257`).

### 1.2. Subclase de `MCPlatformSurface` — 8 métodos virtuales puros (`engine/src/platform-internal.h:30-41`, envueltos en `platform-surface.cpp:39-81`)
- `LockGraphics(area, r_context, r_raster)` (`L30`) / `UnlockGraphics(area, context, raster)` (`L31`)
- `LockPixels(area, r_raster, r_locked_area)` (`L33`) / `UnlockPixels(area, raster)` (`L34`)
- `LockSystemContext(r_context)` (`L36`) / `UnlockSystemContext()` (`L37`)
- `Composite(dst_rect, src_image, src_rect, opacity, blend)` (`L39`)
- `GetBackingScaleFactor()` (`L41`)

### 1.3. Funciones C `MCPlatform*` por subsistema (`engine/src/platform.h`)
- **Bucle de eventos, entrada y sistema (`L499-569`):** `MCPlatformGet/SetSystemProperty` (`L499-500`), `MCPlatformSetWaitForEventCallbacks` (`L514`), `MCPlatformBreakWait` (`L517`), `MCPlatformWaitForEvent` (`L522`), `MCPlatformDisable/Enable/GetAbortKey*` (`L525-531`), `MCPlatformGetMouseButtonState` (`L534`), `MCPlatformGetKeyState` (`L537`), `MCPlatformGetModifiersState` (`L540`), `MCPlatformGetMouseClick` (`L544`), `MCPlatformGet/SetMousePosition` (`L547-549`), `MCPlatformGrab/UngrabPointer` (`L552-555`), `MCPlatformGetWindowAtPoint` (`L558`), `MCPlatformGetWindowWithId` (`L560`), `MCPlatformGetEventTime` (`L563`), `MCPlatformFlushEvents` (`L566`), `MCPlatformBeep` (`L569`).
- **Pantallas y capturas (`L573-581`):** `MCPlatformGetScreenCount` (`L573`), `PixelScale` (`L574`), `Viewport` (`L575`), `Workarea` (`L576`), y 4 funciones `MCPlatformScreenSnapshot*` (`L578-581`).
- **Fuentes, color y máscaras (`L587-607`):** `MCPlatformLoad/UnloadFont` (`L587-588`), `MCPlatformCreate/Retain/Release/ApplyColorTransform` (`L594-598`), `MCPlatformWindowMaskCreate*/Retain/Release` (`L604-607`).
- **Menús (`L651-683`):** 15 funciones (`Create/Retain/ReleaseMenu`, `SetMenuTitle`, `Count/Add/Remove*MenuItem*`, `GetMenuParent`, `Get/SetMenuItemProperty`, `PopUpMenu`, `SetIconMenu`, `Show/Hide/Set/GetMenubar`).
- **Cursores y DnD (`L701-727`):** `CreateStandard/CustomCursor`, `Retain/ReleaseCursor`, `SetCursor`, `HideCursorUntilMouseMoves` (`L701-707`); `MCPlatformDoDragDrop` (`L727`).
- **Diálogos nativos (`L949-978`):** impresión (`L949-951`), archivo/carpeta (`BeginFolderOrFileDialog`, `EndFolderDialog`, `EndFileDialog`, `L971-975`), color (`Begin/EndColorDialog`, `L977-978`).
- **Tema de controles (`L1339-1343`):** `MCPlatformGetControlThemeProp{Bool,Integer,Color,Font,String}`.
- **Subsistemas opcionales/stubables inicialmente:** `MCPlatformPlayer*` (`L1074-1110` + `MCPlatformPlayer` en `platform-internal.h:233-268`), `MCPlatformScriptEnvironment*` (`L1120-1125`), `MCPlatformSound*` (`L1138-1151`), `MCPlatformSoundRecorder*` (`L1214-1253` + `platform-internal.h:273-312`).

### 1.4. Callbacks que el backend debe emitir al motor (`engine/src/platform-internal.h:320-380`, implementados en `platform.cpp` → `desktop.cpp`)
- Aplicación/pantalla: `SendApplication{Startup,Shutdown,ShutdownRequest,Run,Suspend,Resume}` (`L320-325`), `SendScreenParametersChanged`, `SendSystemAppearanceChanged` (`L327-328`).
- Ventana: `SendWindow{CloseRequest,Close,Cancel,Reshape,Constrain,Redraw,Iconify,Uniconify,Focus,Unfocus}` (`L330-339`).
- Ratón y DnD: `SendModifiersChanged` (`L341`), `SendMouse{Down,Up,Drag,Release,Enter,Leave,Move,Scroll}` (`L343-350`), `SendDrag{Enter,Leave,Move,Drop}` (`L352-355`).
- Teclado e IME: `Send{RawKeyDown,KeyDown,KeyUp}` (`L357-360`), `SendTextInput{QueryTextRanges,QueryTextIndex,QueryTextRect,QueryText,InsertText,Action}` (`L362-367`).
- Menús, vistas, multimedia: `SendMenu{Update,Select}` (`L369-370`), `SendViewFocusSwitched` (`L372`), `SendPlayer*` (`L374-378`), `SendSoundFinished` (`L380`).

### 1.5. Interfaces auxiliares fuera de `platform.h`
- **`MCRawClipboard`** (`engine/src/raw-clipboard.h:198`): 3 fábricas (`CreateSystem{Clipboard,Dragboard,SelectionClipboard}`) y métodos virtuales de representación.
- **`MCSystemInterface`** (`engine/src/system.h`): ya existe una base POSIX headless en `engine/src/haiku-server-system.cpp` (429 líneas).
- **Texto en `libGraphics`:** `MCGPlatformInitialize/Finalize`, `MCGContextDrawPlatformText`, `__MCGContextMeasurePlatformText`, `MCGContextMeasurePlatformTextImageBounds` (`libgraphics/include/graphics.h:1067-1070`).

---

## 2. Qué backend conviene imitar y por qué (con evidencia)

**Conclusión de estudio:** conviene tomar como modelo el **backend de macOS (`MCPlatform*`)** —no `lnx*` ni `w32*`— por cuatro evidencias medidas en el árbol:

1. **Reutiliza 8.424 líneas ya escritas y prácticamente libres de código específico de macOS:** en todo `desktop*.cpp/h` y `platform*.cpp/h` solo existen **3 directivas `#ifdef _MAC*`** (`platform-player.cpp:186` y `platform-window.cpp:653,655`). En cambio, imitar `lnx*` (18.256 líneas) o `w32*` (23.170 líneas) obliga a duplicar `MCScreenDC` (115 métodos virtuales en `uidc.h`) y las variantes `stack`/`ans`/`image` por plataforma.
2. **Desacopla el dibujado del sistema de ventanas mediante Skia + raster por región sucia:** en `engine/src/mac-surface.mm:92-156`, `LockGraphics()` llama a `LockPixels()` para obtener un `MCGRaster` del tamaño del rectángulo sucio (`MCGRegionGetBounds(m_update_rgn)`) y crea un contexto Skia con `MCGContextCreateWithRaster(t_raster, t_gcontext)` (`L99`). El motor **ya pinta todo con Skia en un búfer de píxeles** (la misma `libskia.a` ya compilada en Haiku); el backend solo entrega un raster y lo vuelca en la ventana nativa.
3. **Cumple la restricción IDE + player sin duplicar código:** tanto `engine/kernel-development.gyp:33` (IDE) como `engine/kernel-standalone.gyp:27` (player/standalone) incluyen exactamente el mismo `engine/engine-sources.gypi`. Actualmente `engine-sources.gypi:1197-1220` excluye `desktop-*.cpp` y `platform-*.cpp` para `OS == "linux" or OS == "haiku"`; habilitarlos en Haiku (solo en builds GUI) sirve automáticamente a ambos modos.
4. **Aísla subsistemas no esenciales:** en `mac-*.mm`, el núcleo de ventana/superficie/eventos/cursores (`mac-core.mm`, `mac-window.mm`, `mac-surface.mm`, `mac-cursor.mm`) está separado por archivo de multimedia (`mac-av-player.mm`, `mac-qt-*.mm`), impresión (`mac-printer.mm`) y scripting (`mac-scripting.mm`), lo que permite stubear lo opcional sin tocar el núcleo.

*Nota sobre `gui/material/YabWindow.cpp` (361 líneas):* `yab` construye widgets nativos de Haiku (`BButton`, `BCheckBox`, `BTextControl`, etc.) y reenvía mensajes `BMessage` a un bucle de script. Sirve como referencia directa de `BWindow`/`BView`/`BMessage`/`BLooper` y `BFilePanel` en Haiku, pero el modelo de tarjetas/controles de OpenXTalk-Beyond renderiza controles propios vía Skia sobre `MCPlatformSurface`, no mediante árboles de `BButton` nativos (salvo menús/diálogos).

---

## 3. Supuestos que no se pueden verificar solo leyendo el árbol

- **Supuesto 1 (rendimiento de volcado en Haiku):** cuánto tarda `app_server` de Haiku en volcar un `BBitmap` de ventana completa o región sucia vía `BView::DrawBitmap` (latencia en ms/fotograma y FPS reales en la VM). Requiere medición en P4.
- **Supuesto 2 (sincronización de hilos `BLooper` ↔ motor):** `BWindow` corre en su propio hilo `BLooper` en Haiku, mientras el motor de OpenXTalk-Beyond es monohilo y bloquea en `MCPlatformWaitForEvent(duration, blocking)` (`platform.h:522`). No está verificado aún el mecanismo exacto (p. ej. cola de eventos + `BMessage`/pipe/semáforo y cuándo es seguro llamar `BWindow::LockLooper()` sin interbloqueo durante `DoUpdate`/`HandleRedraw`).
- **Supuesto 3 (IME, acentos y teclas muertas en Haiku):** no se ha verificado en Haiku real cómo se mapean `B_KEY_DOWN`/`B_UNMAPPED_KEY_DOWN` y `B_INPUT_METHOD_EVENT` de Haiku a `MCPlatformKeyCode` y a los 6 callbacks `MCPlatformCallbackSendTextInput*` (`platform-internal.h:362-367`).
- **Supuesto 4 (renderizado de texto en `libGraphics` sobre Haiku):** en el port `server`, `MCGContextDrawPlatformText` y `__MCGContextMeasurePlatformText` están stubeados en `haiku-server-system.cpp`. Para GUI hará falta texto real (FreeType/Skia o `BFont`); no está verificado todavía qué fuentes del sistema Haiku y qué backend de `libGraphics` (`graphics-text-*.cpp`) compilan y miden glifos sin Fontconfig/Pango.
- **Supuesto 5 (compatibilidad de `desktop-*.cpp` con compilación GCC 15 en Haiku):** aunque solo tienen 3 `#ifdef _MAC*`, no se ha intentado compilar `desktop-*.cpp` ni `platform-*.cpp` en Haiku (prohibido en P0).

---

## 4. Preguntas del brief (`01-BRIEF-COMUN.md`) que siguen sin respuesta tras P0

| Pregunta del brief | Estado tras P0 | Qué falta resolver |
|---|---|---|
| **1. Interfaz abstracta (archivos y funciones)** | **Respondida en P0** (sección 1) | Confirmar en P1 qué funciones de `platform.h` son obligatorias para enlazar `kernel-development` vs. stubables. |
| **2. Qué backend imitar y por qué** | **Respondida en P0 con evidencia** (macOS / `MCPlatform*`, sección 2) | Contraste ciego con las otras propuestas en P1/P2. |
| **3. Cómo dibujar en `BView` y coste por fotograma** | **Parcial:** confirmado que el motor entrega un `MCGRaster` por región sucia vía Skia (`mac-surface.mm:92-156`) | **Sin dato:** coste real en ms/fotograma en Haiku (bitmap completo vs. región sucia, `BBitmap` compartido). Se mide en P4. |
| **4. Eventos, foco, IME y regla de hilo de `BWindow`** | **Sin respuesta** (solo identificados los callbacks `MCPlatformCallbackSend*` y `MCPlatformWaitForEvent`) | Diseño concreto de puente `BLooper` → hilo del motor sin deadlock, mapa de teclas Haiku e IME/teclas muertas (P1 + prueba en P4). |
| **5. Corte vertical mínimo (ventana + botón + clic)** | **Sin respuesta** (prohibido proponer en P0) | Definir lista mínima de archivos/pasos en P1. |
| **6. Qué queda fuera sin romper la sensación de IDE** | **Sin respuesta** (prohibido proponer en P0) | Acotar exclusiones de primera entrega en P1 (audio, player, DnD, impresión, etc.). |
| **7. Tres riesgos fatales y pruebas baratas previas** | **Sin respuesta** (solo supuestos listados en sección 3) | Formalizar los 3 riesgos y experimentos de verificación en P1/P4. |
