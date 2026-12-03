# Estado del proyecto

**Actualizado:** 2026-12-03, 07:10 EST · **Autor:** Lisa (verificado en máquina)

---

## 1 · Lo que YA funciona (probado)

| Pieza | Evidencia | Dónde |
|---|---|---|
| Motor OpenXTalk-Beyond compilado para Haiku x86_64 | `put 6*7` → `42`, `EXIT=0` | VM Haiku R1~beta6 |
| Commit del port | `2c3c77d1` · 47 archivos · +1.008/−211 · rama `haiku-server-port` | fork `tesla963/OpenXTalk-Beyond` |
| CLI para agentes | `oxt-cli {run,new,eval,check,objects}` con `--json` | `/boot/home/config/non-packaged/bin/oxt-cli` |
| **Física Bullet 3.17** | caída libre: `err_y=0,628 %`, `vy=−9,81 m/s` exacta, **0,0307 ms/paso** | sonda `pruebas/bullet_smoke.cpp` |
| **Qt3D 6.10.3** | compila, enlaza y crea entidades | sonda `pruebas/qt3d_smoke.cpp` |
| **Entorno Genio** | compila un `BWindow` en **6,955 s**; `clangd` autocompleta en 207 ms; `gdb 17.2` probado | `docs/gui/GENIO-ENTORNO.md` |
| Planos del MVP | MVP v2, manual de funcionalidad, 4 contratos, arquitectura de plugins | `docs/gui/` |

## 2 · Lo que está medido y es un LÍMITE (no un fallo)

| Hecho | Consecuencia |
|---|---|
| La VM emula x86 sobre ARM (~31× más lenta, sin GPU) | **Ningún FPS de la VM vale**. Sirve para corrección, no para rendimiento |
| El render de Qt3D no entregó ni un cuadro en la VM | Falta saber si es contexto GL o lentitud: la ThinkPad P53 con Haiku nativo es la única fuente válida de FPS (su puesta a punto la gestiona jorge en su propia sesión, no forma parte de este plan) |
| Bullet de HaikuPorts está en doble precisión pero su `pkg-config` no lo dice | **Todo build debe usar `-DBT_USE_DOUBLE_PRECISION`** o falla el enlace |
| La deriva de energía con `dt=5 ms` es 2,45 % | Para clase, usar `dt=1 ms` (0,49 %) y mostrar el método en pantalla |
| El árbol del proyecto son 2,8 GB / 1.740 objetos | En Genio se abre **solo** la carpeta del IDE, no el build |

## 3 · Lo que falta y es la pieza crítica

> **Backend gráfico de Haiku en el motor** (`MCPlatform*` al estilo macOS): que un programa de OpenXTalk abra una `BWindow`, reciba eventos y dibuje.

Sin eso, lo planificado es **un editor de escenas al lado del motor**, no OpenXTalk funcionando en Haiku. Debe entrar al alcance del MVP.

| Pieza | Estado | Nota |
|---|---|---|
| `MCPlatform*` para Haiku (16 + 8 métodos) | ❌ no empezado | imitar `mac-*.mm` |
| Superficie dibujable del motor (BView + búfer) | ❌ no empezado | el volcado ya se midió: 12,57 ms |
| Módulo de física dentro del motor | ⏳ planificado | la sonda ya validó Bullet |
| Widget `view3d` (visor Qt3D) | ⏳ planificado | depende de medir FPS |
| Goma Python (G2) | ⏳ planificado | PySide6 bloqueado por `llvm17_clang` |

## 4 · Lo que NO se va a hacer

Exportar a Android/iOS/Web/tiendas · portar cocos2d-x · integrar el SDK de FBX (propietario) · copiar `.bbdoc`, código o assets de Buildbox · usar Skia en la edición Haiku.

## 5 · Siguiente paso

1. Meter el **backend gráfico del motor** en el alcance y en el MVP.
2. Ordenar a Antigravity la primera pieza de código: **módulo de física dentro del motor** (ya tiene las condiciones medidas) o **backend gráfico** (la pieza que define el producto).
3. Medir en la ThinkPad P53 con Haiku nativo las tres cifras que faltan: FPS de Qt3D, FPS base del sistema, coste del volcado con escenas grandes (su puesta a punto la gestiona jorge en su propia sesión, no forma parte de este plan).
