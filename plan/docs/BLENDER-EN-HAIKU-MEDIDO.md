# Blender 3.3.21 en Haiku — medido (no supuesto)

**Fecha:** 2026-12-03 · **Ejecutó:** agente Hermes dentro de la VM de Haiku · **Verificado por:** Lisa
**Objetivo:** saber si Blender de Haiku sirve para producir los `.glb` + `.oxp` del proyecto.

---

## 1 · Veredicto

> **SIRVE PARA EXPORTAR.** Modelado, escenas simples y exportación glTF funcionan sin interfaz.
> Con **una condición**: definir `BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent` en cada invocación.

## 2 · Lo que se probó y salió bien

| Prueba | Resultado literal |
|---|---|
| Instalación | `blender3` 3.3.21 desde HaikuPorts |
| Arranque sin interfaz | ✅ funciona (23 s la primera vez, 35–36 s después) |
| Python embebido | **3.10.22** |
| Exportación glTF | `INFO: Finished glTF 2.0 export in 0,0298 s` · `GLTF_OK {'FINISHED'}` |
| Archivo generado | `/boot/home/prueba.glb` — **1.936 bytes** |
| Validación byte a byte | magic `glTF`, versión 2, longitud declarada = real, generador *«Khronos glTF Blender I/O v3.3.36»*, 1 malla `Cube`, 1 primitiva |
| Ida y vuelta | reimportación del `.glb` → `IMPORT_OK` |

**Rendimiento real:** exportación **0,03–0,08 s**; importación **0,04 s**. Todo el tiempo se va en arrancar y cerrar el proceso, no en el trabajo.

## 3 · La condición obligatoria

El add-on glTF **no se registra** si no encuentra la biblioteca de compresión Draco, y en Haiku no está. La solución medida:

```
export BLENDER_EXTERN_DRACO_LIBRARY_PATH=/nonexistent
blender -b escena.blend --python export.py
```

Consecuencia: **no hay compresión Draco** (glTF sin comprimir, más pesado pero válido). Debe ir en el lanzador y en el README del exportador.

## 4 · Límites que hay que asumir

| Límite | Detalle |
|---|---|
| `.blend` de versiones nuevas **no se abren** | la compatibilidad de `.blend` va solo hacia adelante: un archivo guardado en 5.3 **no abre** en 3.3.21 |
| Add-ons de 5.x **no cargan** | el Python de Haiku es **3.10.22** y la API es `bpy` de 3.3 |
| Sin herramientas 4.x/5.x | nada de EEVEE Next ni operadores nuevos |
| Sí se puede | modelar, editar escenas simples y **exportar glTF** |

## 5 · Archivos que quedaron en la VM (nada borrado)

| Ruta | Qué es |
|---|---|
| `/boot/home/prueba.glb` · `prueba3.glb` | 1,9 KB cada uno, de prueba |
| `/boot/home/.config/blender/3.3/patch_haiku_workaround/io_scene_gltf2` | copia parcheada usada para diagnosticar; **no** está en `scripts/addons`, no interfiere |

`/boot/home/oxt-beyond` **intacto**.

## 6 · Qué significa para el proyecto

1. **El exportador se puede escribir y probar entero en Haiku.** No hace falta ninguna máquina externa. Jorge tenía razón.
2. El objetivo técnico es **`bpy` de Blender 3.3 con Python 3.10** — no 3.11 ni 5.3.
3. El `.glb` sale de Haiku **hoy**; el `.oxp` lo genera nuestro add-on.
4. El port de **Blender 4.2** sigue teniendo sentido (Python 3.11, soporte), pero **ya no es un requisito para arrancar**: con 3.3 se puede trabajar.
