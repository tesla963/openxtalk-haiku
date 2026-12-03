# Expediente — Licencias de raíz y sustitución de GENTLE

**Fecha:** 2026-12-03 · **Emite:** Lisa, por orden de jorge
**Destinatario:** Antigravity · **Respuesta esperada:** opinión, plan de sustitución y ejecución

---

## 0 · La orden de jorge (literal)

> «Me parece que debemos buscar un reemplazo para el IDE gentle. Usarlo nos limita en GUI que vamos a crear. Es una camisa de fuerza y una amenaza legal. **Todo el producto de nuestro trabajo debe estar bajo el paraguas de la licencia global**, o sea GNU GPL v3 + LICENSE-EXCEPTION.md (se mantiene). Con los otros componentes (explícame qué hacen y qué tan difícil es reemplazarlos) preguntemos a Antigravity cómo resolver y planificar su sustitución. Arreglemos esto de las licencias de raíz para comenzar un proyecto que en su momento tendremos que hacer público, porque así el proyecto original, LiveCode, lo estableció.»

**Consecuencia de trabajo:** el proyecto **será público** algún día. Por eso la higiene de licencias no es opcional ni se puede dejar «para cuando distribuyamos»: se arregla ahora.

---

## 1 · Hechos verificados por Lisa (no supuestos)

| # | Hecho | Evidencia |
|---|---|---|
| 1 | GENTLE 97 Campus Edition es **solo para uso personal, educativo y no comercial**; el comercial «requiere una licencia especial de Metarga GmbH» | `toolchain/gentle/LICENSE`, líneas 17-20 |
| 2 | **No se puede redistribuir GENTLE** | ídem: «You may not redistribute GENTLE 97» |
| 3 | El software **generado** con GENTLE se licencia bajo **GPL v2** | ídem, segunda sección del archivo |
| 4 | **El motor NO contiene código de GENTLE.** Su parser de scripts está escrito a mano (`lextable.cpp`, `menuparse.cpp`, `parsedef.h`); no hay archivos `.y`/`.l` ni marcas de generación en `engine/src` | búsqueda en el árbol |
| 5 | GENTLE genera **el parser del compilador de LiveCode Builder**: `toolchain/lc-compile/src/syntax-gen.c`, a partir de `grammar.g` y `syntax.g` | `git grep` de `gentle` en los `.gyp` |
| 6 | También lo usa `toolchain/lc-compile-ffi-java` (runtime `grts`) | `lc-compile-ffi-java-generate.gyp` |
| 7 | Hay **46 archivos** que referencian a gentle | `git grep -l -i gentle \| wc -l` |

**Traducción honesta, y con esto corrijo una idea extendida:** GENTLE **no limita la GUI** que vamos a construir — nuestra GUI es C++ nativo con widgets de Haiku y no pasa por GENTLE. Lo que GENTLE condiciona es **el compilador de LiveCode Builder** (`lc-compile`), es decir, la capacidad de compilar widgets y extensiones escritas en `.lcb`.

Y aun así la orden de reemplazarlo es correcta, por dos razones de peso:
1. Una dependencia **no comercial y no redistribuible** dentro de un producto que será **GPLv3 y público** es una amenaza legal y una mancha en el historial del proyecto.
2. El código generado es **GPLv2**, y GPLv2-only combinado con GPLv3 es un problema de compatibilidad. Reemplazarlo devuelve **todo** al paraguas único: **GPLv3 + LICENSE-EXCEPTION.md**.

---

## 2 · Las cuatro acciones del veredicto (ejecutables hoy, < 2 h)

| # | Acción | Criterio de aceptación |
|---|---|---|
| **A1** | Crear `NOTICE` en la raíz y **empaquetarlo** en el `.hpkg` junto al binario | el paquete instalado contiene el `NOTICE` y el diálogo «Acerca de» lo muestra |
| **A2** | Añadir al árbol los textos que faltan: **BSD-3 de Skia** (sus cabeceras remiten a un `LICENSE` inexistente) y **MIT completo de libffi** | `thirdparty/libskia/LICENSE` y `thirdparty/libffi/LICENSE` existen y su texto coincide con la licencia declarada |
| **A3** | Excluir del `.hpkg`: `ide/` (OpenXTalk Lite, con ítems sin licencia), `toolchain/gentle`, `toolchain/reflex` y `lc-compile` | el manifiesto del paquete no contiene ninguna de esas rutas |
| **A4** | Incluir `LICENSE`, `LICENSE-EXCEPTION.md` y la oferta de código fuente correspondiente (GPLv3 §6) | el `.hpkg` los lleva y el `NOTICE` lo declara |

Y las dos que ya estaban en el inventario: **mención expresa del Independent JPEG Group** (obligación de la licencia IJG) y **crear los dos archivos que el documento de auditoría cita y no existen** (`THIRD-PARTY-NOTICES.md`, `NOTICE-OF-MODIFICATIONS.md`), o eliminar esas citas.

---

## 3 · Qué hace cada componente y qué tan difícil es reemplazarlo

Clasificación para decidir qué se sustituye y qué solo se documenta.

### 3.1 Bloqueantes de la licencia — hay que sustituir

| Componente | Qué hace | Reemplazo | Dificultad |
|---|---|---|---|
| **GENTLE + reflex** | generan el parser del compilador de LCB (`syntax-gen.c`) a partir de `grammar.g` y `syntax.g` | **Bison + re2c** (Bison tiene excepción: sus parsers generados no heredan GPL), o **Lemon** (dominio público) + re2c | **Media-alta**: las gramáticas están en archivos legibles, pero las acciones semánticas son C y hay que migrarlas con pruebas. Estimación: **3–5 semanas** con pruebas de regresión del compilador |
| **libskia** | rasterizado 2D (interfaz y dibujo del motor) | **Ya se retira en F2** por los widgets nativos de Haiku | **Baja**: es una eliminación planificada, no una sustitución |

### 3.2 No se sustituyen: solo se documenta su aviso

| Componente | Qué hace | Por qué no se sustituye |
|---|---|---|
| **libffi** | permite llamar código C desde LCB (puente de funciones) | no hay sustituto práctico; solo falta el texto MIT completo |
| **libcurl** | HTTP/HTTPS del motor | estándar de facto; su curl-license ya está en el árbol |
| **libjpeg** | decodificar JPEG | universal; solo falta la mención al IJG |
| **libpng / libgif / libz / libzip** | PNG, GIF, compresión, ZIP | permisivas y sin fricción; reemplazarlas no aporta nada |
| **libpcre** | expresiones regulares (PCRE1) | permisiva; a futuro se podría pasar a PCRE2, sin urgencia |
| **bsdiff + SHA-2/3** | parches binarios y hashes | son del propio proyecto, permisivas |

### 3.3 Opcionales: se excluyen del paquete y no molestan

| Componente | Qué hace | Decisión |
|---|---|---|
| **libpq / libmysql / libsqlite / libiodbc** | drivers de base de datos (PostgreSQL, MariaDB, SQLite, ODBC) | se empaquetan **solo si se usan**; licencias compatibles (PostgreSQL, LGPL-2.1, dominio público, BSD) |
| **libxml / libxslt** | XML y transformaciones XSLT | MIT; se quedan con aviso |
| **libcairo** | impresión a PDF | LGPL-2.1 o MPL-1.1; válido si se enlaza dinámicamente |
| **libcef** | navegador embebido | **no existe para Haiku**: se excluye |
| **gnuplot** | gráficas del laboratorio de física | se invoca como **programa externo**, nunca enlazado (su licencia no es compatible con enlace GPL); alternativa futura: `matplotlib` (BSD) |

---

## 4 · Lo que se pide a Antigravity

1. **Opinión franca** sobre el reemplazo de GENTLE: ¿de acuerdo?, ¿qué se gana y qué se pierde?, ¿qué alternativa elegiría (Bison+re2c, Lemon, otra) y por qué?
2. **Plan de sustitución** con fases, archivos que se tocan, pruebas de regresión del compilador LCB y criterio de aceptación medible (por ejemplo: compilar los mismos `.lcb` de prueba y comparar el resultado con el actual).
3. **Ejecutar A1–A4** del §2 y las dos de la nota final.
4. **Actualizar** `plan/docs/TERCEROS-LICENCIAS.md` con: la corrección del §1.4 (GENTLE no afecta al motor ni a la GUI, solo a `lc-compile`), las dos citas fantasma, y la sección de sustituciones.
5. **Estimar** el trabajo total para dejar el árbol «publicable»: qué falta para que el repositorio pueda hacerse público sin ninguna licencia en duda.

---

## 5 · Restricciones

- La licencia global **no se toca**: **GNU GPL v3 + `LICENSE-EXCEPTION.md`**.
- Nada se borra: se excluye del paquete y se documenta.
- Toda afirmación con cita o medición; lo no verificado se marca **«no determinado»**.
- Sin push a `main`: rama propia (`licencias/gentle`), y Lisa integra.
