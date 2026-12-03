# Contratos Técnicos IDE ↔ Motor ↔ Worker 3D ↔ Python y Esquema `.oxp` (B1–B4)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity · **Base:** `gui/21-PLANOS-ANTES-DE-CODIFICAR.md` (§B1–B4), `gui/PLAN-GUI-V2-ANTIGRAVITY.md`, `gui/MANUAL-FUNCIONALIDAD-GUI-OXT-HAIKU.md`
- **Regla:** plano normativo previo a escribir código de GUI. Todo dato no medido aún en hardware se marca `supuesto`.

---

## B1 · API interna Motor ↔ IDE (`engine/src/oxt_ide_bridge.h`)

El IDE nativo de Haiku (`BWindow` / `BLooper`) **no** accede a estructuras internas (`MCStack`, `MCObject`, `btRigidBody`) directamente: toda interacción pasa por esta interfaz C++ con enlace C estable, evitando acoplamiento y habilitando deshacer/rehacer (B5) y ejecución desde `oxt-cli`.

### B1.1. Tipos base y firmas concretas

```cpp
typedef enum {
    OXT_VAL_NULL = 0, OXT_VAL_BOOL, OXT_VAL_INT64, OXT_VAL_DOUBLE,
    OXT_VAL_STRING, OXT_VAL_VEC3, OXT_VAL_RGBA, OXT_VAL_JSON
} OxtValueType;

typedef struct {
    OxtValueType type;
    union {
        bool     b;
        int64_t  i64;
        double   f64;
        double   vec3[3];
        uint8_t  rgba[4];
    };
    const char* str; // UTF-8 para STRING/JSON; propiedad del llamador al escribir
} OxtValue;

typedef struct {
    double t;
    const char* body_id;
    double pos[3], vel[3], acc[3];
    double ec, ep, etotal;
    double momentum[3];
} OxtTelemetryRow;

typedef enum {
    OXT_EVT_LOG = 1, OXT_EVT_ERROR, OXT_EVT_TELEMETRY,
    OXT_EVT_COLLISION, OXT_EVT_HOTSPOT, OXT_EVT_PROP_CHANGED, OXT_EVT_SIM_STATE
} OxtEventKind;

typedef void (*OxtEventCallback)(OxtEventKind kind, const char* json_payload, void* user_data);

// Ciclo de vida y proyecto
int  oxt_engine_init(OxtEventCallback cb, void* user_data);
void oxt_engine_shutdown(void);
int  oxt_project_open(const char* oxp_path, char* err_buf, size_t err_len);
int  oxt_project_save(const char* oxp_path, char* err_buf, size_t err_len);

// CRUD de objetos y propiedades (por id inmutable)
int  oxt_obj_create(const char* scene_id, const char* kind, const char* id,
                    const char* parent_id, const char* props_json);
int  oxt_obj_delete(const char* scene_id, const char* id);
int  oxt_obj_list(const char* scene_id, char** out_json); // liberar con oxt_free()
int  oxt_obj_get_prop(const char* scene_id, const char* id, const char* key, OxtValue* out_val);
int  oxt_obj_set_prop(const char* scene_id, const char* id, const char* key,
                      const OxtValue* val, uint64_t* out_undo_token);
int  oxt_undo(void);
int  oxt_redo(void);

// Ejecución y simulación física de paso fijo (Bullet cargado bajo demanda con dlopen)
int  oxt_sim_run(void);
int  oxt_sim_pause(void);
int  oxt_sim_step(uint32_t steps); // 1 paso = fixedStep (por defecto 0.005 s)
int  oxt_sim_reset(void);
int  oxt_sim_set_debug_draw(bool enabled);
int  oxt_sim_record_telemetry(const char* csv_path); // NULL detiene grabación
void oxt_free(void* ptr);
```

### B1.2. Regla de hilos y ejemplo de eventos JSON

- El callback `OxtEventCallback` puede invocarse desde el hilo del motor; el adaptador del IDE **nunca** toca widgets directamente: empaqueta `json_payload` en un `BMessage(kMsgOxtEvent)` y lo despacha con `BMessenger(fMainWindow).SendMessage(&msg)`.

```json
{"event":"telemetry","t":1.000,"id":"bola","pos":[0.0,0.095,0.0],"vel":[0.0,-9.81,0.0],"ec":48.118,"ep":0.932,"etotal":49.050}
```
```json
{"event":"collision","t":0.450,"a":"bola","b":"plano","impulse":4.414,"point":[0.0,0.0,0.0]}
```

### B1.3. Tabla de errores B1

| Código | Nombre | Causa | Acción del IDE |
|---:|---|---|---|
| `0` | `OXT_OK` | Operación exitosa | Actualizar UI normalmente |
| `1` | `OXT_ERR_NOT_FOUND` | `scene_id` o `id` inexistente | Refrescar árbol y avisar en Consola |
| `2` | `OXT_ERR_TYPE` | Tipo de `OxtValue` incompatible con propiedad | Revertir campo en Inspector y marcar borde |
| `3` | `OXT_ERR_RANGE` | Valor fuera de rango (ej. `masa < 0`) | Mostrar rango válido en Consola |
| `4` | `OXT_ERR_LOCK` | Recurso ocupado por simulación en curso | Pausar o reintentar tras `oxt_sim_pause()` |
| `5` | `OXT_ERR_SCRIPT` | Error de sintaxis/ejecución en `.lc` | Mostrar `archivo:fila:col` en pestaña Errores |
| `6` | `OXT_ERR_PHYSICS_UNLOADED` | `libBulletDynamics.so` no disponible en `dlopen` | Avisar paquete faltante (`bullet`) |
| `7` | `OXT_ERR_IO` | Fallo al leer/escribir `.oxp` o CSV | Mostrar diálogo `BAlert` con `errno` |

---

## B2 · Protocolo IDE ↔ `oxt-3d-worker`

Aísla Qt3D 6.10.3 (o el Plan B `BGLView` + `assimp`) en un proceso hijo opcional. Canal de control: **JSON-RPC NDJSON por `stdin`/`stdout`**; canal de datos masivos: **área de memoria compartida de Haiku (`create_area` / `clone_area`)**.

### B2.1. Formato y tamaño del área compartida (`OxtShmLayout`)

- Tamaño por defecto para `1280×720` (`B_RGBA32`, 4 B/píxel): **`8.388.608 B` (8 MiB)** alineado a página (`B_PAGE_SIZE = 4096`). Si la ventana crece (ej. `1920×1080`), el IDE recrea el área con nuevo `area_id` y envía `resize`.
- Distribución binaria (little-endian, empaquetada):
  1. `OxtShmHeader` (`64 B`): `uint32 magic (0x3344584F)`, `uint32 version (1)`, `uint32 width`, `uint32 height`, `uint32 stride`, `uint32 active_slot (0|1)`, `uint64 gen_id`, `uint32 body_count`, `uint32 debug_line_count`, `uint32 dirty_rect[4] (x,y,w,h)`, `uint32 reserved[4]`.
  2. `uint8 fb_slot[2][width * height * 4]`: doble búfer `B_RGBA32` (`2 × 3.686.400 B = 7.372.800 B` a `1280×720`).
  3. `OxtBodyTransform transforms[1024]`: `uint32 body_idx; float pos[3]; float quat[4];` (`32 B × 1024 = 32 KiB`).
  4. `OxtDebugLine debug_lines[16384]`: `float a[3]; float b[3]; uint32 rgba;` (`28 B × 16384 = 448 KiB`).

### B2.2. Sincronización (doble búfer + semáforo)

- El IDE crea dos semáforos de Haiku (`fFrameReqSem`, `fFrameDoneSem`, o usa la respuesta NDJSON + `active_slot = gen_id % 2`):
  1. El IDE escribe `transforms[]` + `debug_lines[]`, incrementa `gen_id`, y envía `{"id":N,"op":"frame","gen":gen_id,"slot":gen_id%2,...}` por `stdin`.
  2. El worker renderiza únicamente en `fb_slot[slot]`, escribe `dirty_rect` y `active_slot`, y responde `{"id":N,"ok":true,"gen":gen_id,"ms":14.2}` por `stdout`.
  3. El IDE espera con timeout (`2000 ms`); al recibir `ok:true`, adquiere `LockLooperWithTimeout(50000)` (`0,001 ms` medido en `P4-BLIT.md`) y llama `BView::DrawBitmap` sobre `fb_slot[slot]` (`12,571 ms` completo / `0,312 ms` sucio `200×100`).
- **Garantía:** el worker nunca escribe en el slot que `DrawBitmap` está leyendo (`slot 0` vs `slot 1`) → **0 desgarros (*tearing*)** y **0 copias IPC**.

### B2.3. Operaciones JSON (ejemplos reales)

```json
// 1. Inicializar con área compartida
→ {"id":1,"op":"init","area_id":482911,"width":1280,"height":720,"format":"B_RGBA32","plugin":"offscreen"}
← {"id":1,"ok":true,"renderer":"Mesa llvmpipe","gl_version":"3.3"}

// 2. Cargar escena
→ {"id":2,"op":"loadScene","path":"/boot/home/proyectos/tour/scenes/escena1.json"}
← {"id":2,"ok":true,"objects":14,"triangles":18420}

// 3. Renderizar cuadro con cámara y debug Bullet
→ {"id":3,"op":"frame","gen":42,"slot":0,"camera":{"pos":[0,1.7,6],"mira":[0,1,0],"fov":60},"body_count":2,"debug_lines":48}
← {"id":3,"ok":true,"gen":42,"ms":18.6,"dirty":[0,0,1280,720],"labels":[{"id":"hs1","u":640,"v":312,"visible":true}]}

// 4. Picking de hot spot / objeto
→ {"id":4,"op":"pick","x":640,"y":312}
← {"id":4,"ok":true,"hit":true,"id":"corazon","point":[0.12,0.84,-0.05]}

// 5. Snapshot PNG / Grabación / Redimensionado / Cierre
→ {"id":5,"op":"snapshot","out":"/boot/home/proyectos/tour/Default.png","width":640,"height":360}
← {"id":5,"ok":true,"bytes":48120}
```

### B2.4. Política ante caída del worker (`SIGSEGV` / `EOF` / timeout)

1. El lector del IDE detecta `EOF` en `stdout` o timeout `> 2000 ms` en 2 cuadros consecutivos (`kill(pid, SIGKILL)` + `waitpid`).
2. `OxtViewportView` pinta un banner nativo («Visor 3D reiniciando…») **sin cerrar ni congelar el IDE ni perder la simulación Bullet**.
3. Reintento automático con *backoff* (`0,5 s`, `1,5 s`, `3 s`, máximo 3 intentos), reenviando `init` + `loadScene` + última cámara. Si agota los 3 intentos, marca el visor en modo detenido con botón `[Reintentar visor]` y vuelca `stderr` del worker a Zona G.

### B2.5. Tabla de errores B2

| Código | Nombre | Causa | Acción del IDE |
|---:|---|---|---|
| `0` | `W_OK` | Éxito | Volcar `fb_slot[slot]` |
| `10` | `W_ERR_NO_GL` | `QOpenGLContext` inválido en `libqhaiku`/`libqoffscreen` | Registrar en Consola; sugerir Plan B (`BGLView`) |
| `11` | `W_ERR_SHM` | `clone_area()` falló | Recrear área y reenviar `init` |
| `12` | `W_ERR_MESH` | `assimp` no pudo abrir `.obj`/`.glb` | Mostrar malla placeholder + error en Zona G |
| `13` | `W_ERR_TIMEOUT` | Frame excedió `2000 ms` | Reiniciar worker tras 2 timeouts seguidos |
| `14` | `W_ERR_CRASH` | Worker murió con señal o `EOF` | Recuperación automática (máx. 3 intentos) |
| `15` | `W_ERR_BAD_JSON` | Mensaje mal formado | Descartar petición y registrar |
| `16` | `W_ERR_OOM` | Sin memoria al asignar malla/textura | Avisar al usuario; no reiniciar en bucle |

---

## B3 · Protocolo IDE ↔ Python (`oxt-python` runner)

Ejecuta scripts del usuario y librerías científicas/3D (`numpy`, `scipy`, `matplotlib`, `trimesh`, `manim`, `moviepy`) en un subproceso aislado dentro del `venv` del proyecto.

### B3.1. Resolución del `venv`, ejecución y cancelación

- **Orden de búsqueda del intérprete (cero rutas absolutas incrustadas):** (1) `<proyecto>/.venv/bin/python3`, (2) variable `OXT_PYTHON`, (3) `python3` en `PATH` (`3.14.7` nativo en Haiku).
- **Grupo de procesos:** el runner se lanza con `setpgid(0, 0)` para que cancelar una ejecución mate al script y a todos sus hijos (`ffmpeg`, `gnuplot`, etc.) con `kill(-pgid, SIGTERM)`, espera `2 s`, y si sigue vivo `kill(-pgid, SIGKILL)`.
- **Detección de artefactos:** antes y después de correr el script, el runner registra archivos nuevos/modificados en `out_dir` (`.png`, `.csv`, `.obj`, `.glb`, `.mp4`, `.wav`) y los emite como eventos `artifact` para que el IDE los abra automáticamente en Consola, Visor o Video.

### B3.2. Mensajes NDJSON reales (`stdin` → runner / runner → `stdout`)

```json
// Solicitud del IDE
→ {"id":1,"op":"run","venv":"/boot/home/proyectos/fisica/.venv","script":"caida.py","cwd":"/boot/home/proyectos/fisica","args":{"masa":1.0},"timeout_s":60}

// Streaming en vivo hacia Zona G (Consola) y Zona D
← {"id":1,"event":"stdout","text":"Simulacion terminada: 12000 filas\n"}
← {"id":1,"event":"artifact","kind":"csv","path":"/boot/home/proyectos/fisica/caida.csv","bytes":842100}
← {"id":1,"event":"artifact","kind":"image","path":"/boot/home/proyectos/fisica/energia.png","bytes":64210}
← {"id":1,"event":"done","exit":0,"ms":412}

// Caso error de sintaxis (criterio P3: salto directo a línea)
← {"id":2,"event":"traceback","file":"caida.py","line":14,"message":"SyntaxError: invalid syntax"}
← {"id":2,"event":"done","exit":1,"ms":18}

// Cancelación por botón [⏹ Detener]
→ {"id":1,"op":"cancel"}
← {"id":1,"event":"done","exit":143,"cancelled":true,"ms":5210}
```

### B3.3. Tabla de errores B3

| Código | Nombre | Causa | Acción del IDE |
|---:|---|---|---|
| `0` | `PY_OK` | Script terminó con `exit 0` | Mostrar artefactos en Zona D/G |
| `20` | `PY_ERR_NO_VENV` | Intérprete del `venv` no encontrado | Ofrecer crear `.venv` o usar `python3` del sistema |
| `21` | `PY_ERR_SYNTAX` | `SyntaxError` / `IndentationError` | Resaltar línea exacta en `OxtPythonWorkspaceView` |
| `22` | `PY_ERR_RUNTIME` | Excepción en tiempo de ejecución | Mostrar *traceback* clicable en Zona G |
| `23` | `PY_ERR_TIMEOUT` | Excedió `timeout_s` | `SIGTERM`/`SIGKILL` al `pgid` y aviso en Consola |
| `24` | `PY_ERR_CANCELLED` | Cancelado por usuario (`[⏹ Detener]`) | Limpiar estado y dejar editor listo |
| `25` | `PY_ERR_IO` | Script o `cwd` ilegible | Mostrar error en Zona G |

---

## B4 · Esquema definitivo de la escena `.oxp` (JSON v1)

### B4.1. Estructura en disco y atributos BFS (B6)

Un proyecto `.oxp` es una **carpeta** (empaquetable como ZIP/`.hpkg` al distribuir):
```text
mi_proyecto.oxp/
├── project.oxp.json     # manifiesto raíz (UTF-8, JSON estricto)
├── scenes/escena1.json  # definición de cada escena
├── scripts/             # .lc y .py del proyecto
├── mallas/              # .obj / .glb / .gltf
├── media/               # .png, .mp3, .wav, .mp4, .srt
├── Default.png          # miniatura generada por oxt-3d-worker --snapshot
├── .autosave.json       # respaldo temporal automático cada 60 s (no pisa scenes/*.json)
└── .venv/               # entorno Python opcional del proyecto
```
Atributos BFS escritos en `mi_proyecto.oxp` y `project.oxp.json`: `OXT:tipo` (`"tour"|"fisica"|"video"|"mixto"`), `OXT:schema_version` (`int32 = 1`), `OXT:escenas` (`int32`), `OXT:cuerpos` (`int32`), `OXT:energia_ok` (`bool`).

### B4.2. Esquema JSON v1 (`scenes/escena1.json`) — campos, tipos y unidades SI

```json
{
  "schemaVersion": 1,
  "id": "escena1",
  "nombre": "Caida libre y tour",
  "unidades": { "longitud": "m", "masa": "kg", "tiempo": "s", "angulo": "deg" },
  "fondo": [37, 37, 37, 255],
  "camaras": [
    { "id": "cam_principal", "proyeccion": "perspectiva", "pos": [0, 1.7, 6], "mira": [0, 1, 0], "fov": 60, "near": 0.1, "far": 1000 }
  ],
  "camaraActiva": "cam_principal",
  "luces": [
    { "id": "sol", "tipo": "sol", "dir": [-1, -2, -1], "color": [255, 255, 255, 255], "intensidad": 1.0 }
  ],
  "fisica": {
    "habilitada": true,
    "gravedad": [0, -9.81, 0],
    "pasoFijo": 0.005,
    "referenciaEpY": 0.0,
    "semilla": 42,
    "telemetria": { "archivo": "experimento.csv", "columnas": ["t","id","pos","vel","ec","ep","etotal"] },
    "cuerpos": [
      { "id": "plano", "forma": "caja", "tam": [10, 0.1, 10], "pos": [0, -0.05, 0], "masa": 0, "fric": 0.4, "rest": 0.8 },
      { "id": "bola",  "forma": "esfera", "radio": 0.1, "pos": [0, 5.0, 0], "masa": 1.0, "fric": 0.4, "rest": 0.8, "damping": 0.0 }
    ],
    "restricciones": [
      { "id": "bisagra1", "tipo": "bisagra", "a": "brazo", "b": "base", "pivote": [0, 1, 0], "eje": [0, 0, 1] }
    ],
    "softBodies": []
  },
  "objetos": [
    { "id": "obj_bola", "malla": "mallas/esfera.glb", "pos": [0, 5.0, 0], "rot": [0, 0, 0], "escala": [1, 1, 1], "fisicaDe": "bola", "visible": true }
  ],
  "hotspots": [
    { "id": "hs1", "pos": [-1.5, 1.2, 0], "etiqueta": "Friccion", "accion": "mostrarFicha", "datos": { "texto": "mu = 0.4", "audio": "media/voz1.wav" } }
  ],
  "reglas": [
    { "id": "r1", "cuando": { "evento": "choque", "a": "bola", "b": "plano" }, "si": null, "hacer": [{ "accion": "anotarTelemetria", "campo": "impacto" }] }
  ],
  "keyframes": [
    { "t": 0.0, "objetivo": "cam_principal", "prop": "pos", "valor": [0, 1.7, 6], "interp": "lineal" }
  ],
  "video": { "resolucion": [1280, 720], "fps": 30, "pistas": { "video": [], "audio": [], "subtitulos": [] } },
  "pruebas": [
    { "tipo": "fisica", "pasos": 200, "cuerpo": "bola", "esperar": { "y": 0.095, "toleranciaPct": 1.0, "derivaEnergiaPct": 1.0 } }
  ],
  "_ext": {}
}
```

### B4.3. Versionado y migración

- `schemaVersion` es entero monolítico (`1`, `2`, …). Al abrir un archivo con `schemaVersion < CURRENT`: (1) se crea copia de respaldo `escena.json.vN.bak`, (2) se ejecutan migradores puros encadenados `migrate_v1_to_v2(doc)`, (3) se valida el resultado antes de guardar.
- Campos desconocidos de versiones futuras se conservan intactos bajo `_ext` sin pérdida silenciosa; si `schemaVersion > CURRENT`, se rechaza con `OXP_ERR_SCHEMA_VER`.

### B4.4. Tabla de errores B4 (validador de esquema)

| Código | Nombre | Causa | Acción |
|---:|---|---|---|
| `0` | `OXP_OK` | Documento válido | Cargar en motor y UI |
| `30` | `OXP_ERR_SCHEMA_VER` | `schemaVersion` superior a la soportada | Avisar versión requerida; no sobrescribir |
| `31` | `OXP_ERR_MISSING_FIELD` | Falta clave obligatoria (`schemaVersion`, `id`, `unidades`) | Indicar ruta JSON exacta en Consola |
| `32` | `OXP_ERR_DUP_ID` | Dos entidades/cuerpos/cámaras comparten `id` | Bloquear carga hasta desambiguar |
| `33` | `OXP_ERR_BROKEN_REF` | `fisicaDe`, `camaraActiva` o `restriccion` apunta a `id` inexistente | Marcar referencia rota en Zona A y Consola |
| `34` | `OXP_ERR_UNIT` | Unidad no reconocida fuera de SI | Rechazar con lista de unidades válidas |
| `35` | `OXP_ERR_RANGE` | Valor fuera de dominio (`pasoFijo <= 0`, `masa < 0`, `fov <= 0`) | Mostrar campo y rango esperado |
