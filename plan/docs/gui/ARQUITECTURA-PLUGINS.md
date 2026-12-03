# Arquitectura de Plugins de Terceros para OpenXTalk-Beyond en Haiku OS (R16)

- **Fecha:** 2026-12-03 · **Autor:** Antigravity (requisito R16 de Jorge; actualizado con los 2 niveles aprobados)
- **Propósito:** incorporar en los planos del edificio la capacidad de extender OpenXTalk-Beyond mediante **plugins** (como Hermes Desktop, Obsidian y Brave), sin comprometer la estabilidad del núcleo ni reescribir el MVP cuando se activen.
- **Relación con otros planos:** extiende `plan/docs/gui/CONTRATOS-IDE-MOTOR.md` (B1–B4), `plan/docs/gui/MVP-BASE-MINIMA.md` (v2) y `plan/docs/PIPELINE-BLENDER-OXP.md`.

---

## 0. Dos niveles de extensibilidad aprobados por jorge (2026-12-03)

Todo lo que extiende `OxtIDE` se clasifica en **dos niveles**, compartiendo **la misma API pública** (`OxtCommandRegistry`, `OxtSlotRegistry`, `B1`), pero con distinto modelo de confianza y aislamiento:

| Nivel | Confianza y empaquetado | Aislamiento y permisos | Ejemplos |
|---|---|---|---|
| **(a) Plugin de terceros** | Instalado por el usuario (`add-ons/OXT/` o `.oxtplugin`); **no confiable por defecto**. | **Aislado** (subproceso Python `pgid` o cuarentena tras fallos), manifiesto obligatorio y **permisos declarativos revocables** (`proyecto:*`, `red`, `procesos:*`, `autoarranque`). | Sensores de laboratorio, importadores/exportadores de formatos, filtros de video, temas de alto contraste, herramientas CLI para Hermes. |
| **(b) Módulo de primera parte** | **De confianza**, empaquetado y probado junto con el producto (`ide-haiku/modules/`, GPLv3). | Usa **la misma API pública** (`OxtCommandRegistry`, `OxtSlotRegistry`, `B1`) para mantener el núcleo limpio y desacoplado, sin exigir diálogos de permiso al usuario. | Importador `.oxp`/Blender, visor de telemetría/gráficas, módulo de laboratorio físico, espacio de video (`G7`). |

*(Nota: el editor de escenas 3D **NO** es ni plugin ni módulo: por decisión de jorge del 2026-12-03, la autoría 3D se hace externamente en **Blender** — ver `plan/docs/PIPELINE-BLENDER-OXP.md`.)*

---

## 1. Tipos de plugin y hoja de ruta (v1 vs fases posteriores)

| Tipo | Formato y ubicación en Haiku | Aislamiento | Soporte | Uso ideal |
|---|---|---|---|---|
| **(a) Add-on nativo C++** | Biblioteca compartida `.so` (`TYPE = SHARED`) en `/boot/home/config/non-packaged/add-ons/OXT/` | En proceso (con verificación ABI + `--safe-mode`) | **v1.1 (post-MVP, F3)** | Nuevos paneles nativos `BView`, importadores/exportadores de alto rendimiento, actuadores Bullet en tiempo real. |
| **(b) Widget LCB** | Paquete `.lce` / `.lcb` compilado por el motor OpenXTalk | Sandbox del motor LCB | **v2 (F4)** | Controles reutilizables escritos en LiveCode Builder, compatibles con el ecosistema histórico de OXT. |
| **(c) Plugin Python** | Carpeta con `plugin.oxt.json` + scripts `.py` hablando por la goma **B3** (`oxt-python` NDJSON) | **Subproceso aislado** (`pgid` propio; si revienta, el IDE sigue intacto) | **v1 (primero en abrirse a terceros)** | Herramientas científicas (`numpy`/`scipy`), generadores 3D (`trimesh`/`manim`), filtros de video (`ffmpeg`), importadores rápidos y **herramientas CLI para agentes Hermes**. |
| **(d) Tema / Estilo** | Carpeta con `plugin.oxt.json` + `theme.json` (paleta, contraste alto, tamaños de fuente, atajos) | Solo datos declarativos (cero código ejecutable) | **v1 (junto con el MVP/post-MVP inmediato)** | Accesibilidad (alto contraste / tipografía grande para ambliopía), modo oscuro/claro, perfiles de clase. |

**Por qué Python + Temas primero en v1:** los plugins Python reutilizan al 100 % el protocolo NDJSON aislado de **B3** ya diseñado, ofrecen aislamiento total por proceso (imposible tumbar `OxtIDE` con un `SIGSEGV`) y aprovechan el ecosistema científico/3D/video que Jorge quiere. Los add-ons C++ `.so` llegan en v1.1 una vez congelada la ABI C de **B1**.

---

## 2. Manifiesto obligatorio (`plugin.oxt.json`)

Todo plugin —sea Python, C++, LCB o Tema— debe llevar un archivo `plugin.oxt.json` en su raíz (UTF-8, JSON estricto). Sin manifiesto válido el IDE **no lo carga**.

### Ejemplo real (`oxt-pendulo-lab/plugin.oxt.json`)

```json
{
  "manifestVersion": 1,
  "id": "org.fisica.pendulo-lab",
  "nombre": "Laboratorio de Péndulo y Osciloscopio",
  "version": "1.0.0",
  "autor": "Equipo Física OXT",
  "licencia": "MIT",
  "tipo": "python",
  "apiMinima": "1.0.0",
  "entrada": "main.py",
  "cliAgente": "tools/pendulo_cli.py",
  "descripcion": "Añade generador paramétrico de péndulos, sensor de fase y gráfica de espacio de fases.",
  "permisos": [
    "proyecto:leer",
    "proyecto:escribir",
    "fisica:leer",
    "procesos:gnuplot"
  ],
  "puntosExtension": [
    { "slot": "menu.fisica", "id": "cmd.crear_pendulo", "etiqueta": "Nuevo péndulo simple…", "atajo": "Alt+Shift+P" },
    { "slot": "panel.bottom", "id": "panel.espacio_fases", "etiqueta": "Espacio de fases" },
    { "slot": "physics.sensor", "id": "sensor.angulo", "etiqueta": "Sensor angular (rad)" },
    { "slot": "io.exporter", "id": "exp.latex_tabla", "etiqueta": "Exportar tabla LaTeX (.tex)" }
  ],
  "configSchema": {
    "longitudDefecto": { "tipo": "number", "min": 0.1, "max": 20.0, "default": 1.0, "etiqueta": "Longitud (m)" },
    "mostrarVectorVelocidad": { "tipo": "boolean", "default": true, "etiqueta": "Mostrar vector velocidad" }
  }
}
```

---

## 3. API de extensión: qué PUEDE hacer un plugin y qué NO puede tocar

### Qué PUEDE hacer (vía `OxtPluginAPI` / puente B1–B3)
1. **Menús y comandos:** registrar ítems en `BMenuBar` y acciones en la paleta/atajos con `OxtCommandRegistry`.
2. **Paneles y espacios de trabajo:** aportar un panel en Zona A/F/G o una pestaña nueva en Zona D (`workspace.tab`).
3. **Nodos de lógica / Brainboxes:** registrar nuevos bloques en el Mapa mental / editor de lógica con entradas, salidas y esquema JSON.
4. **Cargadores e importadores de formato:** registrar extensiones (`.stl`, `.ply`, `.csv`, `.srt`, etc.) para abrirlas como mallas, datos o medios.
5. **Exportadores:** generar salidas adicionales (LaTeX, informes HTML/PDF, paquetes educativos, presets de video).
6. **Sensores y actuadores de física:** suscribirse a telemetría paso a paso (`OXT_EVT_TELEMETRY`) y aplicar fuerzas/restricciones declaradas vía **B1**.
7. **Herramientas y filtros de video:** aportar pasos de postprocesado (`ffmpeg`), generadores de subtítulos o plantillas de composición.
8. **Modo dual dueño + agente Hermes:** declarar `cliAgente` para que Hermes/Lisa invoque el mismo plugin desde terminal (`oxt-cli plugin run <id> ...`) sin duplicar lógica.

### Qué NO puede tocar (límites duros)
1. **Nunca acceder a memoria/estructuras internas del motor** (`MCStack`, `MCObject`, `btRigidBody`) fuera de la API pública **B1**.
2. **Nunca escribir directamente en `scenes/*.json` ni en tablas/archivos del núcleo a espaldas del host:** toda mutación del proyecto pasa por `B1` (`oxt_obj_set_prop` / `oxt_obj_create`) para que funcionen validaciones, autoguardado, atributos BFS y Deshacer/Rehacer.
3. **Nunca tocar widgets de `BWindow` desde un hilo externo:** toda actualización UI entra por `BMessenger` o por los mensajes declarativos del slot.
4. **Nunca modificar archivos de otros plugins ni instalar binarios globales** sin permiso explícito del usuario.
5. **Nunca ejecutar código al descubrirse:** un plugin solo corre tras ser habilitado por el usuario.

---

## 4. Permisos y seguridad

### Permisos declarativos (modelo de mínimo privilegio)
- `proyecto:leer` / `proyecto:escribir`: acceso acotado exclusivamente a la carpeta del proyecto `.oxp` abierto.
- `fs:lectura` / `fs:escritura`: acceso fuera del proyecto (requiere `BFilePanel` confirmado por el usuario).
- `red`: conexiones HTTP/sockets (desactivado por defecto).
- `procesos:<binario>` o `procesos:todos`: lanzar herramientas externas (`gnuplot`, `ffmpeg`, `piper`).
- `fisica:leer` / `fisica:escribir`: leer telemetría o inyectar fuerzas/cuerpos en Bullet.
- `autoarranque`: activarse automáticamente al abrir `OxtIDE` (sin este permiso, el plugin solo arranca bajo demanda).

### Modelo de confianza y experiencia de usuario
1. **Tres niveles visibles:** `Integrado` (viene con OXT), `Verificado localmente` (hash SHA-256 registrado por el usuario), `Tercero sin verificar` (aviso claro en amarillo).
2. **Diálogo de permisos al activar:** al activar un plugin por primera vez (o si una actualización pide un permiso nuevo), `OxtIDE` muestra una lista corta en español de qué pide (`Leer proyecto`, `Usar red`, `Ejecutar procesos`) y botones `[Permitir]` / `[Cancelar]`, 100 % operable por teclado.
3. **Revocación instantánea:** desde `Preferencias → Plugins` se puede desactivar cualquier plugin o revocar `red`/`procesos` sin reinstalarlo.

---

## 5. Descubrimiento, ciclo de vida y aislamiento ante fallos

### Carpetas estándar de Haiku (orden de precedencia, cero rutas fijas)
1. `<proyecto>.oxp/.oxt-plugins/` (plugins locales del proyecto; requieren confirmación explícita al abrir el proyecto).
2. `/boot/home/config/non-packaged/add-ons/OXT/` (plugins instalados por el usuario — ruta recomendada).
3. `/boot/system/add-ons/OXT/` (plugins instalados por paquete `.hpkg` del sistema).
4. Variable opcional `OXT_PLUGIN_PATH` (útil para desarrollo y pruebas automatizadas).

### Ciclo de vida e instalación
- **Instalación:** copiar carpeta en `add-ons/OXT/`, importar archivo `.oxtplugin` (ZIP con `plugin.oxt.json`), o instalar un `.hpkg` estándar de Haiku.
- **Estados:** `descubierto` → `validado` (manifiesto y `apiMinima <= OXT_API_VERSION`) → `habilitado` → `activo` (`onLoad`) → `deshabilitado` (`onUnload`) / `en_cuarentena`.
- **Compatibilidad y migración:** versionado semántico (`MAYOR.MENOR.PARCHE`). Si `apiMinima` tiene `MAYOR` distinto, el IDE bloquea la carga con mensaje claro (`Requiere OXT API 2.x`). Los ajustes del plugin se guardan en `/boot/home/config/settings/OXT/plugins/<id>.json` con `configVersion` propio.

### Qué pasa si un plugin revienta (aislamiento)
- **Plugin Python (v1):** corre en su propio proceso (`setpgid`) supervisado por **B3**. Si lanza una excepción, excede `timeout_s` o muere por `SIGSEGV`/`EOF`:
  1. `OxtIDE` **no cae** ni pierde el proyecto.
  2. Se cierra el `pgid` completo (`SIGTERM` → `SIGKILL`), se registra el *traceback* en Zona G (Consola).
  3. Tras 2 fallos seguidos, el plugin pasa automáticamente a **`en_cuarentena`** (deshabilitado con botón `[Reintentar]` y `[Ver registro]`).
- **Add-on C++ `.so` (v1.1):** antes de `dlopen`, el IDE escribe un archivo centinela `loading.<id>.lock`; si `OxtIDE` cae durante la carga o ejecución, al reabrir detecta el centinela y arranca marcando ese add-on `en_cuarentena`. Además existirá el flag **`OxtIDE --safe-mode`** que inicia sin ningún plugin.

---

## 6. Puntos de extensión en la UI (sin tocar el núcleo)

| Slot (`puntosExtension[].slot`) | Dónde aparece en la ventana | Qué puede inyectar |
|---|---|---|
| `menu.archivo` / `menu.ver` / `menu.fisica` / `menu.herramientas` | `BMenuBar` (subsección separada al final del menú) | Ítem de menú + atajo de teclado |
| `toolbar.extra` | Extremo derecho de la botonera (`BGroupView`) | Botón `BButton` con icono/texto |
| `panel.left` | Pestaña adicional en Zona A (junto al Árbol) | Vista de lista/navegador |
| `panel.bottom` | Pestaña adicional en Zona G (junto a Consola/Telemetría) | Gráfica, tabla o visor de logs |
| `workspace.tab` | Pestaña nueva en Zona D (`BTabView` del centro) | Espacio de trabajo completo |
| `inspector.section` | Sección plegable al final de Zona F (Inspector) | Campos declarativos desde `configSchema` |
| `nodegraph.node` | Paleta de nodos del Mapa mental / Lógica (F4) | Bloque con puertos de entrada/salida |
| `io.importer` / `io.exporter` | `BFilePanel` (filtros de archivo en Abrir/Exportar) | Conversor de formato |
| `physics.sensor` / `physics.actuator` | Panel de Física y ciclo de paso fijo Bullet | Lectura/acción por paso `dt` |
| `video.filter` | Espacio de trabajo de Video (F4) | Filtro o generador de pista |

---

## 7. Qué tomamos y qué NO de los tres modelos que cita Jorge

| Modelo | Qué SÍ tomamos para OpenXTalk-Beyond | Qué NO tomamos |
|---|---|---|
| **Hermes Desktop** | Manifiesto claro; arquitectura **dual dueño + agente** (`cliAgente` para que Hermes use los mismos plugins); regla estricta de **no escribir a espaldas del host** (mutaciones solo vía API). | Dependencia de Electron/JS como entorno de ventanas principal (en Haiku la UI es 100 % Be API nativa). |
| **Obsidian** | API limpia y estable centrada en el documento (`.oxp` equivalente al *vault*); registro declarativo de comandos, atajos y vistas; ciclo `onLoad`/`onUnload` simple; ecosistema comunitario sin burocracia. | Ejecución sin permisos declarativos (en Obsidian un plugin JS puede leer todo el disco/red en silencio) ni *monkey-patching* directo del árbol de vistas interno. |
| **Brave (Extensiones Chromium)** | Manifiesto versionado con **permisos explícitos** revisados por el usuario; **aislamiento por proceso** (si un plugin cae, la app sigue viva); puntos de extensión acotados por contrato. | La complejidad de múltiples procesos Chromium/V8, tiendas cerradas obligatorias o restricciones de firma remota para instalar plugins locales. |

---

## 8. Impacto en el MVP — Qué dejar preparado DESDE AHORA (crítico)

Para que los plugins de terceros se puedan añadir después **sin reescribir ni una sola pantalla del MVP**, el MVP debe respetar estas **6 reglas de diseño desde el día 1** (coste adicional estimado: `~0,5 días`, ya absorbible en el marco `OxtMainWindow` sin inflar el alcance):

1. **`OxtCommandRegistry` desde el día 1:** todos los comandos del MVP (`archivo.abrir`, `fisica.paso`, `fisica.graficar`, etc.) se registran en una tabla `{id, etiqueta, atajo, callback}` que construye `BMenuBar`, la botonera `BGroupView` y la ventana de ayuda `F1`. Así un plugin luego solo llama `registerCommand(...)` sin tocar `OxtMainWindow`.
2. **`OxtSlotRegistry` para paneles y pestañas:** las zonas A, D, F y G aceptan vistas registradas por `slot_id` en lugar de punteros fijos incrustados.
3. **Cero mutaciones directas fuera de B1:** el Inspector y el Árbol del MVP llaman únicamente a `oxt_ide_bridge.h` (`B1`). Cuando lleguen plugins, usarán la misma puerta con el mismo historial y validación.
4. **Cero rutas absolutas fijas:** toda búsqueda de recursos/plantillas/plugins usa `find_directory` de Haiku (`B_USER_NONPACKAGED_ADDONS_DIRECTORY`, etc.) y variables de entorno.
5. **Espacio `_ext` reservado en `.oxp` v1 (`B4`):** ya incluido en `CONTRATOS-IDE-MOTOR.md`; cada plugin guarda sus datos bajo `_ext["<plugin_id>"]` sin romper la validación del núcleo ni de `oxt-cli`.
6. **Arranque `--safe-mode`:** añadir la bandera en `main()` desde el primer ejecutable para poder diagnosticar cualquier fallo futuro aislando plugins.
