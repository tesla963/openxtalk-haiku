# Arquitectura — ¿El Editor de Escenas debe ser Plugin, Módulo Interno o Programa Aparte?

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (respuesta a la pregunta arquitectónica de jorge)
- **Contexto:** el núcleo incluye el backend gráfico (`B0–B4` en curso, `plan/docs/BACKEND-GRAFICO-HAIKU.md`); el editor de escenas completo es fase posterior al MVP.
- **Referencias:** `plan/docs/gui/ARQUITECTURA-PLUGINS.md`, `plan/docs/gui/CONTRATOS-IDE-MOTOR.md` (B1–B4), `plan/docs/EXPEDIENTE-LICENCIAS.md`.

---

## 1. Respuesta directa: ¿plugin, módulo interno o programa aparte?

**Veredicto: módulo de primera parte (desacoplado dentro de `OxtIDE`, bajo GPLv3), NO plugin de terceros ni programa aparte.**

| Criterio | (A) Plugin de terceros (aislado) | **(B) Módulo de primera parte (`ide-haiku/modules/scene-editor/`)** *(recomendado)* | (C) Programa aparte (vía CLI/MCP) |
|---|---|---|---|
| **Latencia Visor 3D (`area_id` + Bullet)** | Alta / forzada: la API v1 es Python NDJSON, no comparte `BBitmap`/`BView` directo | **Mínima (0 copias):** comparte `area_id` de `oxt-3d-worker` y `LockLooper` (`0,001 ms`) | Media: requiere otro `area_id` o ventana separada |
| **Experiencia 100 % teclado (ambliopía)** | Limitada por slots de terceros | **Óptima:** una sola ventana `BWindow`, un solo mapa de atajos (`Alt+1..4`, `F5..F10`) | **Mala:** dos ventanas/procesos compitiendo por foco de teclado |
| **Undo/Redo + `.oxp` + autoguardado** | Exige exponer toda la transaccionalidad del documento por ABI estable | **Directa:** usa `B1` (`oxt_ide_bridge.h`) y comparte el historial único del IDE | Duplicación de estado entre dos procesos |
| **Acoplamiento con el núcleo** | Bajo, pero obliga a congelar una ABI gigante antes de tiempo | **Bajo y limpio:** usa `B1` + `OxtSlotRegistry` + `OxtCommandRegistry`, pero se compila junto con `OxtIDE` | Desacoplamiento total |
| **Licencia** | GPLv3 si es `.so` en proceso; libre si es proceso externo | **GPLv3** (mismo paraguas que el motor y el IDE) | Puede tener otra licencia si habla solo por CLI/MCP |

---

## 2. ¿Alcanza la API de `ARQUITECTURA-PLUGINS.md` o el editor la desborda?

**La desborda claramente.** `ARQUITECTURA-PLUGINS.md` está diseñada para **extender** el IDE (añadir un comando, un panel auxiliar, un nodo Brainbox, un sensor físico, un importador o un filtro de video), no para **construir el espacio de trabajo central** del editor.

| Requisito del Editor de Escenas | ¿Lo cubre `ARQUITECTURA-PLUGINS.md` v1? | Qué faltaría si el editor fuera plugin de terceros |
|---|---|---|
| **Modelo de documento (`.oxp`, dirty state, autoguardado 60 s, BFS)** | Parcial (solo lectura/escritura vía B1 y metadatos en `_ext`) | Propiedad del ciclo de vida Abrir/Guardar/Recuperar/Cerrar del documento raíz |
| **Paneles (Árbol + Inspector + Consola + Timeline)** | Parcial (`OxtSlotRegistry` da 1 panel auxiliar) | Coordinación multi-panel sincronizada (selección múltiple compartida entre Árbol, Visor 3D, Inspector y Timeline) |
| **Viewport 3D (`oxt-3d-worker` por `area_id`)** | **No** (v1 de plugins es Python NDJSON) | Exponer `BView` nativo + `area_id` + eventos de ratón/teclado a 60 FPS por ABI C++ |
| **Telemetría Bullet (`200 Hz` / paso `5 ms`)** | Parcial (eventos NDJSON) | Lectura binaria directa de transformaciones sin serializar JSON 200 veces por segundo |
| **Deshacer/Rehacer transaccional** | **No** | Transacciones compuestas (ej. arrastrar un gizmo 60 frames = 1 sola acción de Undo) |

**Conclusión:** forzar al editor de escenas a vivir dentro de la API de plugins de terceros obligaría a cuadruplicar la superficie de la ABI antes de tener una sola escena funcionando.

---

## 3. Dos niveles distintos (no mezclarlos)

| Nivel | Qué es | Confianza y aislamiento | Qué entra aquí |
|---|---|---|---|
| **(a) Plugin de terceros** | Extensión instalada por el usuario (`add-ons/OXT/`), con manifiesto y permisos declarativos | **No confiable por defecto:** aislado (subproceso Python `pgid` o cuarentena), revocable | Nodos Brainbox nuevos, sensores de laboratorio (péndulo, osciloscopio), importadores `.stl`/`.ply`, exportadores LaTeX, filtros de video, temas de alto contraste |
| **(b) Módulo de primera parte** | Componente modular empaquetado con `OxtIDE` (`ide-haiku/modules/`), que consume `B1` y `OxtSlotRegistry` | **De confianza (compilado y probado con el IDE):** acceso directo a `BView`/`area_id` y transacciones Undo | **El Editor de Escenas 3D/Física**, el Timeline (`G6`), el editor de Lógica/Mapa mental (`G8`), el espacio de Video (`G7`) |

El editor de escenas cae sin duda en el **nivel (b): módulo de primera parte**. (Es el mismo patrón que usa Blender con sus *workspaces* internos o VS Code con sus *built-in extensions*: arquitectura modular, pero primera parte).

---

## 4. Coste de cada ruta y el riesgo de diseñar editor + API de plugins a la vez

| Ruta | Coste extra de arquitectura (`supuesto`) | Riesgo principal |
|---|---|---|
| **Módulo de primera parte** (`ide-haiku/modules/scene-editor/`) | **+0 días** (reutiliza `B1`, `OxtCommandRegistry` y `OxtSlotRegistry` del MVP) | Bajo: modular en código sin congelar una ABI externa prematura |
| **Plugin de terceros estricto** | **+2 a 3 semanas** diseñando y manteniendo una ABI C++ binaria estable (`liboxt_plugin_abi.so`) | **Muy alto:** diseñar el editor y la API de plugins a la vez genera retrabajo constante; cada cambio en Inspector, Timeline o gizmos rompe la ABI |
| **Programa aparte (CLI/MCP)** | **+1,5 a 2 semanas** de sincronización de estado, ventana doble y protocolo de foco | **Alto en UX:** rompe la operación fluida 100 % por teclado en una sola ventana |

---

## 5. Consideración legal para jorge (GPLv3 vs licencia separada)

- **Cargado dentro del proceso de `OxtIDE` (módulo de primera parte o plugin `.so` con `dlopen`):** al compartir espacio de direcciones y estructuras con código GPLv3, forma una obra combinada bajo **GNU GPL v3** (+ `LICENSE-EXCEPTION.md`).
- **Programa aparte hablando solo por CLI / MCP / pipes:** corre en otro proceso mediante un protocolo documentado (`oxt-cli` / JSON-RPC), por lo que **podría tener otra licencia** (incluso comercial cerrada) sin violar GPLv3.
- **Cuál conviene y por qué:** dado que jorge ya decidió en `plan/docs/EXPEDIENTE-LICENCIAS.md` que **todo el producto quedará bajo el paraguas único GPLv3 + `LICENSE-EXCEPTION.md` y será público**, separar el editor en otro proceso solo por licencia **no aporta ventaja legal** y sí empeora latencia, foco de teclado y mantenimiento. Conviene **módulo de primera parte GPLv3** dentro de `OxtIDE` (y mantener `oxt-cli` / MCP abiertos para que agentes Hermes o herramientas externas de terceros sí puedan operar desde fuera con cualquier licencia).

---

## 6. Recomendación final y orden de trabajo

> **Recomendación en una frase:** construye el editor de escenas como **módulo de primera parte (GPLv3)** montado sobre `B1` y `OxtSlotRegistry` dentro de `OxtIDE`, y reserva los **plugins de terceros** para extender el editor (nodos, sensores, importadores, video), no para sustituirlo.

### Orden de trabajo propuesto
1. **Ahora (en curso):** cerrar **B0–B2** del backend gráfico del motor (*ventana real de Haiku con «hola»*) y ejecutar la **prueba de 1 día de GENTLE** (`plan/pruebas/lcb-spike/`).
2. **Siguiente:** completar **B3–B4** (dibujo del motor + eventos) y cerrar el **MVP base** con `OxtCommandRegistry` y `OxtSlotRegistry` ya en su sitio.
3. **Post-MVP (fase de editor):** construir el **Editor de Escenas** como módulo de primera parte en `ide-haiku/modules/scene-editor/` consumiendo únicamente `B1`, `B2` (`area_id`) y los registros del MVP.
4. **Extensibilidad a terceros:** con el editor funcionando en la práctica, abrir la **API de plugins de terceros** (Python B3 + Temas primero; add-ons C++ `.so` después) extrayendo solo los puntos de extensión que ya estén probados y estables.
