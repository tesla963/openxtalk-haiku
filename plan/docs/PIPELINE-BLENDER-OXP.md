# Pipeline de Autoría Externa: Blender → `.oxp` → Haiku OS

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (decisión de jorge)
- **Decisión base:** el editor de escenas 3D es **Blender (externo, fuera de Haiku)**. No se construye editor de escenas propio ni como plugin ni como módulo. La autoría se hace en Blender (macOS/Linux) y el resultado viaja a Haiku OS para importarse, validarse y ejecutarse en `OxtIDE` + motor OpenXTalk-Beyond + Bullet + `oxt-3d-worker`.
- **Referencias:** `plan/docs/gui/CONTRATOS-IDE-MOTOR.md` (B1–B4), `plan/docs/gui/MVP-BASE-MINIMA.md`, `plan/docs/gui/PLAN-GUI-V2-ANTIGRAVITY.md`.

---

## 1. Flujo de autoría completo (de punta a punta)

```text
[Autor en Mac/Linux]
  Blender (.blend)
   · Mallas, materiales PBR, luces, cámaras, animación por objeto
   · Custom Properties oxt_* (física Bullet, hot spots, waypoints, lógica, voz)
        │
        ▼  Add-on «Exportar a OpenXTalk (.oxp)» (Python bpy, GPLv3)
        │   1) Valida escena (unidades SI, escalas, IDs, audios)
        │   2) Exporta mallas/escena a glTF 2.0 binario (.glb, Y-up)
        │   3) Genera project.oxp.json + scenes/<escena>.json + copia media/
        ▼
  Carpeta/ZIP <proyecto>.oxp/
        │
        ▼  Transferencia a Haiku OS (carpeta compartida / SCP / Git / USB)
[Haiku OS]
  Importador en OxtIDE / oxt-cli check
   · Valida esquema .oxp v1 (B4), existencia de .glb y media/
   · Escribe atributos BFS (OXT:tipo, OXT:escenas, OXT:cuerpos)
        │
        ▼
  Ejecución nativa en Haiku
   · Motor OpenXTalk + Bullet 3.17 (-DBT_USE_DOUBLE_PRECISION)
   · Visor 3D (oxt-3d-worker Qt3D / Plan B BGLView) + picking + telemetría CSV/gnuplot
```

---

## 2. Reparto exacto del formato: glTF 2.0 (`.glb`) vs Sidecar `.oxp` (JSON v1)

| Dominio | Qué vive en **glTF 2.0 (`mallas/<escena>.glb`)** | Qué vive en el **sidecar `.oxp` (`scenes/<escena>.json`)** |
|---|---|---|
| **Geometría y apariencia** | Mallas (triángulos, normales, UVs), materiales PBR básicos (`Principled BSDF`: color base, metálico, rugosidad, alfa, texturas embebidas), jerarquía de nodos, transformaciones base (ya en **Y-up**). | Referencia `malla: "mallas/<escena>.glb"` + `nodoGltf: "<nombre_nodo>"`, visibilidad inicial y metadatos de escena (`fondo`, `unidades`). |
| **Cámaras y recorrido** | Cámara inicial base (`fov`, `near`, `far`). | **Waypoints de cámara** (`id`, `orden`, `pos`, `mira`, `fov`, `duracion_s`, `easing`) y cámara activa. |
| **Interacción y tours** | *Nada* (glTF no modela lógica de interacción). | **Hot spots** (`id`, `pos`, `etiqueta`, `accion`, `datos.texto`, `datos.audio`) y **reglas/lógica** (`cuando`/`si`/`hacer`). |
| **Física Bullet 3.17** | *Nada* (glTF 2.0 core no trae física Bullet). | **Cuerpos rígidos** (`masa`, `forma`, `tam`/`radio`, `fric`, `rest`, `damping`), **restricciones** (`bisagra`, `resorte`, `deslizador`, `punto`), `softBodies`, `gravedad`, `pasoFijo`, `referenciaEpY` (`Ep = 0` en `y = 0`). |
| **Telemetría y multimedia** | *Nada*. | Configuración de **telemetría** (`archivo`, `columnas`), rutas de **textos, voz y subtítulos** (`media/*.wav`, `media/*.srt`), y bloque `_ext` para plugins. |
| **Animación** | Animaciones por objeto (TRS: posición/rotación/escala) en `.glb`. | Disparadores de animación desde reglas o waypoints (`reproducirAnimacion`). |

---

## 3. Tabla de mapeo: Custom Properties de Blender → Campos `.oxp` v1

Convención única: todas las propiedades del autor en Blender llevan prefijo **`oxt_`** (en el objeto o en la `Scene`). Los objetos sin `oxt_*` se exportan como mallas visuales estáticas en el `.glb` sin cuerpo físico.

| Nivel en Blender | Custom Property (`oxt_*`) | Tipo en Blender | Campo destino en `scenes/<escena>.json` | Ejemplo / Regla |
|---|---|---|---|---|
| **Scene** | `oxt_project_type` | `str` | `project.oxp.json → tipo` + BFS `OXT:tipo` | `"fisica"` \| `"tour"` \| `"mixto"` |
| **Scene** | `oxt_gravity_y` | `float` | `fisica.gravedad` | `-9.81` → `[0, -9.81, 0]` |
| **Scene** | `oxt_fixed_step` | `float` | `fisica.pasoFijo` | `0.005` (o `0.001` para lab de alta precisión) |
| **Scene** | `oxt_ref_ep_y` | `float` | `fisica.referenciaEpY` | `0.0` (`Ep = 0` en el suelo) |
| **Scene** | `oxt_telemetry_csv` | `str` | `fisica.telemetria.archivo` | `"experimento.csv"` |
| **Object** | `oxt_kind` | `str` | Determina la sección destino | `"objeto"` (defecto) \| `"cuerpo"` \| `"hotspot"` \| `"waypoint"` |
| **Object (cuerpo)** | `oxt_mass` | `float` | `fisica.cuerpos[].masa` | `0.0` (estático) o `> 0` (dinámico, en kg) |
| **Object (cuerpo)** | `oxt_shape` | `str` | `fisica.cuerpos[].forma` | `"esfera"` \| `"caja"` \| `"capsula"` \| `"malla_estatica"` |
| **Object (cuerpo)** | `oxt_friction` | `float` | `fisica.cuerpos[].fric` | `0.4` (`0.0..2.0`) |
| **Object (cuerpo)** | `oxt_restitution` | `float` | `fisica.cuerpos[].rest` | `0.8` (`0.0..1.0`) |
| **Object (cuerpo)** | `oxt_damping` | `float` | `fisica.cuerpos[].damping` | `0.0` (`0.0..1.0`) |
| **Object (restricción)** | `oxt_constraint_type` | `str` | `fisica.restricciones[].tipo` | `"bisagra"` \| `"resorte"` \| `"deslizador"` \| `"punto"` |
| **Object (restricción)** | `oxt_constraint_target` | `str` | `fisica.restricciones[].b` | Nombre del segundo objeto conectado |
| **Object (restricción)** | `oxt_constraint_axis` | `str` | `fisica.restricciones[].eje` | `"0,0,1"` (transformado a Y-up al exportar) |
| **Empty (`hotspot`)** | `oxt_hotspot_label` | `str` | `hotspots[].etiqueta` | `"Fricción"` |
| **Empty (`hotspot`)** | `oxt_hotspot_text` | `str` | `hotspots[].datos.texto` | `"Coeficiente mu = 0.4"` |
| **Empty (`hotspot`)** | `oxt_hotspot_audio` | `str` | `hotspots[].datos.audio` | `"media/voz1.wav"` (el exportador copia el archivo a `media/`) |
| **Camera/Empty (`waypoint`)** | `oxt_waypoint_order` | `int` | `waypoints[].orden` | `1`, `2`, `3`… |
| **Camera/Empty (`waypoint`)** | `oxt_waypoint_duration` | `float` | `waypoints[].duracion_s` | `2.5` (segundos de transición) |
| **Camera/Empty (`waypoint`)** | `oxt_waypoint_target` | `str` | `waypoints[].mira` | Nombre del objeto al que apunta (convertido a `[x,y,z]` Y-up) |
| **Object (lógica)** | `oxt_rule_event` | `str` | `reglas[].cuando.evento` | `"clic"` \| `"choque"` \| `"inicio"` |
| **Object (lógica)** | `oxt_rule_action` | `str` | `reglas[].hacer[0].accion` | `"mostrarFicha"` \| `"irWaypoint"` \| `"anotarTelemetria"` |

---

## 4. El add-on exportador de Blender (`oxt_blender_exporter`)

- **Licencia:** **GNU GPL v3** (100 % compatible con Blender, cuya licencia es **GPLv2+**).
- **Alcance mínimo (~350 líneas Python `bpy`):**
  1. Panel simple en la barra lateral `N` de Blender (*OpenXTalk-Beyond*) con botones rápidos para añadir los presets `oxt_*` (Cuerpo físico, Hot Spot, Waypoint) sin escribir claves a mano.
  2. Entrada `File → Export → OpenXTalk-Beyond (.oxp)`.
  3. **Validación previa a exportar (bloquea con mensaje claro antes de escribir archivos):**
     - Unidades de la escena en **metros** (`unit_settings.system == 'METRIC'`, `scale_length == 1.0`).
     - Escala aplicada (`scale == (1,1,1)`) en todo objeto con `oxt_kind == "cuerpo"` (evita colisionadores Bullet deformados).
     - IDs únicos (sin nombres duplicados tras sanitizar a ASCII/UTF-8).
     - Al menos 1 cámara activa en la escena.
     - Rangos físicos válidos (`oxt_mass >= 0`, `oxt_fixed_step > 0`, `oxt_restitution` en `[0,1]`).
     - Todo archivo referenciado en `oxt_hotspot_audio` existe en disco.
     - **Avisos no bloqueantes:** detecta nodos de shader no soportados o `Armature` (huesos) y advierte qué se ignorará en v1.
  4. Invoca `bpy.ops.export_scene.gltf(export_format='GLB', export_yup=True, export_apply=True)` → `mallas/<escena>.glb`, convierte las coordenadas de `hotspots`, `waypoints` y `cuerpos` de **Z-up (Blender)** a **Y-up (glTF/Qt3D/Bullet)** mediante `(x, y, z)_blender → (x, z, -y)_oxp`, y escribe `project.oxp.json` + `scenes/<escena>.json`.

---

## 5. El importador en el IDE de Haiku (`OxtIDE` y `oxt-cli`)

| Qué recibe | Acción | Código / Mensaje exacto al usuario |
|---|---|---|
| Carpeta `.oxp` o `.oxp.zip` válido (`schemaVersion == 1`) | **Acepta**, valida contra esquema `B4`, escribe atributos BFS (`OXT:tipo`, `OXT:escenas`, `OXT:cuerpos`) y carga en motor + visor 3D. | `OXP_OK (0)`: *«Proyecto importado: N objetos, M cuerpos, K hot spots.»* |
| `schemaVersion > 1` | **Rechaza** sin sobrescribir. | `OXP_ERR_SCHEMA_VER (30)`: *«El proyecto requiere OXT esquema vN (esta versión soporta v1).»* |
| Falta `schemaVersion`, `id` o `unidades` | **Rechaza**. | `OXP_ERR_MISSING_FIELD (31)`: *«Falta campo obligatorio: <ruta.json>.»* |
| Dos objetos/hot spots/waypoints con el mismo `id` | **Rechaza**. | `OXP_ERR_DUP_ID (32)`: *«ID duplicado en escena: '<id>'.»* |
| `mallas/<escena>.glb` o `media/<audio>` no existe | **Rechaza** (o carga placeholder si solo falta audio con aviso). | `OXP_ERR_BROKEN_REF (33)`: *«Archivo referenciado no encontrado: '<ruta>'.»* |
| Unidades distintas de SI (`m`/`kg`/`s`) o valores fuera de rango (`masa < 0`, `pasoFijo <= 0`) | **Rechaza**. | `OXP_ERR_UNIT (34)` / `OXP_ERR_RANGE (35)` con campo y rango válido. |
| `.glb` contiene *skinning* (huesos) o extensión glTF no soportada en v1 | **Acepta con aviso** en Consola (carga malla en pose base). | *«Aviso: animación por huesos en '<nodo>' no soportada en v1; se muestra pose estática.»* |

---

## 6. Qué se cae del plan y cuántos días ahorramos

### Piezas eliminadas del plan de GUI de Haiku
1. **Timeline y editor de keyframes (`G6`)** → **ELIMINADO** (se anima en Blender) → **−5,0 días**.
2. **Mapa de nodos / Editor visual de Lógica y Brainboxes (`G8`)** → **ELIMINADO** del editor propio (las reglas se declaran en Blender `oxt_rule_*` / `.oxp` JSON / scripts xTalk y Python) → **−5,5 días**.
3. **Inspector completo de edición de escena 3D + gizmos de traslación/rotación** → **ELIMINADO** (reemplazado por un panel ligero de **parámetros de simulación física en vivo** para clase: `masa`, `gravedad`, `pasoFijo`, `fric`, `rest`) → **−4,5 días** en el plan completo (`−2,0 días` en el MVP).

### Piezas nuevas añadidas por esta decisión
- Add-on exportador de Blender (`oxt_blender_exporter`, Python `bpy`): **`+2,0 días`** (`supuesto`).
- Importador/validador `.oxp` + carga `.glb` en Haiku: **`+1,0 día`** (`supuesto`).

### Estimaciones actualizadas (honestas)

| Plan | Antes | Después (con Blender externo) | Ahorro neto |
|---|---:|---:|---:|
| **Plan GUI completo** (`PLAN-GUI-V2`) | 32,0 días (`supuesto`) | **~20,0 días** (`supuesto`) | **−12,0 días** *(y 0 widgets custom complejos de Timeline/NodeGraph)* |
| **MVP IDE (sin backend gráfico)** (`MVP-BASE-MINIMA` v2) | 10,5 días (`supuesto`) | **~8,5 días** (`supuesto`, más +3,0 d del pipeline Blender = **11,5 días** con exportador incluido) | Simplifica radicalmente el Inspector y entrega autoría 3D real desde el día 1 |
| **MVP completo con backend gráfico B0–B4** | 10,5 + 13,5 = 24,0 días | **~22,0 días** (con pipeline Blender) | Menor riesgo de UI y mejor calidad visual |

---

## 7. Riesgos técnicos y mitigaciones

| Riesgo | Impacto real | Mitigación obligatoria |
|---|---|---|
| **Blender no corre en Haiku OS** | La autoría siempre ocurre fuera (Mac/Linux). | Flujo documentado de carpeta compartida / SCP / Git hacia Haiku; botón `[Recargar .oxp]` (`Alt+Shift+R`) en `OxtIDE` para iterar en segundos. |
| **Ejes Z-up (Blender) vs Y-up (glTF/Qt3D/Bullet)** | Objetos o hot spots aparecen rotados 90° o enterrados. | `export_yup=True` en glTF + conversión verificada `(x, y, z)_blender → (x, z, -y)_oxp` en el exportador para todo vector del `.oxp`, cubierta por prueba unitaria. |
| **Escala sin aplicar (`Scale != 1,1,1`)** | Malla visual y colisionador Bullet no coinciden. | Validación obligatoria en el exportador que bloquea o aplica escala (`export_apply=True`) antes de generar `.glb` y `tam`/`radio`. |
| **Materiales complejos de Blender (Cycles / nodos procedurales)** | No se traducen a glTF 2.0 ni a Qt3D. | Soportar solo `Principled BSDF` + texturas imagen; el exportador avisa si detecta nodos no estándar y recomienda *bake* a PNG. |
| **Animaciones por hueso (`Armature`/skinning) vs por objeto (TRS)** | Rigging esquelético es pesado en Qt3D/BGLView v1. | Soportar animaciones por objeto (TRS) en v1; detectar `Armature` al exportar y emitir aviso claro (*skinning* entra en fase posterior si se necesita). |

---

## 8. Criterio de aceptación medible (puerta de salida del pipeline)

1. Crear un archivo `prueba_blender.blend` con exactamente:
   - **3 objetos 3D** (ej. suelo + mesa + esfera con `oxt_kind="cuerpo"`, `oxt_mass=1.0`),
   - **1 hot spot** (`Empty` con `oxt_kind="hotspot"`, `oxt_hotspot_label="Esfera"`, `oxt_hotspot_text="Masa 1 kg"`),
   - **1 cámara con 2 waypoints** (`oxt_kind="waypoint"`, `oxt_waypoint_order=1` y `2`, `oxt_waypoint_duration=2.0`).
2. Exportar desde Blender con `oxt_blender_exporter` → genera `prueba_blender.oxp/` con `EXIT=0` y **0 errores de validación**.
3. Copiar `prueba_blender.oxp/` a Haiku OS y validar con `oxt-cli check prueba_blender.oxp` → **`EXIT=0`**.
4. Importar en `OxtIDE` en Haiku OS:
   - Los **3 objetos** se renderizan en la orientación **Y-up** correcta (sin rotación de 90° ni escalas rotas).
   - La cámara recorre los **2 waypoints** suavemente al activarlos (por clic o teclado).
   - Al hacer clic (o pulsar `H` + `Enter` sin ratón) sobre el **hot spot**, `pick` devuelve su `id` y la Consola muestra `"Masa 1 kg"`.
