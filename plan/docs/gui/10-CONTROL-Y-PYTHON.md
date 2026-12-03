# CONTROL POR AGENTE Y PYTHON — diseño para OpenXTalk-Beyond en Haiku

**Pregunta de jorge (2026-12-02):** que OpenXTalk-Beyond se pueda manejar por **API, CLI o MCP**, para que un
agente Hermes haga programas para Haiku; y si se le puede **incorporar Python**, y de qué forma.

## 1. Qué trae ya el motor (verificado en el árbol)

| Pieza | Archivo | Estado |
|---|---|---|
| **Modo servidor / CGI** | `mode_server.cpp`, `srvmain.cpp`, `srvcgi.cpp`, `srvdebug.cpp`, `exec-server.cpp` | ✅ existe, y **ya lo compilamos**: `server-community` ejecuta `.lc` |
| Automatización del IDE en macOS/Windows | `dskmac.cpp` (AppleScript/VBScript) | ❌ **no aplica a Haiku**: no hay AppleScript ni VBScript |
| Canal de control tipo socket/JSON | — | ❌ **no existe**: `control.cpp` es de controles de UI (scrollbars), no de IPC |
| Extensiones nativas | `libexternal`, `*.lcb` (Builder) | ✅ existe la vía moderna para añadir capacidades |

**Conclusión:** no hay una API lista que podamos «encender». Hay que construir la capa de control, y el
hecho de que `oxt-server` ya corra scripts significa que **la mitad del trabajo está hecha**.

## 2. Las tres caras, y cuál conviene

| Cara | Qué es | Coste | Para qué |
|---|---|---|---|
| **CLI** (`oxt-cli` / `oxt-server`) | Ejecuta `.lc`, devuelve texto y códigos de salida | **bajo** (ya casi) | generar y probar programas en lote, desde SSH |
| **API local** (JSON-RPC sobre socket) | Habla con el **IDE en marcha**: pila actual, insertar objeto, leer error | medio | lo que necesita estado: el editor abierto |
| **MCP** (stdio) | Herramientas tipadas con esquema: `create_stack`, `add_button`, `run_script`, `build_standalone` | bajo, **encima del CLI** | **es la que habla el agente Hermes** |

### Recomendación (orden de construcción)

1. **CLI primero.** Es el cimiento, se prueba en una terminal, funciona por SSH y no depende de nada.
2. **MCP después, como envoltorio del CLI.** El agente no necesita «una API bonita»: necesita **herramientas
   con nombre, parámetros y resultado verificable**. MCP aporta eso, y por stdio no abre puertos.
3. **API sobre socket sólo para el IDE abierto.** Es la única que necesita el motor corriendo con ventana.

> Para un agente Hermes, **MCP sobre CLI** es la mejor: descubre herramientas, recibe errores
> estructurados, y todo lo que hace se puede repetir a mano en la terminal para verificarlo. Una API sin
> CLI deja al agente sin forma de comprobar nada.

## 3. Python: cuatro maneras y su precio

| Ruta | Qué es | Coste | Riesgo |
|---|---|---|---|
| **A. `shell()` desde el script** | el programa llama a `python3` y lee la salida | **horas** | tipos pobres; sin estado |
| **B. Python como constructor** | el agente escribe `.lc` y un script de Python arma, ejecuta y prueba con el CLI | **días** | ninguno (fuera del motor) |
| **C. Worker en Python + JSON** | proceso aparte; el script llama `py.call("f", args)` y habla JSON por stdio | **semanas** | medio: hay que diseñar el protocolo |
| **D. Embeber CPython** (enlazar `libpython`) | intérprete dentro del motor | **meses** | alto: el GIL contra el bucle del motor, hilos, cierres sucios |

### Recomendación

- **A y B ahora**: dan valor esta semana, cero riesgo, y son suficientes para que un agente genere
  programas. En Haiku hay **Python 3.14 nativo**, así que no hay que portar nada.
- **C cuando aparezca una necesidad real** (por ejemplo, que un programa generado use librerías de Python
  desde dentro). Diseño limpio: proceso aparte, JSON, sin tocar el motor.
- **D sólo si C no alcanza.** Embeber Python en un motor con su propio bucle de eventos es una fuente
  histórica de cuelgues, y no lo necesitamos para las metas 1 y 2.

**Licencias:** Python (PSF) es compatible con GPLv3, así que embeberlo sería legal; el problema es técnico,
no jurídico.

## 4. Cómo encaja con el plan

Esta capa es **independiente de la GUI**: se puede construir **mientras** se diseña la interfaz. Y es
justamente lo que convierte a OpenXTalk-Beyond en algo que un agente puede usar: generar, ejecutar,
verificar y empaquetar sin tocar el ratón.

| Fase | Entregable |
|---|---|
| 1 | `oxt-cli` con subcomandos (`run`, `new`, `add`, `build`) sobre el `server-community` que ya existe |
| 2 | Servidor **MCP** que envuelve esos subcomandos |
| 3 | Socket JSON-RPC para el IDE abierto |
| 4 | Worker de Python (ruta C) si hace falta |

## 5. Pregunta abierta para la mesa del 11

¿La capa de control entra en el plan de la GUI (mismo backend, misma ronda) o va como frente separado con
su propio hito? Mi voto: **frente separado**, porque no depende de `BWindow` y puede avanzar en paralelo.
