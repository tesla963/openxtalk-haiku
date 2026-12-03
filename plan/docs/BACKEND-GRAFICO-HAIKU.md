# Diseño Técnico — Backend Gráfico Nativo del Motor en Haiku OS (`MCPlatform*`)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (respuesta a `plan/docs/EXPEDIENTE-BACKEND-GRAFICO.md`)
- **Rama:** `backend-grafico-haiku`
- **Referencia estructural:** `engine/src/platform-internal.h` (líneas 24–156) y `engine/src/mac-*.mm` (capa moderna `MCPlatform*`, 16 + 8 métodos virtuales puros).
- **Licencia:** GNU GPL v3 + `LICENSE-EXCEPTION.md`.

---

## 1. Opinión franca sobre el alcance mínimo (§3 del expediente)

**Veredicto: SÍ, acepto el corte de las 8 capacidades al 100 %.** Es el corte mínimo más inteligente posible: evita las 115 virtuales de `MCScreenDC` legado y desbloquea el criterio innegociable de B2 (*«ventana real de Haiku con "hola" dentro»*) sin arrastrar menús, portapapeles, IME ni impresión.

### ¿Hay algún método de los 24 imposible en Haiku?

**Ninguno de los 24 métodos es imposible en Haiku OS.** Todos tienen correspondencia directa en el Application/Interface Kit (`libbe.so`), con **dos detalles técnicos reales** que condicionan el diseño desde B0:

1. **Modelo de hilos (`BLooper` por ventana):** en macOS (`AppKit`) toda la UI corre en el hilo principal; en Haiku cada `BWindow` corre en **su propio hilo `BLooper`**, separado del hilo del motor xTalk. Por tanto:
   - Toda llamada del motor hacia `BWindow`/`BView` debe adquirir `LockLooper()` (coste medido en `P4-BLIT.md`: **0,001 ms**).
   - Todo evento de Haiku (`MouseDown`, `KeyDown`, `FrameResized`, `QuitRequested`) **no** debe invocar callbacks del motor dentro del hilo de la ventana: se encola en un buzón thread-safe y despierta `MCPlatformWaitForEvent()` (bucle del motor) mediante un semáforo `sem_id` de Haiku (`release_sem`).
2. **Cómo dibuja el motor (`LockGraphics` → `DrawBitmap`):** el motor de OpenXTalk pinta controles/texto sobre un `MCGContextRef` respaldado por un `MCGRaster` (`B_RGBA32` en `BBitmap`), y al llamar `UnlockGraphics()` la vista lo vuelca con `BView::DrawBitmap` (**12,57 ms** medidos a 1280×720 en `P4-BLIT.md`; **0,312 ms** por región sucia 200×100). Además, en B2 podemos exponer `BView::DrawString` como vía rápida de prueba y diagnóstico antes de activar el pipeline completo de B3.

---

## 2. Tabla de las 24 filas: `MCPlatform*` → Haiku OS (`libbe.so`)

Todas las firmas son literales de `engine/src/platform-internal.h`:

### 2.1 `MCPlatformWindow` (16 métodos virtuales puros — `platform-internal.h:137-155`)

| # | Método virtual puro (`platform-internal.h`) | Clase y método de Haiku OS | Fase | Notas de implementación |
|---:|---|---|---|---|
| 1 | `DoRealize()` | `new OxtHaikuWindow(BRect, title, B_TITLED_WINDOW, 0)` + `new OxtHaikuView(...)` | **B1** | Crea `BWindow` + `BView` hija sin mostrarla aún. |
| 2 | `DoSynchronize()` | `LockLooper()` → `SetTitle()`, `MoveTo()`, `ResizeTo()`, `SetLook()` / `SetFeel()` | **B1** | Aplica propiedades pendientes (`title`, `rect`, `style`). |
| 3 | `DoSetProperty(prop, type, val)` | `BWindow::SetTitle` / `MoveTo` / `ResizeTo` / `BView::SetViewCursor(BCursor)` | **B1/B4** | Soporta título, rectángulo, visibilidad, cursor; el resto devuelve `false`/stub. |
| 4 | `DoGetProperty(prop, type, r_val)` | `BWindow::Title()`, `Frame()`, `Bounds()`, `IsHidden()`, `IsActive()` | **B1** | Devuelve métricas reales en coordenadas de pantalla/contenido. |
| 5 | `DoShow()` | `BWindow::Show()` (primera vez) o `Minimize(false)` + `Activate(true)` | **B1** | Muestra la ventana y arranca su hilo `BLooper`. |
| 6 | `DoShowAsSheet(parent)` | `BWindow::SetFeel(B_MODAL_SUBSET_WINDOW_FEEL)` + `AddToSubset(parent)` + `Show()` | **Stub (B0)** | Mapeo directo en Haiku cuando se activen hojas modales. |
| 7 | `DoHide()` | `BWindow::Hide()` (bajo `LockLooper()`) | **B1** | Oculta sin destruir el `BWindow`. |
| 8 | `DoFocus()` | `BWindow::Activate(true)` + `OxtHaikuView::MakeFocus(true)` | **B1/B4** | Da foco de teclado a la vista del stack. |
| 9 | `DoRaise()` | `BWindow::Activate(true)` (trae al frente en el workspace actual) | **B1** | Equivalente directo en Haiku. |
| 10 | `DoUpdate()` | `OxtHaikuView::Invalidate(dirtyRect)` + `BWindow::UpdateIfNeeded()` | **B2/B3** | Dispara `OxtHaikuView::Draw(BRect)` → `HandleRedraw()`. |
| 11 | `DoIconify()` | `BWindow::Minimize(true)` | **B1** | Minimiza en Deskbar. |
| 12 | `DoUniconify()` | `BWindow::Minimize(false)` | **B1** | Restaura desde Deskbar. |
| 13 | `DoConfigureTextInput()` | Stub (`no-op`) | **Stub (B0)** | IME fuera del corte mínimo (§4). |
| 14 | `DoResetTextInput()` | Stub (`no-op`) | **Stub (B0)** | IME fuera del corte mínimo (§4). |
| 15 | `DoMapContentRectToFrameRect(content, r_frame)` | `BWindow::DecoratorFrame()` / margen de marco de `BWindow` | **B1** | En Haiku `Frame()` es el área de contenido; ajusta con borde/pestaña si se requiere. |
| 16 | `DoMapFrameRectToContentRect(frame, r_content)` | Inversa de `DoMapContentRectToFrameRect` (`BWindow::Frame()`) | **B1** | Mapeo 1:1 en área de cliente. |

### 2.2 `MCPlatformSurface` (8 métodos virtuales puros — `platform-internal.h:30-41`)

| # | Método virtual puro (`platform-internal.h`) | Clase y método de Haiku OS | Fase | Notas de implementación |
|---:|---|---|---|---|
| 17 | `LockGraphics(area, r_context, r_raster)` | Asigna/reutiliza `BBitmap(BRect, B_RGBA32)` → llena `MCGRaster` (`bits()`, `BytesPerRow()`) → `MCGContextCreateWithRaster()` | **B3** | Permite que el motor pinte sobre el búfer de píxeles en `B_RGBA32`. |
| 18 | `UnlockGraphics(area, context, raster)` | `MCGContextRelease(context)` → `OxtHaikuView::DrawBitmap(fBitmap, src, dst)` (por región sucia) | **B3** | Volcado medido en `P4-BLIT.md`: **0,312 ms** (200×100) / **12,57 ms** (1280×720). |
| 19 | `LockPixels(area, r_raster, r_locked_area)` | Expone `BBitmap::Bits()` + `BytesPerRow()` directamente como `MCGRaster` (`kMCGRasterFormat_xRGB` / `ARGB`) | **B2/B3** | Acceso directo sin copia al búfer de la ventana. |
| 20 | `UnlockPixels(area, raster)` | `OxtHaikuView::DrawBitmap(fBitmap, area, area)` + `Sync()` | **B2/B3** | Vuelca solo el rectángulo modificado. |
| 21 | `LockSystemContext(r_context)` | `OxtHaikuView::LockLooper()` → devuelve `static_cast<void*>(fView)` (`BView*`) | **B2** | Permite dibujo nativo directo (`BView::DrawString`, `FillRect`, `StrokeLine`) para B2 y F2. |
| 22 | `UnlockSystemContext()` | `OxtHaikuView::Flush()` + `UnlockLooper()` | **B2** | Libera el looper de la vista tras dibujo nativo. |
| 23 | `Composite(dst_rect, src_image, src_rect, opacity, blend)` | `BView::SetDrawingMode(B_OP_ALPHA)` + `BView::DrawBitmap` (con `BBitmap` temporal o cacheado) | **B3** | Composición con alfa para capas e imágenes del motor. |
| 24 | `GetBackingScaleFactor()` | Devuelve `1.0f` (`MCGFloat(1.0)`) | **B0** | Haiku trabaja a escala 1:1 (escalado por tamaño de fuente `be_plain_font`). |

---

## 3. Desglose propio de fases B0–B4 (archivos y días)

| Fase | Archivos concretos | Días (`supuesto`) | Criterio verificable |
|---|---|---:|---|
| **B0 · Esqueleto compilable y enlazado** | `engine/src/haiku/haiku-platform.h`, `haiku-platform.cpp`, `haiku-window.cpp`, `haiku-surface.cpp`, `haiku-stubs.cpp` + target Haiku GUI en `.gyp` | **2,5 días** | Los 24 métodos existen, compilan contra `libbe.so` y enlazan un binario GUI sin romper `server-community` (`EXIT=0`). |
| **B1 · Ventana + `BApplication` + bucle** | `haiku-platform.cpp` (`BApplication` en hilo dedicado + cola de eventos + `sem_id`), `haiku-window.cpp` (`OxtHaikuWindow`/`OxtHaikuView`) | **3,0 días** | Un script xTalk abre una `BWindow` con título, responde a `FrameResized` y cierra limpio con `Alt+Q` / botón cerrar (`EXIT=0`, 0 zombis). |
| **B2 · Primer texto («hola»)** | `haiku-surface.cpp` (`LockSystemContext`/`DrawString` + `FillRect`/`StrokeLine`) + ruta de arranque de stack mínimo | **2,5 días** | **Criterio del §0:** un programa xTalk de 2 líneas abre una ventana de Haiku y escribe **«hola»** dentro. |
| **B3 · Volcado de búfer del motor** | `haiku-surface.cpp` (`LockGraphics`/`UnlockGraphics` con `BBitmap(B_RGBA32)` + región sucia `DrawBitmap`) | **3,0 días** | Un campo de texto y un botón pintados por el motor se ven en la `BWindow`; **≤ 20 ms/cuadro** a 800×600. |
| **B4 · Eventos ratón, teclado y cursores** | `haiku-events.cpp` (`MouseDown/Up/Moved`, `KeyDown/Up` → `HandleKeyDown`, `BCursor`) | **2,5 días** | Clic en botón dispara `mouseUp` en xTalk y el script escribe respuesta en la ventana; teclas llegan al campo. |
| **Total B0–B4** | **6 archivos nuevos en `engine/src/haiku/`** + `.gyp` | **13,5 días** *(~2,5–3 semanas)* | Confirma la estimación de 2–3 semanas del expediente. |

---

## 4. Qué falta en el MVP para probar B2 de punta a punta

Para ejecutar el criterio exacto del §0 (*«un programa de dos líneas en xTalk abre una ventana de Haiku y escribe "hola" dentro»*), faltan **3 piezas concretas**:

1. **Target GUI separado de `server-community`:** `server-community` compila con `#define _SERVER` (sin `platform*.cpp` ni `desktop-*.cpp`). Hay que añadir un target `gui-community` (o `standalone-community` para Haiku) en GYP que compile `desktop-*.cpp` + `platform*.cpp` + `engine/src/haiku/*.cpp` enlazando `-lbe`.
2. **Comandos xTalk que abren ventana y escriben texto:** ya existen en el lenguaje del motor:
   ```livecode
   create stack "Hola Haiku"
   create field "saludo"; put "hola" into field "saludo"
   ```
   *(O en forma de stack mínimo `.oxtstack`/`.livecode` abierto por argumento de línea de comandos).*
3. **Gancho de arranque por script en modo GUI (`-e` o archivo `.lc`):** el ejecutable desktop tradicional espera abrir un stack binario (`.livecode`); para probar B2 sin depender del IDE clásico (`ide/`), añadir en `main()` de Haiku un flag `--script <archivo.lc>` que ejecute esas 2 líneas tras inicializar `MCPlatformInitialize()` y entre al bucle de eventos `BApplication`.
