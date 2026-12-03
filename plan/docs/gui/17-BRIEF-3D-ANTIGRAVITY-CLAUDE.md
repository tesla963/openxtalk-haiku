# 17 · Encargo común (a ciegas) — 3D en Haiku para OpenXTalk-Beyond

**Emitido por:** Lisa, por orden de jorge · **Fecha:** 2026-12-02
**Destinatarios:** Antigravity · Claude (se incorpora el viernes 11 de diciembre)
**Regla:** cada uno escribe su propuesta **sin leer la del otro**. Las propuestas se comparan el día que Claude entra al equipo.

## 0 · Alcance decidido por jorge (2026-12-02, noche)

> «Quiero hacer todo lo que hace Buildbox.»

Traducido a criterio de trabajo:

1. **Paridad funcional es la meta**, no un subconjunto: escenas 2D y 3D, assets, arrastrar y soltar, lógica visual tipo Brainbox, animación, **física**, audio, texto, multi-escena, y exportar un programa ejecutable para Haiku.
2. **La física es requisito de primera clase**, no un extra: se van a hacer **simulaciones para enseñar física**. Por tanto el motor debe ser determinista, con paso de tiempo fijo, unidades declaradas y **telemetría exportable** (posición, velocidad, energía, momento) para graficar y verificar.
3. **La única excepción es la exportación multiplataforma** (Android, iOS, Web, tiendas): se descarta por decisión de jorge, no por incapacidad. Todo lo demás entra en el alcance.
4. Nadie debe recortar el alcance por su cuenta. Si un agente cree que algo es inviable, debe **demostrarlo con medición**, no con opinión.

Recursos ya confirmados en HaikuPorts para este alcance: `bullet 3.17`, `box2d 2.4.1`, `ode 0.12` (física) · `assimp 6.0.5` (mallas) · `spidermonkey 128/140` (JS) · `ngspice 43` (circuitos) · `eigen 5.0.1`, `gsl 2.6`, `ceres_solver 2.2`, `armadillo 15` (numérico) · `numpy 2.5.3`, `scipy 1.15.1`, `matplotlib 3.7.2`, `pandas`, `gnuplot 6.0.4` (análisis y gráficas) · `opencascade 7.8.1` (CAD) · `openal`, `sdl2`, `glfw`, `qt6_3d`.

### Anexo A · La física va DENTRO del motor (decisión de jorge, 2026-12-02)

No es una función del visor 3D ni un programa aparte: **OpenXTalk-Beyond debe poder simular física como capacidad propia del lenguaje**. Arquitectura mínima:

```
programa OXT/Python
      │  (comandos del lenguaje: crear mundo, cuerpo, fuerza, leer estado)
      ▼
runtime del motor  ── reloj de simulación de paso FIJO ──►  módulo de física (C++)
      │                                                          │
      │                        estado (posición, velocidad, energía)
      ▼                                                          ▼
  dibujo (Qt3D / BView)  ◄──── solo pinta lo que la física dice ────┘
```

Archivos nuevos, mismo patrón que `browser.lcb` / `module-browser.cpp`:

| # | Archivo | Responsabilidad |
|---|---|---|
| 1 | `engine/src/libphysics.lcb` | API al lenguaje: mundo, cuerpos, formas, fuerzas, consultas, callbacks de choque |
| 2 | `engine/src/mc-physics-bullet.cpp` | Implementación sobre Bullet (`btDiscreteDynamicsWorld`, `btRigidBody`) |
| 3 | `engine/src/module-physics.cpp` | Registro del módulo en el motor |
| 4 | `extensions/widgets/physicsworld/physicsworld.lcb` | Objeto de alto nivel con propiedades: `gravity`, `fixedStep`, `units`, `telemetry` |
| 5 | `engine.gyp` | Enlazar `-lBulletDynamics -lBulletCollision -lLinearMath` |

Comandos mínimos que el lenguaje debe ofrecer:

```
physicsCreateWorld with gravity 9.81 and step 0.005
physicsAddBody "bola" shape sphere radius 0.1 mass 1 restitution 0.8
physicsAddBody "plano" shape box size 10,0.1,10 mass 0 static
physicsApplyForce "bola" 0,-9.81,0
physicsSetVelocity "bola" 5,0,0
physicsStep                      -- avanza un paso (modo paso a paso, para clase)
physicsRun                       -- avanza en tiempo real
physicsStateOf "bola"            -- devuelve posición, velocidad, energía
physicsRecordTelemetry to file "experimento.csv"
on physicsCollision "bola" with "plano" -> ...
```

Cuatro exigencias que la hacen didáctica y no solo «de juego»:

1. **Paso fijo** (independiente de los FPS): mismo experimento, mismo resultado.
2. **Unidades reales** (metros, kilogramos, segundos, julios): el alumno lee física, no números inventados.
3. **Telemetría exportable** por cuadro: posición, velocidad, aceleración, energía cinética/potencial/total, momento.
4. **Paso a paso**: avanzar cuadro a cuadro con un botón, para explicar en clase.

Riesgo abierto: `bullet 3.17` tiene receta, pero **no está verificado** que compile y corra en Haiku con el Mesa actual. Es una de las pruebas de la P53.

#### Bullet es requisito firme (jorge, 2026-12-02)

No es «opcional si hace falta»: es el motor de física elegido para OpenXTalk-Beyond. Lo que aporta, y que ninguna otra pieza del proyecto da:

| Capacidad de Bullet | Para qué nos sirve |
|---|---|
| Cuerpos rígidos (`btRigidBody`) | bloques, planos inclinados, choques, fricción, rebote |
| **Restricciones**: `btHingeConstraint`, `btSliderConstraint`, `btPoint2PointConstraint`, `btConeTwistConstraint` | péndulos, bisagras, pistones, articulaciones, mecanismos de máquinas |
| **Soft body** (`btSoftBody`) | cuerdas, telas, cadenas, muelles «blandos» |
| Mallas cóncavas (`btBvhTriangleMeshShape`) | que el suelo sea la maqueta real y no una caja invisible |
| Consultas por rayo (`rayTest`) | saber qué toca el alumno sin depender del render |
| **Dibujante de depuración** (`btIDebugDraw`) | dibujar vectores de fuerza, cajas de colisión y contactos encima de la escena: la pizarra de la clase |
| Controlador de personaje / vehículos | si algún día se quiere un recorrido con gravedad |

Módulos a enlazar: `-lBulletDynamics -lBulletCollision -lLinearMath` (y `-lBulletSoftBody` si se habilita tela/cuerda).

---

## 1 · Qué se pide

Un documento de propuesta, con el formato de la sección 5, que responda **cómo se integra 3D en OpenXTalk-Beyond sobre Haiku** y **si conviene construir un estudio de escenas al estilo Buildbox**.

No se pide código. Se pide **criterio con evidencia**: qué archivos se tocan, cuánto mide cada cosa y cómo se prueba.

## 2 · Material obligatorio de lectura

| Orden | Archivo | Qué buscar |
|---|---|---|
| 1 | `gui/16-3D-AVANCE-INVESTIGACION.md` | el panorama completo; es el documento base |
| 2 | `gui/15-QT3D-EN-HAIKU.md` | evidencia literal de la instalación y de las pruebas |
| 3 | `gui/14-3D-Y-RENDERIZADO.md` | qué 3D hay en Haiku y qué no |
| 4 | `gui/13-PIVOTE-NATIVO.md` | **decisión de jorge**: widgets nativos; Skia sale en F2 |
| 5 | `gui/11-PYTHON-GUI-E-IDE-PYTHON.md` | requisito de Python con ventanas |
| 6 | `gui/material/be/3D_on_the_BeOS.txt` | GLView/GLScreen, software-only, la tetera del 3D Kit |
| 7 | `gui/material/be/Be_Newsletters_Volume_1_1995_1996.txt` | por qué BeOS hizo su propio 3D Kit |
| 8 | Árbol real del motor: `engine/src/browser.lcb`, `engine/src/module-browser.cpp`, `extensions/widgets/browser/browser.lcb` | **el patrón de integración que ya existe** |

## 3 · Hechos que no se discuten (verificados por Lisa en la máquina)

Se dan por ciertos; si alguien cree que alguno es falso, debe traer la medición que lo contradiga.

1. Haiku **no tiene** el 3D Kit de BeOS; sí tiene OpenGL (`BGLView`, Mesa 22.0.5, sin GPU).
2. `qt6_3d` 6.10.3 está **instalado**; un programa que crea un `Qt3DCore::QEntity` **compila, enlaza y corre**.
3. La sonda de render **no entregó ni un cuadro** en la VM (QEMU, emulado, sin GPU). **Ningún FPS de QEMU es válido.**
4. `pyside6_python3.14` **existe pero no se instala**: exige `libclang>=21.1.8` y desinstalaría `llvm17_clang`, que es parte del entorno de compilación de OXT-B. **No se tocó.**
5. Buildbox 3.4.2.5221 usa **Qt3D** para su 3D (33 frameworks Qt verificados en la Mac).
6. Existen plugins `libqhaiku.so` y **`libqoffscreen.so`**: se puede renderizar sin ventana.

## 4 · Restricciones del proyecto

- **Haiku-only**: nada de macOS, Windows, Linux, Android ni iOS en la edición Haiku.
- **Widgets nativos de Haiku** en el IDE; Qt solo donde sea imprescindible, y **opcional** (quien no usa 3D no carga Qt).
- **Un área por agente**; ramas separadas; **nada de push a `main`**; Lisa integra y verifica.
- Nada se borra: se excluye.
- Toda afirmación con fuente o medición; lo supuesto se marca «supuesto».
- Prohibido decir «es fácil»: se dice cuánto mide, qué archivos toca y cómo se prueba.

## 5 · Formato obligatorio de la propuesta

```markdown
# Propuesta 3D — <agente> — <fecha>

## 1. Resumen (máximo 10 líneas)

## 2. Arquitectura propuesta
   - diagrama en texto: OXT-B ↔ goma ↔ motor 3D
   - qué corre en qué proceso y por qué

## 3. Goma entre OXT-B y el motor 3D
   - ¿G1 PySide6, G2 puente propio, G3 proceso aparte? Justificar con números
   - cómo se resuelve (o se evita) el choque con llvm17_clang

## 4. Visor 3D dentro del motor
   - los archivos exactos a crear, con ruta y responsabilidad
   - cómo se engancha al patrón browser.lcb / module-browser.cpp

## 5. Formato de escena y lógica
   - esquema JSON propuesto (con ejemplo)
   - cómo representa la lógica visual (equivalente a Brainboxes)
   - cómo lo escribe y verifica un agente Hermes

## 6. Estudio de escenas al estilo Buildbox
   - qué piezas sí y cuáles no
   - estimación por etapas, con criterio de corte

## 7. Mediciones que propone hacer
   - qué se mide en la P53 con Haiku nativo
   - criterio de aceptación y criterio de rechazo (números)

## 8. Riesgos, con su mitigación

## 9. Lo que NO haría, y por qué

## 10. Fuentes y mediciones propias
```

## 6 · Las seis preguntas que hay que responder

1. ¿Goma **G2 (puente propio)** o **G1 (PySide6)**? ¿Cómo se resuelve el choque con `llvm17_clang` sin romper el compilador?
2. ¿Visor **dentro** de la ventana de OXT (`BGLView` hijo) o **en proceso aparte** devolviendo imágenes? Coste real de cada uno.
3. Editor del estudio de escenas: ¿**Qt Widgets**, **Qt Quick/QML** o **widgets nativos de Haiku**? Respetar la decisión de jorge.
4. ¿Cómo se describe la lógica visual en un formato **abierto y verificable** por un agente Hermes?
5. ¿Qué se mide en la P53 y con qué criterio se autoriza o se rechaza la fase siguiente?
6. ¿Se prototipa primero en la Mac con PySide6 (misma API Qt3D) y se traslada después? Ventajas y trampas.

## 7 · Entregables

| Entregable | Ruta | Quién |
|---|---|---|
| Propuesta con el formato de §5 | `gui/PROPUESTA-3D-ANTIGRAVITY.md` | Antigravity |
| Propuesta con el formato de §5 | `gui/PROPUESTA-3D-CLAUDE.md` | Claude |
| Crítica cruzada (cuando ambos existan) | `gui/CRITICA-3D-<agente>.md` | ambos |

**Estado:** esperando propuestas. La mesa se cierra con el plan consolidado de Lisa y la aprobación de jorge.
