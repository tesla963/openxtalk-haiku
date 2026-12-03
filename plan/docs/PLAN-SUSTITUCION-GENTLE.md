# Plan de Sustitución de GENTLE y Hoja de Ruta «Árbol Publicable»

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (respuesta a `plan/docs/EXPEDIENTE-LICENCIAS.md`)
- **Rama de trabajo:** `licencias/gentle`
- **Licencia objetivo única:** **GNU GPL v3 + `LICENSE-EXCEPTION.md`** (sin tocar la licencia global).

---

## 1. Opinión franca sobre el reemplazo de GENTLE

**Veredicto: SÍ, completamente de acuerdo con jorge y Lisa.**

- **Aclaración técnica previa (corrigiendo mi redacción anterior):** GENTLE **no toca el motor (`engine/src`) ni la GUI nativa (`ide-haiku/`)**. El parser de xTalk en el motor es manual (`engine/src/lextable.cpp`, `menuparse.cpp`, `parsedef.h`). GENTLE se usa únicamente en el compilador de LiveCode Builder (`toolchain/lc-compile/`, 8.467 líneas `.g`) y en el generador FFI Java (`toolchain/lc-compile-ffi-java/`, 3.642 líneas `.g`, solo Android/Java).
- **Qué se gana al sustituirlo:**
  1. Se elimina la única dependencia **no comercial y no redistribuible** del repositorio (`toolchain/gentle/LICENSE`: Metarga GmbH).
  2. Se elimina el conflicto **GPLv2-only vs GPLv3** del código generado (`lc-compile` + runtime `grts`).
  3. El compilador de LCB pasa a C++17 + herramientas estándar mantenidas (en vez de un generador de 1997 sin soporte).
  4. **No bloquea el MVP:** como GENTLE no toca `engine/src` ni `ide-haiku/`, el MVP avanza con A1–A4 ya ejecutados y la sustitución de GENTLE puede ejecutarse en paralelo o en fase F4 (cuando entren widgets LCB).
- **Qué se pierde / coste real:**
  - GENTLE no es solo un generador de parser: además de la gramática (`grammar.g` 1.453 lín. + `syntax.g` 329 lín.), los otros 5 archivos (`types.g` 391, `support.g` 800, `bind.g` 970, `check.g` 2.216, `generate.g` 2.308 = **6.685 lín.**) implementan todo el análisis semántico y generación de código en el lenguaje de predicados de GENTLE. Hay que reescribir esas fases en C++17 (aprovechando que `emit.cpp`, 2.613 lín., ya es C++ GPLv3).

### Alternativa elegida: **GNU Bison 3.8.2 + Flex 2.6.4 + fases semánticas en C++17 (GPLv3)**

Verificado directamente en la VM de Haiku OS:

| Criterio | **Bison 3.8.2 + Flex 2.6.4** *(elegida)* | Bison + re2c | Lemon + re2c |
|---|---|---|---|
| **Disponibilidad en Haiku VM** | **Ya instalados de serie:** `/boot/system/bin/bison` (`3.8.2`) y `/boot/system/bin/flex` (`2.6.4`) | `re2c` **no** está instalado ni en búsqueda básica | `lemon` y `re2c` **no** están instalados |
| **Licencia del código generado** | **Excepción especial verificada** en `/packages/bison-3.8.2-1/.self/data/bison/skeletons/bison.m4` (líneas 79–90, desde Bison 2.2): permite distribuir el parser generado bajo **GPLv3 + `LICENSE-EXCEPTION.md`**. Flex 2.6.4 es **BSD 2-Clause**. | Igual para Bison; re2c es dominio público | Lemon y re2c son dominio público |
| **Compatibilidad con `grammar.g`** | GENTLE internamente genera archivos `.y` (Yacc/Bison) y `reflex` genera `.l` (Lex/Flex); la migración sintáctica es la más directa posible. | Requiere reescribir el lexer `.t`/`.b` a sintaxis re2c | Requiere reescribir acciones y lexer a sintaxis Lemon/re2c |
| **Mantenibilidad** | Estándar POSIX/GNU en Haiku, Linux y macOS | Herramienta extra | Herramienta extra |

---

## 2. Plan de sustitución de GENTLE (fases S0–S5)

**Alcance real medido:**
- `toolchain/lc-compile/src/`: 7 archivos `.g` (**8.467 líneas**) + 12 archivos `.t`/`.b` de `reflex`.
- `toolchain/lc-compile-ffi-java/src/`: 7 archivos `.g` (**3.642 líneas**) → **se excluye en Haiku** (Android/Java fuera de alcance; si se publica el árbol completo se archiva o migra en fase opcional S6).
- **Batería de regresión real en el repo:** **159 archivos `.lcb`** verificados con `find . -name '*.lcb' | wc -l`.

| Fase | Qué se hace | Archivos que se crean / tocan | Duración (`supuesto`) | Criterio de salida medible |
|---|---|---|---|---|
| **S0 · Línea base (congelar oráculo)** | Compilar los 159 `.lcb` del repo con el `lc-compile` actual en Linux/macOS/Haiku y guardar sus salidas (`.lcm`, `.lci`, diagnósticos de error) como oráculo de referencia. | `plan/pruebas/lcb-regression/run_oracle.py` | 2 días | 159/159 `.lcb` producen hashes SHA-256 de referencia para `.lcm` y `.lci`. |
| **S1 · Lexer Flex + Parser Bison + AST C++17** | Traducir `*.t`/`*.b` a `lexer.l` (Flex 2.6.4) y `grammar.g` (1.453 lín.) + `syntax.g` (329 lín.) a `parser.y` (Bison 3.8.2 `%define api.pure full`) generando un AST limpio en `ast.hpp`/`ast.cpp` (GPLv3). | `toolchain/lc-compile-ng/src/{lexer.l, parser.y, ast.hpp, ast.cpp}` | 1,5 semanas | 159/159 `.lcb` parsean con 0 errores de sintaxis y AST equivalente. |
| **S2 · Tipos y soporte (`types.g` + `support.g`)** | Portar los 1.191 líneas de tabla de tipos y utilidades a C++17 (`types.cpp`, `support.cpp`). | `toolchain/lc-compile-ng/src/{types.cpp, support.cpp}` | 4 días | Pruebas unitarias de resolución de tipos LCB en verde (`EXIT=0`). |
| **S3 · Enlazado y chequeo (`bind.g` + `check.g`)** | Portar las 3.186 líneas de resolución de símbolos y chequeo semántico a C++17 (`bind.cpp`, `check.cpp`). | `toolchain/lc-compile-ng/src/{bind.cpp, check.cpp}` | 1,5 semanas | Todos los casos válidos e inválidos emiten los mismos errores de compilación que el oráculo S0. |
| **S4 · Generación de bytecode (`generate.g` → `emit.cpp`)** | Portar las 2.308 líneas de `generate.g` a `generate.cpp`, conectando directamente con el `emit.cpp` existente (2.613 lín., ya C++ GPLv3). | `toolchain/lc-compile-ng/src/generate.cpp`, reutiliza `emit.cpp` | 1 semana | **Criterio de aceptación duro:** al compilar los **159 `.lcb`** con el compilador viejo y el nuevo, los `.lcm` y `.lci` resultantes son **idénticos byte a byte** (o con diff funcional = 0 verificado ejecutando `lc-run` sobre la suite de tests). |
| **S5 · Retiro de GENTLE del build** | Conectar `lc-compile-ng` al `.gyp`/`Makefile`, retirar `toolchain/gentle` y `toolchain/reflex` del build por defecto, actualizar `NOTICE` y `TERCEROS-LICENCIAS.md`. | `toolchain/lc-compile/lc-compile.gyp`, `NOTICE`, `plan/docs/TERCEROS-LICENCIAS.md` | 2 días | `git grep -i gentle` = 0 referencias en targets de compilación de Haiku; 159/159 `.lcb` compilan sin `gentle` ni `reflex`. |

**Total estimado:** **~5 semanas de agente** (`supuesto`), ejecutable **sin bloquear el MVP** porque el motor y `ide-haiku/` no dependen de GENTLE.

---

## 3. Estimación total para dejar el árbol 100 % «publicable» sin licencias en duda

| Nivel de publicación | Qué incluye | Qué ya está listo hoy | Qué falta exactamente | Esfuerzo restante (`supuesto`) |
|---|---|---|---|---|
| **Nivel 1 · Binario / `.hpkg` de Haiku (Motor + `ide-haiku/`)** | `server-community` + `OxtIDE` + Bullet + Qt3D + Python/gnuplot externos | **A1–A4 ejecutados hoy** (`NOTICE`, `thirdparty/libskia/LICENSE`, `thirdparty/libffi/LICENSE`, manifiesto de exclusiones `.hpkg`) | 1) Empaquetar `LICENSE`, `LICENSE-EXCEPTION.md`, `NOTICE` y `NOTICE-OF-MODIFICATIONS.md` en el script `.hpkg` y mostrar `NOTICE` en «Acerca de».<br>2) Retirar `libskia` en F2 (opcional para legalidad ya que ahora tiene `LICENSE`, obligatorio para la arquitectura Haiku). | **0,5 días** al crear el empaquetador `.hpkg` |
| **Nivel 2 · Repositorio público limpio (sin `ide/` legado ni GENTLE)** | Todo el código del motor + `ide-haiku/` + `lc-compile-ng` bajo **GPLv3 + `LICENSE-EXCEPTION.md`** | Inventario completo en `TERCEROS-LICENCIAS.md` + `NOTICE` + `PROTOCOLO-REPOSITORIO.md` | 1) Sustituir GENTLE en `lc-compile` (fases S0–S5: **~5 semanas**).<br>2) Sacar de la rama pública (o excluir del historial público) `toolchain/gentle/` (no redistribuible por Metarga), `toolchain/lc-compile-ffi-java/` (si no se migra), y los ítems sin licencia de `ide/` (`devguides`, `calendar`/`piechart`, `neville-segments.mp4`, `fontawesome.ttf`/`lcideicons.ttf`, `community.openxtalk.plugin.oxtlite`).<br>3) Añadir aviso o reemplazar `thirdparty/tools/perfect.c` (1 hora; solo build-time). | **~5 semanas** (dominado al 95 % por S0–S5 de GENTLE; la limpieza de `ide/` y `perfect.c` toma **< 1 día**) |
