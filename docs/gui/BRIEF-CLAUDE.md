# BRIEF DE CLAUDE — plan de interfaz gráfica para OpenXTalk-Beyond en Haiku

> Se entrega el viernes 11 de diciembre. **Claude no verá los planes de Lisa ni de Antigravity antes de escribir el suyo.**

## Qué se te entrega

Todo lo producido hasta ahora **excepto los planes**: estado del motor (compilado, commiteado, instalado), P0 de contrato, P4 de rendimiento, manuales indexados, decisiones de estrategia y cerco de alcance. Ver `CLAUDE-INPUT.md`.

## Qué tienes que producir

`gui/PLAN-CLAUDE.md`, con la plantilla `03-PLANTILLA-PROPUESTA.md` extendida, y **obligatoriamente**:

1. **Evaluación de los tres repositorios donantes** — macOS (`mac-*`, 21 archivos, 17.633 líneas, arquitectura moderna `MCPlatform*`), Windows (`w32*`, 39/24.816, legada) y Linux (`lnx*`, 36/19.421, legada). Di **qué patrón concreto** se reutiliza de cada uno, con archivo y línea, y cuál es el mejor donante y por qué.
2. Arquitectura propuesta sobre `MCPlatformWindow` (16 virtuales) y `MCPlatformSurface` (8).
3. Corte vertical mínimo y orden de archivos a crear.
4. Pruebas por hito, usando los manuales (`rawKeyDown`, `closeStackRequest`, `answer file`, `screenRect`, `menuPick`).
5. Qué queda fuera y por qué.
6. Riesgos, cada uno con su experimento barato.
7. Esfuerzo por hito en días.

## Reglas

- **A ciegas:** no leas `PLAN-LISA.md` ni `PLAN-ANTIGRAVITY.md` antes de terminar el tuyo.
- Todo lo que no hayas abierto se marca **supuesto**.
- Sin código y sin tocar el repositorio en esta ronda.
- Alcance: Haiku y nada más. Fuera macOS, Windows, Linux, Android e iOS como destino.
- El mismo código debe servir al **IDE** y al **player**; una propuesta que solo resuelva el IDE se penaliza.

## Requisito adicional (jorge, 2026-12-02)

Python debe poder **mostrar resultados en ventanas** de OpenXTalk-Beyond, y OpenXTalk-Beyond debe poder
funcionar como **IDE de Python** (abrir `.py`, ejecutar, ver salida y errores). Tu plan debe decir cómo
encaja esto sin tocar el backend de ventana, y cómo se prueban los criterios P1–P4 de
`11-PYTHON-GUI-E-IDE-PYTHON.md`. Lo que **no** se pide: que Python cree ventanas del sistema por su cuenta.

## Decisión vigente sobre el renderizado (jorge, 2026-12-02, tarde)

La estrategia cambió y **tu plan debe partir de esto**:

- Una sola edición: **Haiku**. Se abandona macOS/Windows/Linux como destino (y móviles).
- Se quiere que los programas usen **widgets nativos de Haiku** (`BButton`, `BTextView`, `BListView`,
  `BMenuBar`, `BScrollBar`, `BBitmap`…) en lugar de pintar el contenido a mano. El argumento de jorge: si
  yab no necesita renderizador propio porque usa los widgets del sistema, OXT-B tampoco.
- Por tanto **Skia se retira del build de Haiku**, pero **en dos fases**: F1 híbrido (la tarjeta conserva
  lienzo, los controles estándar pasan a nativos) y F2 nativo pleno (se retira el lienzo cuando la matriz de
  controles lo cubra). Nunca al revés: sin renderizador y sin widgets no se puede dibujar nada.
- Lo que se te pide de forma explícita: la **matriz de controles y propiedades** (qué se soporta nativo en F1,
  qué se ignora con aviso) y el **criterio de retirada de Skia**.

Lee `13-PIVOTE-NATIVO.md`. Los documentos `09-ESTRATEGIA-DOS-EDICIONES.md` y `12-DECISION-RENDERIZADO.md`
quedan como historia del razonamiento, no como reglas vigentes.
