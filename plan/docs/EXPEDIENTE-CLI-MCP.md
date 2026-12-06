# EXPEDIENTE — CLI + MCP para OpenXTalk-Beyond en Haiku

**Para:** Antigravity · **Ordena:** jorge · **Verifica:** Lisa
**Fecha:** 2026-12-02 · **Prioridad:** alta (frente independiente de la GUI, puede avanzar en paralelo)

## 1. Objetivo

Que un agente (Hermes, Antigravity o Grok Build) pueda **hacer programas para Haiku** con OpenXTalk-Beyond **sin tocar el ratón**: crear, editar, ejecutar, comprobar y empaquetar, todo por comandos y por herramientas MCP.

## 2. Punto de partida (verificado, no supongas otro)

| Hecho | Dato |
|---|---|
| Motor compilado | `/boot/home/oxt-beyond/build-haiku-x86_64/livecode/out/Debug/server-community` (224.073.472 B) |
| Instalado como comando | `/boot/home/config/non-packaged/bin/oxt-server` |
| Prueba que funciona | `oxt-server archivo.lc` con `<?lc put 6*7 ?>` → `42`, `EXIT=0` |
| Ruido conocido | escribe `[pid] Graphic object count = 0` en **stderr** (inofensivo) |
| Modo servidor en el árbol | `mode_server.cpp`, `srvmain.cpp`, `srvcgi.cpp`, `srvdebug.cpp`, `exec-server.cpp` |
| Lo que **NO** hay | API por socket, AppleScript/VBScript, ni herramienta MCP |
| Python en Haiku | **3.14.7 nativo** (úsalo; no hay que portar nada) |

## 3. Alcance de esta ronda

### 3.1 CLI (`oxt-cli`)

Programa en **Python 3** que envuelve al motor. Instalado en `/boot/home/config/non-packaged/bin/oxt-cli`.

| Subcomando | Qué hace | Criterio de aceptación |
|---|---|---|
| `oxt-cli run <archivo.lc>` | ejecuta y devuelve stdout, stderr y código de salida | con `put 6*7` imprime `42` y sale 0 |
| `oxt-cli new <dir>` | crea un proyecto mínimo (carpeta + `.lc` de ejemplo + `README`) | `new` seguido de `run` imprime el saludo del ejemplo |
| `oxt-cli eval "<script>"` | ejecuta un script pasado por argumento | `eval 'put 21*2'` → `42` |
| `oxt-cli check <archivo.lc>` | ejecuta y devuelve solo el código de salida, silenciando el ruido de stderr | 0 si va bien, distinto de 0 si el script falla |
| `oxt-cli objects <archivo.lc>` | ejecuta un script que lista los objetos de la pila | lista con al menos la tarjeta y sus controles |

Reglas del CLI:
- **No** reimplementes el lenguaje: todo lo ejecuta `oxt-server`.
- Devuelve JSON con `{"exit": N, "stdout": "...", "stderr": "..."}` cuando se le pase `--json` (el agente lo necesita).
- Nada de rutas absolutas incrustadas: el motor se busca por `PATH` y se puede forzar con la variable `OXT_SERVER`.

### 3.2 MCP (`oxt-mcp`)

Servidor **stdio** (JSON-RPC 2.0 según la especificación MCP) en Python, que expone el CLI como herramientas.

| Herramienta | Envuelve | Entrada | Salida |
|---|---|---|---|
| `oxt_run_script` | `oxt-cli run --json` | ruta o texto del script | salida y código |
| `oxt_eval` | `oxt-cli eval --json` | expresión/script corto | salida |
| `oxt_new_project` | `oxt-cli new` | ruta destino | rutas creadas |
| `oxt_check` | `oxt-cli check` | ruta | si compila/ejecuta |
| `oxt_list_objects` | `oxt-cli objects` | ruta | lista de objetos |

Criterio de aceptación del MCP: desde un cliente MCP, `oxt_eval` con `put 6*7` devuelve `42` y `exit: 0`. Y `oxt_new_project` + `oxt_run_script` funciona de punta a punta en una carpeta nueva.

## 4. Fuera de alcance (no lo hagas aunque parezca fácil)

- ❌ API por socket con el IDE abierto (eso es otra ronda).
- ❌ Embeber Python dentro del motor.
- ❌ Tocar la GUI, el backend `MCPlatform*` o el build del motor.
- ❌ Añadir features nuevas al lenguaje: solo se envuelve lo que el motor ya sabe hacer.
- ❌ Cualquier plataforma que no sea Haiku.

## 5. Reglas de trabajo

- Rama local propia o carpeta nueva; **nada de push**; no tocar `main`.
- No modificar el árbol de `/boot/home/oxt-beyond` salvo que sea imprescindible, y si lo es, dilo y justifícalo.
- Cada herramienta se prueba **en la VM** con salida literal; no se declara nada sin `EXIT` y su salida.
- Los cambios van en `/boot/home/oxt-cli/` (código, README y pruebas) y el CLI se instala en `non-packaged/bin`.
- Máximo realismo: si algo del motor no permite un subcomando, **dilo y propón alternativa**, no lo simules.

## 6. Entrega

Archivo **nuevo**: `/Users/tesla369/.hermes/work/haiku-kn/CLI-MCP.md`, con:

1. Lista de archivos creados y sus líneas.
2. Salida literal de cada criterio de aceptación (los cinco del CLI y los dos del MCP).
3. Cómo se invoca el MCP desde un cliente (comando exacto).
4. Qué quedó fuera y por qué.
5. Errores encontrados y cómo se resolvieron.

## 7. Después de esta ronda

Lisa verifica cada criterio por su cuenta, y sólo entonces se pasa a la ronda 2: socket JSON-RPC para el IDE abierto (si el plan del 11 lo pide) y, más adelante, el ayudante de Python en proceso aparte.
