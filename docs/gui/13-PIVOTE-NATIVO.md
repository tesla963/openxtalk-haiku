# PIVOTE — OpenXTalk-Beyond con widgets nativos de Haiku, sin Skia (jorge, 2026-12-02)

**Decisión de jorge:** migración a Haiku, sin vuelta a macOS/Linux/Windows. Sin yab ni BASIC dentro del motor.
Si yab no necesita renderizador porque usa los widgets de Haiku, OXT-B tampoco: **usar los widgets nativos**
y quedar más nativo.

## 1. Por qué este argumento cambia mi recomendación

Mi objeción principal era: «quitar Skia obliga a mantener dos renderizadores». **Esa objeción desaparece
si se abandona la edición de macOS.** Ya no hay dos: hay uno, el de Haiku. Con eso, el camino de jorge es
**racional**, y en un punto es mejor que el mío:

| Ventaja de los widgets nativos | Qué te ahorra |
|---|---|
| El aspecto lo pone Haiku | **fuera el tema**: no hay que imitar grises, bordes ni tipografía |
| IME, acentos y selección de texto | **fuera el hito G3 más difícil**: lo resuelve `BTextView` |
| Accesibilidad, foco, atajos | gratis |
| No hay raster ni regiones sucias | **fuera el volcado por bitmap** y sus 12,57 ms |
| Sin Skia | 264 MB y miles de archivos menos en el build |

## 2. Lo que hay que construir (y no es un backend de pintura)

No es «otro renderizador»: es un **puente del modelo de objetos a widgets nativos**.

| Pieza | Qué hace |
|---|---|
| **Fábrica de controles** | cada control del lenguaje (botón, campo, casilla, radio, lista, barra, imagen, menú) crea su `BView` correspondiente |
| **Tabla de propiedades** | `the rect`, `the label`, `the text`, `the textSize`, colores, visibilidad… → métodos del widget nativo |
| **Enrutado de eventos** | `BMessage` del widget → mensaje del lenguaje con su destinatario (`mouseDown`, `keyDown`, `menuPick`) |
| **Ciclo de vida** | crear, mover, ocultar y destruir según se crean y borran objetos del stack |
| **Modo** | un interruptor de compilación («controles nativos») para no arrastrar el dibujo propio |

## 3. Los tres límites honestos

1. **Pintura libre sobre la tarjeta**: si un stack dibuja vectores o formas a mano, un widget nativo no lo
   expresa. Solución por fases (abajo): la tarjeta conserva un lienzo mientras haga falta.
2. **Superficie de propiedades**: el lenguaje tiene cientos; cada control nativo cubre un subconjunto. Hay que
   **definir la matriz** de qué se soporta y qué se ignora con aviso, antes de escribir código.
3. **Estilos propios del lenguaje**: botones con formas raras, transparencias, imágenes de fondo. Nativos: no.

## 4. Cómo hacerlo sin romper nada: dos fases

| Fase | Qué | Resultado |
|---|---|---|
| **F1 — Híbrido** | la tarjeta sigue siendo lienzo (Skia), pero los **controles estándar** pasan a widgets nativos | aspecto de Haiku + se conserva la pintura libre; Skia sigue presente pero cada vez menos usado |
| **F2 — Nativo pleno** | cuando la matriz de controles esté cubierta y medido el uso real, se retira Skia del build de Haiku | build mucho más pequeño, cero raster propio |

**Regla de orden:** *no se quita el renderizador hasta que los widgets cubran lo que el renderizador hace.*
Al revés, en el momento en que falte un control, el proyecto se queda sin poder dibujar nada.

## 5. Lo que hay que decidir antes de escribir código

1. **Matriz de controles y propiedades**: qué se soporta nativo en F1, qué se ignora con aviso. Es el
   entregable central del plan del 11.
2. **Primer corte vertical**: ventana nativa + `BButton` + `BTextView` + un handler, con una pila real.
3. **Criterio de retirada de Skia**: qué porcentaje de controles y qué stacks de prueba deben verse bien.

## 6. Efecto sobre la estrategia escrita antes

Este documento **deja sin efecto** dos decisiones anteriores:

- `09-ESTRATEGIA-DOS-EDICIONES.md`: ya no hay «edición completa en macOS». Una sola edición, Haiku.
- `12-DECISION-RENDERIZADO.md`: la recomendación de conservar Skia queda **supeditada** a F1; se retira en F2.

Ambas quedan como historia del razonamiento, no como reglas vigentes.

## 7. Lo que se gana en la práctica

Un programa hecho con OpenXTalk-Beyond en Haiku se verá y se sentirá **como una app de Haiku**: mismos
botones, mismo foco, misma tipografía, mismos menús, y el texto se escribe como en cualquier app del sistema.
Y el binario pesa una fracción de lo que pesa hoy.
