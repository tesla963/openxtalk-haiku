# Mapa de Decisiones del Proyecto (`openxtalk-haiku-base`)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (consolidado desde los planos vigentes)
- **Propósito:** índice rápido de **todas las decisiones cerradas** y **decisiones abiertas/pendientes de OK de jorge**, con fecha, responsable y documento fuente, para que ningún agente reabra discusiones cerradas ni improvise sobre decisiones pendientes.

---

## 1. Decisiones cerradas (mandan hoy)

| ID | Fecha | Quién | Decisión | Documento fuente |
|---|---|---|---|---|
| **D1** | 2026-11-30 | jorge | Plataforma objetivo: **Haiku OS x86_64** (en lugar de portar a Linux/Windows). | `plan/HISTORIA.md` |
| **D2** | 2026-12-02 | jorge / verificación | Licencia **GPLv3** (irrevocable; todo código nuevo entra bajo GPLv3). | `plan/HISTORIA.md` |
| **D3** | 2026-12-02 | jorge | Capa gráfica del motor basada en **`MCPlatform*`** (16 + 8 métodos, imitando macOS `mac-*.mm`), no `MCScreenDC` legado (115 métodos). | `plan/docs/gui/P0-ANTIGRAVITY.md` |
| **D4** | 2026-12-02 | jorge | **Pivote nativo:** el IDE usa **widgets 100 % nativos de Haiku** (Be API pública: `BGroupView` + `BButton`, sin `BToolBar`, sin Skia en la edición Haiku). | `plan/docs/gui/13-PIVOTE-NATIVO.md`, `MVP-BASE-MINIMA.md` |
| **D5** | 2026-12-03 | jorge | **Paridad funcional con Buildbox 3**, excepto exportación a móviles/web/tiendas (descartada explícitamente). | `plan/docs/gui/18-PLAN-IMPLEMENTACION-BUILDBOX-EN-OXT-B.md` |
| **D6** | 2026-12-03 | jorge | **Física dentro del motor con Bullet 3.17** (rígidos, restricciones, soft body, `btIDebugDraw`), paso fijo. Compilar **siempre con `-DBT_USE_DOUBLE_PRECISION`** en HaikuPorts. | `plan/docs/F0A-BULLET-SONDA.md` |
| **D7** | 2026-12-03 | jorge / Lisa | **Visor 3D con Qt3D 6.10.3** en proceso aislado (`oxt-3d-worker`) por memoria compartida `create_area`/`clone_area`. | `plan/docs/gui/15-QT3D-EN-HAIKU.md`, `CONTRATOS-IDE-MOTOR.md` |
| **D8** | 2026-12-03 | Lisa / verificación | **Python como goma (puente propio G2)** sin PySide6 (bloqueado por `llvm17_clang`); incluye capacidades de gráficas y edición/generación de video. | `plan/docs/gui/15-QT3D-EN-HAIKU.md`, `19-EXPECTATIVAS-PRODUCTO-Y-PYTHON.md` |
| **D9** | 2026-12-03 | jorge | **Genio 6.0.2-3** como IDE de desarrollo en Haiku (abriendo solo la carpeta del IDE, no el build de 2,8 GB). | `plan/docs/gui/GENIO-ENTORNO.md` |
| **D10** | 2026-12-03 | jorge | **Accesibilidad OBLIGATORIA:** jorge tiene ambliopía (ojo vago) y opera **100 % por atajos de teclado**; toda función del IDE debe ejecutarse sin ratón. | `plan/docs/gui/MVP-BASE-MINIMA.md`, `plan/AGENTES.md` |
| **D11** | 2026-12-03 | jorge | **Hardware de medición:** la **ThinkPad P53 con Haiku nativo** es la única fuente válida de FPS; su puesta a punto la gestiona jorge en su propia sesión, no forma parte de este plan. | `plan/ESTADO.md`, `plan/docs/ENTORNO.md` |
| **D12** | 2026-12-03 | jorge | **Plugins de terceros (R16)** incluidos en los planos del edificio (Python + Temas en v1, Add-ons C++ `.so` en v1.1, LCB en v2). | `plan/docs/gui/ARQUITECTURA-PLUGINS.md` |
| **D13** | 2026-12-03 | jorge | **Repositorio único privado:** `tesla963/openxtalk-haiku-base` (`main` = árbol GUI moderna `mac-*.mm`, `haiku-server-port` = port `53a923d3`, `plan/` = planos, `upstream` = `SethMorrowSoftware/OpenXTalk-Beyond`). El repo viejo `openxtalk-haiku` queda archivado. | `EMPEZAR-AQUI.md`, `plan/docs/PROTOCOLO-REPOSITORIO.md` |
| **D14** | 2026-12-03 | jorge | **Reparto de trabajo:** Antigravity propone e implementa; Lisa verifica en máquina, aporta y mantiene el plan. Trabajamos sin esperar a Claude. | `plan/AGENTES.md` |
| **D18** | 2026-12-05 | jorge | **Se retira Claude del plan y entra Grok Build como Implementación B** (agente de Orca, `xai-org/grok-build`). Ver sección `D-2026-12-05`. | `plan/AGENTES.md` |
| **D15** | 2026-12-03 | jorge | **Backend gráfico `MCPlatform*` entra al MVP (Opción A):** criterio innegociable B2 = programa xTalk de 2 líneas que abre una ventana real de Haiku y escribe «hola». | `plan/docs/EXPEDIENTE-BACKEND-GRAFICO.md`, `BACKEND-GRAFICO-HAIKU.md` |
| **D16** | 2026-12-03 | jorge | **Sustitución de GENTLE:** eliminar GENTLE 97 (no comercial / GPLv2) reemplazándolo en `lc-compile` por **GNU Bison 3.8.2 + Flex 2.6.4 + C++17 (GPLv3)** (previa prueba de 1 día). | `plan/docs/EXPEDIENTE-LICENCIAS.md`, `PLAN-SUSTITUCION-GENTLE.md` |
| **D17** | 2026-12-03 | jorge | **Editor de escenas externo en Blender:** no se construye editor de escenas propio (caen Timeline, NodeGraph e Inspector 3D completo). Flujo `Blender → glTF + sidecar .oxp → Haiku`. | `plan/docs/PIPELINE-BLENDER-OXP.md` |
| **D18** | 2026-12-03 | jorge | **Dos niveles de plugins aprobados:** (a) plugin de terceros aislado con permisos; (b) módulo de primera parte de confianza compartiendo la misma API pública. | `plan/docs/gui/ARQUITECTURA-PLUGINS.md` |

---

## 2. Decisiones propuestas / abiertas (pendientes de OK de jorge)

| ID | Tema | Propuesta actual | Estado | Fuente |
|---|---|---|---|---|
| **P1** | **Ubicación del código del IDE y `oxt_ide_bridge.h`** | Dentro de este mismo repo (`tesla963/openxtalk-haiku-base`), rama **`haiku-ide`**, carpeta **`ide-haiku/`** (misma licencia GPLv3 y sincronizado con el puente del motor). | *Propuesta de Lisa, pendiente de OK de jorge* | `plan/AGENTES.md` |
| **P2** | **Backend gráfico `MCPlatform*` dentro del MVP** | Incorporar el backend gráfico nativo de Haiku (`MCPlatform*` + superficie `BView`) al alcance del MVP para que un programa OXT abra su propia ventana, y decidir si se construye antes o después del módulo de física Bullet. | *Abierta (siguiente decisión crítica)* | `plan/ESTADO.md` §3 y §5 |
| **A1** | **Alcance mínimo del MVP** | `MVP-BASE-MINIMA.md` v2 (16 funciones, 4 zonas, 9 criterios `MVP-1..MVP-9`, 100 % teclado, autoguardado 60 s, 2 proyectos `.oxp`, 10,5 días). | *Propuesta de Antigravity, evaluada por Lisa, pendiente de OK final* | `plan/docs/gui/MVP-BASE-MINIMA.md` §10 |
| **A2** | **Stacks legacy vs `.oxp`** | Solo `.oxp` JSON v1 en el IDE v1; scripts `.lc` existentes siguen ejecutándose vía `oxt-cli`. | *Propuesta de Antigravity, pendiente de OK* | `plan/docs/gui/MVP-BASE-MINIMA.md` §10 |
| **A3** | **Idioma inicial del GUI** | Español de salida, con cadenas aisladas en tabla lista para `BLocale`/`BCatalog`. | *Propuesta de Antigravity, pendiente de OK* | `plan/docs/gui/MVP-BASE-MINIMA.md` §10 |
| **A4** | **Prioridad primera entrega: física vs tours** | Física primero (corre ya en la VM); tours al cerrar medición F0b en P53. | *Propuesta de Antigravity, pendiente de OK* | `plan/docs/gui/MVP-BASE-MINIMA.md` §10 |
| **A5** | **v1 sin Mapa mental ni Lógica visual** | Fuera del MVP (entran en `G8`/`F4`); las reglas siguen funcionando en `escena.json`. | *Propuesta de Antigravity, pendiente de OK* | `plan/docs/gui/MVP-BASE-MINIMA.md` §10 |
| **F0b** | **Puerta de decisión Qt3D vs Plan B (`BGLView`)** | Medir FPS reales de Qt3D en la ThinkPad P53 con Haiku nativo; si falla o rinde mal, activar Plan B (`BGLView` + `assimp`). | *Pendiente de medición en P53* | `plan/docs/gui/15-QT3D-EN-HAIKU.md` |


## D-2026-12-03b · El backend gráfico del motor entra al MVP

**Decisión (jorge):** opción A. El MVP incluye la capa gráfica de Haiku para el motor
(`MCPlatform*`, 16 métodos de ventana + 8 de superficie, imitando macOS).
**Motivo:** sin ella no se cumple la meta 1 («OpenXTalk funcionando en Haiku con su GUI»);
lo planificado sería un editor de escenas al lado del motor.
**Criterio:** un programa xTalk de dos líneas abre una ventana de Haiku y escribe «hola».
**Coste:** +2–3 semanas, en paralelo al editor y a la física.
**Documento:** `plan/docs/EXPEDIENTE-BACKEND-GRAFICO.md`.


## D-2026-12-03c · El editor de escenas es Blender, externo (no plugin)

**Decisión (jorge):** la autoría de escenas se hace en **Blender, como herramienta externa**. No se construye
editor de escenas propio ni como plugin ni como módulo.

**Consecuencias:**
- El producto en Haiku es **runtime + IDE** (ejecuta y muestra escenas), no editor visual de escenas.
- Hace falta un **exportador de Blender** (add-on Python) que produzca el formato `.oxp` + assets, y un
  **importador** en el IDE que lo valide y lo cargue.
- Se caen del plan: timeline propio, mapa de nodos, inspector de escena (el mayor coste del GUI).
- Aceptado conscientemente: **Blender no corre en Haiku**; la autoría ocurre fuera y el resultado viaja al Haiku.

**Pendiente de diseño:** `plan/docs/PIPELINE-BLENDER-OXP.md` (encargado a Antigravity).


## D-2026-12-03d · Dos niveles de plugin (aprobado)

**Decisión (jorge):** se distinguen y se aceptan dos niveles:
1. **Plugin de terceros** — aislado, con manifiesto y permisos, no puede tumbar el IDE.
2. **Módulo de primera parte** — empaquetado con el producto, de confianza, misma API pública.

Ambos usan la misma API de extensión; la diferencia es el nivel de confianza y de permisos.


## D-2026-12-05 · Sale Claude, entra Grok Build como Implementación B

**Decisión (jorge):** se retira **Claude** del plan de agentes —figuraba como «Implementación B, aún no incorporado» y nunca llegó a operar— y en su lugar entra **Grok Build** (`xai-org/grok-build`, Apache-2.0, Rust, 28.132 ★), ejecutado como agente dentro de **Orca**.

**Razones, con la evidencia que había sobre la mesa (sesión del 2026-12-05, 19:35):**

| Benchmark (Vals AI, harness uniforme, 2026-12-02) | Resultado |
|---|---|
| SWE-bench Verified — Claude Opus 5 | 97,00 % · US$1,29/tarea |
| SWE-bench Verified — Grok 4.6 | 95,60 % · US$0,78/tarea |
| Terminal-Bench 4.0 — Claude Fable 5.2 / Opus 5.5 | **65,15 %** · US$12–14/tarea |
| Terminal-Bench 4.0 — Grok 4.7 | **28,79 %** · US$18,01/tarea |

La decisión **no** se apoya en que Grok sea mejor modelo: en tareas de terminal encadenadas es la mitad y cuesta más por tarea. Se apoya en el **harness**: skills en `SKILL.md` (formato portable, el mismo de Hermes), plugins, hooks `PreToolUse`/`PostToolUse`, subagentes, checkpoints y ACP; Orca lo trata como chat estructurado, y la suscripción (Plus US$8 / Premium US$30) convierte el costo marginal en fijo dentro de la cuota.

**Consecuencias:**

- **Grok no es el implementador principal de tareas largas.** Su sitio: explorar un árbol de 1.534 `.cpp`, mapear `MCPlatform*`, revisar diffs, generar documentación y planos, y atacar tareas cortas y bien acotadas. La implementación profunda sigue en Antigravity.
- **Credencial medible:** `XAI_API_KEY` para workers en paralelo y modo headless; `grok login` (bolsillo semanal) solo para uso interactivo, porque no permite atribuir costo.
- **Contexto obligatorio:** Grok recibe `AGENTES.md`, `ESTADO.md`, `DECISIONES.md` y la skill del proyecto antes de escribir una línea. No conoce Haiku ni xTalk.
- **Verificación intacta:** todo diff de Grok lo revisa Lisa y se prueba en la máquina Haiku; su autoinforme no es prueba.
- **No se toca el producto:** el *xTalk MCP Bridge* que permite a Claude trabajar sobre stacks sigue siendo una función del IDE para usuarios; esta decisión solo cambia el **equipo de agentes del plan**, no la funcionalidad del producto.

**Criterio de salida (revisión a 14 días, 2026-12-19):** si menos del **70 % de las entregas de Grok Build pasan la verificación de Lisa sin reescritura**, se retira el agente y se conserva su valor real —los `SKILL.md` y los hooks— para el worker que lo sustituya. La cuota fija no justifica un asiento permanente sin entregas verificables.

**Correcciones aceptadas de Antigravity (verificadas en máquina):** (1) Skia **no** hay que portarla, está vendorizada en `thirdparty/libskia/` y compiló (muro 7 de `HISTORIA.md`); (2) la capa de plataforma imita `mac-*.mm` (`MCPlatform*`), no `dsklnx`/`lnxdc`, y `engine/src/haiku/` ya tiene código. Ver `docs/gui/23-LECCIONES-VERIFICADAS.md` §7.
