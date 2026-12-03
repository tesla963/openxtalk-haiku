# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Generate sample.blend for acceptance testing (3 objects + 1 hot spot + 1 camera + 2 waypoints).

Usage:
  blender -b --factory-startup --python make_sample.py
"""

import math
import os
import bpy

OUT_BLEND = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sample.blend")

# Clean scene
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.name = "escena_muestra"
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 1.0

# Scene custom properties
scene["oxt_project_type"] = "mixto"
scene["oxt_gravity_y"] = -9.81
scene["oxt_fixed_step"] = 0.005
scene["oxt_ref_ep_y"] = 0.0
scene["oxt_telemetry_csv"] = "experimento.csv"


def make_pbr_material(name, rgba):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Roughness"].default_value = 0.5
    return mat


# Object 1: suelo (static physics body at Z = -0.05 -> OXT Y = -0.05, top surface at Y = 0)
bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, -0.05))
suelo = bpy.context.active_object
suelo.name = "suelo"
suelo.scale = (10.0, 10.0, 0.1)
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
suelo.data.materials.append(make_pbr_material("MatSuelo", (0.25, 0.28, 0.30, 1.0)))
suelo["oxt_kind"] = "cuerpo"
suelo["oxt_mass"] = 0.0
suelo["oxt_shape"] = "caja"
suelo["oxt_friction"] = 0.5
suelo["oxt_restitution"] = 0.3

# Object 2: mesa (visual object at Z = 0.4 -> OXT Y = 0.4)
bpy.ops.mesh.primitive_cube_add(size=1.0, location=(2.0, 0.0, 0.4))
mesa = bpy.context.active_object
mesa.name = "mesa"
mesa.scale = (1.2, 0.8, 0.8)
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
mesa.data.materials.append(make_pbr_material("MatMesa", (0.55, 0.35, 0.20, 1.0)))
mesa["oxt_kind"] = "objeto"

# Object 3: bola (dynamic 1 kg sphere at Z = 5.0 -> OXT Y = 5.0, Ep = 0 at ground Y = 0)
bpy.ops.mesh.primitive_uv_sphere_add(radius=0.25, location=(0.0, 0.0, 5.0))
bola = bpy.context.active_object
bola.name = "bola"
bola.data.materials.append(make_pbr_material("MatBola", (0.85, 0.20, 0.15, 1.0)))
bola["oxt_kind"] = "cuerpo"
bola["oxt_mass"] = 1.0
bola["oxt_shape"] = "esfera"
bola["oxt_friction"] = 0.4
bola["oxt_restitution"] = 0.8
bola["oxt_damping"] = 0.0
bola["oxt_rule_event"] = "choque"
bola["oxt_rule_action"] = "anotarTelemetria"

# Hot spot: hs_bola (Empty at Blender (-1.5, 0.0, 1.2) -> OXT (-1.5, 1.2, 0.0))
bpy.ops.object.empty_add(type="PLAIN_AXES", location=(-1.5, 0.0, 1.2))
hs = bpy.context.active_object
hs.name = "hs_bola"
hs["oxt_kind"] = "hotspot"
hs["oxt_hotspot_label"] = "Esfera 1 kg"
hs["oxt_hotspot_text"] = "Caida libre desde y = 5.0 m con Ep = 0 en el suelo (y = 0)."
hs["oxt_rule_event"] = "clic"
hs["oxt_rule_action"] = "mostrarFicha"

# Main Camera
bpy.ops.object.camera_add(location=(0.0, -8.0, 3.0), rotation=(math.radians(75.0), 0.0, 0.0))
cam = bpy.context.active_object
cam.name = "cam_principal"
scene.camera = cam

# Waypoint 1
bpy.ops.object.empty_add(type="ARROWS", location=(0.0, -8.0, 3.0))
wp1 = bpy.context.active_object
wp1.name = "wp_inicio"
wp1["oxt_kind"] = "waypoint"
wp1["oxt_waypoint_order"] = 1
wp1["oxt_waypoint_duration"] = 2.0
wp1["oxt_waypoint_target"] = "bola"

# Waypoint 2
bpy.ops.object.empty_add(type="ARROWS", location=(4.0, -5.0, 2.5))
wp2 = bpy.context.active_object
wp2.name = "wp_detalle"
wp2["oxt_kind"] = "waypoint"
wp2["oxt_waypoint_order"] = 2
wp2["oxt_waypoint_duration"] = 2.5
wp2["oxt_waypoint_target"] = "mesa"

# Light
bpy.ops.object.light_add(type="SUN", location=(3.0, -3.0, 8.0))
sol = bpy.context.active_object
sol.name = "sol"
sol.data.energy = 2.0

bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
print(f"SAMPLE_BLEND_SAVED={OUT_BLEND}")
