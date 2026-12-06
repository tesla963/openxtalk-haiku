# OpenXTalk-Beyond Scene Exporter para Blender 3.3.x en Haiku OS (`.oxp` + `.glb`)

Add-on oficial (**GPLv3**) diseñado para **Blender 3.3.21 en Haiku OS** (paquete HaikuPorts: **`blender3`**, Python embebido **`3.10.22`**). Exporta escenas 100 % dentro de Haiku OS:
- Geometría, materiales PBR, cámaras y luces en **glTF 2.0 binario (`.glb`, Y-up, sin compresión Draco)**.
- Física Bullet, *hot spots*, *waypoints* de cámara, reglas y telemetría en **`.oxp` JSON v1**.

**Requisito único:** `Blender 3.3.x` en Haiku OS (`pkgman install -y blender3`).

> **Nota obligatoria en Haiku OS (Draco):** la librería de compresión Draco no existe en Haiku. Para que el exportador glTF (`io_scene_gltf2`) se registre correctamente, **es obligatorio definir** antes de lanzar Blender:
> ```sh
> export BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent
> ```
> **Compatibilidad de archivos `.blend`:** los archivos `.blend` guardados en Blender 5.x **NO abren en Blender 3.3** (Blender solo garantiza compatibilidad hacia adelante). Crea y guarda tus `.blend` directamente en Blender 3.3 en Haiku.

---

## Instalación en 3 pasos (sin programar)

1. **Copia la carpeta del add-on** `oxt_blender_exporter` en la carpeta de add-ons de Blender en Haiku OS:
   ```text
   /boot/home/config/settings/blender/3.3/scripts/addons/oxt_blender_exporter
   ```
2. **Arranca Blender con la variable Draco y activa el add-on:**
   ```sh
   export BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent
   /boot/system/apps/Blender3/Blender
   ```
   Luego ve a `Edit > Preferences > Add-ons` → busca **`OpenXTalk-Beyond Scene Exporter`** y marca la casilla.
3. **Exporta tu escena:**
   - Pulsa la tecla **`N`** en el visor 3D → pestaña **`OpenXTalk`** para aplicar presets (*Cuerpo*, *Hot Spot*, *Waypoint*), pulsar **Validar escena** y **Exportar a .oxp**; o usa **`File > Export > OpenXTalk Scene (.oxp)`**.

---

## Uso por línea de comandos en Haiku OS (modo headless)

Con el lanzador incluido (ya exporta `BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent`):

```sh
sh run_haiku_export.sh sample.blend /boot/home/sample.oxp
```

O manualmente paso a paso:

```sh
export BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent
/boot/system/apps/Blender3/Blender -b --factory-startup --python make_sample.py
/boot/system/apps/Blender3/Blender -b sample.blend --python export.py -- --out /boot/home/sample.oxp
```

Salida esperada: `VALIDATION_ERRORS=0`, `EXPORT_OXP_DIR=...` y código de salida `EXIT=0`.

---

## Prueba unitaria de conversión de ejes (sin abrir Blender)

Verifica la transformación `(x, y, z)_blender → (x, z, -y)_oxp` (Z-up a Y-up, Python 3.10+):

```sh
python3 test_axes.py
```
