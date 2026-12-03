# 18 · Plan de implementación — capacidades tipo Buildbox dentro de OpenXTalk-Beyond (Haiku)

**Fecha:** 2026-12-02 · **Autor:** Lisa · **Aprobación:** jorge · **Revisión pedida a:** Antigravity y Claude
**Estado:** plan para crítica. No es código ni verdad revelada: es la propuesta base sobre la que discutir.

---

## 0 · Alcance y criterio

**Meta:** paridad funcional con Buildbox 3 dentro de OpenXTalk-Beyond, ejecutando en **Haiku OS**, con **una sola excepción**: no se exporta a Android, iOS, Web ni tiendas (decisión de jorge).

**Requisitos firmes:**

| # | Requisito |
|---|---|
| R1 | Editor visual: escenas 2D y 3D, árbol, propiedades, arrastrar y soltar |
| R2 | Visor 3D con cámara, luces, materiales y mallas (`.obj`, `.glb`, `.gltf`) |
| R3 | **Física dentro del motor** con **Bullet**: cuerpos rígidos, restricciones, soft body |
| R4 | Lógica visual tipo Brainbox, en formato abierto y verificable |
| R5 | Animación por keyframes y timeline |
| R6 | Audio, texto, multi-escena y transiciones |
| R7 | Salida: programa ejecutable para Haiku |
| R8 | **Telemetría** de simulación exportable (CSV/JSON) para enseñar física |
| R9 | Todo opcional por peso: quien no usa 3D ni física no carga Qt ni Bullet |

---

## 1 · Arquitectura en capas

```
┌─────────────────────────────────────────────────────────────┐
│  IDE  ·  widgets NATIVOS de Haiku (BWindow / BView)         │
│  árbol de escena · propiedades · timeline · nodos de lógica │
└───────────────┬─────────────────────────────────────────────┘
                │ comandos del lenguaje + escena JSON
┌───────────────▼─────────────────────────────────────────────┐
│  MOTOR OpenXTalk-Beyond (C++, GPLv3)                        │
│                                                             │
│  · runtime y máquina virtual del lenguaje                   │
│  · módulo FÍSICA  →  Bullet (rigid, constraints, soft)      │
│  · reloj de simulación de PASO FIJO                         │
│  · telemetría por cuadro                                    │
└───────┬────────────────────────────────┬────────────────────┘
        │ estado (posición, rotación)     │ imagen ya dibujada
┌───────▼──────────────┐        ┌────────▼────────────────────┐
│ VISOR 3D             │        │ Escena de negocio           │
│ Qt3D 6.10.3          │        │ (2D, formularios, listas)   │
│ vía PySide6 6.10.3   │        │ — nativa, sin Qt            │
│ o puente propio G2   │        └─────────────────────────────┘
└──────────────────────┘
```

**Principio rector:** *la física calcula, el visor dibuja*. Bullet no necesita OpenGL ni ventana; el visor no sabe de física. Eso permite **simular sin dibujar** (lote de experimentos, verificación por agente) y **dibujar sin simular** (tours).

---

## 2 · Piezas, origen y licencia

| Pieza | De dónde sale | Licencia | Estado en Haiku |
|---|---|---|---|
| Motor OXT-B | fork propio | GPLv3 | ✅ compilado y probado (`42`) |
| Widgets del IDE | Haiku nativo | — | ✅ existe |
| Visor 3D | **Qt3D 6.10.3** | LGPLv3/GPLv3 | ✅ instalado y enlazado |
| Goma Python | **PySide6 6.10.3** (o puente G2 con `pybind11`) | LGPLv3 / BSD | ⚠️ binding bloqueado por `llvm17_clang` |
| Física | **Bullet 3.17** | zlib (permisiva) | ⚠️ receta existe, **sin verificar** |
| Mallas | **assimp 6.0.5** | BSD-3 | ⚠️ receta, sin verificar |
| Texto | FreeType | FTL/GPLv2 | ✅ del sistema |
| Audio | Media Kit / OpenAL | — | ✅ del sistema |
| Análisis y gráficas | numpy · scipy · matplotlib · gnuplot | BSD | ⚠️ recetas, sin verificar |

Compatibilidad de licencias: **ningún conflicto**. Qt3D (LGPLv3) se enlaza dinámicamente con un proyecto GPLv3; Bullet y assimp son permisivas.

---

## 3 · Modelo de datos: una escena, con física

```json
{
  "version": 1,
  "unidades": { "longitud": "m", "masa": "kg", "tiempo": "s" },
  "mundo": {
    "camara": { "pos": [0, 1.7, 6], "mira": [0, 1, 0], "fov": 60 },
    "luz":    { "tipo": "sol", "dir": [-1, -2, -1], "color": "#ffffff" },
    "fisica": { "gravedad": [0, -9.81, 0], "paso": 0.005,
                "telemetria": "experimento.csv",
                "cuerpos": [
                  { "id": "plano", "forma": "caja", "tam": [10,0.1,10], "masa": 0 },
                  { "id": "bola",  "forma": "esfera", "radio": 0.1, "masa": 1,
                    "rest": 0.8, "fric": 0.4, "vel": [5,0,0] }
                ],
                "restricciones": [
                  { "tipo": "bisagra", "entre": ["brazo","base"], "eje": [0,0,1] }
                ]
    },
    "objetos": [
      { "id": "bola",  "malla": "mallas/esfera.glb", "fisicaDe": "bola" },
      { "id": "plano", "malla": "mallas/suelo.glb",  "fisicaDe": "plano" },
      { "id": "ficha1", "etiqueta": "Fricción", "pos": [-2, 1, 0],
        "accion": { "alTocar": "mostrarTexto", "texto": "μ = 0,4" } }
    ],
    "logica": [
      { "cuando": "choque", "a": "bola", "con": "plano",
        "hacer": [ { "accion": "anotarEnTelemetria", "campo": "impacto" } ] }
    ]
  }
}
```

Nota de diseño: **la física y el dibujo se referencian por `id`/`fisicaDe`, no por nombre de archivo**. (Buildbox 3.4.2 enlaza por nombre y es frágil; esto es una mejora nuestra.)

---

## 4 · Los módulos del motor

### 4.1 Visor 3D (Anexo del motor)

| Archivo | Responsabilidad |
|---|---|
| `engine/src/libgl3d.lcb` | API al lenguaje: crear superficie, cargar escena, dibujar cuadro, redimensionar |
| `engine/src/mc-gl3d-haiku.cpp` | Implementación (Qt3D o `BGLView`) |
| `engine/src/module-gl3d.cpp` | Registro — copia del patrón `module-browser.cpp` (88 líneas) |
| `extensions/widgets/view3d/view3d.lcb` | Widget `com.lisa.widget.view3d`: `scene`, `camera`, `mesh`, `fps` |
| `engine.gyp` | `-lQt63DCore -lQt63DRender -lQt63DExtras -lQt63DInput -lQt63DAnimation` |

### 4.2 Física (Anexo del motor)

| Archivo | Responsabilidad |
|---|---|
| `engine/src/libphysics.lcb` | API: mundo, cuerpos, formas, fuerzas, restricciones, consultas, choques |
| `engine/src/mc-physics-bullet.cpp` | `btDiscreteDynamicsWorld` / `btSoftRigidDynamicsWorld`, `btRigidBody`, constraints |
| `engine/src/module-physics.cpp` | Registro del módulo |
| `extensions/widgets/physicsworld/physicsworld.lcb` | Objeto de alto nivel: `gravity`, `fixedStep`, `units`, `telemetry`, `debugDraw` |
| `engine.gyp` | `-lBulletDynamics -lBulletCollision -lLinearMath [-lBulletSoftBody]` |

### 4.3 Comandos del lenguaje (superficie mínima)

```
physicsCreateWorld with gravity 9.81 and step 0.005
physicsAddBody "bola" shape sphere radius 0.1 mass 1 restitution 0.8
physicsAddBody "plano" shape box size 10,0.1,10 mass 0 static
physicsAddConstraint "bisagra" between "brazo","base" axis 0,0,1
physicsApplyForce "bola" 0,-9.81,0
physicsStep                       -- un paso, para clase
physicsRun                        -- tiempo real
physicsStateOf "bola"             -- posición, velocidad, energías
physicsRecordTelemetry to file "experimento.csv"
physicsShowDebug on               -- vectores, cajas, contactos
on physicsCollision "bola" with "plano" -> ...
```

---

## 5 · El bucle: física fija, dibujo variable

| Pieza | Frecuencia | Por qué |
|---|---|---|
| Física | **paso fijo** (p. ej. 5 ms), con acumulador | determinismo: mismo experimento, mismo resultado |
| Dibujo | lo que aguante el equipo | no altera la simulación |
| Telemetría | un registro por paso | graficar y verificar |

Consecuencia: si el visor va a 12 FPS, la simulación sigue siendo exacta. Y un programa puede correr 60 s de simulación **sin dibujar** en una fracción de segundo.

---

## 6 · Telemetría y verificación por agente

Cada paso puede escribir: `t, id, x,y,z, vx,vy,vz, ax,ay,az, Ec, Ep, Etotal, momento`.

Eso permite que un agente Hermes verifique física **sin mirar la pantalla**:

| Verificación | Ejemplo de criterio |
|---|---|
| Conservación de energía | `Etotal` varía menos del 1 % en caída libre sin roce |
| Ley de la palanca | momento de entrada ≈ momento de salida |
| Rebote | altura final / inicial ≈ `rest²` |
| Reproducibilidad | dos corridas con la misma semilla dan el mismo CSV |

---

## 7 · Fases y criterios de salida

| Fase | Entrega | Criterio de salida |
|---|---|---|
| **F0** | Verificación de plataforma | Bullet compila y simula una esfera en Haiku · Qt3D dibuja ≥ 30 FPS con 50 cubos · decidida la goma (PySide6 o G2) |
| **F1** | Visor 3D + escena JSON | abrir un JSON y ver la escena, mover cámara, hot spot con acción |
| **F2** | **Física en el motor** | esfera que cae con telemetría correcta (energía ±1 %) y modo paso a paso |
| **F3** | Editor visual | crear escena, añadir cuerpo, guardar, reabrir |
| **F4** | Lógica visual y multi-escena | un juego/visita completa de 3 escenas |
| **F5** | Salida a Haiku | empaquetar como programa Haiku ejecutable |

F1 y F2 ya son producto vendible: tours (F1) y clases de física (F2).

---

## 8 · Riesgos y pruebas de la P53

| Riesgo | Prueba | Criterio de rechazo |
|---|---|---|
| Qt3D sin contexto GL válido en Haiku | cubo en ventana nativa | no abre ventana → replantear visor |
| FPS insuficientes con render por CPU | 50 y 200 cubos a 1280×720 | < 15 FPS con 50 cubos → 3D solo para casos simples |
| **Bullet no compila/corre en Haiku** | compilar y simular 1000 pasos | falla → física en proceso aparte o Box2D |
| PySide6 vs `llvm17_clang` | instalar `llvm21_clang` y luego PySide6 | rompe el compilador → puente G2 |
| Software GL inestable con escenas grandes | medir memoria y estabilidad 10 min | caídas → bajar resolución o escenas |

---

## 9 · Lo que NO se hace, y por qué

| No se hace | Motivo |
|---|---|
| Exportar a Android/iOS/Web/tiendas | decisión de jorge: el producto es Haiku |
| Portar cocos2d-x | es el runtime de *sus* juegos; el nuestro usa Qt3D |
| Integrar el SDK de FBX | propietario de Autodesk; `assimp` + Blender cubren |
| Copiar `.bbdoc`, código o assets de Buildbox | legalidad; y su motor no nos sirve en Haiku |
| Usar Skia en la edición Haiku | decisión previa: widgets nativos |

---

## 10 · Lo que se pide a Antigravity (y después a Claude)

**No es una crítica: es su opinión y sus ideas.**

1. **Opinión franca** del plan: qué convence, qué no, y por qué.
2. **Aportes propios**: qué haría diferente, qué atajo conoce, qué herramienta o librería de Haiku añadiría, cómo lo simplificaría.
3. ¿La física debe vivir en el motor o en el visor? Argumentos con coste.
4. ¿Goma PySide6 o puente G2? ¿Cómo se resuelve `llvm17_clang` sin romper el compilador?
5. ¿El editor es viable con widgets nativos de Haiku, o hay que apoyarse en Qt también para el editor?
6. ¿Qué orden de fases cambiaría y por qué?
7. ¿Qué tres mediciones haría primero en la P53?
8. ¿Qué idea se le ocurre que no esté en este plan?

Los riesgos se dicen, pero **con la solución propuesta al lado**.

Formato: `gui/OPINION-PLAN-BUILDBOX-ANTIGRAVITY.md`, con evidencia o medición en cada afirmación. Sin decir «es fácil».
