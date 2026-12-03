# P0 — MEDICIÓN REAL DEL ÁRBOL (Lisa, 2026-12-02)

Medido en el clon local `~/Documents/github/OpenXTalk-Beyond`, no supuesto.

## El tamaño de la montaña, con número

La capa de plataforma **no es un archivo**: es una familia completa con una responsabilidad por archivo.

| Dato | Valor |
|---|---|
| Implementaciones `.cpp` de plataforma Linux (`lnx*`) | **24** |
| Archivos totales de esa familia (con cabeceras) | **36** |
| Total de archivos con prefijo de plataforma en `engine/src` | **147** (incluye macOS, Windows, iOS, Android) |
| Dónde se declaran las fuentes por plataforma | `engine/engine-sources.gypi` |

## Las responsabilidades que hay que cubrir en Haiku

Leídas de los nombres reales del backend Linux:

| Responsabilidad | Archivo modelo |
|---|---|
| Contexto de dibujo | `lnxdc.cpp`, `lnxdcs.cpp`, `lnxdce.cpp`, `lnxdclnx.cpp` |
| Cursor | `lnxcursor.cpp` |
| Color | `lnxcolor.cpp` |
| Imágenes y caché | `lnximage.cpp`, `lnximagecache.cpp` |
| Portapapeles | `lnx-clipboard.cpp` |
| Arrastrar y soltar | `lnxdnd.cpp` |
| Mapa de teclas | `lnxkeymapping.cpp` |
| Lista de fuentes | `lnxflst.cpp` |
| Tema / dibujo de controles | `lnxgtktheme.cpp`, `lnxgtkthemedrawing.cpp` |
| Audio y reproductor | `lnxaudio.cpp`, `lnxgstplayer.cpp`, `lnxmplayer.cpp` |
| Miscelánea y elevación de privilegios | `lnxmisc.cpp`, `lnxelevate.cpp` |
| Antialiasing / render de texto | `lnxans.cpp` |

## Consecuencias para el plan

1. **No se porta «una ventana»: se porta una familia.** Estimar el trabajo como «un archivo de plataforma» es el error que hunde estos proyectos.
2. **Hay dos cortes verticales posibles**, y el plan debe elegir uno antes de escribir:
   - **Corte corto**: solo `dc + cursor + color + image + keymapping + clipboard` → ventana que dibuja y recibe teclado. Deja fuera DnD, audio y tema.
   - **Corte completo**: la familia entera. Multiplica el esfuerzo y aplaza la primera ventana.
3. **El prefijo de los archivos nuevos** no debe imitar `lnx`: conviene uno propio (`hk*`) para que el build y las búsquedas no confundan plataformas.
4. **`engine-sources.gypi` es el punto de enganche**, no `livecode.gyp`: ahí se declara qué archivos entran por plataforma, y ahí debe aparecer la rama de Haiku.

## Lo que sigue sin respuesta (y se mide, no se discute)

- Cuánto tarda Haiku en pintar un bitmap del tamaño de una ventana: **sin dato**.
- Si el motor quiere dibujar directamente o entregar un búfer: **sin dato** (depende del contrato de `dc`).
- Qué backend conviene imitar (macOS suele ser el más limpio; Windows el más completo): **a decidir con evidencia en P1**.

Estos tres puntos son, por diseño, el contenido de la fase P4 y del primer experimento de la mesa.
