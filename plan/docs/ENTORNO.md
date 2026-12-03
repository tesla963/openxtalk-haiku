# Entorno de Desarrollo Verificado — Haiku OS x86_64

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (verificado en máquina real)
- **Propósito:** referencia técnica única (cero secretos) para que cualquier agente de IA nuevo pueda conectarse, compilar y probar en la VM de Haiku sin preguntar rutas, versiones ni banderas de compilación.

---

## 1. Máquina virtual de desarrollo (VM)

| Parámetro | Valor verificado |
|---|---|
| **Sistema operativo** | `Haiku shredder R1~beta6 hrev59866+79 Aug 25 2026 03:02: x86_64 x86_64 Haiku` |
| **Acceso SSH** | `user@127.0.0.1` · puerto **`2223`** (la clave privada SSH vive fuera del repositorio, en la máquina local del operador) |
| **Uso de la VM** | Compilación, corrección lógica, pruebas unitarias y sondas funcionales. **Ningún FPS medido en la VM es válido** (emulación x86 sobre ARM, sin GPU). |
| **Hardware de medición FPS** | La **ThinkPad P53 con Haiku nativo** es la única fuente válida de FPS; su puesta a punto la gestiona jorge en su propia sesión, no forma parte de este plan. |

---

## 2. Paquetes instalados y pendientes en HaikuPorts

| Paquete / herramienta | Estado | Versión verificada | Notas |
|---|---|---|---|
| `genio` | Instalado | `6.0.2-3` (`/boot/system/apps/Genio`) | IDE nativo de Haiku; enlazado con `libgit2.so.1.9` y `/boot/system/apps/Debugger` |
| `clangd` | Instalado | `17.0.6` (`/boot/system/bin/clangd`) | Configurado en `/boot/system/data/Genio/lsp/clangd.yaml` (`bear`/`compiledb` no disponibles) |
| `gdb` | Instalado | `17.2` (`/boot/system/bin/gdb`) | Instalado con `pkgman install -y gdb`; probado con breakpoints y backtrace |
| `bullet` + `bullet_devel` | Instalado | `3.17-3` | Incluye `libBulletSoftBody.so.3.17`. **Ver regla obligatoria en §4.** |
| `qt6_3d` | Instalado | `6.10.3` | Compila y enlaza; pendiente medir FPS en P53 |
| `python3` | Instalado | `3.14.7` | Intérprete nativo en Haiku (`pyside6` bloqueado por conflicto `llvm17_clang`) |
| `gnuplot` | **PENDIENTE** | — | Requerido por `MVP-4`. Instalar con: `pkgman install -y gnuplot && gnuplot --version` |

---

## 3. Repositorios, rutas y binarios en la VM

| Componente | Ruta / Referencia | Detalle |
|---|---|---|
| **Repo único (fuente de verdad)** | `tesla963/openxtalk-haiku-base` (privado, GPLv3) | `main` = árbol OpenXTalk-Beyond con GUI moderna (`mac-*.mm`, `MCPlatform*`); `plan/` = todos los planos y sondas; `upstream` = `SethMorrowSoftware/OpenXTalk-Beyond`. El repo viejo `openxtalk-haiku` queda archivado (solo lectura). |
| **Port del motor Haiku** | Rama **`haiku-server-port`** (commit **`53a923d3`** en GitHub; clon de trabajo en VM: `/boot/home/oxt-beyond`) | 47 archivos, `+1008/-211`. Tamaño en disco en la VM con build: **2,8 GB** (17.901 entradas, 1.740 `.o`). |
| **Futuro código del IDE** | Rama **`haiku-ide`**, carpeta **`ide-haiku/`** dentro de este mismo repo (`tesla963/openxtalk-haiku-base`) | Incluye `oxt_ide_bridge.h` y el IDE nativo *(decisión propuesta por Lisa, pendiente del OK de jorge)*. |
| **Binarios instalados en VM** | `/boot/home/config/non-packaged/bin/` | `oxt-server`, `oxt-cli`, `oxt-mcp`, `oxt-py`, `oxt-build` |
| **Sondas en VM** | `/boot/home/physics-test/` · `/boot/home/genio-smoke/` | Pruebas independientes fuera del árbol del motor |

---

## 4. Comandos exactos de compilación y reglas obligatorias

### 4.1 Compilar el motor (`server-community`, GYP existente)
```bash
make -C /boot/home/oxt-beyond/build-haiku-x86_64/livecode -j2 server-community
```
Prueba rápida del motor compilado:
```bash
printf '<?lc put 6*7 ?>\n' | /boot/home/config/non-packaged/bin/oxt-server
# Salida esperada: 42 (EXIT=0)
```

### 4.2 Compilar el IDE nativo en Haiku (`makefile-engine`)
```bash
make -C /boot/home/oxt-beyond/ide-haiku DEBUGGER=TRUE SYMBOLS=TRUE
```
*(En Genio, abrir **solo** la carpeta `ide-haiku/`, nunca `/boot/home/oxt-beyond` completo con `build-haiku-x86_64/`.)*

### 4.3 Regla obligatoria de Bullet 3.17 en HaikuPorts (`-DBT_USE_DOUBLE_PRECISION`)
El paquete `bullet-3.17-3` de HaikuPorts está compilado en **doble precisión**, pero `pkg-config --cflags bullet` **no** incluye `-DBT_USE_DOUBLE_PRECISION`. Sin esta bandera el enlazador falla con `undefined reference to btSphereShape::calculateLocalInertia(float, ...)`.

Comando obligatorio para compilar cualquier fuente que enlace con Bullet en Haiku:
```bash
g++ -O2 -DBT_USE_DOUBLE_PRECISION archivo.cpp $(pkg-config --cflags --libs bullet) -o binario
```
- **Nota de integración física:** para mantener deriva de energía `< 1 %` en clases de física con Euler simpléctico, usar `dt = 0,001 s` (1 ms) o iniciar con `y0 = 5,0 m` y referencia `Ep = 0` en `y = 0,0 m`.
