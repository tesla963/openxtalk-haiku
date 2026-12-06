# OpenXTalk-Beyond en Haiku OS — planos del proyecto

**Repositorio privado unificado (`tesla963/openxtalk-haiku-base`).** Contiene el árbol de OpenXTalk-Beyond con la GUI moderna (`main`), la rama del port a Haiku (`haiku-server-port`, commit `53a923d3`), y esta carpeta `plan/` con **todo lo que sabemos, lo que decidimos y lo que medimos**.

> Si eres un agente de IA recién llegado: lee **este README**, después `ESTADO.md`, después `AGENTES.md`, y luego `HISTORIA.md`. Con eso entiendes el proyecto sin que nadie te lo explique de cero.

---

## 1 · Qué se está construyendo

**OpenXTalk-Beyond** (fork comunitario GPLv3 del motor de LiveCode, C++) ejecutándose de forma **nativa en Haiku OS**, con:

- IDE con **widgets nativos de Haiku** (nada de Skia en la edición Haiku);
- **visor 3D** con Qt3D 6.10.3;
- **física dentro del motor** con Bullet 3.17;
- **Python como goma** para librerías de terceros (gráficas, video, ciencia);
- capacidad de **plugins de terceros**;
- salida: programas ejecutables para Haiku (`.hpkg`).

La meta funcional es **paridad con Buildbox** (editor de juegos sin código) **menos la exportación a móviles, web y tiendas**, que se descartó por decisión del dueño del proyecto.

## 2 · Por qué existe este repositorio

Antes de poner el primer ladrillo, el plano tiene que estar escrito y a la vista de todos. Este repositorio es ese plano: **decisiones, medidas y contratos**, con fecha y evidencia, para que:

1. ningún agente de IA tenga que reconstruir el contexto desde una conversación;
2. cada afirmación se pueda auditar contra una medición;
3. los errores queden registrados junto con su corrección.

## 3 · Cómo está organizado

| Ruta | Qué contiene |
|---|---|
| `README.md` | este documento: qué es el proyecto y cómo leer el repositorio |
| `ESTADO.md` | estado actual: qué está hecho, qué está probado, qué no, y qué sigue |
| `AGENTES.md` | quién hace qué y con qué reglas (jorge, Lisa, Antigravity, Grok Build) |
| `HISTORIA.md` | cronología de lo hecho, con fechas y evidencia |
| `docs/` | documentos de trabajo del proyecto (`ENTORNO.md`, `DECISIONES.md`, `PROTOCOLO-REPOSITORIO.md`, propuesta, spec, build, CLI/MCP, Python, sonda Bullet) |
| `docs/GROK-BUILD-Y-REPOS.md` | **repositorios elegidos y descartados + carril de Grok Build** (consolidado de la opinión de Antigravity) |
| `docs/gui/` | **la mesa de planificación de la GUI**: índice, briefs, MVP, manual de funcionalidad, contratos, plugins, entorno Genio, lecciones |
| `docs/buildbox/` | ingeniería inversa de Buildbox: encargo, informe y notas |
| `pruebas/` | código de las sondas usadas para medir (Qt3D y Bullet) |

Documentos clave, en orden de lectura:

1. `docs/gui/00-INDICE.md` — índice de la mesa de planificación
2. `docs/gui/MVP-BASE-MINIMA.md` — **qué se va a construir primero y qué no**
3. `docs/gui/MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md` — qué hará el IDE, función por función
4. `docs/gui/CONTRATOS-IDE-MOTOR.md` — los cuatro contratos técnicos (motor, worker 3D, Python, formato `.oxp`)
5. `docs/gui/ARQUITECTURA-PLUGINS.md` — extensibilidad de terceros
6. `docs/gui/23-LECCIONES-VERIFICADAS.md` — **trampas medidas**; leer antes de escribir código
7. `docs/gui/PLAN-GUI-V2-ANTIGRAVITY.md` — plan de GUI del agente implementador

## 4 · Lo que NO está aquí (a propósito)

| Excluido | Motivo |
|---|---|
| PDFs y textos extraídos de documentación de Be Inc. | material de terceros con derechos; se citan por nombre de archivo |
| Proyectos `.bbdoc` de Buildbox y sus assets | propietarios; solo se documenta su estructura |
| Llaves, tokens, contraseñas | nunca entran a un repositorio |
| Artefactos de compilación (`.o`, binarios, `.hpkg`) | se regeneran; aquí van las fuentes y las medidas |
| El código del motor OpenXTalk-Beyond y futuro IDE | vive en este mismo repositorio (`tesla963/openxtalk-haiku-base`, GPLv3): `main` = GUI moderna (`mac-*.mm`), `haiku-server-port` = port del motor (commit `53a923d3`); `oxt_ide_bridge.h` y el código del IDE irán en la rama `haiku-ide`, carpeta `ide-haiku/` *(decisión propuesta por Lisa, pendiente del OK de jorge)*. El repo viejo `openxtalk-haiku` queda archivado. |

## 5 · Reglas del proyecto

1. **El trabajo lo hace Antigravity; Lisa verifica y aporta.** Cuando aparece un muro: primero Antigravity, después Lisa, y se itera hasta la solución final.
2. **Nada se borra: se excluye.** Si algo estorba, se mueve a cuarentena y se deja constancia.
3. **Toda afirmación lleva fuente o medición.** Lo que no se midió se marca «supuesto» o «no determinado».
4. **Nada de push a `main`** en los repos de código; ramas separadas y revisión.
5. **El plan es una hoja de ruta, no piedra**: se corrige cuando la realidad lo contradice, y se deja escrito qué cambió y por qué.
6. **Accesibilidad OBLIGATORIA (requisito duro del dueño):** jorge tiene ambliopía (ojo vago) y opera **100 % por atajos de teclado**. Ninguna pantalla o flujo del IDE es aceptable sin operación completa sin ratón.
7. **Hardware de medición de FPS:** la **ThinkPad P53 con Haiku nativo** es la única fuente válida de FPS; su puesta a punto la gestiona jorge en su propia sesión, no forma parte de este plan.
8. **Higiene del repositorio:** ver `docs/PROTOCOLO-REPOSITORIO.md` y `docs/ENTORNO.md`.

## 6 · Estado en una línea

Motor compilado y ejecutando en Haiku (`put 6*7` → `42`), física **verificada** (Bullet, 0,0307 ms/paso), entorno de desarrollo verificado (Genio compila un `BWindow` en 6,955 s), y los planos del MVP cerrados. **Falta el backend gráfico del motor**, que es la pieza que convierte esto en «OpenXTalk en Haiku» y no en «un editor de escenas al lado».

Detalle completo en `ESTADO.md`.
