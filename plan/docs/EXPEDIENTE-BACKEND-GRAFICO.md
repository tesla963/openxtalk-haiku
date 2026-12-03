# Expediente — Backend gráfico del motor para Haiku (entra al MVP)

**Fecha:** 2026-12-03 · **Emite:** Lisa · **Decisión de jorge:** **A — se incluye en el MVP**
**Destinatario:** Antigravity · **Rama propuesta:** `backend-grafico-haiku`

---

## 0 · La decisión

> El MVP **incluye** la capa gráfica del motor. No se entrega un editor de escenas sin que OpenXTalk pueda abrir una ventana en Haiku.

**Criterio de aceptación único e innegociable (el que define si esto es OpenXTalk o no):**

> Un programa de dos líneas en xTalk, ejecutado en Haiku, **abre una ventana del sistema y escribe «hola» dentro**. Sin consola, sin trucos: una ventana real de Haiku con ese texto.

---

## 1 · Por qué entra (y por qué no es negociable)

| Situación actual | Consecuencia |
|---|---|
| El motor compila y ejecuta en Haiku (`put 6*7` → `42`) | el motor **piensa**, pero no **muestra** |
| No existe capa de plataforma para Haiku | un programa de OpenXTalk **no puede abrir ventana** en Haiku |
| El MVP planificado (escenas + física + visor) es un programa aparte que llama al motor por `oxt-cli` | al terminar tendríamos **un editor al lado del motor**, no OpenXTalk funcionando |

La meta 1 del proyecto es *«que OpenXTalk-Beyond funcione en Haiku con su GUI»*. Sin esta capa, esa frase sigue siendo falsa al terminar el MVP.

---

## 2 · Lo que ya está medido (no se vuelve a investigar)

| Dato | Valor | Fuente |
|---|---|---|
| Dos generaciones de capa de plataforma | legada `MCScreenDC` = **115 métodos virtuales** · moderna `MCPlatform*` = **16 de ventana + 8 de superficie** | estudio P0 de Antigravity |
| Referencia a imitar | `mac-*.mm` (la capa de macOS), 8.424 líneas genéricas con solo 3 `#ifdef _MAC*` | ídem |
| Cómo pinta macOS | dibuja con Skia en un búfer por región sucia | `mac-surface.mm:92-156` |
| Coste de copiar el búfer a la ventana | **12,57 ms** por cuadro a 1280×720 | medición P4 |
| Alternativa si falla | `BGLView` no aplica aquí: la capa debe ser `BView` + búfer | — |

**Conclusión de partida:** imitar macOS, no Linux ni Windows. Es 6 veces menos superficie de trabajo.

---

## 3 · Alcance del backend MÍNIMO (lo que sí)

| # | Capacidad | Widget de Haiku |
|---|---|---|
| 1 | Abrir y cerrar una ventana con título | `BWindow` |
| 2 | Dibujar texto con la fuente del sistema | `BView::DrawString` |
| 3 | Dibujar rectángulos, líneas y rellenos | `BView::FillRect`, `StrokeLine` |
| 4 | Copiar un búfer de imagen a la ventana | `BView::DrawBitmap` |
| 5 | Recibir eventos: ratón (clic, movimiento), teclado | `BWindow::MessageReceived` |
| 6 | Saber el tamaño de la ventana y redimensionar | `BWindow::FrameResized` |
| 7 | Bucle de eventos integrado con el motor | `BApplication` + `MCEngineRunloopWait` |
| 8 | Cursores básicos | `BCursor` |

## 4 · Lo que queda FUERA (a propósito, para no inflar)

Menús de sistema · diálogos (`BFilePanel`, alertas) · portapapeles · arrastrar y soltar · IME / entrada de idiomas · pantalla completa y multi-monitor · impresión · notificaciones · accesibilidad del sistema · controles nativos como widgets del lenguaje (eso es F2, no el backend).

Todo eso se **stubbea** (se deja declarado y sin implementar) para que el motor enlace, y se completa después.

---

## 5 · Fases y criterios de salida medibles

| Fase | Qué se hace | Criterio de salida (medible) |
|---|---|---|
| **B0 · Esqueleto enlazado** | `engine/src/haiku/haiku-platform.cpp` + `haiku-surface.cpp` con los 24 métodos, vacíos, y el `.gyp` para Haiku | `server` sigue compilando y **el binario GUI enlaza** (`EXIT=0`) |
| **B1 · La ventana existe** | `BApplication` + `BWindow` desde el motor; bucle de eventos conectado | un `.lc` con `create stack` abre **una ventana con título** y el proceso no muere |
| **B2 · Primer texto** | superficie + `DrawString` con la fuente del sistema | **criterio del §0: ventana con «hola» dentro** |
| **B3 · Dibujo del motor** | volcado del búfer a la ventana por región sucia | un campo de texto y un botón dibujados por el motor se ven; **≤ 20 ms por cuadro** a 800×600 |
| **B4 · Eventos** | clic y teclado llegan al script | pulsar el botón dispara su `mouseUp` y el script responde escribiendo en la ventana |

**Estimación:** 2–3 semanas (`supuesto`, a confirmar por Antigravity con su propio desglose).

---

## 6 · Riesgos y su plan B

| Riesgo | Señal temprana | Plan B |
|---|---|---|
| El bucle de eventos de Haiku no encaja con el del motor | la ventana se congela o no reparte eventos | hilo propio con `BMessageRunner` y cola de mensajes |
| El volcado es lento con ventanas grandes | > 30 ms por cuadro | regiones sucias más finas, o doble búfer con `BBitmap` |
| Faltan símbolos en el `server` build | errores de enlace en B0 | compilar un target `gui-community` separado del `server` |
| Diferencias de fuente y métricas | texto desalineado | usar `BFont` del sistema y medir con `StringWidth` |

---

## 7 · Lo que se pide a Antigravity

1. **Su opinión**: ¿acepta el alcance mínimo del §3, o propone otro corte? ¿Ve algún método de los 24 que sea imposible en Haiku?
2. **Su desglose** de las fases B0–B4 en archivos concretos y días, con su propia estimación.
3. **Empezar por B0–B2** (esqueleto → ventana → «hola»), porque B2 es el criterio que decide si el MVP es OpenXTalk.
4. **Un documento** `plan/docs/BACKEND-GRAFICO-HAIKU.md` con el diseño: qué método del motor mapea a qué clase de Haiku, tabla de 24 filas.
5. **Decir qué falta en el MVP** para que el criterio del §0 se pueda probar de punta a punta (por ejemplo: un comando del lenguaje que abra ventana).

---

## 8 · Efecto sobre el MVP

| Antes | Ahora |
|---|---|
| 9,5 días, sin capa gráfica del motor | **+ 2–3 semanas**, con capa gráfica mínima |
| Producto: editor de escenas que llama al motor | Producto: **OpenXTalk que abre ventanas en Haiku** y, encima, el editor |

El editor y la física **no se retrasan**: siguen su curso en paralelo, porque el backend es C++ del motor y el editor es otra pieza.
