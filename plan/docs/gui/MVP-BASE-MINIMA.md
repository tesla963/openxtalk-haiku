# MVP — Funcionalidad Base Mínima del GUI de OpenXTalk-Beyond en Haiku OS (v2)

- **Fecha:** 2026-12-03 · **Versión:** v2 (incorpora los 8 puntos verificados de Lisa sobre la máquina real)
- **Autor:** Antigravity (con aportes verificados de Lisa, para decisión de Jorge)
- **Propósito:** definir sin ambigüedad la **planta baja mínima** del IDE nativo en Haiku OS, justificar con números si conviene ir por MVP o por el edificio completo, y proponer respuesta a las 5 decisiones de producto **A1–A5** de `gui/21-PLANOS-ANTES-DE-CODIFICAR.md`.
- **Regla:** cero código de GUI todavía; cada cifra sin medir en hardware se marca `supuesto`. El MVP **no recorta el alcance final** de `19-EXPECTATIVAS`: ordena qué se construye primero sin desechar código.

---

## 1. Recomendación explícita: ¿MVP o edificio completo?

**Veredicto: SÍ al MVP base mínima (10,5 días), NO a atacar el edificio completo de golpe (32–40 días).**

| Criterio | MVP base mínima | Edificio completo de golpe | Evidencia / cálculo |
|---|---|---|---|
| **Tiempo hasta primera app usable** | **10,5 días** de agente | **32–40 días** de agente | `PLAN-GUI-V2` §7 (~7.600 lín. totales vs ~2.100 lín. MVP, `supuesto`) |
| **Widgets personalizados desde cero** | **1** (`OxtViewportView`, blit ya medido en `P4-BLIT.md`) | **3** (`Viewport` + `Timeline` 5 d + `NodeGraph` 5,5 d) | El **33 %** del esfuerzo total está en 2 widgets que Haiku no trae hechos |
| **Riesgo de retrabajo si falla un contrato** | **Bajo:** valida B1, B2 (`area_id`), B4 (`.oxp`) en ~2 semanas | **Alto:** si B1/B2/B4 cambian, rompen 7 zonas y 6 pestañas a la vez | `21-PLANOS §B` |
| **Código desechable al crecer al edificio** | **0 %** (ventana, árbol, inspector, consola y `OxtViewportView` se conservan íntegros) | 0 % | El edificio añade pestañas al `BTabView` y la zona E (`Timeline`) al `BSplitView` |
| **Valor vendible inmediato** | **Sí:** clases de física (paso a paso + CSV + `gnuplot`) y visor de tours (`.oxp` + cámara + hot spot) | Retrasado 4–6 semanas | `20-PLAN §4` |

**Conclusión:** construir el edificio completo de golpe bloquea la validación de la arquitectura real (motor ↔ `BWindow` ↔ `oxt-3d-worker` ↔ Bullet) detrás de 10,5 días de curvas Bézier y timeline, más 6–8 días de video. El MVP entrega un programa real, estable, operable 100 % por teclado y útil en **10,5 días** sobre el cual se montan las plantas superiores sin reescribir nada.

---

## 2. Qué HACE exactamente el MVP (lista cerrada de 16 funciones)

1. Abrir la ventana nativa `OxtMainWindow` (`BWindow` + `BSplitView`) y cerrar limpiamente sin procesos zombi.
2. Abrir un proyecto `.oxp` (`scenes/*.json`) mediante `BFilePanel` nativo (`Alt+O`).
3. Guardar cambios del proyecto `.oxp` (`Alt+S`) actualizando atributos BFS (`OXT:tipo`, `OXT:escenas`, `OXT:cuerpos`).
4. **Autoguardado cada 60 s** en archivo temporal `<proyecto>/.autosave.json` cuando hay cambios sin guardar, con recuperación automática al reabrir tras un cierre inesperado *(aporte de Lisa, verificado)*.
5. Mostrar el árbol de la escena activa en `BOutlineListView` (Escena → Cámara, Luz, Cuerpos Bullet, Objetos 3D, Hot Spots).
6. Seleccionar cualquier elemento del árbol y mostrar sus propiedades editables en el Inspector (`BTextControl`, `BSlider`, `BCheckBox`, `BColorControl`).
7. Editar propiedades en vivo (`pos`, `rot`, `escala`, `masa`, `fric`, `rest`, `gravedad`, `pasoFijo`, `visible`) validando rangos y reflejándolas en el motor vía B1 (`oxt_obj_set_prop`).
8. Mostrar la escena 3D en `OxtViewportView` recibiendo frames `B_RGBA32` desde `oxt-3d-worker` por memoria compartida `area_id` (`B2`).
9. Orbitar/hacer zoom de cámara con ratón **o teclado** y activar un *hot spot* (`pick` con clic o ciclo de foco por teclado) mostrando su ficha de texto en Consola/panel *(aporte de Lisa, verificado)*.
10. Ejecutar simulación física Bullet en tiempo real (`▶ Ejecutar`, `F5`), pausarla (`⏸ Pausa`, `F6`) y reiniciarla (`↺ Reiniciar`, `F8`).
11. Avanzar la simulación exactamente **1 paso fijo (`5 ms`)** con `[⏭ Paso]` (`F7`) para explicación en clase.
12. Activar/desactivar la depuración física `btIDebugDraw` (`F9`) sobre el visor.
13. Mostrar telemetría en vivo (`t, y, v, Ec, Ep, Etotal`, con referencia explícita `Ep = 0` en el suelo `y = 0`) y logs/errores del motor en la Consola (`BTextView` solo lectura) *(aporte de Lisa, verificado)*.
14. Grabar telemetría a CSV (`Alt+R`) y generar gráfica PNG con `[📊 Graficar]` (`gnuplot`, `F10`).
15. Operar **todas las funciones del MVP sin ratón** mediante atajos de teclado documentados (§5) *(aporte de Lisa, verificado)*.
16. Cargar y guardar proyectos compatibles 100 % con `/boot/home/config/non-packaged/bin/oxt-cli` y agentes Hermes (esquema `.oxp` v1 de `B4`), incluyendo **2 proyectos de ejemplo entregables** (`caida_libre.oxp` y `tour_depto.oxp`) *(aporte de Lisa, verificado)*.

### Prerrequisitos de entorno en Haiku OS (verificados)

| Prerrequisito | Estado previo en VM | Acción obligatoria en el MVP | Origen |
|---|---|---|---|
| `gnuplot` | No instalado (`which gnuplot` → not found) | Ejecutar `pkgman install -y gnuplot` y verificar `gnuplot --version` (`EXIT=0`) antes de `MVP-4`. | *(aporte de Lisa, verificado)* |
| `bullet` + desarrollo | No instalado; `/boot/home/physics-test` no existía | Instalar paquetes Bullet de Haiku y cerrar sonda `F0a` (`fisica/F0A-BULLET-SONDA.md`) antes de `MVP-3`. | *(aporte de Lisa, verificado)* |
| `oxt-cli` | Ya instalado en `/boot/home/config/non-packaged/bin/oxt-cli` | Usar directamente para validar `MVP-7`. | *(aporte de Lisa, verificado)* |
| Cabeceras Be API | `OutlineListView.h`, `SplitView.h`, `StatusBar.h`, `storage/FilePanel.h` existen; **`BToolBar` NO existe** en Haiku beta6 | Implementar la botonera con `BGroupView` (`B_HORIZONTAL`) + `BButton` + `BSeparatorView`. | *(aporte de Lisa, verificado)* |

### Proyectos de prueba entregables del MVP *(aporte de Lisa, verificado)*

El MVP incluye explícitamente dos proyectos válidos contra el esquema `.oxp` v1 (`CONTRATOS-IDE-MOTOR.md §B4`):

1. **`caida_libre.oxp`**: escena física con suelo en `y = 0,0 m`, esfera `bola` de `1,0 kg` en `y = 5,0 m`, gravedad `-9,81 m/s²`, paso fijo `0,005 s`, referencia `Ep = 0` en `y = 0`, y un *hot spot* `hs1` ("Fricción"). Usado en `MVP-1`, `MVP-2`, `MVP-3`, `MVP-4`, `MVP-6`, `MVP-7`, `MVP-8` y `MVP-9`.
2. **`tour_depto.oxp`**: escena de recorrido 3D con cámara orbital, luz direccional, 2 volúmenes de habitación y 2 *hot spots* navegables (`hs_sala`, `hs_cocina`). Usado en `MVP-1`, `MVP-6` y `MVP-7`.

---

## 3. Qué NO hace el MVP (lista explícita — entra en fases posteriores)

1. **Sin Timeline ni keyframes** (entra en `G6`).
2. **Sin Mapa mental ni editor visual de Lógica/Brainboxes** (entra en `G8` / `F4`; las reglas siguen funcionando desde `escena.json`).
3. **Sin espacio de trabajo de Video (`ffmpeg`, `pipertts`, subtítulos)** (entra en `G7` / `F4`).
4. **Sin pestaña de editor Python integrado** (entra en `G3`; mientras tanto `oxt-py` y `python3` siguen operando por CLI/script).
5. **Sin pila completa de Deshacer/Rehacer** (entra en `F3`; mitigado en el MVP con **autoguardado cada 60 s** y reapertura del último guardado).
6. **Sin arrastrar y soltar archivos desde Tracker ni gizmos 3D de traslación/rotación** (la edición numérica va por Inspector; gizmos en `F3`).
7. **Sin Soft Body (`btSoftBody`) ni las 4 restricciones en UI** (en el MVP solo cuerpos rígidos; restricciones y soft body entran en `F1`).
8. **Sin edición multi-escena en el IDE** (el MVP abre y edita una escena por vez; multi-escena en `F3`).
9. **Sin empaquetador `.hpkg` desde menú** (entra en `F5`).
10. **Sin compatibilidad con stacks binarios legacy de LiveCode** (solo `.oxp` JSON v1 y scripts `.lc` vía `oxt-cli`).

---

## 4. Qué se ve en pantalla (4 zonas + barra superior nativa)

- **Menús (4 mínimos en `BMenuBar`):** `Archivo` (Abrir, Guardar, Guardar como, Recuperar autoguardado, Salir) · `Ver` (Foco Árbol/Visor/Inspector/Consola, Mostrar/ocultar paneles, Debug Bullet) · `Física` (Ejecutar, Pausa, Paso a paso, Reiniciar, Grabar CSV, Graficar `gnuplot`) · `Ayuda` (Mapa de atajos).
- **Botonera (`BGroupView` horizontal + `BButton` + `BSeparatorView`, NO `BToolBar`)** *(aporte de Lisa, verificado)*:
  `[Abrir]` `[Guardar]` `|` `[▶ Ejecutar]` `[⏸ Pausa]` `[⏭ Paso 5ms]` `[↺ Reiniciar]` `|` `[Debug]` `[📊 Graficar]` + `BStatusBar` (estado/FPS/autoguardado).
  - *Nota técnica:* En Haiku beta6 no existe `BToolBar` (`ls /boot/system/develop/headers/be/interface | grep -i tool` no devuelve cabeceras de toolbar; solo `GroupLayout.h`, `GroupLayoutBuilder.h`, `GroupView.h`). Se usa `BGroupView(B_HORIZONTAL)` con `BLayoutBuilder::Group<>`, botones `BButton` planos y `BSeparatorView(B_VERTICAL)`.
- **4 zonas visibles:** **A · Árbol** (`BOutlineListView`), **D · Visor 3D** (`OxtViewportView`), **F · Inspector** (`BScrollView` + controles nativos), **G · Consola / Telemetría** (`BTextView` solo lectura).

---

## 5. Mapa completo de atajos de teclado *(aporte de Lisa, verificado)*

Diseñado para que Jorge pueda operar el 100 % del MVP sin tocar el ratón (accesibilidad para ambliopía):

| Categoría | Atajo (Haiku `Alt` = `B_COMMAND_KEY`) | Acción |
|---|---|---|
| **Archivo** | `Alt+O` | Abrir proyecto `.oxp` (`BFilePanel`) |
| **Archivo** | `Alt+S` | Guardar proyecto `.oxp` y actualizar atributos BFS |
| **Archivo** | `Alt+Shift+S` | Guardar como… |
| **Archivo** | `Alt+Q` | Cerrar `OxtIDE` limpiamente |
| **Foco entre zonas** | `Alt+1` | Enfocar **A · Árbol** (`BOutlineListView`) |
| **Foco entre zonas** | `Alt+2` | Enfocar **D · Visor 3D** (`OxtViewportView`) |
| **Foco entre zonas** | `Alt+3` | Enfocar **F · Inspector** (primer campo editable) |
| **Foco entre zonas** | `Alt+4` | Enfocar **G · Consola / Telemetría** |
| **Árbol / Inspector** | `↑` / `↓` / `←` / `→` | Navegar y expandir/colapsar nodos en Árbol |
| **Árbol / Inspector** | `Tab` / `Shift+Tab` | Avanzar / retroceder campos en Inspector |
| **Árbol / Inspector** | `Enter` | Confirmar valor editado en Inspector (`oxt_obj_set_prop`) |
| **Árbol / Inspector** | `Esc` | Cancelar edición en curso y restaurar valor anterior |
| **Visor 3D (con foco)** | `↑` `↓` `←` `→` (o `W` `A` `S` `D`) | Orbitar cámara 3D en pasos de 5° |
| **Visor 3D (con foco)** | `+` / `-` | Acercar / alejar zoom de cámara |
| **Visor 3D (con foco)** | `H` / `Shift+H` | Ciclar foco por los *hot spots* de la escena |
| **Visor 3D (con foco)** | `Enter` / `Espacio` | Activar (`pick`) el *hot spot* seleccionado y mostrar su ficha |
| **Física** | `F5` | `▶ Ejecutar` simulación |
| **Física** | `F6` | `⏸ Pausar` simulación |
| **Física** | `F7` | `⏭ Paso 5 ms` (exactamente 1 paso fijo) |
| **Física** | `F8` | `↺ Reiniciar` simulación a estado inicial |
| **Física** | `F9` | Activar / desactivar `btIDebugDraw` |
| **Telemetría** | `Alt+R` | Iniciar / detener grabación CSV |
| **Telemetría** | `F10` | `[📊 Graficar]` con `gnuplot` → `grafica.png` |
| **Paneles / Ayuda** | `Alt+Shift+1/3/4` | Mostrar / ocultar Árbol / Inspector / Consola |
| **Paneles / Ayuda** | `F1` | Mostrar ventana de ayuda con este mapa de atajos |

---

## 6. Servicios mínimos requeridos del motor (B1) y del worker 3D (B2)

- **De B1 (`oxt_ide_bridge.h`, 13 funciones):** `oxt_engine_init`, `oxt_engine_shutdown`, `oxt_project_open`, `oxt_project_save`, `oxt_obj_list`, `oxt_obj_get_prop`, `oxt_obj_set_prop`, `oxt_sim_run`, `oxt_sim_pause`, `oxt_sim_step`, `oxt_sim_reset`, `oxt_sim_record_telemetry`, `oxt_sim_set_debug_draw`.
- **De B2 (`oxt-3d-worker`, 5 operaciones):** `init` (con `area_id`), `loadScene`, `frame` (con `transforms[]` + `debug_lines[]`), `pick`, `shutdown`.

---

## 7. Cinco pantallas de flujo del MVP

*(Nota didáctica verificada: en `caida_libre.oxp` la referencia de energía potencial es explícitamente **`Ep = 0` en el suelo `y = 0,0 m`** y la esfera parte de **`y = 5,0 m`** para que `y ≥ 0` y `Ep ≥ 0` durante toda la caída de 1 s — aporte de Lisa, verificado.)*

### Flujo 1 · Abrir proyecto (`Alt+O` → `BFilePanel` → carga `.oxp`)
```text
┌──────────────────────────────────────────────────────────────────────┐
│ Archivo  Ver  Física  Ayuda                                          │
│ [Abrir] [Guardar] | [▶] [⏸] [⏭ Paso] [↺] | [Debug] [📊 Graficar]    │
├──────────────────┬───────────────────────────────┬───────────────────┤
│ A · ÁRBOL        │  ┌─── Abrir proyecto (.oxp) ─┐│ F · INSPECTOR     │
│ (vacío)          │  │ /boot/home/proyectos/     ││                   │
│                  │  │  > caida_libre.oxp  [OXT] ││ (sin selección)   │
│                  │  │  > tour_depto.oxp   [OXT] ││                   │
│                  │  │        [Cancelar] [Abrir] ││                   │
│                  │  └───────────────────────────┘│                   │
├──────────────────┴───────────────────────────────┴───────────────────┤
│ G · CONSOLA   Listo. Usa Archivo > Abrir (Alt+O) para cargar .oxp    │
└──────────────────────────────────────────────────────────────────────┘
```

### Flujo 2 · Ver escena (`OxtViewportView` + `oxt-3d-worker` por `area_id`)
```text
┌──────────────────────────────────────────────────────────────────────┐
│ Archivo  Ver  Física  Ayuda                        caida_libre.oxp   │
│ [Abrir] [Guardar] | [▶] [⏸] [⏭ Paso] [↺] | [Debug] [📊 Graficar]    │
├──────────────────┬───────────────────────────────┬───────────────────┤
│ A · ÁRBOL        │  D · VISOR 3D (32 FPS)        │ F · INSPECTOR     │
│ ▼ escena1        │                               │ Escena: escena1   │
│   · cam_princ    │            ( O )  bola y=5,0m │ Gravedad: -9,81   │
│   · sol          │              ↓                │ Paso fijo: 0,005s │
│   ▼ cuerpos      │                               │ Ref Ep=0: y=0,0m  │
│     · plano      │  ___________________________  │ Objetos: 2        │
│     · bola       │  [HotSpot: Fricción] (y=0m)   │ Cuerpos: 2        │
├──────────────────┴───────────────────────────────┴───────────────────┤
│ G · CONSOLA   Escena cargada: 2 objetos, 2 cuerpos. Worker OK (32FPS)│
└──────────────────────────────────────────────────────────────────────┘
```

### Flujo 3 · Tocar inspector (`Alt+1` seleccionar `bola`, `Alt+3` cambiar `masa` a `2,5`)
```text
┌──────────────────┬───────────────────────────────┬───────────────────┤
│ A · ÁRBOL        │  D · VISOR 3D                 │ F · INSPECTOR     │
│ ▼ escena1        │                               │ Objeto: bola      │
│   ▼ cuerpos      │            ( O )  ← selec.    │ Pos: 0 | 5,0 | 0  │
│     · plano      │                               │ Masa (kg): [2,5_] │
│   ▶ [bola]       │                               │ Fric:  [===|---]  │
│   · hs1          │  ___________________________  │ Rebote:[======|-] │
│                  │                               │ [✓] Usa física    │
├──────────────────┴───────────────────────────────┴───────────────────┤
│ G · CONSOLA   bola.masa = 2.5 kg (guardado pendiente *; autosave 60s)│
└──────────────────────────────────────────────────────────────────────┘
```

### Flujo 4 · Ejecutar física (`F5` / `F7` paso 5 ms con `F9` `btIDebugDraw`)
```text
┌──────────────────┬───────────────────────────────┬───────────────────┤
│ [Abrir] [Guardar*] | [▶] [⏸] [⏭ Paso 5ms] [↺] | [✓ Debug] [📊 Graf] │
├──────────────────┬───────────────────────────────┬───────────────────┤
│ A · ÁRBOL        │  D · VISOR 3D  [PAUSA t=0,45s]│ F · INSPECTOR     │
│ ▼ escena1        │                               │ bola (en vivo)    │
│   ▼ cuerpos      │            [ O ]  ← caja col. │ y = 4,007 m       │
│     · plano      │              | v = -4,41 m/s  │ vy = -4,415 m/s   │
│   ▶ [bola]       │                               │ Ec = 24,36 J      │
│                  │  ___________________________  │ Ep = 98,27 J      │
├──────────────────┴───────────────────────────────┴───────────────────┤
│ G · TELEMETRÍA  t=0,450s | y=4,007m | vy=-4,415m/s | Etotal=122,63 J │
└──────────────────────────────────────────────────────────────────────┘
```

### Flujo 5 · Leer consola, telemetría CSV (`Alt+R`) y gráfica `gnuplot` (`F10`) *(aporte de Lisa, verificado)*
```text
┌──────────────────────────────────────────────────────────────────────┐
│ G · CONSOLA / TELEMETRÍA (Ref Ep=0 en y=0,0m)  [Grabar CSV] [📊 F10] │
│  t=0.000s  y=5.000m  vy= 0.000m/s  Ec=  0.00J  Ep=122.63J  Et=122.63J│
│  t=0.450s  y=4.007m  vy=-4.415m/s  Ec= 24.36J  Ep= 98.27J  Et=122.63J│
│  t=1.000s  y=0.095m  vy=-9.810m/s  Ec=120.30J  Ep=  2.33J  Et=122.63J│
│  CSV guardado: experimento.csv (200 filas) · Deriva Etotal: 0.04% OK │
│  gnuplot -> grafica.png generada (EXIT=0)                            │
└──────────────────────────────────────────────────────────────────────┘
```

---

## 8. Criterios de aceptación cerrados del MVP (MVP-1 a MVP-9)

| # | Prueba concreta en Haiku OS | Resultado obligatorio |
|---|---|---|
| **MVP-1** | Abrir `OxtIDE`, abrir `caida_libre.oxp` y luego `tour_depto.oxp`, cerrar con `Alt+Q` | Ventana abre con 4 zonas, ambos proyectos cargan sin error, cierra con `EXIT=0`, 0 procesos `OxtIDE` ni `oxt-3d-worker` en `ps`. |
| **MVP-2** | Editar `masa` de `bola` (`1.0` → `2.5`) en Inspector y pulsar `Alt+S` | `escena1.json` refleja `"masa": 2.5` y `listattr` muestra atributos BFS actualizados. |
| **MVP-3** | Pulsar `[⏭ Paso]` (`F7`) 200 veces (o `F5` 1 s) en `caida_libre.oxp` (`y0 = 5,0 m`, `Ep = 0` en `y = 0,0 m`) *(aporte de Lisa, verificado)* | Consola muestra `y ≈ 0,095 m` (`±1 %` respecto a `5,0 - 4,905`), `Ep ≥ 0` en todo el trayecto, deriva `Etotal < 1 %`, CSV con 200 filas. |
| **MVP-4** | Verificar `gnuplot --version` tras `pkgman install -y gnuplot`, luego pulsar `[📊 Graficar]` (`F10`) *(aporte de Lisa, verificado)* | `gnuplot` instalado y funcional; `F10` sale con `EXIT=0` y genera `grafica.png` no vacía (`> 5 KB`). |
| **MVP-5** | Matar `oxt-3d-worker` con `kill -9` mientras el IDE está abierto | El IDE **no cae**, muestra banner de reinicio y recupera el visor en `< 3 s`. |
| **MVP-6** | Activar *hot spot* `hs1` en `caida_libre.oxp` (y `hs_sala` en `tour_depto.oxp`) por clic o teclado (`H` + `Enter`) | `pick` devuelve el `id` correcto y la Consola muestra el texto de la ficha. |
| **MVP-7** | Validar `caida_libre.oxp` y `tour_depto.oxp` con `/boot/home/config/non-packaged/bin/oxt-cli` desde terminal *(aporte de Lisa, verificado)* | `oxt-cli` valida ambos proyectos con `EXIT=0` (compatibles con Hermes). |
| **MVP-8** | **Operación sin ratón** *(aporte de Lisa, verificado)*: desconectar/no tocar el ratón y ejecutar Abrir (`Alt+O`), editar `masa` (`Alt+1` → `Alt+3` → `Enter`), simular (`F5`/`F6`/`F7`/`F8`/`F9`), activar hot spot (`Alt+2` → `H` → `Enter`), graficar (`F10`), guardar (`Alt+S`) y salir (`Alt+Q`) | **Todas las funciones del MVP se ejecutan sin ratón** con `EXIT=0` y sin quedar ningún control inaccesible. |
| **MVP-9** | **Recuperación de autoguardado** *(aporte de Lisa, verificado)*: editar `masa` a `3,5`, esperar 65 s sin pulsar `Alt+S`, matar `OxtIDE` con `kill -9`, reabrir `OxtIDE` y aceptar recuperación | `.autosave.json` existe en disco; al reabrir, el IDE ofrece recuperar y restaura `masa = 3.5` sin corromper `escena1.json`. |

---

## 9. Estimación en días del MVP (10,5 días de agente)

| Pieza del MVP | Días (`supuesto`) | Dependencia previa |
|---|---:|---|
| Marco `OxtMainWindow` (`BWindow`, `BSplitView`, `BMenuBar`, botonera `BGroupView`+`BButton`, `BFilePanel`, mapa de atajos completo) | 2,5 días | C1–C7 (Genio verificado) |
| Árbol `BOutlineListView` + Inspector dinámico + guardado `.oxp`/BFS + autoguardado 60 s + 2 proyectos (`caida_libre.oxp`, `tour_depto.oxp`) | 3,0 días | B4 cerrado |
| Integración B1 (`oxt_ide_bridge`) + Bullet paso fijo (`Ep=0` en `y=0`) + Consola/CSV/`gnuplot` | 2,5 días | F0a (sonda Bullet OK) + `gnuplot` instalado |
| `OxtViewportView` + `area_id` + `oxt-3d-worker` mínimo (o Plan B `BGLView`) + `pick` ratón/teclado | 2,5 días | F0b (sonda GL en P53) |
| **Total MVP base mínima** | **10,5 días** | *(+1,0 d respecto a v1 por botonera `BGroupView`, accesibilidad 100 % teclado, autoguardado 60 s y 2 proyectos `.oxp`; vs 32–40 días edificio completo)* |

---

## 10. Propuesta de respuesta a las 5 decisiones de producto (`21-PLANOS §A1–A5`)

*(Propuesta de Antigravity para que Jorge apruebe o modifique):*

| # | Pregunta (`21-PLANOS §A`) | Propuesta de Antigravity | Por qué |
|---|---|---|---|
| **A1** | ¿Cuál es el mínimo del GUI que ya sirve? | **Este MVP v2 exacto:** abrir/guardar `.oxp` con autoguardado 60 s, árbol, visor 3D, inspector, física (`▶`/`⏭`, `Ep=0` en `y=0`), consola/CSV/`gnuplot`, 100 % operable por teclado, con `caida_libre.oxp` y `tour_depto.oxp`. | Entrega valor real en 10,5 días y valida B1, B2 y B4 con 0 % de código desechable. |
| **A2** | ¿Stacks existentes de OXT o solo `.oxp`? | **Solo `.oxp` en el IDE v1**; los `.lc` existentes siguen ejecutándose vía `oxt-cli` (y un importador puntual si hace falta). | Evita duplicar dos modelos de documento en la primera versión sin romper ningún `.lc` actual. |
| **A3** | ¿Idioma del GUI: español, inglés o ambos? | **Español de salida**, con todas las cadenas en una tabla separada (`strings_es.h`) lista para `BLocale`/`BCatalog` (inglés en 1 día cuando se quiera). | Jorge trabaja en español; separar las cadenas desde el día 1 evita retrabajo futuro a coste casi cero. |
| **A4** | ¿Prioridad primera entrega: física o tours? | **Física primero (semana 1–2)** porque corre hoy en la VM sin P53; **Tours inmediatamente al cerrar F0b en la P53 (semana 2–3)**. | Aprovecha el tiempo muerto de hardware: los dos comparten exactamente este mismo MVP. |
| **A5** | ¿Aceptamos v1 sin Mapa mental ni Lógica visual? | **Sí, fuera del MVP** (entran en `G8`/`F4`). Las reglas siguen ejecutándose desde `escena.json` y Hermes puede editarlas desde el día 1. | Ahorra **10,5 días** de riesgo UI (33 % del proyecto) antes de tener probado el corazón del sistema. |

---

## ENMIENDA 2026-12-03 (decisión de jorge: opción A)

El MVP **incluye la capa gráfica del motor para Haiku**. Sin ella, el producto sería un editor de escenas al lado del motor y no OpenXTalk funcionando en Haiku.

- Alcance y fases: `plan/docs/EXPEDIENTE-BACKEND-GRAFICO.md` (B0–B4, 2–3 semanas).
- Criterio de aceptación que manda sobre todo lo demás: **un programa xTalk de dos líneas abre una ventana de Haiku y escribe «hola» dentro**.
- El editor y la física **no se retrasan**: avanzan en paralelo.
