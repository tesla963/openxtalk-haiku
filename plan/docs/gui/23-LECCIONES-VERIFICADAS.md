# 23 · Lecciones verificadas (tarjeta de referencia)

**Fecha:** 2026-12-03 · **Autor:** Lisa · **Origen:** verificación propia de las entregas de Antigravity y del entorno real de Haiku.
**Uso:** consultar antes de escribir código. Cada línea está medida; ninguna es suposición.

---

## 1 · Bullet en Haiku — la trampa del ABI

| Hecho | Evidencia |
|---|---|
| El paquete `bullet-3.17-3` de HaikuPorts está compilado **en doble precisión** (`sizeof(btScalar) = 8` en ejecución) | `btScalar_bytes=8` |
| **`pkg-config --cflags bullet` NO incluye el flag** — solo devuelve `-I…/headers/bullet` | salida literal de `pkg-config` |
| Compilar sin el flag **falla en el enlace**, no en la compilación | `undefined reference to btSphereShape::calculateLocalInertia(float, btVector3&) const` y `btRigidBody::setDamping(float, float)` |
| Compilar con `-DBT_USE_DOUBLE_PRECISION` **funciona** | `EXIT=0`, caída libre correcta |

**Regla:** todo archivo que incluya `btBulletDynamicsCommon.h` se compila con **`-DBT_USE_DOUBLE_PRECISION`** o no enlaza. Va en el `Makefile` y en el GYP.

## 2 · Precisión de la simulación (para clase)

| Medición | Valor |
|---|---|
| `dt = 5 ms`, 200 pasos, `y₀ = 1 m` | `err_y = 0,628 %` · velocidad exacta `−9,81 m/s` · **0,0307 ms por paso** |
| Deriva de energía a `y₀ = 1 m` | **2,45 %** |
| Deriva con `dt = 1 ms` o con `y₀ = 5 m` | **0,49 %** (< 1 %) |

**Interpretación honesta:** la deriva no es un fallo, es el sesgo del integrador **Euler simpléctico** de Bullet, y coincide con el término teórico `−½·g·T·dt`. Para laboratorios de precisión, el valor por defecto debe ser **`dt = 1 ms`**, y la interfaz debe mostrar el método y su error, no esconderlo.

**Cuidado con la energía potencial:** con `Ep = m·g·y` referida al suelo, todo lo que cae por debajo de `y = 0` da **Ep negativa**. En la primera clase eso confunde: o se elige la referencia en el punto de partida, o se explica la referencia en pantalla.

## 3 · Genio 6.0.2-3 — qué sí y qué no

| Prueba | Resultado |
|---|---|
| Compilar un `BWindow` con `makefile-engine` | ✅ **6,955 s**, binario ELF con `debug_info` |
| Árbol real del proyecto | **2,8 GB**, 17.901 entradas, 1.740 `.o` — mayor que la estimación previa |
| `clangd 17.0.6` | ✅ init 178 ms · símbolos 2,6 s · autocompletado 207 ms |
| `bear` / `compiledb` | ❌ no están → hace falta un target propio para `compile_commands.json` |
| Depuración | Genio lanza el **`Debugger` nativo** de Haiku (no GDB-MI); `gdb 17.2` instalado y probado por terminal |
| Plantillas | 3 de `BApplication` (con ventana, menú, filepanel). **No hay plantilla de librería**, pero `TYPE = SHARED` en el Makefile lo resuelve |
| Git | `libgit2` para estado y diff en el margen; commits mejor por terminal |

**Condiciones que se aceptan:** abrir en Genio **solo** la carpeta del IDE (no el árbol de build del motor) y **no usar cabeceras privadas** de Haiku, aunque la plantilla las incluya.

**Licencia — verificada el 2026-12-05, sin duda:** Genio es **MIT**. Su `License.md` dice literalmente *«Permission is hereby granted, free of charge, to any person obtaining a copy of this software… without restriction»*, con copyright de Nexus6, A. Anzani, S. Ceccherini y del editor Ideam. GitHub la etiqueta «Other» solo porque el archivo se llama `License.md` y no `LICENSE`; **no hay cláusula limitante**.

Y el punto que importa: **el IDE no licencia el código que escribes**. La licencia del editor cubre el editor, no tus archivos; lo único que arrastra licencia es lo que **copias** de él (plantillas, ejemplos), y las plantillas de Genio también son MIT. Las dos licencias que sí limitaron en este proyecto fueron otras: **GENTLE** (no comercial, sustituido por Bison + Flex, D16) y **yab** (Artistic: se lee como modelo y no se copia).

## 4 · Widgets de Haiku — lo que existe y lo que no

| Existe | No existe |
|---|---|
| `BOutlineListView`, `BSplitView`, `BStatusBar`, `BTextView`, `BGroupView`, `BButton`, `BTabView`, `BTextControl`, `BSlider`, `BCheckBox`, `BColorControl`, `BMenuBar`, `BFilePanel` | **`BToolBar`** (no está en beta6 — la botonera se hace con `BGroupView` + `BButton`) |
| `listattr`, `addattr` (atributos BFS) | — |

## 5 · Estado del CLI

`oxt-cli` **funciona** y expone `run`, `new`, `eval`, `check`, `objects`, con `--json`.
Ruta: `/boot/home/config/non-packaged/bin/oxt-cli`.

## 6 · La regla de oro de las mediciones

**Ningún número de la VM sirve para rendimiento.** La VM emula x86 sobre ARM (~31× más lenta, sin GPU). Sirve —y sirvió— para verificar **corrección** (física, enlaces, compilación) y para probar Genio. Para FPS y para el visor, la cifra válida es de hardware real.

## 7 · Tres creencias falsas que reaparecen al proponer herramientas (2026-12-05)

| Creencia | Realidad verificada |
|---|---|
| «Skia no está en HaikuPorts: hay que portarla» | **Falso.** Está **vendorizada** en `thirdparty/libskia/` (20 MB) y **ya compiló**: `libskia` + `libGraphics`, 1.361 objetos, 34 `.a` (muro 7). No se porta. Por D4 sale del render final en F2. |
| «La capa de plataforma se escribe como `dsklnx.cpp`/`lnxdc.cpp`» | **Falso.** El molde es `mac-*.mm` (`MCPlatform*`, 16 + 8 virtuales); `MCScreenDC` legado tiene 115 y no se toca. `engine/src/haiku/` ya tiene `haiku-window.cpp`, `haiku-surface.cpp` y `haiku-platform.cpp`. |
| «ImGui sirve para inspeccionar el IDE» | **No.** Exige bucle GL/SDL2 dentro del IDE nativo y no es operable 100 % por teclado (regla de ambliopía). El inspector va en `BWindow` nativo o `oxt-cli inspect --json`. |

**Regla:** antes de proponer una librería o un repositorio, `ls` del árbol y lectura de `DECISIONES.md`. Una propuesta externa no conoce lo ya medido.
