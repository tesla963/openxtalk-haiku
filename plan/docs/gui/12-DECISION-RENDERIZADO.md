> [!NOTE]
> **SUPERADO (2026-12-03):** reemplazado por `docs/gui/13-PIVOTE-NATIVO.md`. Se conserva por historial.

# DECISIÓN DE RENDERIZADO — «quitar Skia y verse como Haiku» (jorge, 2026-12-02)

**Lo que pidió jorge:** romper compatibilidad con macOS/Windows/Linux, olvidar móviles, **eliminar Skia** y
usar algo fácil de Haiku y Python, para que los programas se vean **como la interfaz de Haiku** y cuesten
menos trabajo.

## 1. El objetivo y el camino son dos cosas distintas

| Objetivo | ¿De acuerdo? |
|---|---|
| Que los programas se vean como apps de Haiku | ✅ **sí, y es lo correcto** |
| Fuera móviles | ✅ ya estaba decidido |
| Fuera compatibilidad con Mac/Win/Linux **en la edición Haiku** | ✅ ya estaba decidido (cerco de alcance) |
| **Eliminar Skia** | ❌ **esto es lo que cuesta caro** |

## 2. Por qué quitar Skia no ahorra: tres razones medidas

1. **Ya está compilado y funcionando.** `libskia.a` son 264.795.020 B que hoy existen y se enlazan sin hacer
   nada más. Quitarlo **no ahorra trabajo futuro: crea trabajo nuevo hoy**.
2. **Skia no es un capricho de OXT: es la abstracción que el proyecto ya usa.** `libGraphics` (la API `MCG…`)
   se apoya en Skia para rutas, degradados, transformaciones, recortes, antialiasing y texto. Si se quita,
   hay que **escribir un renderizador propio** sobre primitivas de `BView` (`StrokeRect`, `FillRect`,
   `DrawString`, `BShape`). Eso es, en volumen, el trabajo más grande de todo el port después de la ventana.
3. **Sería un renderizador que mantenemos nosotros para siempre.** La edición completa (macOS) sigue usando
   Skia; la de Haiku usaría el nuestro. Cada cambio de `libGraphics` en upstream habría que implementarlo
   **dos veces** y verificar dos veces. Eso es lo contrario de ahorrar: es duplicar el mantenimiento.

## 3. Lo que sí consigue el objetivo, con una fracción del trabajo

| Camino | Qué da | Esfuerzo | Riesgo |
|---|---|---|---|
| **A. Tema Haiku sobre el lienzo** (recomendado) | colores, tipografía, alturas, radios, borde y anillo de foco **iguales a Haiku**; el contenido se sigue pintando | **semanas** | bajo |
| **B. Chrome nativo** (ya previsto) | menús `BMenu`, diálogos `BFilePanel`, alertas `BAlert` | semanas | bajo |
| **C. `BTextView` nativo incrustado** para los campos de texto | resuelve **IME, cursor, selección, copiar/pegar** gratis: es la parte más difícil de un lienzo propio | semanas | medio |
| **D. Quitar Skia y escribir renderizador propio** | mismo aspecto que A, sin Skia | **meses** y mantenimiento doble | alto |

**A + B + C dan el 100% de lo que jorge quiere** («se ve como Haiku y cuesta menos») sin pagar D.

## 4. Cómo se ve «A» en la práctica

Un tema es una tabla: por cada control (botón, campo, casilla, lista, pestaña), sus medidas y colores
oficiales de Haiku, y una función de dibujo que usa la API `MCG` que ya existe.

```
control → geometría + colores + fuente (tabla del tema)
        → dibujo con MCG (rutas y rellenos)
        → Skia lo rasteriza
        → BView::DrawBitmap
```

Resultado: píxeles que **parecen** un botón de Haiku, con el mismo gris, el mismo borde de 1 px y la misma
tipografía. No es el `BButton` del sistema, pero a la vista es indistinguible para el 95% de los casos.

Y donde la diferencia **sí** se nota —escribir texto, menús, abrir archivos— se usa el widget **nativo** (B y C).

## 5. Lo que se pierde si se sigue el camino D

- Los **gráficos vectoriales y los controles personalizados** de las pilas existentes dejarían de verse: un
  `BButton` no puede dibujar un degradado ni una forma libre. Muchas apps hechas con el lenguaje usan eso.
- Se rompe la **fidelidad de las pilas**: la misma pila se vería distinta en la Mac y en Haiku.
- Se pierde el **antialiasing fino y las transparencias** tal como están hoy.

## 6. Recomendación

**No eliminar Skia.** Adoptar el tema Haiku (A) + chrome nativo (B) + `BTextView` incrustado para el texto (C).
Eso cumple el objetivo de jorge —aspecto de Haiku, menos trabajo, sin multiplataforma— y evita meses de
escribir y mantener un renderizador propio.

Si más adelante el tamaño del binario o el tiempo de compilación molestan, hay una salida más barata que
quitarlo: **compilar Skia solo con lo necesario** (sin GPU, sin codecs, sin las 12 variantes SIMD si no se
usan). Eso recorta tamaño sin escribir nada nuevo.

## 7. Pregunta para la mesa del 11

¿El tema Haiku va como parte del backend de ventana (mismo hito) o como hito propio después de G2 (dibujo)?
Mi voto: **después de G2**, porque sin dibujo funcionando no hay nada que vestir.
