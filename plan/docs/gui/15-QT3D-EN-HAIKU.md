# 15 · Qt3D en Haiku — informe verificado y arquitectura de integración

**Fecha:** 2026-12-02 · **Máquina:** VM Haiku R1~beta6 hrev59866 (QEMU, x86_64 emulado, sin GPU)
**Autor:** Lisa · **Estado:** informe + decisión pendiente de medición en hardware real

---

## 1 · Qué se instaló y qué se comprobó (evidencia)

| Comprobación | Resultado literal |
|---|---|
| Paquetes instalados | `qt6_3d-6.10.3-2-x86_64.hpkg` · `qt6_3d_devel-6.10.3-2-x86_64.hpkg` |
| Librerías en `/boot/system/lib` | `libQt63DCore` · `libQt63DRender` · `libQt63DExtras` · `libQt63DInput` · `libQt63DLogic` · `libQt63DAnimation` (+ variantes `Quick*`) |
| Base Qt6 | **237** librerías `libQt6*` presentes |
| Cabeceras | `/boot/system/develop/headers/Qt6/Qt3DRender/…` (y `Qt3DCore`, `Qt3DExtras`, …) |
| Compilador | gcc 15.3.0 · cmake 4.5.0 · `qmake6` · `qtpaths6` |
| OpenGL | Mesa 22.0.5 · único add-on: `Software Pipe` (13.442.979 B) · **render 100 % CPU, sin driver de GPU** |
| Plugins de plataforma Qt6 | `/boot/system/add-ons/Qt6/platforms/`: **`libqhaiku.so`**, `libqoffscreen.so`, `libqminimal.so`, `libqeglfs.so` |
| Estilo nativo | `/boot/system/add-ons/Qt6/styles/libqhaikustyle.so` |
| Peso del paquete | 5.4 MB el módulo (`qt6_3d`), más la base Qt6 ya presente |

### Prueba 1 — enlazado (superada)

```cpp
#include <Qt3DCore/QEntity>
int main(){ Qt3DCore::QEntity e; printf("OK\n"); }
```
```
g++ -std=c++17 … -lQt63DCore -lQt6Core -o qt3d_smoke   →  EXIT_COMPILE=0
./qt3d_smoke  (7.760 B)                                →  "Qt3D enlazado y objeto creado: OK", EXIT_RUN=0
```

### Prueba 2 — render con captura de cuadros (NO superada)

Programa `qt3d_fps_v2.cpp`: 50 cubos, ventana 1280×720, `QRenderCapture`, 10 cuadros, registro en `result.txt`.

**Lanzado por SSH** (`QT_QPA_PLATFORM=offscreen` y `=haiku`): se colgaba **dentro de `QGuiApplication`**, antes de imprimir nada. Causa: un proceso gráfico lanzado por SSH no tiene enlace con el `app_server`.

**Lanzado con `open` (sesión gráfica real de la VM):**

```
--- ejecucion nueva ---
QGuiApplication OK; plataforma=haiku
Qt3DWindow creada
escena creada: 50 cubos
ventana mostrada; empieza la captura de 10 cuadros
```
… y **nunca llegó el primer cuadro**; el proceso terminó sin escribir el resumen ni `frame.png`.

### Lectura honesta de ese fallo

No distingue entre tres causas, porque la VM las mezcla:

1. Qt3D no consigue contexto OpenGL válido con el `libqhaiku` actual (lo más probable).
2. El render por CPU con `Software Pipe` tarda tanto que el guardia de 8 s por cuadro se agota.
3. La emulación completa (Intel sobre Apple Silicon, ~31× más lenta, sin HVF) hace inválida cualquier medida.

**Consecuencia: ningún FPS medido en QEMU sirve como dato.** La prueba decisiva tiene que correr en **Haiku nativo sobre hardware real** (disco 2 de la ThinkPad P53, plan ya acordado).

---

## 2 · Por qué Qt3D no es «una librería que se pega»

`qt6_3d` no es un rasterizador: es un **toolkit completo** con su propio:

- grafo de escena (entidades, transformaciones, jerarquía),
- cámaras, luces, materiales,
- cargadores de malla (`.obj`, `.ply`, `.gltf` vía assimp),
- **bucle de eventos y tipo de ventana propios** (`Qt3DWindow` es un `QWindow`),
- dependencia de `QGuiApplication` y del plugin de plataforma.

OpenXTalk-Beyond, en cambio:

- dibuja con **Skia** sobre un `BView` de Haiku,
- tiene **su propio bucle** y su propio modelo de ventanas,
- hoy no tiene ninguna dependencia de Qt.

Meter Qt3D **dentro** del proceso de OpenXTalk significa dos toolkits gráficos, dos bucles de eventos y dos dueños del `app_server` en el mismo binario. Es la clase de acoplamiento que produce cuelgues difíciles de diagnosticar. **No es un problema de licencias** (Qt6 en Haiku es LGPLv3/GPLv3, compatible con el GPLv3 de OpenXTalk-Beyond): es un problema de arquitectura.

Por eso la integración correcta es la que ya está probada en este motor para el navegador, pero **en proceso aparte**:

```
OpenXTalk-Beyond (widget view3d)  ──JSON──►  Python (goma)  ──►  Qt3D (render, proceso propio)
        ▲                                                              │
        └──────────────── imagen / textura ◄───────────────────────────┘
```

---

## 3 · Python como goma — la idea de Jorge, evaluada

### Lo bueno, verificado

| Comprobación | Resultado |
|---|---|
| ¿Existe binding de Qt6 para Python en Haiku? | **Sí**: `pyside6_python3.14` (Python bindings for Qt 6) |
| ¿Está instalado? | No |
| ¿Se puede instalar hoy en esta VM? | **No, por conflicto de dependencias** (ver abajo) |

### El muro encontrado

```
problem 1: package pyside6_python3.14-6.10.3-3 requires lib:libclang>=21.1.8,
           but none of the providers can be installed
solution 1: allow deinstallation of llvm17_clang-17.0.6-3
```

Traducido: instalar PySide6 obligaría a **quitar `llvm17_clang`**, que es parte del entorno donde compilamos OpenXTalk-Beyond. No se toca: romper el compilador para probar un binding es un mal negocio.

### Las tres formas de hacer la goma (recomendación al final)

| Variante | Cómo | Ventaja | Coste / riesgo |
|---|---|---|---|
| **G1. PySide6 directo** | Python importa `PySide6.Qt3DCore` y maneja Qt3D | API completa, cero C++ propio | Bloqueado en esta VM por clang; hay que resolverlo o probarlo en otra instalación |
| **G2. Puente propio mínimo** | Un `.so` en C++ con **~15 funciones** (`crear_escena`, `cargar_malla`, `mover`, `camara`, `render`, `capturar`), expuesto a Python con `pybind11` | Sin PySide6, sin clang 21, sin dependencias exóticas | Hay que escribir y mantener ese puente (~300 líneas) |
| **G3. Qt3D como programa aparte** | App Qt3D que recibe órdenes por tubería y devuelve cuadros | Aislamiento total: si Qt3D muere, el IDE vive | Dos procesos y copia de imagen por cuadro |

**Recomendación: G2 como camino principal, G3 como envoltorio.** Es decir: el puente propio (G2) vive dentro de un proceso separado (G3). Se consigue lo mejor de ambos: control total de la API y aislamiento de fallos.

### Por qué esto encaja con el proyecto

- Encaja con la **decisión ya tomada** de tener CLI primero y MCP encima: la escena 3D se describe en **JSON**, y un agente Hermes puede escribir ese JSON sin abrir ninguna ventana.
- Encaja con **«orquestar, no reimplementar»**: no escribimos un motor 3D, escribimos el pegamento.
- Encaja con la regla de **peso opcional**: quien no usa 3D no carga Qt3D ni Python-Qt.

---

## 4 · Modelo de datos propuesto (formato abierto propio)

Inspirado en lo observado en Buildbox (`World → Scene → Scene Tree`, objetos con propiedades, lógica aparte), pero **nuestro**:

```json
{
  "version": 1,
  "mundo": {
    "camara": { "pos": [0, 2, 8], "mira": [0, 0, 0], "fov": 60 },
    "luz":    { "tipo": "sol", "direccion": [-1, -2, -1], "color": "#ffffff" },
    "objetos": [
      { "id": "coral1", "malla": "mallas/coral.obj", "textura": "tex/coral.png",
        "pos": [1, 0, 2], "rot": [0, 45, 0], "escala": 1.0 },
      { "id": "jugador", "malla": "mallas/sub.obj",
        "pos": [0, 0, 0], "logica": "logica/jugador.json" }
    ]
  }
}
```

La lógica va aparte, igual que las *Brainboxes* de Buildbox, pero en archivos propios y legibles.

---

## 5 · Fases, con su puerta de decisión

| Fase | Prueba | Coste | Si falla |
|---|---|---|---|
| 0 · Instalar y enlazar | ✅ **hecho** (`qt3d_smoke`) | — | — |
| 1 · Render con captura + FPS | **pendiente, en hardware real** | Horas | Qt3D descartado para Haiku |
| 2 · Goma de Python (G2) | Puente de 15 funciones que pinta un cubo desde Python | Días | G3 (proceso aparte) |
| 3 · Widget `view3d` en el motor | Copiar el patrón de `browser` (3 archivos) | Semanas | — |
| 4 · Escena JSON + cargadores | Abrir `.obj` y `.gltf` propios | Semanas | — |
| 5 · Editor visual tipo Buildbox | Árbol de escena, propiedades, timeline | Meses | — |

**Puerta crítica = fase 1.** Sin un FPS medido en hardware real, todo lo demás es especulación.

### Qué medir exactamente en la P53

1. `glteapot` (tetera OpenGL nativa de Haiku) → FPS base del sistema.
2. La sonda `qt3d_fps_v2` con 10, 50 y 200 cubos a 1280×720 → FPS de Qt3D.
3. Consumo de CPU por cuadro y tamaño del búfer copiado.

Criterio de aceptación propuesto: **≥ 30 FPS con 50 cubos** para escenas de negocio y tours; **≥ 15 FPS** para maquetas 3D de anatomía no interactivas.

---

## 6 · Riesgos abiertos

| Riesgo | Estado |
|---|---|
| Qt3D no obtiene contexto GL con `libqhaiku` | **sin verificar** — es la fase 1 |
| FPS insuficientes con render por CPU | **sin verificar** |
| PySide6 choca con `llvm17_clang` | **verificado**: bloquea G1 en esta VM |
| Licencias | Sin conflicto: Qt6 LGPLv3/GPLv3 ↔ OpenXTalk GPLv3 |
| Doble bucle de eventos si se integra en el mismo proceso | **evitado por diseño** (goma en proceso aparte) |
| Buildbox sigue siendo propietario | La idea se copia, el código no — ver sección 7 |

---

## 7 · Relación con Buildbox (para el encargo a Claude)

Verificado en la Mac de Jorge: **Buildbox 3.4.2.5221**, bundle `com.eightcell.buildbox`, 412 MB, binario de 176 MB compilado en julio de 2021, **33 frameworks Qt**, entre ellos `Qt3DCore`, `Qt3DRender`, `Qt3DExtras`, `Qt3DAnimation`, `Qt3DInput`, `Qt3DLogic` y `QtOpenGL`.

**El 3D de Buildbox es Qt3D sobre OpenGL.** Ese es el puente conceptual: no hay que adivinar cómo lo hace, ya se sabe. Lo que no se copia es su código ni su formato.

Límites del encargo de ingeniería inversa:

1. Documentar **comportamiento** (nodos, propiedades, flujo) — sin riesgo.
2. Describir el formato `.bbdoc` **solo como referencia** — zona gris por contrato de licencia.
3. **No** descompilar ni reutilizar código o assets.

Y el argumento decisivo: el motor de ejecución de Buildbox no existe en Haiku; aunque copiáramos el formato, el motor hay que escribirlo igual.

---

## 8 · Resumen en dos frases

Qt3D está instalado, compila, enlaza y crea escenas en Haiku: la puerta del 3D está abierta. Lo que falta no es teoría sino un número — **FPS en hardware real con OpenGL de Haiku** — y sobre ese número se elige entre Qt3D con goma de Python o quedarse en 2D.
