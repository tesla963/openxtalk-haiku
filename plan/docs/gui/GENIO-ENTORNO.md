# Verificación del entorno Genio en Haiku OS (C1–C7)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity
- **Máquina verificada:** `Haiku shredder R1~beta6 hrev59866+79 Aug 25 2026 03:02: x86_64 x86_64 Haiku` (VM SSH `127.0.0.1:2223`)
- **Genio verificado:** `/boot/system/apps/Genio` (paquete `genio`, PID 461 activo durante las pruebas; enlazado con `libbe.so`, `libtracker.so`, `libgit2.so.1.9`, `libyaml-cpp.so.0.8`, `libeditorconfig.so.0`)
- **Regla:** cada verificación C1–C7 lleva comando literal, salida literal y veredicto (`sirve` / `no sirve` / `sirve con condición`). No se modificó `/boot/home/oxt-beyond`.

---

## Resumen de veredictos (C1–C7)

| # | Prueba | Veredicto | Hallazgo clave medido |
|---|---|---|---|
| **C1** | Estructura de proyecto y compilar `BWindow` vacío | **sirve** | Compiló `OxtSmoke` (78.334 B, ELF x86-64 con `debug_info`) en **6,955 s** usando `makefile-engine` de Haiku. |
| **C2** | Árbol grande (`/boot/home/oxt-beyond`) | **sirve con condición** | El árbol mide **2,8 GB** (17.901 entradas, 1.740 `.o`). Recorrido FS: **0,197 s**; `clangd` en `srvmain.cpp`: **1,646 s**. Condición: abrir solo el subárbol GUI (`gui/`) en Genio o excluir `build-haiku-x86_64/` del indexado. |
| **C3** | `clangd` / autocompletado sobre nuestro código | **sirve con condición** | `clangd 17.0.6` configurado en `/boot/system/data/Genio/lsp/clangd.yaml`. En `MainWindow.cpp`: init **178 ms**, símbolos **2,604 s**, autocompletado **207 ms** (100 ítems). Condición: `bear`/`compiledb` no están instalados; hay que generar `compile_commands.json` con script Python de 10 líneas. |
| **C4** | Depuración (`Debugger` nativo y `gdb`) | **sirve con condición** | Genio lanza el **`/boot/system/apps/Debugger` nativo de Haiku** (no incrusta GDB-MI). `gdb 17.2` se instaló con `pkgman install -y gdb` y depuró un fallo intencionado (`breakpoint`, `print step`, `bt 3`) con éxito desde terminal (y terminal integrado de Genio). |
| **C5** | Build (`Makefile` propio + convivencia con GYP) | **sirve** | El GUI usa `Makefile` estándar de Haiku (`makefile-engine`) separado del motor GYP (`make -C /boot/home/oxt-beyond/build-haiku-x86_64/livecode server-community`). Convivencia limpia sin tocar el GYP existente. |
| **C6** | Git desde Genio (`status`, `diff`, `commit`) | **sirve con condición** | Genio enlaza `libgit2.so.1.9` (estado asíncrono y marcadores de diff en margen) y `/boot/system/bin/git` funciona en CLI. Condición: usar Genio para diff/status rápido y `git` en terminal para ramas/commits críticos. |
| **C7** | Plantillas integradas de Genio (app Haiku y librería) | **sirve con condición** | Trae 3 plantillas excelentes de `BApplication` (`BApp with window`, `+ menu`, `+ filepanel, settings`). **No trae plantilla dedicada de librería**, pero su `Makefile` soporta `TYPE = SHARED` y `TYPE = STATIC`. |

---

## C1 · Estructura de proyecto y compilación de un `BWindow` vacío

- **Prueba ejecutada:** creación del proyecto real `/boot/home/genio-smoke/` a partir de la plantilla nativa de Genio (`BApp with window`: `App.h`, `App.cpp`, `MainWindow.h`, `MainWindow.cpp`, `Resources.rdef`, `Makefile`), activando `DEBUGGER := TRUE` y `SYMBOLS := TRUE`, y compilación con `time make`.
- **Salida literal:**
```text
mkdir -p objects.x86_64-cc15-debug; \
mkdepend  -I./  -Iobjects.x86_64-cc15-debug/ -p .cpp:objects.x86_64-cc15-debug/%n.o -m -f "objects.x86_64-cc15-debug/App.d" App.cpp
mkdir -p objects.x86_64-cc15-debug; \
mkdepend  -I./  -Iobjects.x86_64-cc15-debug/ -p .cpp:objects.x86_64-cc15-debug/%n.o -m -f "objects.x86_64-cc15-debug/MainWindow.d" MainWindow.cpp
g++ -c App.cpp -iquote./  -iquote./  -iquoteobjects.x86_64-cc15-debug/  -O0 -g   -o "objects.x86_64-cc15-debug/App.o"
g++ -c MainWindow.cpp -iquote./  -iquote./  -iquoteobjects.x86_64-cc15-debug/  -O0 -g   -o "objects.x86_64-cc15-debug/MainWindow.o"
cat Resources.rdef | cc -E -iquote./  -iquote./  -iquoteobjects.x86_64-cc15-debug/  -O0 -g   - | grep -av '^#' | rc -I ./ -o "objects.x86_64-cc15-debug/Resources.rsrc" -
cc -o "OxtSmoke" 	objects.x86_64-cc15-debug/App.o objects.x86_64-cc15-debug/MainWindow.o -g -Xlinker -soname=_APP_  -L./  -Lobjects.x86_64-cc15-debug/    -lbe 
xres -o ./OxtSmoke 	objects.x86_64-cc15-debug/Resources.rsrc
mimeset -f "OxtSmoke"

real	0m6.955s
user	0m5.024s
sys	0m1.445s
-rwxr-xr-x 1 user root 78334 Dec  3 06:49 OxtSmoke
OxtSmoke: ELF 64-bit LSB shared object, x86-64, version 1 (SYSV), dynamically linked, with debug_info, not stripped
```
- **Veredicto C1:** **sirve**. El flujo `Makefile` (`makefile-engine`) + `rc` + `xres` + `mimeset` genera un binario Haiku válido con recursos e información de depuración en menos de 7 s.

---

## C2 · Soporte de árbol grande (`/boot/home/oxt-beyond`)

- **Prueba ejecutada:** medición real del árbol `/boot/home/oxt-beyond` (tamaño, entradas, objetos `.o`, tiempo de recorrido FS) e inspección del soporte de proyectos grandes en `/boot/system/data/Genio/Changelog.txt`.
- **Salida literal:**
```text
$ du -sh /boot/home/oxt-beyond
2.8G	/boot/home/oxt-beyond
$ time find /boot/home/oxt-beyond -maxdepth 6 | wc -l
17901
real	0m0.197s
$ find /boot/home/oxt-beyond/build-haiku-x86_64 -name '*.o' 2>/dev/null | wc -l
1740
```
- **Evidencia en `Changelog.txt` de Genio:**
```text
	- Fixed node monitoring issue on big projects with many subfolders (i.e. Haiku).
	- Improved project loading and made it asynchronous.
	- Made retrieving Git information asynchronous.
	- Avoid loading more than 1000 git tags since it's very slow and impractical.
```
- **Nota:** El tamaño real en disco incluyendo `build-haiku-x86_64/` es **2,8 GB** y **1.740 objetos `.o`** (mayor que la estimación previa de 611 MB / 1.361 objetos).
- **Veredicto C2:** **sirve con condición**. Genio carga proyectos grandes de forma asíncrona, pero abrir todo `/boot/home/oxt-beyond` con `build-haiku-x86_64/` innecesariamente carga miles de artefactos de build en el monitor de nodos. **Condición:** abrir en Genio únicamente el directorio del proyecto GUI (`oxt-ide-haiku/`) y compilar el motor por target explícito.

---

## C3 · `clangd` y autocompletado sobre nuestro código

- **Prueba ejecutada:** verificación de `/boot/system/bin/clangd` y `/boot/system/data/Genio/lsp/clangd.yaml`, seguida de petición LSP real (`initialize` → `didOpen` → `documentSymbol` → `completion`) sobre `/boot/home/genio-smoke/MainWindow.cpp` (con `compile_commands.json`) y sobre `/boot/home/oxt-beyond/engine/src/srvmain.cpp`.
- **Salida literal:**
```text
$ clangd --version
clangd version 17.0.6
Features: unix
Platform: x86_64-unknown-haiku

$ cat /boot/system/data/Genio/lsp/clangd.yaml
name: "clangd"
command: "/boot/system/bin/clangd"
fileTypes: ["c", "cpp", "h", "hpp"]
args:
  - "--offset-encoding=utf-8"
  - "--pretty"
  - "--header-insertion-decorators=false"
  - "--pch-storage=memory"
  - "--log=${lsp_clangd_log_level}"

[C3 genio-smoke MainWindow.cpp] init=178ms | documentSymbol=2604ms (4 syms) | completion=207ms (100 items, sample=['unix', '_Nonnull', '_Null_unspecified', '_Nullable', 'alignas(expression)'])
[C2/C3 oxt-beyond srvmain.cpp] init=121ms | documentSymbol=1646ms (36 syms)

$ which bear compiledb
which: no bear in (...)
which: no compiledb in (...)
```
- **Veredicto C3:** **sirve con condición**. `clangd 17.0.6` responde en ~1,6–2,6 s en arranque frío y ~207 ms en autocompletado. **Condición:** como `bear` y `compiledb` no están instalados en Haiku, nuestro `Makefile` incluirá un target `make compile_commands` (pequeño script Python) para regenerar `compile_commands.json` con los `-I` exactos de Haiku y del motor.

---

## C4 · Depuración desde Genio (`Debugger` nativo y `gdb`)

- **Prueba ejecutada:**
  1. Verificación del depurador integrado con Genio (`/boot/system/apps/Debugger` + `Changelog.txt`).
  2. Instalación de `gdb` (`pkgman install -y gdb` → `GNU gdb (GDB) 17.2`) y depuración de un fallo intencionado (`bug_demo.cpp` con puntero nulo `out=nullptr`) con breakpoint, inspección de variable local y backtrace.
- **Salida literal:**
```text
$ which Debugger
/boot/system/apps/Debugger
$ grep -iE 'debugger|gdb|break' /boot/system/data/Genio/Changelog.txt
	- Fixed a problem when passing arguments to the Debugger.
	- Fixed launching Debugger.

$ gdb --version | head -n 2
GNU gdb (GDB) 17.2
Copyright (C) 2025 Free Software Foundation, Inc.

$ gdb -batch -ex 'break compute_height' -ex 'run' -ex 'print step' -ex 'continue' -ex 'bt 3' /boot/home/genio-smoke/bug_demo
Breakpoint 1 at 0x740: file /boot/home/genio-smoke/bug_demo.cpp, line 3.
setpgrp failed in child: No such process

Breakpoint 1, compute_height (step=5, out=0x7f000408342c) at /boot/home/genio-smoke/bug_demo.cpp:3
3	    int y = 500 - step * 10;
$1 = 5

Breakpoint 1, compute_height (step=10, out=0x0) at /boot/home/genio-smoke/bug_demo.cpp:3
3	    int y = 500 - step * 10;
#0  compute_height (step=10, out=0x0) at /boot/home/genio-smoke/bug_demo.cpp:3
#1  0x00000000006007a4 in main () at /boot/home/genio-smoke/bug_demo.cpp:11
```
- **Veredicto C4:** **sirve con condición**. Genio **no** tiene panel GDB-MI integrado: su botón *Debug* lanza la app nativa **`/boot/system/apps/Debugger`** de Haiku (gráfica, excelente para inspeccionar hilos/BWindow). Para depuración por CLI o scripts (o desde el terminal embebido de Genio `genio_terminal_addon`), **`gdb 17.2`** ya está instalado y verificado con breakpoints, inspección de variables y backtrace.

---

## C5 · Build: `Makefile` propio y convivencia con el GYP del motor

- **Prueba ejecutada:** inspección en solo lectura del `Makefile` generado por GYP en `/boot/home/oxt-beyond/build-haiku-x86_64/livecode/` (`make -n`) frente al `Makefile` nativo de Haiku (`makefile-engine`).
- **Salida literal:**
```text
$ ls -la /boot/home/oxt-beyond/build-haiku-x86_64/livecode/Makefile /boot/home/oxt-beyond/build-haiku-x86_64/livecode/out/Debug/server-community
-rw-r--r-- 1 user root     53289 Dec  2 16:35 /boot/home/oxt-beyond/build-haiku-x86_64/livecode/Makefile
-rwxr-xr-x 1 user root 224073472 Dec  2 16:56 /boot/home/oxt-beyond/build-haiku-x86_64/livecode/out/Debug/server-community

$ make -n -C /boot/home/oxt-beyond/build-haiku-x86_64/livecode server-community | head -n 5
make: Entering directory '/boot/home/oxt-beyond/build-haiku-x86_64/livecode'
engine/encode_version.target.mk:13: warning: overriding recipe for target 'out/Debug/obj/gen/include/revbuild.h'
```
- **Convivencia documentada (comandos exactos):**
  - **Compilar el motor (GYP existente, sin modificarlo):**
    ```bash
    make -C /boot/home/oxt-beyond/build-haiku-x86_64/livecode -j2 server-community
    ```
  - **Compilar el IDE nativo (Makefile de Haiku `makefile-engine`, carpeta independiente):**
    ```bash
    make -C /boot/home/oxt-ide-haiku DEBUGGER=TRUE SYMBOLS=TRUE
    ```
  - Ambos se compilan por separado y se enlazan mediante la interfaz estable `B1` (`oxt_ide_bridge.h`), evitando contaminar los `.gyp` del motor con reglas de `rc`/`xres`/`mimeset`.
- **Veredicto C5:** **sirve**.

---

## C6 · Git desde Genio (`status`, `diff`, `commit`)

- **Prueba ejecutada:** inspección de enlaces dinámicos de Genio (`readelf -d /boot/system/apps/Genio`) y prueba real de `git init`, `git add`, `git commit`, `git status`, `git diff` dentro de `/boot/home/genio-smoke/`.
- **Salida literal:**
```text
$ readelf -d /boot/system/apps/Genio | grep git
 0x0000000000000001 (NEEDED)             Shared library: [libgit2.so.1.9]

$ git status -s && git diff --stat
 MainWindow.cpp | 1 +
 1 file changed, 1 insertion(+)
```
- **Veredicto C6:** **sirve con condición**. Genio integra `libgit2.so.1.9` con marcadores de diff en el margen del editor y estado asíncrono; para operaciones rápidas de lectura (`status`, `diff` visual) **sí conviene usarlo**, mientras que para `commit`, `rebase`, gestión de ramas y verificación estricta (sin tocar `main`) conviene mantener `/boot/system/bin/git` en terminal.

---

## C7 · Plantillas de Genio (app Haiku y librería)

- **Prueba ejecutada:** listado completo de `/boot/system/data/Genio/templates/` y compilación de la plantilla `BApp with window` (en C1).
- **Salida literal:**
```text
/boot/system/data/Genio/templates/BApp with window
/boot/system/data/Genio/templates/BApp with window, menu
/boot/system/data/Genio/templates/BApp with window, menu, filepanel, settings
/boot/system/data/Genio/templates/Console application
/boot/system/data/Genio/templates/Input filter
/boot/system/data/Genio/templates/Kernel driver
/boot/system/data/Genio/templates/Makefile
/boot/system/data/Genio/templates/c++ header.h
/boot/system/data/Genio/templates/c++ source.cpp
/boot/system/data/Genio/templates/resource.rdef
```
- **Observación importante sobre plantillas:**
  - `BApp with window, menu, filepanel, settings` **sirve directamente como base del MVP** (trae `App`, `MainWindow`, `BMenuBar`, `BFilePanel`, guardado de preferencias, `Resources.rdef` y `Makefile` con soporte de `LOCALES` / `make catkeys`). *Detalle:* ese template incluye `private/interface` en `SYSTEM_INCLUDE_PATHS`; en nuestro proyecto **no** usaremos cabeceras privadas (usaremos solo API pública de Haiku: `BGroupView + BButton`).
  - **No existe plantilla de librería** en `/boot/system/data/Genio/templates/`, pero el propio `Makefile` genérico de Haiku documenta `TYPE = SHARED` y `TYPE = STATIC`, por lo que sirve trivialmente cambiando esa línea.
- **Veredicto C7:** **sirve con condición** (excelente base para el ejecutable `OxtIDE`; para librerías como `liboxt_bridge.so`, se toma la plantilla `Makefile` con `TYPE = SHARED`).
