# DECISIÓN DE PRIORIDAD — «usar el GUI de yab» (jorge, 2026-12-02)

## Lo que jorge pidió

1. No reinventar la rueda: aprovechar el GUI de **yab** en lugar de escribir la interfaz de OpenXTalk-Beyond desde cero.
2. Prioridad **ahora**: que OpenXTalk-Beyond funcione en Haiku **con su GUI**.
3. Etapa 2 (después): que OpenXTalk-Beyond **genere programas para Haiku**, como ya hace para macOS, Linux, Windows, Android e iOS. Ir observando desde ya qué hará falta.

## Precisión técnica que cambia el plan (a favor)

**yab no tiene un toolkit gráfico propio: su «GUI» es el Interface Kit de Haiku.** Sus 361 líneas de
`YabWindow.cpp` no dibujan nada por su cuenta; crean un `BWindow` y colocan widgets **nativos**
(`BButton`, `BSlider`, `BMenuBar`, `BFilePanel`…).

Por eso «poner el GUI de yab encima de OpenXTalk-Beyond» se traduce en algo mejor y más barato:

| Capa | Qué es | De dónde sale | Esfuerzo |
|---|---|---|---|
| **1. Ventana + superficie de dibujo** | Un `BWindow` con un `BView` donde el motor pinta su contenido | API de Haiku; el patrón de `YabWindow` sirve de modelo | **Pequeño** — es el corte vertical |
| **2. Chrome del IDE** (menús, abrir/guardar, portapapeles) | Widgets **nativos** de Haiku | Aquí sí se copia el **patrón** de yab (reimplementado) | Pequeño-medio |
| **3. Contenido de las pilas** (botones, campos que crea el programa del usuario) | **Lo dibuja el motor**, píxel a píxel; no son widgets del sistema | Backend de dibujo (`dc`) | **Aquí está el trabajo real** |

O sea: **yab ahorra la capa 1 y 2**, que es donde uno se enreda al empezar. **No** puede ahorrar la
capa 3, porque OpenXTalk-Beyond no usa widgets nativos para el contenido: lo dibuja él. Intentar que
use widgets nativos sería reescribir su modelo de dibujo — descartado.

## Consecuencia: la montaña se reduce

El «corte corto» que propuse (ventana + dibujo + teclado + portapapeles) queda confirmado como el
camino. Se pueden dejar **fuera de la primera entrega**, sin romper la experiencia:

- lista de fuentes del sistema y temas,
- arrastrar y soltar,
- audio y reproductores,
- caché de imágenes.

Eso recorta de 24 archivos de plataforma a un puñado. La etapa de «tema» y «fuentes» vuelve después,
cuando ya haya ventana.

## Hitos revisados (prioridad jorge)

| # | Hito | Criterio medible |
|---|---|---|
| **G1** | Ventana nativa con el motor cargado | ventana abre, título correcto, cierra sin zombie |
| **G2** | Dibujo del contenido | una pila de prueba se ve completa; medir fps de repintado |
| **G3** | Ratón y teclado | clic dispara manejador; escribir llega al motor con acentos y ñ |
| **G4** | Chrome mínimo del IDE | menú Archivo + `BFilePanel` para abrir y guardar |
| **G5** | Uso sostenido | 10 minutos de uso, sin cuelgues, `ps` vivo |

Sin G5 no se declara la etapa cumplida, aunque G1–G4 pasen.

## Estado de la dependencia

La GUI **envuelve al motor**: no hay G1 sin `server-community`. Por eso la ronda actual (compilar el
motor) sigue siendo el cuello de botella y no se interrumpe.
