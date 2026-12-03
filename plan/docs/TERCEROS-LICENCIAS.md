# Auditoría de Licencias de Terceros — `openxtalk-haiku-base`

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (construye sobre la medición base de Lisa)
- **Árbol auditado:** `tesla963/openxtalk-haiku-base` (`main` + rama `haiku-server-port`, commit `53a923d3`)
- **Base legal del proyecto (raíz de `openxtalk-haiku-base`, verificado con `git ls-tree main` y `git ls-tree haiku-server-port`):**
  - `./LICENSE` (**GPLv3**)
  - `./LICENSE-EXCEPTION.md` (excepción adicional de LiveCode Ltd que cubre **solo** Microsoft ATL y OpenSSL)
  - `./NOTICE` *(creado en rama `licencias/gentle`, 18.399 B — consolida todos los avisos BSD/MIT/IJG/libpng/zlib/Bullet/Qt3D y la oferta de código fuente GPLv3 §6)*
  - `./NOTICE-OF-MODIFICATIONS.md` (33 líneas, raíz del repo; *nota: existe en `main` y `haiku-server-port` de `openxtalk-haiku-base`, pero NO existe dentro de `plan/` ni en el clon viejo de la VM*)
  - `./THIRD-PARTY-NOTICES.md` (1.001 líneas, raíz del repo; *nota: existe en `main` y `haiku-server-port` de `openxtalk-haiku-base` como inventario heredado para Windows/macOS/Linux; NO cubre Haiku*)
- **Regla de auditoría:** cada fila incluye ruta exacta y cita literal o estado `no determinado`. No se adorna ningún hueco.

---

## 1. Inventario completo de componentes de terceros

### 1.1 Las 23 carpetas en `thirdparty/`

*(Nota sobre «¿Viaja en binario?»: hoy el binario `server-community` de Haiku **NO** incluye ningún archivo `NOTICE` ni bandera `--licenses`; todas las licencias abajo existen **solo en el árbol fuente** hasta que se empaquete `NOTICE` junto al binario/paquete `.hpkg`.)*

| # | Componente | Versión verificada | Licencia | Ruta exacta del aviso + cita literal | Enlazado en Haiku | ¿Aviso viaja en binario hoy? |
|---:|---|---|---|---|---|---|
| 1 | `thirdparty/headers` | `no determinado` | LGPL-2.1 (`audiofile.h`, `gtk/*.h`), BSD (`valgrind.h`) | Sin archivo propio; cabeceras en `thirdparty/headers/linux/include/audiofile.h` (*«Copyright (C) 1998-2000, Michael Pruett ... GNU Library General Public License»*) | **No** (solo Linux) | Solo en fuente |
| 2 | `thirdparty/libcairo` | `1.9.4` (`ORIGIN`) | LGPL-2.1 o MPL-1.1 (pixman: MIT-style) | `thirdparty/libcairo/docs/COPYING` (*«GNU Lesser General Public License (LGPL) version 2.1 or the Mozilla Public License (MPL) version 1.1»*) | Opcional (`revPDFPrinter`) | Solo en fuente |
| 3 | `thirdparty/libcef` | `156.0.26` (`include/cef_version.h`) | BSD 3-Clause | `thirdparty/libcef/LICENSE.txt` (*«Copyright (c) 2008-2020 Marshall A. Greenblatt. Portions Copyright (c) 2006-2009 Google Inc.»*) | **No** en Haiku | Solo en fuente |
| 4 | `thirdparty/libcurl` | `8.22.0` (`include/curl/curlver.h`) | curl (MIT/X-style) | `thirdparty/libcurl/COPYING` (*«Copyright (c) 1996 - 2026, Daniel Stenberg...»*) | Sí (o sistema) | Solo en fuente |
| 5 | `thirdparty/libexpat` | `2.10.0` (`expat_config.h`) | MIT | `thirdparty/libexpat/NOTICE` (*«Copyright (c) 1998-2000 Thai Open Source Software Center Ltd... 2001-2025 Expat maintainers»*) | **No** (Android) | Solo en fuente |
| 6 | `thirdparty/libffi` | `3.2.1` (`include_win64/fficonfig.h`, git `ee718066`) | MIT | **`thirdparty/libffi/LICENSE` creado en A2** (1.152 B, extraído verbatim de `thirdparty/libffi/include_win64/ffi.h`) + incluido en `./NOTICE` | Sí (`libfoundation`/LCB) | En `./NOTICE` (listo para `.hpkg`) |
| 7 | `thirdparty/libfreetype` | `2.14.3` (`ORIGIN`, `THIRD-PARTY-NOTICES.md`) | FTL (BSD-like) o GPLv2 | `thirdparty/libfreetype/docs/LICENSE.TXT` (*«FREETYPE LICENSES ... FTL / GPLv2»*) | Opcional | Solo en fuente |
| 8 | `thirdparty/libgif` | `6.1.3` (`ORIGIN.txt`, `THIRD-PARTY-NOTICES.md`) | MIT | `thirdparty/libgif/docs/COPYING` (*«= MIT LICENSE / Permission is hereby granted, free of charge...»*) | Sí (`libgraphics`) | Solo en fuente |
| 9 | `thirdparty/libharfbuzz` | `0.9.28` (`src/hb-version.h`) | Old MIT | **Sin archivo `COPYING` propio.** Texto completo en cabeceras/fuentes, ej. `thirdparty/libharfbuzz/src/hb-blob.cc` (*«Copyright © 2009 Red Hat, Inc. ... Permission is hereby granted, without written agreement...»*) | **No** en Haiku | Solo en fuente |
| 10 | `thirdparty/libiodbc` | `no determinado` (`ORIGIN` / headers) | LGPL-2.0 o BSD | `thirdparty/libiodbc/docs/LICENSE` + `LICENSE.BSD` + `LICENSE.LGPL` | **No** en Haiku | Solo en fuente |
| 11 | `thirdparty/libjpeg` | `9f` (`docs/README`: *«release 9f of 14-Jan-2024»*) | IJG License | `thirdparty/libjpeg/docs/README` (sección *«LEGAL ISSUES»*) | Sí (`libgraphics`) | Solo en fuente |
| 12 | `thirdparty/libmysql` | `3.4.11` MariaDB Connector/C (`ORIGIN`; `mariadb_version.h` dice `10.8.8-MariaDB`) | LGPL-2.1+ | `thirdparty/libmysql/COPYING.LIB` (*«GNU LESSER GENERAL PUBLIC LICENSE Version 2.1»*) | Solo driver `dbmysql` | Solo en fuente |
| 13 | `thirdparty/libopenssl` | Enlaza sistema (OpenSSL 3.x en Haiku) | Apache 2.0 (OpenSSL 3) | **No vendoriza fuentes:** solo `thirdparty/libopenssl/libopenssl.gyp` + `ssl.stubs`. Aviso cubierto por `LICENSE-EXCEPTION.md` y paquete del sistema. | Dinámico (sistema) | Sistema Haiku |
| 14 | `thirdparty/libpcre` | `8.45` (`THIRD-PARTY-NOTICES.md`) | BSD 3-Clause | `thirdparty/libpcre/docs/LICENCE` (referenciada por `COPYING`) | Sí (`engine`) | Solo en fuente |
| 15 | `thirdparty/libpng` | `1.6.59` (`include/png.h`) | libpng License v2 | `thirdparty/libpng/docs/LICENSE` (*«PNG Reference Library License version 2 / Copyright (c) 1995-2026»*) | Sí (`libgraphics`) | Solo en fuente |
| 16 | `thirdparty/libpq` | `17.12` (`src/include/pg_config.h`) | PostgreSQL License (MIT/BSD-like) | `thirdparty/libpq/COPYRIGHT` (*«Portions Copyright (c) 1996-2026, PostgreSQL Global Development Group»*) | Solo driver `dbpostgresql` | Solo en fuente |
| 17 | `thirdparty/libskia` | rev `20471894eaa441193d5ae8f2395e8244c91c55af` (`git-revision.txt`) | BSD 3-Clause | **`thirdparty/libskia/LICENSE` creado en A2** (1.475 B, BSD-3-Clause extraído verbatim de `ide/Open Source Licenses.txt`) + incluido en `./NOTICE` | **Sí** (actualmente en `server-community`; sale en F2) | En `./NOTICE` (listo para `.hpkg`) |
| 18 | `thirdparty/libsqlite` | SQLite `3.54.1` (`include/sqlite3.h`) + `sqlitedataset 0.1.0` | Public Domain (SQLite) + MIT (`sqlitedataset`) | `thirdparty/libsqlite/include/sqlite3.h` (Public Domain) + `thirdparty/libsqlite/docs/LICENSE` (*«Copyright (c) 2002, Leo Seib, Hannover»*, MIT) | Solo driver `dbsqlite` | Solo en fuente |
| 19 | `thirdparty/libxml` | `2.15.4` (`include/libxml/xmlversion.h`) | MIT | `thirdparty/libxml/docs/COPYING` (*«Copyright (C) 1998-2012 Daniel Veillard»*) | Sí (`revXML`) | Solo en fuente |
| 20 | `thirdparty/libxslt` | `1.1.45` (`include/libxslt/xsltconfig.h`) | MIT | `thirdparty/libxslt/docs/COPYING` (*«Copyright (C) 2001-2002 Daniel Veillard»*) | Sí (`revXML`) | Solo en fuente |
| 21 | `thirdparty/libz` | `1.3.2` (`include/zlib.h`) | zlib License | `thirdparty/libz/docs/README` (sección *«Copyright notice»*) | Sí (`engine` / sistema Haiku) | Solo en fuente |
| 22 | `thirdparty/libzip` | `1.12.1` (`include/zipconf.h`) | BSD 3-Clause | `thirdparty/libzip/docs/LICENSE` (*«Copyright (C) 1999-2026 Dieter Baron and Thomas Klausner»*) | Sí (`revZip`) | Solo en fuente |
| 23 | `thirdparty/tools` | `no determinado` | `apkbuilder`: Apache 2.0 · `perfect.c`: **sin aviso** | `thirdparty/tools/apkbuilder` (*«Copyright 2005-2007, The Android Open Source Project ... Apache License, Version 2.0»*); `thirdparty/tools/perfect.c` cita URL de Bob Jenkins pero **sin licencia explícita**. | **No** (solo build-time) | Solo en fuente |

### 1.2 Otros componentes de terceros fuera de `thirdparty/` (en el árbol)

| Componente | Versión | Licencia | Ruta exacta del aviso | Uso en Haiku | ¿Viaja en binario? |
|---|---|---|---|---|---|
| `bsdiff` (Colin Percival) | `no determinado` | BSD 2-Clause | Cabecera de `engine/src/bsdiff_build.cpp` y `bsdiff_apply.cpp` | Sí (`engine`) | Solo en fuente |
| SHA-2 / SHA-3 (RHash, Aleksey Kravchenko) | `no determinado` | MIT-style (0BSD/MIT) | Cabecera de `engine/src/sha256.cpp`, `sha512.cpp`, `sha3.cpp` | Sí (`engine`) | Solo en fuente |
| `gyp` | `no determinado` | BSD 3-Clause | `gyp/LICENSE` | Solo build-time | No |
| `toolchain/gentle` (GENTLE 97 Campus Edition) | `97` | **No comercial + generado bajo GPLv2** | `toolchain/gentle/LICENSE` (detallado en `THIRD-PARTY-NOTICES.md` §GENTLE) | Solo build-time (`lc-compile`) | **NO distribuir en Haiku** |
| `extensions/libraries/ini/inih` (Ben Hoyt) | `no determinado` | BSD 3-Clause | `extensions/libraries/ini/inih/LICENSE.txt` | Opcional | Solo en fuente |
| `extensions/libraries/timezone/tz` (IANA) | `no determinado` | Public Domain + BSD 3-Clause | `extensions/libraries/timezone/tz/LICENSE` | Opcional | Solo en fuente |
| `mergjson` + `jansson` | `no determinado` | MIT (`jansson`) | `mergjson/LICENSE.txt`, `mergjson/jansson/LICENSE` | Opcional | Solo en fuente |
| `ide/` (OpenXTalk Lite 1.15) | `1.15` | GPLv3 + **varios ítems sin licencia** (ver §2) | `THIRD-PARTY-NOTICES.md` §Still to review | **NO se distribuye en Haiku** (usamos `ide-haiku/` propio) | No |

### 1.3 Dependencias externas del sistema en Haiku OS (HaikuPorts)

| Componente | Versión verificada en VM | Licencia | Compatibilidad con GPLv3 | Forma de uso en Haiku |
|---|---|---|---|---|
| **Bullet Physics** (`bullet-3.17-3`) | `3.17-3` | **zlib License** | Compatible (100 %) | Enlace dinámico (`libBulletDynamics.so.3.17`) |
| **Qt6 / Qt3D** (`qt6_3d`) | `6.10.3` | **LGPLv3 / GPLv3** | Compatible (100 %) | Proceso hijo aislado (`oxt-3d-worker`) |
| **Python 3** | `3.14.7` | **PSF License v2** | Compatible (100 %) | Proceso externo (`oxt-python` / B3) |
| **gnuplot** *(pendiente instalar)* | HaikuPorts `6.x` (`no determinado` aún) | **gnuplot license** (incompatible para enlace GPL) | **OK solo como CLI externo** | Invocado como subproceso externo (`F10`), nunca enlazado |
| **Haiku OS system libs** (`libbe`, `libroot`, `libtracker`, `libnetwork`, `libiconv`, `libz`) | `R1~beta6` | **MIT** (Haiku) | Compatible (GPLv3 §1 *System Libraries*) | Enlace dinámico del SO |

---

## 2. Componentes SIN aviso verificable (sin adornos)

1. **`thirdparty/libskia/` (RESUELTO en A2, y se retira en F2):** se añadió `thirdparty/libskia/LICENSE` (BSD-3-Clause, 1.475 B) y se incluyó en `./NOTICE`.
2. **`thirdparty/libffi/` (RESUELTO en A2):** se añadió `thirdparty/libffi/LICENSE` (MIT completo, 1.152 B) y se incluyó en `./NOTICE`.
3. **`thirdparty/tools/perfect.c` (BAJO, solo build-time):** no tiene licencia en el archivo (solo URL de Bob Jenkins). Excluido del `.hpkg` (`plan/docs/HPKG-EXCLUSIONES-LICENCIAS.md`).
4. **`toolchain/gentle/` — GENTLE 97 Campus Edition (CRÍTICO para publicación del árbol, *corregido con verificación de Lisa*):**
   `toolchain/gentle/LICENSE` contiene **dos secciones** con restricciones severas:
   - **Sección 1 (GENTLE 97 Campus Edition):** uso gratuito **solo personal, educativo o en proyectos no comerciales**; exige explícitamente *«Commercial usage of any kind requires a special license from Metarga GmbH»* y prohíbe la redistribución: *«You may not redistribute GENTLE 97»*.
   - **Sección 2 (Software generado con GENTLE):** el código generado y su runtime (`grts`) se licencian bajo **GNU GPL versión 2** (texto GPLv2 adjunto en el mismo archivo).
   - **Alcance exacto verificado (corrección sobre v1):** GENTLE **NO toca el motor (`engine/src`) ni la GUI nativa (`ide-haiku/`)**. El parser de scripts del motor es manual (`lextable.cpp`, `menuparse.cpp`, `parsedef.h`). GENTLE se usa únicamente en `toolchain/lc-compile/` (8.467 lín. `.g` que generan `syntax-gen.c` y las fases de compilación de LiveCode Builder) y en `toolchain/lc-compile-ffi-java/` (3.642 lín. `.g`, solo Android/Java).
   - **Plan de solución:** excluido de todo `.hpkg` (`HPKG-EXCLUSIONES-LICENCIAS.md`) y planificada su sustitución por **Bison 3.8.2 + Flex 2.6.4 + C++17 (GPLv3)** en `plan/docs/PLAN-SUSTITUCION-GENTLE.md`.
5. **Restos en `ide/` de OpenXTalk Lite (NO afectan a Haiku si no empaquetamos `ide/`):** `community.ferruslogic.plugin.devguides` (sin licencia), `com.livecode.widget.calendar` y `piechart` (sin autor ni licencia), `neville-segments.mp4` (sin autor ni licencia), `ide/Documentation/linked_files/` (sin términos), `fontawesome.ttf`/`lcideicons.ttf` (sin aviso), `community.openxtalk.plugin.oxtlite` (cláusula adicional anti-LiveCode incompatible con GPLv3 §7). **Solución limpia:** el paquete `.hpkg` de Haiku **excluye `ide/` por completo** y usa únicamente `ide-haiku/` (GPLv3 propio).

---

## 3. Propuesta de archivo `NOTICE` para la raíz (y distribución en `.hpkg`)

Al distribuir cualquier binario o paquete `.hpkg` de OpenXTalk-Beyond para Haiku OS, debe incluirse junto al ejecutable (en `/boot/system/data/licenses/OpenXTalk-Beyond` o junto al binario y en el diálogo «Acerca de») un archivo **`NOTICE`** con esta estructura base:

```text
OpenXTalk-Beyond (Haiku OS Edition)
Copyright (C) LiveCode Ltd, OpenXTalk contributors, and OpenXTalk-Beyond Haiku contributors.
Licensed under the GNU General Public License, version 3 (see LICENSE).
Additional permission for ATL and OpenSSL: see LICENSE-EXCEPTION.md.
Record of modifications (GPLv3 §5a): see NOTICE-OF-MODIFICATIONS.md.

This binary distribution includes or links the following third-party software.
Their respective copyright notices and licence terms are preserved below:

1. Skia (BSD 3-Clause) — Copyright (c) 2011-2021 Google Inc.
   [Insertar texto completo BSD-3-Clause de Skia rev 20471894 antes de distribuir si libskia sigue enlazada]

2. libffi 3.2.1 (MIT) — Copyright (c) 1996-2014 Anthony Green, Red Hat, Inc. and others.
   [Insertar texto completo MIT de libffi]

3. libpng 1.6.59 (libpng License v2) — Copyright (c) 1995-2026 The PNG Reference Library Authors.
   Fuente: thirdparty/libpng/docs/LICENSE

4. libjpeg 9f (IJG License) — This software is based in part on the work of the Independent JPEG Group.
   Fuente: thirdparty/libjpeg/docs/README (sección LEGAL ISSUES)

5. giflib 6.1.3 (MIT) — Fuente: thirdparty/libgif/docs/COPYING

6. zlib 1.3.2 (zlib License) — Copyright (C) 1995-2026 Jean-loup Gailly and Mark Adler.
   Fuente: thirdparty/libz/docs/README

7. PCRE 8.45 (BSD 3-Clause) — Copyright (c) 1997-2021 University of Cambridge.
   Fuente: thirdparty/libpcre/docs/LICENCE

8. libxml2 2.15.4 & libxslt 1.1.45 (MIT) — Copyright (C) 1998-2012 Daniel Veillard.
   Fuentes: thirdparty/libxml/docs/COPYING, thirdparty/libxslt/docs/COPYING

9. libzip 1.12.1 (BSD 3-Clause) — Copyright (C) 1999-2026 Dieter Baron and Thomas Klausner.
   Fuente: thirdparty/libzip/docs/LICENSE

10. libcurl 8.22.0 (curl/MIT-style) — Copyright (c) 1996-2026 Daniel Stenberg and contributors.
    Fuente: thirdparty/libcurl/COPYING

11. bsdiff (BSD 2-Clause) — Copyright 2003-2005 Colin Percival (engine/src/bsdiff_*.cpp).

12. RHash SHA-2/SHA-3 (MIT-style) — Copyright (c) 2013 Aleksey Kravchenko (engine/src/sha*.cpp).

13. Bullet Physics 3.17 (zlib License) — Copyright (c) 2003-2021 Erwin Coumans (paquete HaikuPorts).

14. Qt6 / Qt3D 6.10.3 (LGPLv3 / GPLv3) — The Qt Company Ltd (proceso separado oxt-3d-worker).

15. [Si se incluyen drivers DB] SQLite 3.54.1 (Public Domain) + sqlitedataset 0.1.0 (MIT),
    libpq 17.12 (PostgreSQL License), MariaDB Connector/C 3.4.11 (LGPL-2.1+).
```

---

## 4. Regla incorporada a `plan/docs/PROTOCOLO-REPOSITORIO.md`

Se añade en `plan/docs/PROTOCOLO-REPOSITORIO.md` §4:
- **Ningún componente de terceros entra al repositorio ni se distribuye en un binario/paquete `.hpkg` sin su licencia verificada, ruta exacta de aviso y fila en `plan/docs/TERCEROS-LICENCIAS.md`.**
- **Al añadir, actualizar o retirar un componente de terceros, el archivo `NOTICE` se regenera en el mismo commit.**

---

## 5. Clasificación de sustituciones (del expediente §3) y veredicto

| Categoría | Componentes | Acción definitiva |
|---|---|---|
| **Sustituir (bloqueantes)** | `GENTLE + reflex` (`lc-compile`), `libskia` | Sustituir GENTLE por **Bison 3.8.2 + Flex 2.6.4 + C++17** (`PLAN-SUSTITUCION-GENTLE.md`, ~5 semanas); `libskia` se retira en **F2** por widgets nativos de Haiku. |
| **No sustituir (solo aviso en `NOTICE`)** | `libffi`, `libcurl`, `libjpeg` (con mención IJG), `libpng`, `libgif`, `libz`, `libzip`, `libpcre`, `bsdiff`, `RHash SHA-2/3`, `libxml`, `libxslt`, `Bullet 3.17`, `Qt6/Qt3D` | Licencias permisivas o LGPLv3/GPLv3 compatibles; ya incorporadas en `./NOTICE`. |
| **Opcionales / excluidos del `.hpkg`** | `libpq`/`libmysql`/`libsqlite`/`libiodbc` (solo si se usan), `libcairo` (dinámico), `libcef` (no existe en Haiku), `gnuplot` (solo proceso CLI externo), `ide/` (OpenXTalk Lite), `toolchain/gentle`/`reflex`/`lc-compile` | Reglas cerradas en `plan/docs/HPKG-EXCLUSIONES-LICENCIAS.md`. |

### Veredicto actualizado tras ejecutar A1–A4

- **Para distribuir binarios / `.hpkg` de Haiku (motor + `ide-haiku/`):** **LISTO** en cuanto el script de empaquetado `.hpkg` copie `./LICENSE`, `./LICENSE-EXCEPTION.md`, `./NOTICE`, `./NOTICE-OF-MODIFICATIONS.md` y aplique `plan/docs/HPKG-EXCLUSIONES-LICENCIAS.md` (A1–A4 ya están ejecutados en el árbol).
- **Para hacer PÚBLICO el repositorio completo sin ninguna licencia en duda:** falta completar `PLAN-SUSTITUCION-GENTLE.md` (S0–S5, ~5 semanas) y retirar de la rama pública `toolchain/gentle/`, los ítems sin licencia de `ide/` y `thirdparty/tools/perfect.c`.

---

## 6. Preguntas abiertas para jorge (decisiones de cumplimiento)

| # | Pregunta abierta | Por qué importa |
|---|---|---|
| **(a)** | **¿Excluimos explícitamente `lc-compile` y todo `gentle`/`reflex` del paquete `.hpkg` de Haiku?** | Evita redistribuir GENTLE 97 (prohibido por su licencia) y evita enviar el runtime generado bajo GPLv2 dentro del paquete Haiku. |
| **(b)** | **¿Preguntamos a los mantenedores de OpenXTalk (`SethMorrowSoftware/OpenXTalk-Beyond`) cómo gestionan legalmente GENTLE?** | En su propio `THIRD-PARTY-NOTICES.md` (líneas 968–972) reconocen que la compatibilidad GPLv2/no-comercial con GPLv3 «no ha sido revisada». |
| **(c)** | **¿Evaluamos a futuro reemplazar el parser generado por GENTLE?** | Sustituir GENTLE por un generador libre compatible con GPLv3 (ej. Bison/Flex o parser manual) elimina de raíz la dependencia GPLv2/no-comercial si se planea uso comercial. |
| **(d)** | **Si se necesitara licencia comercial de Metarga GmbH para GENTLE, ¿cuánto costaría y sigue vigente?** | Permite comparar el coste de licenciar Metarga frente al esfuerzo técnico de reemplazar el parser. |
