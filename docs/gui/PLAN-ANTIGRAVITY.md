> [!NOTE]
> **SUPERADO (2026-12-03):** reemplazado por `docs/gui/PLAN-GUI-V2-ANTIGRAVITY.md`. Se conserva por historial.

# PLAN PROPUESTO — Interfaz gráfica nativa de OpenXTalk-Beyond en Haiku OS x86_64 (Antigravity, P1 a ciegas)

> **Estado:** Propuesta sellada (ronda P1 a ciegas, 2026-12-02). Extiende `03-PLANTILLA-PROPUESTA.md`. Alcance estricto: **solo edición Haiku (`haiku-only`)**, sin GTK, sin X11, sin código de otras plataformas compilado, y compartiendo el 100 % de la capa gráfica entre modo **IDE** (`kernel-development`) y modo **player** (`kernel-standalone`). Licencia de todo código nuevo: **GPLv3**.

---

## 1. Resumen en 5 líneas

Proponemos construir el backend GUI nativo de Haiku (`engine/src/hk-*.cpp`) **sobre la capa moderna `MCPlatformWindow` / `MCPlatformSurface`** (reutilizando las **8.424 líneas genéricas** de `platform*.cpp` y `desktop-*.cpp`), en lugar de duplicar el monolito legado `MCScreenDC : MCUIDC` (115 métodos virtuales) de Windows/Linux o de mapear controles a widgets `BButton` estilo `yab`. **macOS (`mac-*.mm`) es el donante estructural principal** porque es el único backend que ya implementa `MCPlatform*`, mientras de **Windows (`w32*`)** y **Linux (`lnx*`)** se reutilizan únicamente patrones puntuales (teclado/IME y `MCRawClipboard` en C++ puro). El renderizado usa **Skia (`libskia.a`, ya compilada en Haiku)** pintando sobre `BBitmap` (`B_RGBA32`) con volcado por **región sucia** (`0,312 ms` / `3.169 FPS` medidos en P4; `12,57 ms` / `72,5 FPS` completo). La arquitectura sirve sin duplicación tanto al **IDE** como al **player** porque `kernel-development.gyp:33` y `kernel-standalone.gyp:27` comparten `engine-sources.gypi`.

---

## 2. Punto de partida verificado y evaluación de los tres donantes (`mac`, `w32`, `lnx`)

### 2.1. Base verificada en el árbol (`/boot/home/oxt-beyond`, rama `haiku-server-port`, commit `2c3c77d1`)
- **Capa genérica reutilizable (`8.424` líneas):** `engine/src/platform.h` (1.347), `platform-internal.h` (384), `platform.cpp` (462), `platform-window.cpp` (775), `platform-surface.cpp` (83), `platform-player.cpp` (222), `platform-recorder.cpp` (263), `desktop.cpp` (1.527), `desktop-dc.cpp` (1.247; `MCCreateScreenDC()` en `L1242-1245`), `desktop-dc.h` (161), `desktop-stack.cpp` (501), `desktop-menu.cpp` (1.032), `desktop-ans.cpp` (332), `desktop-image.cpp` (88). Solo contiene **3 `#ifdef _MAC*`** (`platform-player.cpp:186`, `platform-window.cpp:653,655`).
- **Contrato mínimo del backend:** 16 virtuales puros `Do*` en `MCPlatformWindow` (`platform-internal.h:137-155`), 8 virtuales puros en `MCPlatformSurface` (`platform-internal.h:30-41`), funciones C `MCPlatform*` (`platform.h:499-1343`), callbacks `MCPlatformCallbackSend*` (`platform-internal.h:320-380`), `MCRawClipboard` (`raw-clipboard.h:198`) y texto de plataforma en `libGraphics` (`libgraphics/include/graphics.h:1067-1070`).
- **Base Haiku ya funcional y verificada:** `server-community` (`out/Debug/server-community`, 224 MB, `put 6*7` → `42`, `EXIT=0`), `libskia.a` (264,8 MB), `libGraphics.a` (6,57 MB), `libFoundation.a`, `libScript.a` y `engine/src/haiku-server-system.cpp` (429 líneas POSIX).
- **Enganche del build (`haiku-only`):** `engine/engine-sources.gypi:1197-1220` excluye hoy `desktop-*.cpp` y `platform-*.cpp` para `OS == "linux" or OS == "haiku"`; se separará `OS == "haiku"` para incluirlos solo cuando `server_mode == 0`, manteniendo excluidos `lnx*`, `w32*`, `mac-*`, `mbl*`, `em-*` (cumpliendo el cerco de alcance).

### 2.2. Evaluación comparativa de los tres backends existentes como donantes

| Área | macOS (`mac-*.mm`, 17.633 lín.) | Windows (`w32*.cpp`, 23.170 lín.) | Linux (`lnx*.cpp`, 18.256 lín.) | Qué reutilizamos para Haiku |
|---|---|---|---|---|
| **Creación de ventana** | `mac-window.mm:1932` (`MCMacPlatformWindow::DoRealize`) sobre `MCPlatformWindow` | `w32stack.cpp:382,524` (`CreateWindowExW`) acoplado a `MCStack` y `MCScreenDC` | `lnxstack.cpp:139` (`gdk_window_new`) acoplado a GDK/X11 | **macOS:** heredar `MCPlatformWindow`, separar `DoRealize`/`DoSynchronize` sobre `BWindow`+`BView` (referencia Haiku: `YabWindow.cpp:39-75`). |
| **Bucle de eventos** | `mac-core.mm:894` (`MCPlatformWaitForEvent`) + `MCPlatformCallbackSend*` (`platform-internal.h:320-380`) | `w32dce.cpp:500` (`MCScreenDC::wait`) con `PeekMessageW` | `lnxdce.cpp:409` (`MCScreenDC::wait`) sobre bucle GDK | **macOS:** contrato limpio `MCPlatformWaitForEvent(duration, blocking)` + `MCPlatformBreakWait`, alimentado por cola thread-safe desde `BWindow::MessageReceived`. |
| **Menús y diálogos** | `mac-menu.mm:2005` (`MCPlatformPopUpMenu`); `mac-dialog.mm:581` (`MCPlatformBeginFolderOrFileDialog`) | `w32icon.cpp:506` (`TrackPopupMenu`); `w32ans.cpp:661,674` (`GetOpenFileNameW`) | `lnxans.cpp:308-379` (`gtk_file_chooser_dialog_new_ptr`) vía `dlopen` | **macOS:** contrato asíncrono `Begin*/End*` de `platform.h:971-978` mapeado a `BFilePanel` y `BMenuBar`/`BPopUpMenu` (ref. `YabWindow.cpp:92-100`). |
| **Dibujo** | `mac-surface.mm:92,138` (`LockGraphics` → `LockPixels` → `MCGContextCreateWithRaster`) | `w32stack.cpp:937,974,1100` (`LockGraphics`/`LockPixels` sobre DIBSection) | `lnxstack.cpp:905,942` (`LockGraphics`/`LockPixels` sobre XImage/Cairo) | **macOS + patrón Windows:** misma tubería `LockPixels` → `MCGContextCreateWithRaster` sobre `BBitmap` persistente (`B_RGBA32`) por ventana, estilo DIBSection de `w32stack.cpp:974` pero en `MCPlatformSurface`. |
| **Portapapeles** | `mac-clipboard.mm:55` (`MCRawClipboard::CreateSystemClipboard` en Obj-C) | `w32-clipboard.cpp:87` (C++ puro, formatos MIME/UTF-8) | `lnx-clipboard.cpp:71` (C++, pero requiere `gdk_window_new` en `L670`) | **Windows (estructura C++) + `em-clipboard.cpp:71`:** `MCHaikuRawClipboard` en C++ puro sobre `be_clipboard` (`BClipboard::Lock/Data/Commit`). |
| **Entrada de texto / IME** | `mac-window.mm:995,1075,2438` (`DoConfigureTextInput`, `SendTextInputInsertText`) | `w32dcw32.cpp:818,820,1083-1091` (`WM_CHAR`, `WM_IME_COMPOSITION`) | `lnxdclnx.cpp:514,554` (`GDK_KEY_PRESS`, `gdk_keyval_to_unicode`) | **macOS (callbacks) + Windows/Linux (mapeo):** emitir `SendRawKeyDown`/`SendKeyDown` desde `BView::KeyDown` (UTF-8 nativo de Haiku) y `SendTextInputInsertText` desde `B_INPUT_METHOD_EVENT`. |

**Veredicto de donante:** **macOS (`mac-*.mm`) es inequívocamente el mejor donante arquitectónico** aunque esté escrito en Objective-C++. Windows (`w32*`, 23.170 líneas) y Linux (`lnx*`, 18.256 líneas) obligan a reimplementar toda la interfaz legada `MCUIDC` (115 virtuales en `uidc.h`) y duplicar la lógica de `stack`/`menu`/`ans`; macOS ya la extrajo a las 8.424 líneas genéricas de `desktop-*.cpp` + `platform*.cpp`. De Windows se rescata el patrón de búfer persistente C++ (`w32stack.cpp:974`) y la estructura C++ de `w32-clipboard.cpp`, nunca `MCScreenDC`.

---

## 3. Arquitectura propuesta (IDE y player con el mismo código)

```text
+-------------------------------------------------------------------------+
|  OpenXTalk-Beyond Engine (hilo principal del motor — monohilo)          |
|  kernel-development (IDE)  === MISMO ===  kernel-standalone (Player)    |
|  desktop.cpp · desktop-dc.cpp · desktop-stack.cpp · desktop-menu.cpp    |
|  platform.cpp · platform-window.cpp · platform-surface.cpp              |
+-------------------------------+-----------------------------------------+
                                | Llamadas MCPlatform* / Do* / LockPixels
                                | Callbacks MCPlatformCallbackSend*
+-------------------------------v-----------------------------------------+
|  Backend Haiku (engine/src/hk-*.cpp — GPLv3, preset haiku-only)         |
|  - MCHaikuEventQueue (mutex + sem_id / pipe para despertar WaitForEvent)|
|  - MCHaikuPlatformWindow : MCPlatformWindow (envuelve BWindow + BView)  |
|  - MCHaikuPlatformSurface : MCPlatformSurface (BBitmap B_RGBA32 + Skia) |
|  - MCHaikuRawClipboard : MCRawClipboard (be_clipboard)                  |
|  - hk-menu.cpp (BMenuBar/BPopUpMenu) · hk-dialog.cpp (BFilePanel)       |
+-------------------------------+-----------------------------------------+
                                | BMessage / LockLooper() solo para blit
+-------------------------------v-----------------------------------------+
|  Haiku Interface Kit (libbe.so) + app_server                            |
|  BApplication (hilo propio) · BWindow (1 BLooper/ventana) · BView       |
+-------------------------------------------------------------------------+
```

- **Quién manda:** el hilo principal del motor controla el ciclo de vida en `MCPlatformWaitForEvent(duration, blocking)` (`platform.h:522`). `BApplication::Run()` corre en un hilo dedicado de Interface Kit lanzado en `hk-core.cpp`.
- **Quién recibe eventos:** cada `BWindow` recibe eventos en su propio `BLooper` (`MouseDown/Up/Moved`, `KeyDown/Up`, `QuitRequested`, `FrameResized`, `WindowActivated`, `B_INPUT_METHOD_EVENT`, `B_REFS_RECEIVED` de `BFilePanel`), los empaqueta en un struct POD ligero en `MCHaikuEventQueue` y libera el semáforo que despierta `MCPlatformWaitForEvent()`. El `BLooper` **nunca** ejecuta código del motor ni bloquea esperando al motor → **imposible el deadlock circular**.
- **Quién dibuja:** el motor dispara `HandleRedraw` → `MCPlatformSurface::LockGraphics` → `LockPixels` escribe en el `BBitmap` (`B_RGBA32`) con Skia (`MCGContextCreateWithRaster`); en `UnlockPixels`, el hilo del motor adquiere `BWindow::LockLooper()` (medido en `0,001 ms` en P4), ejecuta `fView->DrawBitmap(fBitmap, dirtyRect, dirtyRect)` + `Flush()` y suelta `UnlockLooper()`.
- **IDE + Player sin duplicación:** ambos targets (`engine/kernel-development.gyp:33` y `engine/kernel-standalone.gyp:27`) compilan exactamente los mismos archivos `hk-*.cpp` + `desktop-*.cpp` + `platform*.cpp` vía `engine/engine-sources.gypi`. La única diferencia entre IDE y player es el flag existente `development` vs `standalone`, ya resuelto por el motor.

---

## 4. Corte vertical mínimo y orden de archivos a crear

Objetivo del primer corte (G1 → G3: **abrir ventana, dibujar botón, responder a clic y teclado**):

| Paso | Archivo (nuevo o editado) | Qué hace | Cómo se prueba (con manuales) |
|---|---|---|---|
| **1** | `engine/engine-sources.gypi`, `livecode.gyp`, `config/haiku.gypi` | Habilitar `desktop-*.cpp`, `platform*.cpp` y `hk-*.cpp` cuando `OS == "haiku" and server_mode == 0`; enlazar `-lbe -ltranslation`. Mantener excluidos `lnx*`/`w32*`/`mac-*`. | `config.py --platform haiku-x86_64` + `make -n development standalone` (`EXIT=0`, cero referencias a GTK/X11/Win32/Cocoa). |
| **2** | `engine/src/hk-internal.h`, `engine/src/hk-core.cpp` | Hilo `BApplication`, `MCHaikuEventQueue`, `MCPlatformWaitForEvent`, `MCPlatformBreakWait`, `MCPlatformGetScreen*` (`BScreen::Frame`), `MCPlatformGetEventTime`, `MCPlatformBeep`. | Script evalúa `the screenRect` y `the working screenRect` (`dict2.txt:14965`) → devuelve `0,0,1280,720`. |
| **3** | `engine/src/hk-surface.cpp` | `MCHaikuPlatformSurface : MCPlatformSurface` (8 virtuales puros, `BBitmap` `B_RGBA32` + `MCGContextCreateWithRaster` + `DrawBitmap(dirtyRect)`). | Ventana pinta fondo y rectángulo de prueba; medir FPS de repintado (referencia P4: `>60 FPS` completo / `>1000 FPS` sucio). |
| **4** | `engine/src/hk-window.cpp` | `MCHaikuPlatformWindow : MCPlatformWindow` (16 `Do*` virtuales sobre `BWindow`+`BView`), eventos de ratón/teclado/foco/cierre (`QuitRequested` → `false` + `SendWindowCloseRequest`). | **G1:** abrir pila con título y probar `on closeStackRequest` con y sin `pass` (`dict1.txt:8458`); cerrar sin proceso zombi (`ps`). **G3:** clic en botón dispara `mouseUp`; `on rawKeyDown pKey` (`dict2.txt:4601`) recibe teclas, rueda (`65308`/`65309`), acentos y `ñ`. |
| **5** | `engine/src/hk-text.cpp` *(o enlace con `libGraphics` FreeType)* | Implementar `MCGContextDrawPlatformText` y `__MCGContextMeasurePlatformText` (`graphics.h:1067-1070`) con Skia/FreeType sobre `/boot/system/data/fonts/ttfonts/`. | **G2:** pila de prueba con botón etiquetado y campo de texto se ve legible y completa (`lessons.txt:103`). |
| **6** | `engine/src/hk-stubs.cpp`, `hk-cursor.cpp`, `hk-theme.cpp` | `BCursor` básico, colores/fuentes de tema Haiku (`ui_color(B_PANEL_BACKGROUND_COLOR)`), stubs seguros para `Player`, `Sound`, `Recorder`, `ScriptEnvironment`, `Print`, `DnD`. | Enlace completo de `development` y `standalone` con `EXIT=0` y cero símbolos sin resolver. |
| **7** | `engine/src/hk-menu.cpp`, `hk-dialog.cpp`, `hk-clipboard.cpp` | `BMenuBar`/`BPopUpMenu` (`SendMenuSelect`), `BFilePanel` (`Begin/EndFolderOrFileDialog`), `BClipboard` (`MCHaikuRawClipboard`). | **G4:** menú Archivo dispara `on menuPick` (`dict1.txt:29086`); `answer file` (`dict1.txt:2411`) devuelve ruta en `it` y `"Cancel"` en `the result`; copiar/pegar texto UTF-8. |

---

## 5. Dibujo y rendimiento (datos reales de P4)

- **Método elegido:** `BBitmap` (`B_RGBA32`) persistente por ventana (redimensionado solo en `FrameResized`), pintado por Skia vía `MCGContextCreateWithRaster` sobre el sub-rectángulo sucio `m_update_rgn`, y volcado a `BView` con `DrawBitmap(fBitmap, dirtyRect, dirtyRect)` + `Flush()` (sin `Sync()` bloqueante por cada sub-rectángulo).
- **Coste medido en P4 (`P4-BLIT.md`, VM Haiku `1280x720`, 120 repeticiones):**
  - Volcado completo `1280×720` (`DrawBitmap + Sync`): **12,571 ms** mediana (**72,5 FPS**; **64,7 FPS** con relleno de ruido CPU).
  - Región sucia `200×100` (`DrawBitmap + Sync`): **0,312 ms** mediana (**3.169,9 FPS**, **~40× más rápido**; `0,086 ms` / **11.640 FPS** con `DrawBitmapAsync + Flush` en lote).
  - Sobrecoste `LockLooper + UnlockLooper` desde el hilo del motor: **0,001 ms** mediana (`1 µs`).
- **Cómo se medirá en G2:** contador de frames en `MCHaikuPlatformSurface::UnlockPixels` sobre una pila real con animaciones/scroll y comparativa contra la línea base de P4 (`>= 30 FPS` en arrastre continuo, `>= 60 FPS` en edición normal).

---

## 6. Eventos, foco e IME

- **Regla de hilo de `BWindow`:** ningún callback del motor se invoca desde el `BLooper`. `BView::{MouseDown,MouseUp,MouseMoved,KeyDown,KeyUp}`, `BWindow::{WindowActivated,FrameResized,QuitRequested}` solo copian el evento a `MCHaikuEventQueue` (protegida por `std::mutex`, lock de <1 µs) y hacen `release_sem(fEventSem)`. `MCPlatformWaitForEvent()` consume la cola en el hilo del motor y llama a `MCPlatformCallbackSend*`.
- **Acentos, `ñ` y teclas muertas:** Haiku entrega en `BView::KeyDown(const char *bytes, int32 numBytes)` el carácter ya compuesto en **UTF-8** (incluyendo tildes y `ñ` tras teclas muertas del `input_server`). Se decodifica el codepoint Unicode UTF-8 para `mapped_codepoint`, se mapea `key`/`raw_char` a `MCPlatformKeyCode` (X11/LiveCode keysyms, más `65308`/`65309` para `B_MOUSE_WHEEL_CHANGED`, `dict2.txt:4601`). Para IME asiático/composición extendida, `B_INPUT_METHOD_EVENT` (`B_INPUT_METHOD_CHANGED`/`STOPPED`) se traduce a `MCPlatformCallbackSendTextInputInsertText` (`platform-internal.h:366`). *(Supuesto pendiente de prueba en P4b: comportamiento exacto de teclas muertas españolas bajo `KeyDown` en la VM).*

---

## 7. Qué queda fuera de la primera entrega (G1–G5)

- **Audio y vídeo nativos** (`MCPlatformSound*`, `MCPlatformPlayer*`, `MCPlatformSoundRecorder*`): stubeados limpiamente; no bloquean edición de scripts ni UI del IDE.
- **Impresión nativa** (`MCPlatformBeginPrintSettingsDialog`, `BPrintJob`): stubeada en G1–G5.
- **Drag-and-drop inter-aplicación** (`MCPlatformDoDragDrop`): diferido tras G5 (el IDE funciona con menús, atajos y `BFilePanel`).
- **Scripting de SO ajeno** (`MCPlatformScriptEnvironment*` = AppleScript) y **QuickTime/AVFoundation**: no existen en Haiku; permanecen stubeados permanentemente.
- **Cualquier target distinto de Haiku** (macOS, Windows, Linux, Android, iOS): fuera de alcance por el cerco `haiku-only`.

---

## 8. Riesgos principales y experimentos baratos para validarlos

| # | Riesgo | Impacto | Experimento barato previo (<0,5 días) |
|---|---|---|---|
| **1** | **Renderizado de texto en `libGraphics` sin Fontconfig/Pango** (glifo vacío o métricas erróneas que rompen botones y editor de scripts). | Alto (bloquea G2 y el editor). | Compilar en Haiku un test mínimo que cargue `DejaVuSans.ttf` / `NotoSans` desde `/boot/system/data/fonts/ttfonts/` con `libskia.a` + `libfreetype` y mida/pinte `"Árbol niño 42"` en un `BBitmap`. |
| **2** | **Contención/interbloqueo `BWindow::LockLooper` bajo redimensionado continuo + ráfaga de eventos** (P4 midió `LockLooper` sin contención). | Alto (cuelgue en G5). | Extender `/tmp/p4_blit_bench.cpp` con un bucle de redimensionado + eventos sintéticos durante 60 s verificando cero deadlocks y `LockLooperWithTimeout(50000)`. |
| **3** | **Teclas muertas (´, ¨, ñ) y foco de `BFilePanel` modal** (que `BFilePanel` bloquee el bucle del motor o pierda teclas compuestas). | Medio (bloquea G3/G4). | Mini-programa Haiku de 80 líneas que registre `bytes/numBytes` de `BView::KeyDown` para `á, é, ñ, ü` y abra `BFilePanel` no bloqueante en hilo `BApplication` devolviendo ruta por `B_REFS_RECEIVED`. |

---

## 9. Esfuerzo estimado (en días de trabajo de agente, con margen realista)

| Hito | Alcance | Días estimados |
|---|---|---:|
| **H0 — Pruebas de los 3 riesgos** | Texto FreeType/Skia, `LockLooper` con contención, `KeyDown` UTF-8 + `BFilePanel` | 1,5 días |
| **G1 — Ventana nativa + motor** | `engine-sources.gypi` (`haiku-only`), `hk-core.cpp`, `hk-window.cpp`, `hk-stubs.cpp`, cierre limpio (`closeStackRequest`) | 3,0 días |
| **G2 — Dibujo completo + texto** | `hk-surface.cpp` (`BBitmap` + regiones sucias), `hk-text.cpp` (FreeType/Skia), `hk-theme.cpp`, medición FPS | 3,5 días |
| **G3 — Ratón, teclado, acentos/ñ** | Mapa completo de teclas Haiku → `MCPlatformKeyCode`, rueda (`65308`/`65309`), foco, IME básico | 2,5 días |
| **G4 — Chrome mínimo del IDE** | `hk-menu.cpp` (`BMenuBar`/`BPopUpMenu`), `hk-dialog.cpp` (`BFilePanel` abrir/guardar), `hk-clipboard.cpp` (`BClipboard`), `hk-cursor.cpp` | 3,0 días |
| **G5 — Estabilidad sostenida (10 min)** | Depuración de fugas/bloqueos, verificación `development` + `standalone` (player) en la VM | 2,5 días |
| **Total estimado (G1–G5 + player compartido)** | | **16,0 días** |

---

## 10. Fuentes citadas

- **Árbol real `/boot/home/oxt-beyond` (commit `2c3c77d1`):** `engine/src/platform.h`, `engine/src/platform-internal.h`, `engine/src/platform.cpp`, `engine/src/platform-window.cpp`, `engine/src/platform-surface.cpp`, `engine/src/desktop-dc.cpp`, `engine/src/desktop.cpp`, `engine/src/mac-window.mm`, `engine/src/mac-surface.mm`, `engine/src/mac-core.mm`, `engine/src/mac-menu.mm`, `engine/src/mac-dialog.mm`, `engine/src/mac-clipboard.mm`, `engine/src/w32stack.cpp`, `engine/src/w32dce.cpp`, `engine/src/w32dcw32.cpp`, `engine/src/w32ans.cpp`, `engine/src/w32-clipboard.cpp`, `engine/src/lnxstack.cpp`, `engine/src/lnxdce.cpp`, `engine/src/lnxdclnx.cpp`, `engine/src/lnxans.cpp`, `engine/src/lnx-clipboard.cpp`, `engine/src/uidc.h`, `engine/src/raw-clipboard.h`, `engine/src/haiku-server-system.cpp`, `engine/engine-sources.gypi`, `engine/kernel-development.gyp`, `engine/kernel-standalone.gyp`, `libgraphics/include/graphics.h`.
- **Mediciones propias:** `gui/P0-ANTIGRAVITY.md` (16+8 virtuales, 8.424 líneas genéricas), `gui/P4-BLIT.md` (12,571 ms completo / 0,312 ms sucio / 0,001 ms `LockLooper`).
- **Referencia Haiku y manuales:** `gui/material/YabWindow.cpp:39-100`, `gui/material/docs/dict1.txt` (`L2411`, `L8458`, `L29086`), `gui/material/docs/dict2.txt` (`L4601`, `L14965`), `gui/material/docs/lessons.txt` (`L103`), `gui/01-BRIEF-COMUN.md`, `gui/03-PLANTILLA-PROPUESTA.md`, `gui/06-PRIORIDAD-GUI.md`.
