# REQUISITO — Python con ventanas y OpenXTalk-Beyond como IDE de Python

**jorge, 2026-12-02 (19:54):** «cuando integremos el GUI, los programas de Python deben poder hacer ventanas
en OpenXTalk-Beyond y mostrar resultados. OpenXTalk-Beyond debe poder ser un IDE para Python.»

## Qué significa técnicamente (y qué no)

OpenXTalk-Beyond **dibuja sus propias ventanas** con Skia; no son ventanas del sistema con widgets nativos.
Por tanto:

| Idea | ¿Posible? | Cómo |
|---|---|---|
| **Python crea un `BWindow` dentro de OXT** | ❌ no | OXT no expone su superficie a otros procesos; y Linux/nativo tampoco lo hace |
| **OXT pone la ventana y Python pone la lógica** | ✅ sí | el script OXT llama a Python (`pyCall`, ya funciona) y pinta el resultado en un campo |
| **Python arma la ventana y OXT la ejecuta** | ✅ sí | Python genera la definición (`.lc` o `app.json`) y `oxt-cli` la ejecuta: es la ruta B, ya hecha |
| **OXT-B como IDE para Python** | ✅ sí | editor + ejecutar `python3` + capturar salida y errores en un panel |
| **Python importando el motor como módulo** | 🟡 caro | requiere un external en C++ (LCB) que exponga la API del motor a Python |

## Los tres niveles, con esfuerzo

| Nivel | Qué da | Esfuerzo | Depende de |
|---|---|---|---|
| **1. OXT hospeda, Python calcula** | ventana con botones y un campo que muestra lo que devuelve Python | **ya hecho** en lógica; falta la GUI para verlo | backend de ventana (fase actual) |
| **2. Consola y editor de Python dentro del IDE** | abrir `.py`, ejecutar, ver salida y errores en un panel, como el resto del IDE | **semanas** (scripts del IDE, no C++) | GUI mínima (G4) |
| **3. Python importa el motor** (bindings) | un programa Python crea pilas y ventanas por sí mismo, sin pasar por `.lc` | **meses** (external LCB + API estable) | nivel 2 probado |

## Recomendación

1. **Nivel 1 ahora**: en cuanto exista ventana, un handler `pyCall` pinta resultados en un campo. Es lo que
   jorge pide primero: «mostrar resultados».
2. **Nivel 2 en la misma fase del IDE**: un panel de Python (ejecutar, salida, errores) es lo que convierte
   a OXT-B en **IDE de Python** de verdad, y no exige tocar el motor: el IDE ya sabe editar texto y lanzar
   procesos.
3. **Nivel 3 sólo si aparece la necesidad**: es el caro, y no hace falta para las metas 1 y 2.

## Criterios de aceptación (cuando toque)

| # | Prueba | Esperado |
|---|---|---|
| P1 | botón en la ventana que llama `pyCall("math.factorial", 6)` | el campo muestra `720` |
| P2 | script `.py` abierto en el IDE y ejecutado con un botón | la salida aparece en el panel, no en una terminal aparte |
| P3 | `.py` con error de sintaxis | el IDE muestra mensaje y **línea** |
| P4 | `.py` que escribe un archivo | OXT muestra la ruta y el tamaño, y el archivo existe |

## Por qué esto encaja con lo que ya decidió

Es exactamente el **lenguaje híbrido Python + xTalk** que jorge fijó el 2026-11-30: Python como lenguaje
por defecto del sistema, xTalk para la interfaz, y puentes en las dos direcciones. Este requisito es la
primera forma concreta de ese híbrido.

## Lo que hay que añadir al plan (para el 11)

- El backend de ventana **no cambia** por este requisito: sigue siendo `MCPlatformWindow`/`Surface`.
- Se añade al IDE un **panel de Python** y un handler `python` en el lenguaje (o `pyRun`).
- El brief de Claude debe incluir estos cuatro criterios P1–P4, para que su plan los contemple.
