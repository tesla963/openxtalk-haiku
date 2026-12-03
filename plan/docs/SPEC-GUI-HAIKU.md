> [!NOTE]
> **SUPERADO (2026-12-03):** reemplazado por `docs/gui/18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`, `docs/gui/19-EXPECTATIVAS-PRODUCTO-Y-PYTHON.md` y `docs/gui/MVP-BASE-MINIMA.md` (v2). Se conserva por historial.

# SPEC (borrador) — FASE 2: OpenXTalk-Beyond con ventanas nativas en Haiku

**Estado:** borrador, NO enviado. Se activa cuando `server-community` compile y pase `put 6*7` → `42`.
**Fecha:** 2026-12-02 · **Autora:** Lisa · **Ejecuta:** Antigravity (y refuerzo cuando llegue)

---

## 1. Objetivo

Que OpenXTalk-Beyond deje de ser un motor de línea de comandos y sea una **aplicación con ventana propia en Haiku**, sin GTK, sin X11 y sin capas de emulación.

Criterio de aceptación de la fase (todo medido, nada declarado):

1. Se abre una ventana nativa de Haiku con la barra de menús del IDE.
2. Se abre una pila de prueba y se **dibuja** su contenido (un botón, un campo de texto).
3. Se hace clic en el botón y el manejador de la pila se ejecuta (respuesta visible).
4. Se escribe en el campo y el texto llega al motor (no se pierde ninguna tecla).
5. Se guarda la pila y el archivo cambia en disco (tamaño y mtime distintos).
6. `ps` muestra el proceso vivo después de 10 minutos de uso.

Si algo de eso no pasa, la fase no está entregada.

## 2. Punto de partida real (verificado hoy en el árbol)

- El motor separa plataforma en `engine/src/platform-player.cpp`, `platform-window.cpp`,
  `platform-surface.cpp` y `platform-recorder.cpp`.
- Los backends existentes son Linux **GTK/X11**, macOS y Windows. **No existe backend Haiku.**
- El build es GYP y ya tiene plataforma `haiku-x86_64` (server-only) funcionando.
- El bootstrap del compilador de Builder corre nativo en Haiku; `lc-compile` ejecuta.

> Pendiente de verificar al abrir la fase: nombres exactos de los archivos de backend por
> plataforma y qué interfaz abstracta deben implementar (leer `platform-internal.h` y comparar el
> backend macOS con el de Windows antes de escribir una línea).

## 3. Dos estrategias y por qué se elige una

| Estrategia | Qué es | Coste | Riesgo |
|---|---|---|---|
| **A. Backend completo** | Implementar la capa de plataforma de OpenXTalk-Beyond sobre la API de Haiku (`BApplication`, `BWindow`, `BView`, `BMessage`, `BClipboard`, `BFilePanel`, `BMenu`) | Semanas-meses | Alto: hay que cubrir eventos, foco, IME, portapapeles, menús, diálogos, escalado y arrastrar-y-soltar |
| **B. Shell nativo + motor** | Una app pequeña en Haiku que hospeda el motor como proceso y dibuja en un `BView` | Días-semanas | Medio: se obtiene ventana y dibujo, pero el IDE queda limitado a lo que el shell implemente |

**Recomendación:** **A**, pero precedida de un **prototipo B** de una tarde que pruebe lo único
que puede matar el proyecto: **¿se puede volcar el búfer de imagen del motor a un `BView` a
velocidad usable?** Si ese prototipo falla, no se escribe el backend completo.

## 4. Hitos

| Hito | Entrega medible |
|---|---|
| **M0** | Prototipo: ventana `BWindow` que muestra un bitmap generado por el motor. Medir fps de repintado. |
| **M1** | Ventana real del IDE, sin contenido: título, tamaño, cierre limpio (sin zombie). |
| **M2** | Dibujo del contenido de una pila en el `BView` (ventana completa, sin parpadeo). |
| **M3** | Eventos de ratón: clic y arrastre llegan al motor y disparan manejadores. |
| **M4** | Teclado y foco: escribir en un campo, tab entre campos, acentos y ñ correctos (teclado Latin American). |
| **M5** | Menús, diálogos de archivo (`BFilePanel`), portapapeles (`BClipboard`). |
| **M6** | Guardar/abrir pilas y arrancar un standalone sin IDE. |

Cada hito se entrega con la salida literal de la prueba y su `EXIT`, no con una descripción.

## 5. Riesgos conocidos (los que hunden este tipo de port)

1. **Entrada de texto**: en Haiku el teclado llega por `BMessage` con códigos de tecla y hay que
   traducirlos; el IME y las teclas muertas (acentos) son la parte que siempre se olvida.
2. **Repintado**: si el motor dibuja en un búfer y Haiku copia por `DrawBitmap`, el coste por frame
   puede hacer el IDE inusable. Se mide en M0, no se supone.
3. **Hilos**: el motor trae su propio bucle; `BWindow` exige que se lo toque desde su `BLooper`.
   Toda llamada cruzada va por `BMessage` o se cuelga la app.
4. **Escalado y DPI**: el televisor trabaja a 1920×1080 lógicos; verificar cómo se ve el texto.
5. **Accesibilidad y atajos**: `B_KEYBOARD`/atajos de macOS no existen igual; hay que mapear.
6. **Licencia**: todo lo que se escriba entra como **GPLv3** y se devuelve a upstream. Nada de
   código en el producto propietario de KN+.

## 6. Reglas de trabajo (las mismas de la fase 1)

- Rama local, sin tocar `main`, sin push, sin force-push.
- Un informe por ronda con archivo nuevo (`GUI-M<n>.md`), sin sobrescribir los anteriores.
- Nada a mano en archivos generados: los arreglos van en los `.gyp` o en el código fuente.
- Verificación independiente de Lisa antes de declarar cualquier hito.
- Compilar en la VM solo para pruebas cortas; los builds largos, en Haiku nativo (P53, segundo disco).
