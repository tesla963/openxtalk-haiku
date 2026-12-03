# PLAN DE LISA — Interfaz gráfica de OpenXTalk-Beyond en Haiku (P3, borrador 1)

**Fecha:** 2026-12-02 · **Autora:** Lisa · **Estado:** sellado hasta el viernes 11 (no se comparte con Antigravity ni con Claude antes de esa fecha)

## 1. Resumen

Usar la arquitectura **moderna** `MCPlatform*` (la de macOS) como molde, no la legada `MCScreenDC` (Linux/Windows). El backend de Haiku se limita a: subclase de `MCPlatformWindow` (**16** virtuales) y de `MCPlatformSurface` (**8**), las funciones C `MCPlatform*` y la emisión de callbacks. El dibujo ya lo hace Skia en un raster por región sucia, y medimos que volcarlo a `BView` va a **~72 fps** a pantalla completa y **~3.170 fps** por región. El riesgo que podía matar la fase está descartado con números.

## 2. Estado verificado (no supuestos)

| Hecho | Dato |
|---|---|
| Motor compilado y ejecutando en Haiku | `server-community` 224.073.472 B; `<?lc put 6*7 ?>` → `42`, `EXIT=0` |
| Commit del port | `2c3c77d1`, 47 archivos (+1.008/−211), sin push |
| Instalado como comando | `oxt-server` en `~/config/non-packaged/bin` |
| P0 (contrato) | `platform-internal.h:137-155` (ventana, 16 virtuales), `:30-41` (superficie, 8), `platform.h` (C), `:320-380` (callbacks) |
| P4 (rendimiento) | completo 1280×720: **12,57 ms** mediana; sucio 200×100: **0,312 ms**; `LockLooper` otro hilo: **1 µs** |
| Manuales | 2.169 páginas indexadas en `material/docs/` con mapa por tema |

## 3. Evaluación de los tres repositorios donantes (obligatoria)

| Familia | Archivos | Líneas | Arquitectura | Papel en el plan |
|---|---:|---:|---|---|
| **macOS** (`mac-*`) | 21 | 17.633 | **moderna** `MCPlatform*` sobre 8.424 líneas genéricas con solo **3** `#ifdef _MAC*` | **DONANTE PRINCIPAL** — se copia la forma, no el código |
| **Windows** (`w32*`) | 39 | 24.816 | legada `MCScreenDC` | **donante por piezas**: entrada de texto/IME, aceleradores de menú, diálogos nativos, DPI |
| **Linux** (`lnx*`) | 36 | 19.421 | legada `MCScreenDC` | **consulta**: tabla de teclas, glue POSIX (ya usada en `sysdefs.h`) |

### Qué se toma de macOS, archivo por archivo

| Archivo | Líneas | Qué aporta al backend Haiku |
|---|---:|---|
| `mac-window.mm` | 2.888 | creación de ventana, bucle de eventos, foco, resize, `QuitRequested` |
| `mac-core.mm` | 2.559 | ciclo de vida de la aplicación, `MCPlatformWaitForEvent`, arranque |
| `mac-menu.mm` | 2.316 | barra de menú, atajos, `menuPick` (`item|subitem`) |
| `mac-surface.mm` | ~300 | **clave**: raster por región sucia → `DrawBitmap` (aquí se enchufa Haiku) |
| `mac-dialog.mm` | 992 | `answer`/`ask`/`answer file` → `BFilePanel` y `BAlert` |
| `mac-clipboard.mm`, `mac-pasteboard.mm` | — | portapapeles → `BClipboard` |
| `mac-font.mm` | — | medición y enumeración de fuentes → `BFont` |
| `mac-cursor.mm`, `mac-color.mm`, `mac-theme.mm` | — | cursor, conversión de color, tema |
| `mac-snapshot.mm` | — | captura de la ventana (para miniaturas) |
| `mac-printer.mm` | — | impresión → print kit (fase posterior) |
| `mac-av-player.mm`, `mac-qt-player.mm`, `mac-qt-recorder.mm`, `mac-sound.mm` | 4.600 | **fuera de alcance** en la primera entrega |
| `mac-scripting.mm`, `mac-abort.mm` | — | scripting nativo de macOS y aborto de procesos: se stubean |

**De Windows se consulta, no se copia:** el manejo de IME y composición de texto (lo que más se rompe en un port), los aceleradores de menú y el ajuste por DPI.

## 4. Arquitectura propuesta

```
motor (kernel-development.gyp / kernel-standalone.gyp)
  └─ engine-sources.gypi   ← se habilitan platform-*.cpp y desktop-*.cpp para Haiku
       └─ MCPlatformWindow  (16 virtuales)   ← hk-window.cpp
       └─ MCPlatformSurface (8 virtuales)    ← hk-surface.cpp
       └─ funciones C MCPlatform*            ← hk-core.cpp
       └─ callbacks Send*                    ← hk-events.cpp
```

Mismo código para **IDE** y **player**: los dos gyp incluyen el mismo `engine-sources.gypi`; la diferencia es qué modo arranca, no qué backend se compila.

## 5. Corte vertical mínimo (G1) — archivos en orden

| Orden | Archivo nuevo | Contenido |
|---|---|---|
| 1 | `hk-core.cpp` | `BApplication`, bucle de espera, `MCPlatformWaitForEvent` |
| 2 | `hk-window.cpp` | `MCPlatformWindow` sobre `BWindow` + `BView`; `DoRealize`, `DoUpdate`, `DoFocus`, `DoConfigureTextInput`, `QuitRequested → false` |
| 3 | `hk-surface.cpp` | `MCPlatformSurface`: `LockPixels/UnlockPixels/Composite` con `BBitmap` + `DrawBitmap` por región |
| 4 | `hk-events.cpp` | `BMessageReceived` → `SendMouse*`, `SendKey*`, `SendWindow*`; rueda 65308/65309 |
| 5 | `hk-misc.cpp` | `screenRect`, rutas, `the platform = "Haiku"` |

## 6. Cómo se prueba cada hito (con los manuales)

| Hito | Prueba |
|---|---|
| G1 | `closeStackRequest` con y sin `pass` (`dict1.txt:8458`) → la ventana se cierra o no; sin zombis |
| G2 | `the screenRect` == `BScreen` 1280×720 (`dict2.txt:14965`); pila con gráficos completa |
| G3 | `rawKeyDown` real + rueda 65308/65309 (`dict2.txt:4601`); acentos y ñ en UTF-8 |
| G4 | `menuPick` (`dict1.txt:29086`) y `answer file` con `it` y `"Cancel"` (`dict1.txt:2411`) |
| G5 | 10 minutos de uso: `ps` vivo, sin fugas ni cuelgues |

## 7. Fuera de alcance (cerco)

Audio y reproductores (`mac-av-player`, `qt-player`, `qt-recorder`, `sound`), impresión, scripting nativo, tema completo, y **cualquier** target que no sea Haiku. Se stubean o se posponen; no se borran del árbol (presets).

## 8. Riesgos y experimentos

| Riesgo | Experimento que lo decide |
|---|---|
| Interbloqueo entre `BLooper` y el hilo del motor | ya medimos `LockLooper` (1 µs); falta prueba con eventos concurrentes y resize |
| IME y teclas muertas | probar acentos/ñ con el método de entrada de Haiku antes de G3 |
| Pantalla y DPI | `BScreen::Frame` vs `screenRect`; textos a 1080p |
| Fugas al cerrar | abrir/cerrar 100 veces y mirar conteo de áreas y `ps` |

## 9. Esfuerzo estimado (un agente, días)

| Hito | Días |
|---|---:|
| G1 ventana + raster | 4-6 |
| G2 dibujo completo + medición | 3-4 |
| G3 ratón y teclado con acentos | 4-6 |
| G4 menús y `BFilePanel` | 3-5 |
| G5 estabilidad | 3-5 |
| **Total** | **17-26 días** de un agente, menos con tres |

## 10. Preguntas abiertas para la mesa del 11

1. ¿Se toma `mac-window.mm` como molde línea a línea o se escribe desde el contrato de `platform-internal.h`?
2. ¿Se habilitan `desktop-*.cpp` genéricos desde el inicio (riesgo de compilar código nunca probado en Haiku) o solo el mínimo?
3. ¿Entra `hk-surface` con `DrawBitmapAsync + Flush` desde el primer día (más rápido) o primero lo simple y se mide?
4. ¿El `"Haiku"` de `the platform` se cambia ya, sabiendo que puede romper comparaciones de scripts existentes?
