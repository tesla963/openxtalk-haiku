# OPINIÓN SOBRE LOS MANUALES — GUI en Haiku (Antigravity, 2026-12-02)

> Consulta de solo lectura sobre `gui/material/docs/{00-INDICE-MANUALES.md, dict1.txt, dict2.txt, lessons.txt}`. Máximo una página; solo citas verificadas.

---

## 1. Cuatro cosas concretas que SÍ nos sirven

1. **Contrato de teclado y rueda de ratón (`dict2.txt:4601-4621`, `rawKeyDown`):** especifica qué códigos numéricos espera el motor (`65308` = rueda abajo, `65309` = rueda arriba) y que el mensaje se dirige al control activo o a la tarjeta actual si no hay foco. Sirve como especificación exacta al mapear `B_KEY_DOWN` y `B_MOUSE_WHEEL_CHANGED` en Haiku hacia `MCPlatformCallbackSendRawKeyDown`/`MouseScroll`.
2. **Semántica de cierre de ventana (`dict1.txt:8458-8474`, `closeStackRequest`):** fija que si el manejador **no** hace `pass closeStackRequest`, la ventana **no debe cerrarse**. Eso define el comportamiento obligatorio de `BWindow::QuitRequested()` (devolver `false` y delegar la decisión al motor vía `MCPlatformCallbackSendWindowCloseRequest`).
3. **Contrato observable de diálogos de archivo (`dict1.txt:2411-2431`, `answer file`):** detalla las variantes (`answer file` / `answer files`), la ruta inicial (`with defaultPath`), el título (`titled`), el valor de retorno en `it` (ruta o lista separada por líneas) y `"Cancel"` en `the result`. Es la especificación directa para validar el puente `MCPlatformBeginFolderOrFileDialog` ↔ `BFilePanel`.
4. **Geometría de pantalla y menús (`dict2.txt:14965-14984`, `screenRect`; `dict1.txt:29086-29104`, `menuPick`):** `screenRect` / `working screenRects` fijan el formato de 4 enteros (`BScreen::Frame()` en Haiku → `MCPlatformGetScreenViewport/Workarea`), y `menuPick` define el formato `item|subitem` para los menús de `MCPlatformCallbackSendMenuSelect`.

---

## 2. Tres cosas que NO aportan (y por qué)

1. **Entradas de plataformas fuera del cerco de alcance (`dict1.txt:22755-22768`, `iphoneActivityIndicatorStart` y familia `iphone*`/`mobile*`):** están restringidas a iOS/Android (`OS: iOS`, `PLATFORMS: Mobile`). Quedan explícitamente excluidas en esta etapa (`01-BRIEF-COMUN.md:48-60`).
2. **APIs obsoletas o específicas de otro SO (`dict1.txt:12942-12955`, `dontUseQT`; `dict1.txt:12590`, `do as alternateLanguage`):** dependen de QuickTime o AppleScript/VBScript, que no existen en Haiku y se stubean en el backend.
3. **Recetas de aplicación de alto nivel en `lessons.txt` (p. ej. `lessons.txt:256`, *How do I Create an HTML E-Mail?*; `lessons.txt:366`, *Form with Variable Line Heights*):** asumen un IDE ya operativo y explican programación de usuario final, no la capa C++ de plataforma (`MCPlatformWindow`/`MCPlatformSurface`) que vive en el árbol del motor.

---

## 3. Cómo sirven para definir el criterio de aceptación G1–G5

Los manuales **no** sustituyen al código C++ del árbol, pero sí convierten cada hito de `06-PRIORIDAD-GUI.md:44-48` en pruebas verificables escritas en el propio lenguaje de script:

- **G1 (ventana abre, título, cierra sin zombie):** probar `closeStackRequest` (`dict1.txt:8458`) con y sin `pass` para verificar que `BWindow::QuitRequested()` respeta al motor y no deja procesos zombi.
- **G2 (dibujo completo + FPS):** validar que `the screenRect` / `working screenRect` (`dict2.txt:14965`) coinciden con `BScreen` (`1280x720`) y que una pila con gráficos (`lessons.txt:103`) se renderiza completa.
- **G3 (ratón y teclado con acentos/ñ):** ejecutar manejadores reales de `rawKeyDown` (`dict2.txt:4601`, incluyendo rueda `65308`/`65309`) y `keyDown` verificando UTF-8 (acentos y `ñ`).
- **G4 (menú Archivo + `BFilePanel`):** comprobar `menuPick` (`dict1.txt:29086`) y `answer file` (`dict1.txt:2411`: selección válida en `it` y cancelación con `the result = "Cancel"`).
- **G5 (10 min de uso sostenido):** no se define desde los manuales; sigue siendo prueba operativa en la VM (`ps` vivo, sin cuelgues ni fugas).
