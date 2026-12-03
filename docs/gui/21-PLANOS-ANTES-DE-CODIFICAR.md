> [!IMPORTANT]
> **VIGENTE PARCIAL (2026-12-03):** la lista de decisiones abiertas sigue viva; los entregables resultantes están en `MVP-BASE-MINIMA.md` (v2), `CONTRATOS-IDE-MOTOR.md`, `GENIO-ENTORNO.md` y `ARQUITECTURA-PLUGINS.md`.

# 21 · Planos antes de codificar — lo que falta cerrar

> **BORRADOR DE LISA — no es la versión final.** Por reparto de trabajo, la propuesta definitiva la escribe Antigravity
> (`MVP-BASE-MINIMA.md`, `MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md`, `GENIO-ENTORNO.md`, `CONTRATOS-IDE-MOTOR.md`).
> Este documento es material de entrada: sirve para que él no arranque de cero y para que Lisa tenga contra qué comparar.


**Fecha:** 2026-12-03 · **Autor:** Lisa · **Orden de jorge:** «no quiero estar inventando e improvisando; debemos estar claros qué vamos a construir antes de dedicar tiempo y recursos a programar el GUI»
**Contexto nuevo:** todo el desarrollo del GUI se hará **con Genio**, el IDE de Haiku (versión instalada: **6.0.2-3**).

Regla de este documento: cada punto es una **decisión pendiente**. Mientras no esté cerrada, no se escribe código de GUI. Si se improvisa, se paga dos veces.

---

## A · Decisiones de producto (las decide jorge)

| # | Pregunta | Por qué importa | Si no se decide |
|---|---|---|---|
| A1 | **¿Cuál es el mínimo del GUI que ya sirve?** Mi propuesta: abrir proyecto, ver escena 3D, inspector, ejecutar, consola con telemetría. Nada más. | sin MVP, el GUI crece sin fin y nunca se estrena | se construyen zonas que nadie usa |
| A2 | ¿El IDE abre y guarda **stacks existentes** (formato actual de OXT) o solo el formato nuevo `.oxp`? | define si hay migrador desde el día 1 | dos formatos y pérdida de proyectos viejos |
| A3 | ¿Idioma del GUI: **español, inglés o ambos** desde el inicio? | cambia cómo se escriben las cadenas y los menús | retrabajo de traducción en todo el código |
| A4 | ¿Prioridad de la primera entrega: **clases de física** o **tours virtuales**? | ordena las fases y el esfuerzo | se hacen las dos a medias |
| A5 | ¿Aceptamos que la primera versión **no** tenga mapa mental ni lógica visual? (son las dos piezas más caras: 10,5 días) | el 30 % del esfuerzo está ahí | se promete y no se entrega |

---

## B · Contratos técnicos (Antigravity + Lisa; jorge aprueba)

| # | Pregunta | Por qué importa | Si no se define |
|---|---|---|---|
| B1 | **API interna motor ↔ IDE**: ¿qué funciones expone el motor al IDE para crear objetos, leer y escribir propiedades, ejecutar, detener, recibir eventos y telemetría? | es el plano de la comunicación entre las dos mitades del programa | cada zona inventa su forma de hablar con el motor |
| B2 | **Protocolo IDE ↔ `oxt-3d-worker`**: lista completa de operaciones, códigos de error, tamaño y formato del área compartida (`B_RGBA32`?), sincronización (semáforo o doble búfer), qué pasa si el worker muere | sin esto, el visor se cae y no se sabe por qué | cuelgues difíciles de diagnosticar |
| B3 | **Protocolo IDE ↔ Python**: ruta del venv, ejecución, captura de `stdout`/`stderr`, cancelación, cómo se devuelve una imagen o un CSV | es la base del IDE de Python y de las librerías | procesos huérfanos y resultados perdidos |
| B4 | **Esquema definitivo de la escena** (`.oxp`/JSON): campos, tipos, unidades, versionado y migración | todo depende de este archivo | reescritura del modelo a medio camino |
| B5 | **Modelo de deshacer/rehacer**: ¿comandos reversibles o instantáneas? | afecta a **cada** acción de edición | se implementa tarde y hay que reescribir las ediciones |
| B6 | **Atributos BFS**: qué se escribe en cada archivo (`OXT:tipo`, `OXT:escenas`, `OXT:cuerpos`…), cómo se versiona | es el catálogo gratuito que ya trae Haiku | índices inconsistentes |
| B7 | **Convención de licencia y cabeceras** en archivos nuevos (GPLv3 + aviso) | evita contaminar el producto | lío legal al publicar |
| B8 | **Rutas de instalación** del IDE, del worker, de los add-ons y de los recursos | define el `.hpkg` y las pruebas | el programa no arranca fuera del árbol de compilación |

---

## C · Entorno de trabajo con Genio (lo verifica Antigravity)

| # | Pregunta | Cómo se comprueba |
|---|---|---|
| C1 | **¿Cómo se organiza el proyecto?** carpetas, `Makefile`, targets (IDE, worker, python, pruebas) | crear el proyecto real en Genio y compilar un `BWindow` vacío |
| C2 | **¿Genio soporta el tamaño de nuestro árbol?** (el motor tiene 611 MB y 1.361 objetos) | abrirlo y medir tiempos de indexación |
| C3 | **clangd / autocompletado**: ¿funciona sobre nuestro código? ¿cuánto tarda la primera indexación? | probarlo en `OxtMainWindow.cpp` |
| C4 | **Depuración** desde Genio (gdb): breakpoints, inspección de variables en el motor | depurar un fallo provocado a propósito |
| C5 | **Build**: ¿Makefile hecho a mano o generado? ¿cómo convive con el GYP que ya compila el motor? | documentar el comando exacto que compila el IDE |
| C6 | **Git desde Genio**: estado, diff, commits — ¿lo usamos o trabajo por terminal? | probar en el repo |
| C7 | **Plantillas**: ¿Genio trae plantilla de app Haiku nativa y de biblioteca? ¿sirve como base? | abrir las plantillas y anotar |

---

## D · Calidad y aceptación

| # | Pregunta | Por qué importa |
|---|---|---|
| D1 | **Definición de «terminado» por zona** (A–G): qué debe hacer para considerarse hecha | sin criterio, nada se cierra |
| D2 | **Cómo se prueba el GUI**: ¿pruebas de lógica headless + guion manual, o hay marco de pruebas en Haiku? | no hay `pytest` para interfaces; hay que decidirlo |
| D3 | **Presupuesto de rendimiento**: objetos máximos en el árbol, en el visor y en el timeline | evita que el IDE se arrastre |
| D4 | **Accesibilidad y teclado**: navegación completa sin ratón (jorge tiene ojo perezoso y trabaja con atajos) | si se deja para el final, hay que rehacer el foco |
| D5 | **Estilo visual**: tamaños, tipografía, iconos `HVIF`, colores del tema | evita que el IDE parezca hecho por tres personas distintas |

---

## E · Riesgos que hay que cerrar antes de construir

| # | Riesgo | Prueba que lo cierra |
|---|---|---|
| E1 | Bullet no compila o deriva en energía | sonda F0a (en curso) |
| E2 | Qt3D no obtiene contexto GL en Haiku | sonda en la P53 |
| E3 | Memoria compartida con doble búfer mal sincronizada | prueba de 10.000 cuadros sin desgarro |
| E4 | El timeline y el mapa mental son más caros de lo estimado | prototipo de 2 días de cada uno antes de comprometerlos |

---

## F · Lo que NO se decide ahora (y está bien)

- Exportar a móviles y tiendas: descartado.
- VTK/pyvista/open3d en Haiku: no existen; se sustituyen por el visor propio.
- Soporte de plugins de terceros: fuera de la v1.
- Multi-usuario o colaboración: fuera de la v1.

---

## G · Orden de cierre propuesto

1. **Jorge** cierra A1–A5 (producto).
2. **Antigravity** verifica C1–C7 en Genio y escribe `GENIO-ENTORNO.md`.
3. **Lisa** escribe los contratos B1–B4 como especificación (`CONTRATOS-IDE-MOTOR.md`), con ejemplos de mensajes reales.
4. Solo entonces: primera línea de código de GUI.
