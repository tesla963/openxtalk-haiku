# OpenXTalk-Beyond Scene Exporter para Blender 5.3 (`.oxp` + `.glb`)

Add-on oficial (GPLv3) que exporta escenas de **Blender 5.3** a **OpenXTalk-Beyond en Haiku OS**:
- Geometría, materiales PBR, cámaras y luces en **glTF 2.0 binario (`.glb`, Y-up)**.
- Física Bullet, *hot spots*, *waypoints* de cámara, reglas y telemetría en **`.oxp` JSON v1**.

---

## Instalación en 3 pasos (sin programar)

1. **Copia la carpeta del add-on** `oxt_blender_exporter` dentro de la carpeta de add-ons de Blender 5.3:
   - En macOS: `~/Library/Application Support/Blender/5.3/scripts/addons/oxt_blender_exporter`
2. **Actívalo en Blender:** abre Blender 5.3 → `Edit > Preferences > Add-ons` → busca **`OpenXTalk-Beyond Scene Exporter`** y marca la casilla.
3. **Exporta tu escena:**
   - Pulsa la tecla **`N`** en el visor 3D → pestaña **`OpenXTalk`** para añadir presets (*Cuerpo*, *Hot Spot*, *Waypoint*), pulsar **Validar escena** y **Exportar a .oxp**; o usa el menú **`File > Export > OpenXTalk Scene (.oxp)`**.

---

## Uso por línea de comandos (modo headless, sin abrir ventana)

```bash
/Volumes/1TB_HD/Lisa/apps/Blender.app/Contents/MacOS/Blender \
  -b sample.blend \
  --python export.py \
  -- --out /tmp/sample.oxp
```

Salida esperada: `VALIDATION_ERRORS=0` y código de salida `EXIT=0`.

---

## Prueba unitaria de conversión de ejes (sin abrir Blender)

Verifica la transformación `(x, y, z)_blender → (x, z, -y)_oxp` (Z-up a Y-up):

```bash
python3 test_axes.py
```
