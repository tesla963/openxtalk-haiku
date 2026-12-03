# CLAUDE-INPUT — qué se le entrega y qué NO (viernes 11 de diciembre)

## Se entrega (todo lo verificado, sin planes)

| Documento | Por qué |
|---|---|
| `00-INDICE.md` | roles, fases, reglas de la mesa |
| `01-BRIEF-COMUN.md` | encargo, cerco de alcance y restricción IDE/player |
| `02-MATERIAL.md` | material de lectura y herramientas de Haiku |
| `03-PLANTILLA-PROPUESTA.md` | formato obligatorio de su plan |
| `04-MATRIZ-COMPARACION.md` | criterios con pesos (para que sepa cómo se le evalúa) |
| `05-P0-MEDICION-LISA.md` | 24 implementaciones de plataforma, 147 archivos |
| `06-PRIORIDAD-GUI.md` | hitos G1–G5 y la decisión de aprovechar yab |
| `07-ETAPA2-STANDALONES.md` | meta 2: qué necesitará el player |
| `08-METAS.md` | las tres metas y los límites de Android/iOS |
| `09-ESTRATEGIA-DOS-EDICIONES.md` | edición completa en macOS + edición Haiku-only, excluir no borrar |
| `P0-ANTIGRAVITY.md` | contrato real: 16+8 virtuales, 8.424 líneas genéricas, 3 `#ifdef _MAC*` |
| `P4-BLIT.md` | **los números**: 12,57 ms completo / 0,312 ms sucio / 1 µs el lock |
| `OPINION-MANUALES.md` | qué aporta cada manual y qué no, con citas |
| `material/docs/00-INDICE-MANUALES.md` | mapa de 2.169 páginas por tema y línea |
| `material/yab-Commands`, `YabWindow.cpp`, `GUI-World.yab` | el patrón de puente script↔ventana, 361 líneas |
| Estado del motor | compilado (`server-community` 224 MB), commit `2c3c77d1`, instalado como `oxt-server`, `put 6*7` → `42` |

## NO se entrega (hasta que él escriba su plan)

- `PLAN-LISA.md`
- `PLAN-ANTIGRAVITY.md`
- Cualquier resumen oral o escrito de las conclusiones de esos dos planes.

## Qué se le pide

Escribir `PLAN-CLAUDE.md` siguiendo `03-PLANTILLA-PROPUESTA.md`, con **evaluación obligatoria de los tres repositorios donantes** (macOS, Windows, Linux) y **sin leer** los otros dos planes.

## Después del intercambio

Se abren los tres planes a la vez y se aplica `04-MATRIZ-COMPARACION.md`:
- coincidencias → entran con más confianza («consenso»);
- discrepancias → **no se votan**: se convierten en experimentos;
- toda propuesta que no nombre archivos reales baja «ajuste al árbol» a 1.
