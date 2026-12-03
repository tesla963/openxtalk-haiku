# EMPEZAR AQUÍ

Este repositorio es **la única fuente de verdad** del proyecto: el código base de OpenXTalk-Beyond **con la GUI moderna**, la rama del **port a Haiku**, y todos los **planos, decisiones y mediciones**.

Si eres un agente de IA o una persona que se incorpora: lee en este orden y no necesitarás que nadie te explique el proyecto desde cero.

| Orden | Documento | Qué te da |
|---|---|---|
| 1 | [`plan/README.md`](plan/README.md) | qué se construye, cómo está organizado el repo, qué no está aquí |
| 2 | [`plan/ESTADO.md`](plan/ESTADO.md) | qué funciona hoy (con evidencia), qué falta, qué no se hará |
| 3 | [`plan/AGENTES.md`](plan/AGENTES.md) | quién hace qué y las reglas de trabajo |
| 4 | [`plan/HISTORIA.md`](plan/HISTORIA.md) | cronología con fechas, muros, soluciones y errores corregidos |
| 5 | [`plan/docs/PROTOCOLO-REPOSITORIO.md`](plan/docs/PROTOCOLO-REPOSITORIO.md) | **reglas obligatorias** de este repositorio |
| 6 | [`plan/docs/DECISIONES.md`](plan/docs/DECISIONES.md) | mapa de decisiones cerradas y pendientes de OK de jorge |
| 7 | [`plan/docs/ENTORNO.md`](plan/docs/ENTORNO.md) | acceso VM Haiku, paquetes, comandos de compilación y regla Bullet |
| 8 | [`plan/docs/gui/23-LECCIONES-VERIFICADAS.md`](plan/docs/gui/23-LECCIONES-VERIFICADAS.md) | trampas ya pagadas: leer antes de escribir código |
| 9 | [`plan/docs/gui/MVP-BASE-MINIMA.md`](plan/docs/gui/MVP-BASE-MINIMA.md) | qué se construye primero y qué no |

---

## El código

| Rama | Qué contiene |
|---|---|
| `main` | árbol de OpenXTalk-Beyond **con la GUI moderna** (`engine/src/mac-*.mm`, la capa `MCPlatform*`). Base del proyecto y del fork. |
| **`haiku-server-port`** | **el port a Haiku**: 47 archivos, +1008/−211. El motor `server-community` compila en Haiku x86_64 y ejecuta `put 6*7` → `42`. |

Remotos:

| Remoto | URL | Uso |
|---|---|---|
| `origin` | `tesla963/openxtalk-haiku-base` (privado) | este repositorio, fuente de verdad |
| `upstream` | `SethMorrowSoftware/OpenXTalk-Beyond` (público) | sincronizar con el proyecto original |

**Licencia:** GPLv3, la del proyecto original. Todo lo que se aporte entra con la misma licencia.

---

## Lo que este repositorio NO contiene (a propósito)

PDFs y textos de Be Inc. · proyectos y assets de Buildbox · llaves o tokens · binarios compilados. Ver `plan/docs/PROTOCOLO-REPOSITORIO.md` §4.

---

## Estado en una línea

Motor compilando y ejecutando en Haiku · física Bullet verificada (0,0307 ms/paso) · entorno de desarrollo verificado (Genio compila un `BWindow` en 6,955 s) · planos del MVP cerrados · **falta el backend gráfico del motor**, que es la pieza que convierte esto en «OpenXTalk en Haiku».
