# EXPEDIENTE — Python en OpenXTalk-Beyond: rutas A y B

**Para:** Antigravity · **Ordena:** jorge · **Verifica:** Lisa
**Fecha:** 2026-12-02 · **Base ya lista:** `oxt-cli`, `oxt-mcp` y `oxt-server` funcionando y verificados

## 0. Reglas que no se rompen

- Todo lo ejecuta el motor que ya existe (`oxt-server`). **No** se añaden funciones al lenguaje.
- **No** se embebe CPython. **No** se toca la GUI ni el build del motor. **No** push.
- Cada criterio se prueba en la VM con **salida literal** y su `EXIT`.
- Si algo no se puede, se dice y se propone alternativa. Nada de simular.

## A. Llamar a Python desde el script

### Qué se construye

| Pieza | Ruta | Qué es |
|---|---|---|
| Helper | `/boot/home/oxt-cli/oxt_py.py` | ejecuta una función de Python y devuelve el resultado por **stdout** |
| Comando | `~/config/non-packaged/bin/oxt-py` | enlace al helper, en el PATH |
| Biblioteca de script | `/boot/home/oxt-cli/pylib/oxt_py_lib.lc` | manejadores reutilizables: `pyCall`, `pyCallMany`, `pyLastError` |
| Demo | `/boot/home/oxt-cli/demo/python_demo.lc` | ejemplo ejecutable |

### Protocolo (sencillo y verificable)

```
oxt-py call <modulo> <funcion> [arg1] [arg2] ...
```

- Devuelve **una línea** con el resultado en stdout y sale con 0.
- Si falla: escribe `ERR: <mensaje>` en stderr y sale con un código distinto de 0.
- Los argumentos se pasan tal cual; si son números, se convierten a número en Python.
- Los resultados con espacios, acentos y ñ deben llegar **intactos** (UTF-8).

### Prueba previa obligatoria (no es opcional)

Antes de escribir la biblioteca, averigua **si el motor server entiende JSON**:

```lc
put JSONtoArray("[1,2,3]") into tA
put the number of elements of tA
```

- **Si funciona:** la biblioteca puede devolver JSON y el script lo convierte con `JSONtoArray`.
- **Si no funciona:** usa un protocolo de **una línea por valor** (`clave=valor`), sin JSON. Y dilo en el informe.

> Dato de contexto: los diccionarios que tiene jorge son de febrero de 2019 y no mencionan JSON; el libro de lecciones sí usa `ArrayToJSON`/`JSONtoArray`, pero en el árbol esas funciones viven en la librería `jsoncodec`, **no en el núcleo**. Por eso hay que probarlo, no suponerlo.

### Criterios de aceptación de A

| # | Prueba | Esperado |
|---|---|---|
| A1 | `pyCall("math.sqrt", 16)` desde un `.lc` | `4` |
| A2 | `pyCall("math.factorial", 10)` | `3628800` |
| A3 | función inexistente | `ERR:` con el mensaje, y el script puede detectarlo |
| A4 | cadena con acentos y ñ de ida y vuelta | llega igual, sin corromperse |
| A5 | lo anterior ejecutado con `oxt-cli run --json` | `{"exit":0,...}` y el valor en `stdout` |

## B. Python como constructor

### Qué se construye

| Pieza | Ruta | Qué es |
|---|---|---|
| Constructor | `/boot/home/oxt-cli/oxt_build.py` | genera, ejecuta y prueba proyectos desde una especificación |
| Comando | `~/config/non-packaged/bin/oxt-build` | enlace, en el PATH |
| Plantilla | `/boot/home/oxt-cli/templates/app.json` | ejemplo de especificación |
| Ejemplo | `/boot/home/oxt-cli/demo/` | proyecto generado y probado |

### Subcomandos

| Subcomando | Qué hace |
|---|---|
| `oxt-build init <dir>` | crea `app.json`, `main.lc` vacío y carpeta `test/` |
| `oxt-build generate <app.json>` | escribe el `.lc` a partir de la especificación |
| `oxt-build test <app.json>` | ejecuta las pruebas declaradas y compara con lo esperado |
| `oxt-build run <app.json>` | ejecuta el programa y muestra la salida |

### Formato de especificación (mínimo)

```json
{
  "name": "demo",
  "card": { "controls": [ { "type": "button", "name": "btnSaludar", "label": "Saludar" } ] },
  "handlers": { "btnSaludar": "put \"hola desde Haiku\" " },
  "tests": [ { "script": "click btnSaludar", "expect": "hola desde Haiku" } ]
}
```

### Criterios de aceptación de B

| # | Prueba | Esperado |
|---|---|---|
| B1 | `oxt-build init` en carpeta nueva | crea los tres elementos y lo dice |
| B2 | `oxt-build generate` con la plantilla | `.lc` generado, con la tarjeta y el control |
| B3 | `oxt-build test` | todas las pruebas en verde, salida legible |
| B4 | prueba que debe fallar | `EXIT` distinto de 0 y **el diff** entre esperado y obtenido |
| B5 | `oxt-build run` | imprime la salida del programa |
| B6 | todo apoyado en `oxt-cli` | si `oxt-cli` falla, `oxt-build` lo dice con el error del motor |

## C. Entrega

Archivo **nuevo**: `/Users/tesla369/.hermes/work/haiku-kn/PYTHON-AB.md` con:

1. Archivos creados y sus líneas.
2. Resultado de la **prueba previa de JSON** (sí o no, con la salida literal).
3. Salida literal de A1–A5 y B1–B6, con sus `EXIT`.
4. Qué quedó fuera y por qué.
5. Errores encontrados y cómo se resolvieron.

## D. Fuera de alcance

- ❌ Embeber CPython en el motor (ruta C/D: otra fase, y sólo si hace falta).
- ❌ API por socket para el IDE abierto.
- ❌ GUI y backend `MCPlatform*`.
- ❌ Cambios al lenguaje o al motor.
