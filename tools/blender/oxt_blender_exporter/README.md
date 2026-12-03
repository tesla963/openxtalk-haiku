# OpenXTalk-Beyond Scene Exporter para Blender 3.3.x en Haiku OS (`.oxp` + `.glb`)

Add-on oficial (**GPLv3**) diseñado exclusivamente para **Blender 3.3.x en Haiku OS** (paquete HaikuPorts: **`blender3`**). Exporta escenas a **OpenXTalk-Beyond en Haiku OS**:
- Geometría, materiales PBR, cámaras y luces en **glTF 2.0 binario (`.glb`, Y-up)**.
- Física Bullet, *hot spots*, *waypoints* de cámara, reglas y telemetría en **`.oxp` JSON v1**.

**Requisito único:** `Blender 3.3.x` en Haiku OS (`pkgman install -y blender3`). Todo corre dentro de Haiku.

---

## Instalación en 3 pasos (sin programar)

1. **Copia la carpeta del add-on** `oxt_blender_exporter` en la carpeta de add-ons de Blender en Haiku OS:
   ```text
   /boot/home/config/settings/blender/3.3/scripts/addons/oxt_blender_exporter
   ```
2. **Actívalo en Blender:** abre Blender (`blender3`) → `Edit > Preferences > Add-ons` → busca **`OpenXTalk-Beyond Scene Exporter`** y marca la casilla.
3. **Exporta tu escena:**
   - Pulsa la tecla **`N`** en el visor 3D → pestaña **`OpenXTalk`** para aplicar presets (*Cuerpo*, *Hot Spot*, *Waypoint*), pulsar **Validar escena** y **Exportar a .oxp**; o usa **`File > Export > OpenXTalk Scene (.oxp)`**.

---

## Uso por línea de comandos en Haiku OS (modo headless)

Generar `sample.blend` y exportarlo dentro de la VM de Haiku:

```bash
blender -b --factory-startup --python make_sample.py
blender -b sample.blend --python export.py -- --out /boot/home/sample.oxp
```

Salida esperada: `VALIDATION_ERRORS=0` y código de salida `EXIT=0`.

---

## Prueba unitaria de conversión de ejes (sin abrir Blender)

Verifica la transformación `(x, y, z)_blender → (x, z, -y)_oxp` (Z-up a Y-up):

```bash
python3 test_axes.py
```
