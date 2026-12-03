# Mesa de planificación — Interfaz gráfica de OpenXTalk-Beyond en Haiku

**Dueño:** jorge · **Organiza y verifica:** Lisa · **Ejecuta:** Antigravity (+ Claude desde la próxima semana)
**Fase:** planificación. Aquí NO se escribe código del producto; aquí se decide **qué** se va a construir.

## Roles

| Rol | Quién | Qué decide | Qué NO hace |
|---|---|---|---|
| Dirección | jorge | aprueba el plan, elige entre opciones | no entra al código |
| Organización y verificación | Lisa | estructura, brief, comparación, medición de cada entrega | no implementa por su cuenta |
| Implementación A | Antigravity | viabilidad dentro del árbol real, prototipos | no toca `main`, no hace push |
| Implementación B | Claude (desde la próxima semana) | tercera propuesta independiente y crítica | no escribe en el repo sin brief |

## Fases

| Fase | Qué se produce | Criterio de salida |
|---|---|---|
| **P0 — Estudio** | cada agente lee el material y reporta qué entendió | reporte con citas, sin propuestas todavía |
| **P1 — Propuestas a ciegas** | tres documentos con el mismo formato, **sin ver los otros** | 3 propuestas completas |
| **P2 — Crítica cruzada** | cada uno critica las otras dos con evidencia | 3 críticas |
| **P3 — Plan consolidado** | un solo plan, con decisiones y descartes justificados | aprobación de jorge |
| **P4 — Prototipo M0** | la prueba que puede matar el proyecto (volcado de bitmap a `BView` y fps) | cifra medida |

## Reglas de la mesa

1. **Un documento por ronda y por agente.** Nadie sobrescribe el archivo de otro.
2. **Propuestas a ciegas en P1.** Si un agente lee la propuesta de otro antes de escribir la suya, se pierde el valor de tener tres.
3. **Toda afirmación con fuente**: línea del código, página del manual, o medición propia. Sin fuente, se marca «supuesto».
4. **Se prohíbe decir «es fácil»**: se dice cuánto mide, qué archivos toca y cómo se prueba.
5. **Verificación independiente**: ningún hito se declara sin que Lisa lo mida en la máquina.
6. **Un área por agente** cuando se implemente; ramas separadas; Lisa integra.

## Archivos de la mesa

| Archivo | Para qué |
|---|---|
| `01-BRIEF-COMUN.md` | el encargo idéntico que reciben los tres |
| `02-MATERIAL.md` | qué leer, en qué orden, y qué buscar en cada fuente |
| `03-PLANTILLA-PROPUESTA.md` | formato obligatorio de cada propuesta |
| `04-MATRIZ-COMPARACION.md` | criterios con los que Lisa consolida |
| `05-P0-MEDICION-LISA.md` | tamaño real de la capa de plataforma (24 archivos) |
| `06-PRIORIDAD-GUI.md` | **decisión de jorge**: aprovechar yab, prioridad = GUI funcionando |
| `07-ETAPA2-STANDALONES.md` | observaciones para que OpenXTalk-Beyond genere programas para Haiku |
| `08-METAS.md` | **las tres metas de jorge**, alcance y límites técnicos (Android/iOS) |
| `09-ESTRATEGIA-DOS-EDICIONES.md` | **edición completa en macOS + edición Haiku-only**, cerco de alcance |
| `10-CONTROL-Y-PYTHON.md` | control por API/CLI/MCP y entrada de Python en el motor |
| `11-PYTHON-GUI-E-IDE-PYTHON.md` | Python con ventanas + OpenXTalk-Beyond como IDE de Python (4 criterios) |
| `12-DECISION-RENDERIZADO.md` | «quitar Skia y verse como Haiku»: opciones y consecuencias |
| `13-PIVOTE-NATIVO.md` | **pivote**: widgets nativos de Haiku; Skia sale en fase F2 |
| `14-3D-Y-RENDERIZADO.md` | qué 3D hay en Haiku (`BGLView`, Mesa, GLUT), qué no, y el «mostrador y las cocinas» |
| `15-QT3D-EN-HAIKU.md` | **Qt3D instalado y verificado**; conflicto con PySide6; **Python como goma**; fases y puerta de decisión |
| `16-3D-AVANCE-INVESTIGACION.md` | **avance de investigación**: el 3D de BeOS (3D Kit + OpenGL) con citas, el de Haiku verificado, y el análisis de «clonar Buildbox con Python + Qt3D» |
| `17-BRIEF-3D-ANTIGRAVITY-CLAUDE.md` | **encargo común a ciegas** para Antigravity y Claude: 6 preguntas, formato y entregables |
| `18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md` | **plan consolidado**: paridad con Buildbox, física Bullet dentro del motor, visor Qt3D, escena JSON, telemetría, fases F0–F5 y pruebas de la P53 |
| `19-EXPECTATIVAS-PRODUCTO-Y-PYTHON.md` | **expectativas del producto**: 15 requisitos, diseño de la ventana del IDE (7 zonas), la goma Python↔Qt3D con memoria compartida, librerías de Python del historial y el espacio de video |
| `20-PLAN-TRABAJO-HAIKU-ONLY.md` | **plan de trabajo completo**: inventario verificado en HaikuPorts, fases F0a–F5 con tareas, archivos, pruebas y días; calendario de 6 semanas |
| `PLAN-GUI-V2-ANTIGRAVITY.md` | plan de GUI de Antigravity: 8 pasos, 7 zonas nativas, ~32 días |
| `mockup-ide-oxt-haiku.html` | **mockup visual** del IDE (7 zonas, visor 3D, timeline, consola de telemetría) |
| `SPEC-GUI-HAIKU.md` | borrador previo de Lisa (**SUPERADO** por 18 + 19 + MVP v2) |
| `material/` | `yab-Commands` (819 líneas), `YabWindow.cpp` (361), `GUI-World.yab` (444) |

## Estado de vigencia de los documentos (2026-12-03)

| Estado | Documentos | Nota |
|---|---|---|
| **VIGENTE** | `13-PIVOTE-NATIVO.md`, `14-3D-Y-RENDERIZADO.md`, `15-QT3D-EN-HAIKU.md`, `16-3D-AVANCE-INVESTIGACION.md`, `18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md`, `23-LECCIONES-VERIFICADAS.md`, `MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md`, `CONTRATOS-IDE-MOTOR.md`, `ARQUITECTURA-PLUGINS.md`, `GENIO-ENTORNO.md`, `MVP-BASE-MINIMA.md` (v2) | Fuente de verdad activa para diseñar y construir. |
| **VIGENTE PARCIAL** | `19-EXPECTATIVAS-PRODUCTO-Y-PYTHON.md` (sus requisitos R1–R16 siguen mandando; el resto es contexto), `21-PLANOS-ANTES-DE-CODIFICAR.md` (la lista de decisiones abiertas sigue viva) | Consultar solo las secciones vigentes indicadas. |
| **SUPERADO** | `12-DECISION-RENDERIZADO.md` (por `13`), `docs/SPEC-GUI-HAIKU.md` (por `18` + `19` + `MVP v2`), `PLAN-ANTIGRAVITY.md` (por `PLAN-GUI-V2-ANTIGRAVITY.md`), `CRITICA-PLAN-BUILDBOX-ANTIGRAVITY.md` (por `OPINION-PLAN-BUILDBOX-ANTIGRAVITY.md`), `20-PLAN-TRABAJO-HAIKU-ONLY.md` (por `MVP-BASE-MINIMA.md` v2) | Conservados solo por historial; llevan aviso `SUPERADO` en la cabecera. |
