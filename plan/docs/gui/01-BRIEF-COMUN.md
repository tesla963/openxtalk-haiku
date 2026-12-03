# BRIEF COMÚN — Interfaz gráfica de OpenXTalk-Beyond en Haiku

> Este texto se entrega **idéntico** a cada agente. No se personaliza: si cambia el brief, cambia para todos y se reinicia la ronda.

## Contexto

OpenXTalk-Beyond es una aplicación de escritorio escrita en C++ cuyo motor ya corre sin interfaz en Haiku (compilador de Builder nativo funcionando; el motor `server` en construcción). Hoy **no existe** backend de ventanas para Haiku: los únicos son GTK/X11, macOS y Windows.

## Encargo de esta ronda

Producir un **plan técnico** para que OpenXTalk-Beyond tenga interfaz nativa en Haiku, sin GTK, sin X11 y sin emulación. **No se escribe código en esta ronda.**

## Preguntas que el plan debe responder

1. ¿Cuál es la interfaz abstracta que hay que implementar? Nombra los archivos reales del árbol y las funciones que un backend debe proveer.
2. ¿Qué backend existente conviene tomar como modelo y por qué (macOS, Windows o Linux)?
3. ¿Cómo se dibuja el contenido de la aplicación en un `BView`: bitmap completo, regiones, o dibujo directo? ¿Qué coste tiene por fotograma?
4. ¿Cómo entran los eventos (ratón, teclado, foco, IME, teclas muertas) al bucle del motor, teniendo en cuenta que `BWindow` exige ser tocado desde su `BLooper`?
5. ¿Qué se implementa mínimo para que alguien pueda **abrir una ventana, ver un botón y hacer clic**? Ese es el primer corte vertical.
6. ¿Qué se puede dejar fuera sin romper la sensación de «esto es un IDE»?
7. ¿Cuáles son los tres riesgos que podrían hacer fracasar el port, y cómo se prueban **antes** de invertir semanas?

## Formato

Usa `03-PLANTILLA-PROPUESTA.md`. Sin ese formato, la propuesta no se evalúa.

## Límites

- No se toca `main` ni se hace push.
- No se copia código de licencia incompatible.
- Todo lo que se escriba en el proyecto entra como **GPLv3**.
- Quien afirme algo sin fuente lo marca como **supuesto**, y los supuestos se prueban en P4, no se discuten.

## Material

`02-MATERIAL.md`. Se espera que las propuestas **citen** ese material, no que lo resuman.

## Restricción de diseño obligatoria (metas 1 y 2 comparten código)

Existen dos modos de la misma aplicación: **IDE** (con editor, menús y diálogos) y **player**
(ejecuta un programa generado, sin editor). Un programa generado para Haiku es el **mismo motor** con
la **misma** capa de ventana y el mismo backend de dibujo.

Por tanto, la propuesta debe explicar cómo su diseño sirve a los dos modos **sin duplicar la capa
gráfica**. Una propuesta que sólo resuelva el IDE se penaliza en la matriz: obligaría a rehacer el
trabajo en la meta 2.

Fuera de alcance: generar para macOS, Windows, Linux, Android o iOS. Aquí sólo se planifica Haiku.

## Cerco de alcance (obligatorio desde 2026-12-02)

Hay **dos ediciones** del producto: la **completa** (macOS, que sí genera para todas las plataformas) y
la de **Haiku**, que sólo genera para Haiku. Este proyecto es la edición Haiku.

- **El código NO se borra: se excluye del build** con condicionales en los `.gyp`. Borrar rompe los
  merges con upstream; excluir da el mismo resultado sin ese coste.
- El preset **`haiku-only`** no debe compilar nada de GTK/X11, Win32, Cocoa, Android ni iOS. Si un
  build de Haiku toca una de esas ramas, es un **fallo del preset**, no una curiosidad.
- Fuera del encargo: empaquetadores `.app`/`.exe`/`.apk`/`.ipa`, toolchains móviles y actualizadores
  de otras plataformas.
- Cualquier propuesta que amplíe el alcance sin que jorge lo haya pedido se rechaza en la matriz,
  por buena que sea la idea.
