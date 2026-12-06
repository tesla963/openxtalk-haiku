# Grok Build y los repositorios del GUI — versión consolidada

- **Fecha:** 2026-12-05
- **Origen:** opinión de **Antigravity** (`~/.hermes/work/haiku-kn/OPINION-GROK-OXT-2026-12-05.md`, 10.927 B) revisada y verificada por Lisa contra el árbol y la API de GitHub.
- **Decisión que implementa:** **D18** (`docs/DECISIONES.md`). La opinión la llamó «D19»; la numeración válida es D18.
- **Estado:** cerrada la decisión; **no** activada todavía (falta clon, skills y hooks).

---

## 1 · Veredicto sobre el cambio Claude → Grok Build: **PARCIAL**

| A favor (fundado) | En contra (infundado si se ignora) |
|---|---|
| Harness Apache-2.0 con `SKILL.md`, hooks `PreToolUse`/`PostToolUse`, checkpoints, subagentes y ACP en Orca | Terminal-Bench 4.0: **28,79 %** frente a **65,15 %** de Claude, y **US$18,01 vs US$12–14** por tarea |
| Cuota fija en suscripción (Plus US$8 / Premium US$30) | Falla ~7 de cada 10 tareas encadenadas de terminal; deja parches a medio compilar |

**Conclusión operativa:** Grok Build entra, pero **no como implementador de horizonte largo**. Su carril son tareas de 1–3 pasos donde rinde 95,60 % (SWE-bench): diffs locales, revisión cruzada, pruebas unitarias y scripts.

---

## 2 · Repositorios: lista final

| Repo | ★ (API, 2026-12-05) | Licencia | Veredicto | Uso concreto |
|---|---:|---|---|---|
| `haiku/haiku` | 2.397 | MIT y otras | **Se queda** | Contratos de `BWindow`, `BView`, `BBitmap`, `BFont`; tests como especificación |
| `haikuports/haikuports` | 552 | MIT | **Se queda** | Recetas y parches de Qt6, Bullet, SDL2, Blender; mapa de lo ya resuelto |
| `xai-org/grok-build` | 28.132 | Apache-2.0 | **Se queda** | Harness del worker: skills, hooks, checkpoints, ACP |
| `Genio-The-Haiku-IDE/Genio` | 83 | **MIT** (verificado) | **Se añade** | Referencia real de app Haiku compleja: `BSplitView`, `BOutlineListView`, `clangd`, `libgit2`, `makefile-engine` |
| `ocornut/imgui` | 77.382 | MIT | **Descartado** | Mete SDL2+GL en un IDE 100 % Be API (D4) y no es operable 100 % por teclado (D10) |
| `mirror/scintilla` | 191 | HPND | **Descartado** | Resuelve un editor que ya no construimos: se adoptó Genio |
| `github/spec-kit` | 153.990 | MIT | **Descartado** | Duplica el flujo expediente → plan → contrato que ya funciona |
| `pbakaus/impeccable` | 122.555 | Apache-2.0 | **Marginal** | Solo para el standalone HTML5 y la documentación web (116 HTML frente a 1.534 `.cpp`) |

Nota honesta: **Genio no cumple el criterio de «muchas estrellas»** (83). Se queda por pertinencia —es *el* IDE de Haiku—, no por popularidad.

---

## 3 · Correcciones técnicas verificadas en máquina

| Creencia inicial | Realidad comprobada |
|---|---|
| «Skia hay que portarla desde HaikuPorts» | **Falso.** Está vendorizada en `thirdparty/libskia/` (20 MB) y compiló: 1.361 objetos, 34 `.a` (`HISTORIA.md`, muro 7). Se usa temporalmente en B3 y se retira en F2 (D4). |
| «La capa imita `dsklnx.cpp`/`lnxdc.cpp`» | **Falso.** El molde es `mac-*.mm` (`MCPlatform*`, 16 + 8 virtuales). `engine/src/haiku/` ya tiene `haiku-window.cpp`, `haiku-surface.cpp` y `haiku-platform.cpp`. |
| «ImGui sirve de inspector» | **No.** Inspector alternativo: `BWindow` nativo (`BOutlineListView` + `BColumnListView`) y `oxt-cli inspect --json`, ambos 100 % teclado. |

Detalle completo en `docs/gui/23-LECCIONES-VERIFICADAS.md` §3 y §7.

---

## 4 · Cuatro frentes con ownership por ruta

| Frente | Dueño | Rutas de su propiedad | Regla |
|---|---|---|---|
| 1 · Backend gráfico del motor (B0–B4) | Antigravity | `engine/src/haiku/*`, target GUI `.gyp` | Exclusivo; nadie más edita ahí |
| 2 · Física Bullet | Antigravity o subagente | `engine/src/physics/*`, `plan/pruebas/bullet_*` | `-DBT_USE_DOUBLE_PRECISION` |
| 3 · Revisión, tests y tooling | **Grok Build** | `tools/blender/oxt_blender_exporter/*`, tests `.oxp`, revisión de diffs | **Solo lectura** sobre `engine/` |
| 4 · Integración y verificación | Lisa | `main`, `ESTADO.md`, `DECISIONES.md`, VM/P53 | Única que integra y mide |

Ningún agente comparte directorio de trabajo con otro: clon propio `~/.hermes/work/oxt-base-grok`.

---

## 5 · Aportes de Antigravity que se adoptan

1. **Hooks `PreToolUse` como guardián:** bloquean `git push origin main`, ediciones fuera del ownership y commits con secretos.
2. **`plan/skills/` compartido** entre Hermes, Antigravity y Grok Build: una sola fuente para `-DBT_USE_DOUBLE_PRECISION`, `BLENDER_EXTERN_DRACO_LIBRARY_PATH`, accesibilidad 100 % teclado y prohibición de `BToolBar`.
3. **Genio y `haiku/src/apps/stylededit` como referencia de widgets** (`BLayoutBuilder`, `BSplitView`, `Alt+*`) en lugar de ImGui o Scintilla.
4. **DeepSeek V4 Flash como worker de triaje** (US$0,01/tarea, 88,8 % SWE-bench) si Grok agota cuota en tareas repetitivas: generar casos `.oxp` inválidos, revisar 159 `.lcb`, auditar cabeceras.
5. **Inspector dual sin dependencias:** `--dump-tree` / `oxt-cli inspect --json` más `OxtInspectorWindow` nativo (~150 líneas C++).
6. **Clon dedicado obligatorio** para Grok, desde el día 1.

---

## 6 · Riesgos y mitigaciones

| Riesgo | Mitigación |
|---|---|
| Grok falla en loops largos de compilación en Haiku y quema cuota | Regla dura en `AGENTES.md`: solo tareas acotadas; B0–B4 siguen en Antigravity |
| Grok sigue la premisa errónea (`dsklnx`, portar Skia, ImGui) | Inyectar `DECISIONES.md`, `BACKEND-GRAFICO-HAIKU.md` y `23-LECCIONES-VERIFICADAS.md` en su skill de arranque |
| Choque de ramas con un tercer actor | Clon separado, prefijo `grok/*`, hook que bloquea `main` |
| Inflar el IDE rompiendo D4/D10 | ImGui y Scintilla fuera; inspector nativo o CLI |
| Ilusión de «dos implementadores iguales» | Carril rápido: A avanza B0–B2 sin esperar revisiones; Grok revisa en paralelo sobre ramas ya empujadas |
| Quedar atados sin valor real | Revisión a 14 días: < 70 % de entregas útiles → se revierte conservando `SKILL.md` y hooks |

---

## 7 · Qué falta para activarlo

- [ ] Crear `~/.hermes/work/oxt-base-grok` (clon propio, rama `grok/bootstrap`).
- [ ] Crear `plan/skills/` con `haiku-vm-rules/SKILL.md` y `oxt-arquitectura/SKILL.md`.
- [ ] Escribir `.grok/hooks` con las dos prohibiciones (`push` a `main`, rutas fuera de ownership).
- [ ] Verificar la credencial: `XAI_API_KEY` para paralelo/headless; `grok login` solo interactivo.
- [ ] Primera tarea de prueba: revisión del diff de `tools/blender/oxt_blender_exporter` (ya escrito, pendiente de luz verde).

**Orden de arranque, sin desviar:** cerrar **B0–B2** de `MCPlatform*`. Grok entra después, sobre ramas ya empujadas, no antes.

---

## 8 · Recomendación final (textual de Antigravity)

> Integra Grok Build por su harness (`SKILL.md` + hooks + cuota fija) solo para tareas acotadas de alto acierto (revisión cruzada, tests y tooling Python), descarta ImGui/Scintilla/`spec-kit` en favor de `haiku/haiku` + `Genio`, y mantén intacto el foco en cerrar `MCPlatform*` (B0–B2) sin desviar el plan hacia `dsklnx` ni Skia nuevo.
