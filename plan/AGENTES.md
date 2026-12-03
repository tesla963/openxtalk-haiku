# Agentes y reglas de trabajo

## 1 · Quién es quién

| Rol | Quién | Qué hace | Qué NO hace |
|---|---|---|---|
| **Dirección** | jorge (dueño del proyecto) | decide alcance, aprueba, corrige el rumbo | no programa |
| **Organización y verificación** | **Lisa** (Hermes Agent) | convierte los pedidos en expedientes, mide en la máquina, verifica lo entregado, aporta lo que falta, mantiene el plan y este repositorio | **no implementa por su cuenta** |
| **Implementación A** | **Antigravity** (Gemini, vía Herdr) | escribe propuestas, planos y código; resuelve los muros | no decide alcance ni hace push a `main` |
| **Implementación B** | **Claude** (aún no incorporado) | segunda propuesta independiente y crítica cruzada | no escribe en el repo sin expediente |

## 2 · El ciclo de trabajo

```
jorge pide
   ↓
Lisa escribe el expediente (qué, dónde, criterio de verificación)
   ↓
Antigravity implementa y entrega reporte
   ↓
Lisa verifica EN LA MÁQUINA (no se fía del autoinforme)
   ↓
Lisa reporta: qué aceptó, qué rechazó y por qué; y actualiza el plan
```

## 3 · La regla de los muros

Cuando aparece un problema difícil:

1. **Primero lo intenta Antigravity.**
2. Cuando entrega, **Lisa lo trabaja por su lado**.
3. Se comparte el resultado y **se itera hasta la solución final**.

Nadie se queda esperando al otro, y nadie resuelve solo.

## 4 · Reglas de la casa

1. **Nada se borra: se excluye.** Lo que estorba se mueve a cuarentena y se deja constancia.
2. **Toda afirmación lleva fuente o medición.** Si no se midió, se marca «supuesto» o «no determinado».
3. **Prohibido decir «es fácil»**: se dice cuánto mide, qué archivos toca y cómo se prueba.
4. **Propuestas a ciegas** cuando hay más de un implementador: nadie lee la propuesta del otro antes de escribir la suya.
5. **Nada de push a `main`**; ramas separadas; Lisa integra y verifica.
6. **El plan es una hoja de ruta, no piedra**: se corrige cuando la realidad lo contradice, dejando escrito qué cambió y por qué.
7. **No contaminar sesiones**: cada tema en su sesión; lo ajeno al alcance se aparca, no se mezcla.
8. **Accesibilidad OBLIGATORIA (requisito duro del dueño)**: jorge tiene ambliopía (ojo vago) y trabaja **100 % por atajos de teclado**; toda función de la UI debe poderse operar sin ratón.
9. **Hardware de medición**: la **ThinkPad P53 con Haiku nativo** es la única fuente válida de FPS; su puesta a punto la gestiona jorge en su propia sesión, no forma parte de este plan.
10. **Ubicación del código del IDE** *(decisión propuesta por Lisa, pendiente del OK de jorge)*: vivirá en este mismo repositorio (`tesla963/openxtalk-haiku-base`), rama **`haiku-ide`**, carpeta **`ide-haiku/`** (junto con `oxt_ide_bridge.h`, misma licencia GPLv3). El repo viejo `openxtalk-haiku` queda archivado.
11. **Protocolo de repositorio**: seguir `plan/docs/PROTOCOLO-REPOSITORIO.md` y consultar `plan/docs/ENTORNO.md` y `plan/docs/DECISIONES.md` antes de compilar o abrir la VM. Antes de escribir código del IDE, leer `plan/docs/gui/23-LECCIONES-VERIFICADAS.md` y `plan/docs/gui/MVP-BASE-MINIMA.md`.

## 5 · Herramientas de coordinación

| Herramienta | Para qué |
|---|---|
| **Herdr** (`hc send` / `hc read` / `hc ls`) | hablar con Antigravity en su panel y verlo trabajar |
| **Repositorio privado** (este) | planos, decisiones y medidas, para no reexplicar el proyecto a cada agente nuevo |
| **Sondas en `pruebas/`** | código mínimo que produce una cifra verificable |
| **`docs/gui/23-LECCIONES-VERIFICADAS.md`** | trampas ya pagadas; consultar antes de escribir código |
