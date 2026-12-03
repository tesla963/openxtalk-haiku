# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Exporter from Blender 3.3 (Haiku OS) scene to OpenXTalk-Beyond .oxp v1 + glTF 2.0 (.glb)."""

import json
import math
import os
import shutil
from typing import Any, Dict, List, Tuple

from .coords import (
    blender_to_oxp_euler_deg,
    blender_to_oxp_size3,
    blender_to_oxp_vec3,
    parse_vec3_prop,
    sanitize_id,
)
from .validator import ValidationReport, validate_scene


def build_oxp_documents(scene, glb_rel_path: str, blend_dir: str = "", media_out_dir: str = "") -> Tuple[Dict[str, Any], Dict[str, Any]]:
    """Build project.oxp.json and scenes/<scene_id>.json dictionaries from a Blender scene."""
    scene_id = sanitize_id(scene.name)
    project_type = str(scene.get("oxt_project_type", "mixto"))
    gravity_y = float(scene.get("oxt_gravity_y", -9.81))
    fixed_step = float(scene.get("oxt_fixed_step", 0.005))
    ref_ep_y = float(scene.get("oxt_ref_ep_y", 0.0))
    telemetry_csv = str(scene.get("oxt_telemetry_csv", "experimento.csv"))

    camaras: List[Dict[str, Any]] = []
    luces: List[Dict[str, Any]] = []
    cuerpos: List[Dict[str, Any]] = []
    restricciones: List[Dict[str, Any]] = []
    objetos: List[Dict[str, Any]] = []
    hotspots: List[Dict[str, Any]] = []
    waypoints: List[Dict[str, Any]] = []
    reglas: List[Dict[str, Any]] = []

    obj_by_name = {o.name: o for o in scene.objects}

    for obj in scene.objects:
        oid = sanitize_id(obj.name)
        pos_oxp = blender_to_oxp_vec3(obj.matrix_world.translation)
        rot_oxp = blender_to_oxp_euler_deg(obj.matrix_world.to_euler("XYZ"))
        scale_oxp = blender_to_oxp_size3(obj.matrix_world.to_scale())
        kind = str(obj.get("oxt_kind", "objeto")).strip().lower()

        if obj.type == "CAMERA" and kind != "waypoint":
            cam_data = obj.data
            fov_deg = round(math.degrees(cam_data.angle), 2) if hasattr(cam_data, "angle") else 60.0
            # Forward direction of Blender camera is local -Z
            fwd_b = obj.matrix_world.to_3x3() @ (obj.matrix_world.translation * 0.0 + type(obj.matrix_world.translation)((0.0, 0.0, -1.0)))
            mira_b = obj.matrix_world.translation + fwd_b
            camaras.append({
                "id": oid,
                "proyeccion": "ortografica" if getattr(cam_data, "type", "PERSP") == "ORTHO" else "perspectiva",
                "pos": pos_oxp,
                "mira": blender_to_oxp_vec3(mira_b),
                "fov": fov_deg,
                "near": round(float(getattr(cam_data, "clip_start", 0.1)), 4),
                "far": round(float(getattr(cam_data, "clip_end", 1000.0)), 4),
            })

        elif obj.type == "LIGHT":
            ld = obj.data
            ltype = "sol" if ld.type == "SUN" else ("puntual" if ld.type == "POINT" else "foco")
            col = getattr(ld, "color", (1.0, 1.0, 1.0))
            luces.append({
                "id": oid,
                "tipo": ltype,
                "pos": pos_oxp,
                "color": [int(round(col[0] * 255)), int(round(col[1] * 255)), int(round(col[2] * 255)), 255],
                "intensidad": round(float(getattr(ld, "energy", 1.0)), 3),
            })

        if kind == "hotspot":
            audio_rel = ""
            raw_audio = str(obj.get("oxt_hotspot_audio", "")).strip()
            if raw_audio:
                abs_audio = raw_audio if os.path.isabs(raw_audio) else os.path.join(blend_dir, raw_audio)
                fname = os.path.basename(abs_audio)
                audio_rel = f"media/{fname}"
                if media_out_dir and os.path.exists(abs_audio):
                    os.makedirs(media_out_dir, exist_ok=True)
                    shutil.copy2(abs_audio, os.path.join(media_out_dir, fname))
            hotspots.append({
                "id": oid,
                "pos": pos_oxp,
                "etiqueta": str(obj.get("oxt_hotspot_label", obj.name)),
                "accion": str(obj.get("oxt_rule_action", "mostrarFicha")),
                "datos": {
                    "texto": str(obj.get("oxt_hotspot_text", "")),
                    "audio": audio_rel,
                },
            })

        elif kind == "waypoint":
            target_name = str(obj.get("oxt_waypoint_target", "")).strip()
            if target_name and target_name in obj_by_name:
                mira_oxp = blender_to_oxp_vec3(obj_by_name[target_name].matrix_world.translation)
            else:
                mira_oxp = [0.0, 0.0, 0.0]
            waypoints.append({
                "id": oid,
                "orden": int(obj.get("oxt_waypoint_order", len(waypoints) + 1)),
                "pos": pos_oxp,
                "mira": mira_oxp,
                "fov": float(obj.get("oxt_waypoint_fov", 60.0)),
                "duracion_s": float(obj.get("oxt_waypoint_duration", 2.0)),
                "easing": str(obj.get("oxt_waypoint_easing", "suave")),
            })

        elif obj.type == "MESH":
            fisica_ref = None
            if kind == "cuerpo":
                shape = str(obj.get("oxt_shape", "caja")).strip().lower()
                dims_oxp = blender_to_oxp_size3(obj.dimensions)
                cuerpo: Dict[str, Any] = {
                    "id": oid,
                    "forma": shape,
                    "pos": pos_oxp,
                    "masa": float(obj.get("oxt_mass", 0.0)),
                    "fric": float(obj.get("oxt_friction", 0.4)),
                    "rest": float(obj.get("oxt_restitution", 0.5)),
                    "damping": float(obj.get("oxt_damping", 0.0)),
                }
                if shape == "esfera":
                    cuerpo["radio"] = round(max(dims_oxp) * 0.5, 6)
                else:
                    cuerpo["tam"] = dims_oxp
                cuerpos.append(cuerpo)
                fisica_ref = oid

                if "oxt_constraint_type" in obj.keys():
                    eje_b = parse_vec3_prop(obj.get("oxt_constraint_axis"), (0.0, 0.0, 1.0))
                    restricciones.append({
                        "id": f"restr_{oid}",
                        "tipo": str(obj.get("oxt_constraint_type")),
                        "a": oid,
                        "b": sanitize_id(str(obj.get("oxt_constraint_target", ""))),
                        "pivote": pos_oxp,
                        "eje": blender_to_oxp_vec3(eje_b),
                    })

            objetos.append({
                "id": f"obj_{oid}" if fisica_ref else oid,
                "nodoGltf": obj.name,
                "malla": glb_rel_path,
                "pos": pos_oxp,
                "rot": rot_oxp,
                "escala": scale_oxp,
                "fisicaDe": fisica_ref,
                "visible": not obj.hide_viewport,
            })

        if "oxt_rule_event" in obj.keys() and "oxt_rule_action" in obj.keys():
            reglas.append({
                "id": f"regla_{oid}",
                "cuando": {"evento": str(obj.get("oxt_rule_event")), "objeto": oid},
                "si": None,
                "hacer": [{"accion": str(obj.get("oxt_rule_action"))}],
            })

    waypoints.sort(key=lambda w: w["orden"])

    cam_activa = sanitize_id(scene.camera.name) if scene.camera else (camaras[0]["id"] if camaras else "")
    scene_doc: Dict[str, Any] = {
        "schemaVersion": 1,
        "id": scene_id,
        "nombre": scene.name,
        "unidades": {"longitud": "m", "masa": "kg", "tiempo": "s", "angulo": "deg"},
        "fondo": [37, 37, 37, 255],
        "camaras": camaras,
        "camaraActiva": cam_activa,
        "waypoints": waypoints,
        "luces": luces,
        "fisica": {
            "habilitada": len(cuerpos) > 0,
            "gravedad": [0.0, gravity_y, 0.0],
            "pasoFijo": fixed_step,
            "referenciaEpY": ref_ep_y,
            "semilla": 42,
            "telemetria": {
                "archivo": telemetry_csv,
                "columnas": ["t", "id", "pos", "vel", "ec", "ep", "etotal"],
            },
            "cuerpos": cuerpos,
            "restricciones": restricciones,
            "softBodies": [],
        },
        "objetos": objetos,
        "hotspots": hotspots,
        "reglas": reglas,
        "keyframes": [],
        "video": {"resolucion": [1280, 720], "fps": 30, "pistas": {"video": [], "audio": [], "subtitulos": []}},
        "pruebas": [],
        "_ext": {"exporter": "oxt_blender_exporter", "exporterVersion": "0.1.0"},
    }

    project_doc: Dict[str, Any] = {
        "schemaVersion": 1,
        "nombre": scene.name,
        "tipo": project_type,
        "escenaInicial": f"scenes/{scene_id}.json",
        "escenas": [f"scenes/{scene_id}.json"],
        "resumen": {
            "objetos": len(objetos),
            "cuerpos": len(cuerpos),
            "hotspots": len(hotspots),
            "waypoints": len(waypoints),
        },
        "bfsAtributos": {
            "OXT:tipo": project_type,
            "OXT:schema_version": 1,
            "OXT:escenas": 1,
            "OXT:cuerpos": len(cuerpos),
        },
    }
    return project_doc, scene_doc


def export_oxp(context, out_dir: str) -> Tuple[ValidationReport, str]:
    """Validate and export the active Blender scene into an .oxp directory."""
    import bpy

    scene = context.scene
    blend_path = bpy.data.filepath
    blend_dir = os.path.dirname(blend_path) if blend_path else os.getcwd()

    report = validate_scene(scene, blend_dir=blend_dir)
    if not report.ok:
        return report, ""

    if not out_dir.endswith(".oxp"):
        out_dir = out_dir + ".oxp"

    scene_id = sanitize_id(scene.name)
    scenes_dir = os.path.join(out_dir, "scenes")
    mallas_dir = os.path.join(out_dir, "mallas")
    media_dir = os.path.join(out_dir, "media")
    os.makedirs(scenes_dir, exist_ok=True)
    os.makedirs(mallas_dir, exist_ok=True)
    os.makedirs(media_dir, exist_ok=True)

    glb_rel = f"mallas/{scene_id}.glb"
    glb_abs = os.path.join(out_dir, glb_rel)

    if hasattr(bpy.ops.export_scene, "gltf"):
        bpy.ops.export_scene.gltf(
            filepath=glb_abs,
            export_format="GLB",
            export_yup=True,
            export_apply=True,
            export_cameras=True,
            export_lights=True,
        )
    else:
        report.add_warning(
            scene.name,
            "OXP_WARN_NO_GLTF_OP",
            "bpy.ops.export_scene.gltf no disponible en esta compilacion de blender3.",
            "Activar add-on io_scene_gltf2 en Haiku o usar Plan B (escritor glTF 2.0 puro en Python / assimp en Haiku).",
        )

    project_doc, scene_doc = build_oxp_documents(scene, glb_rel, blend_dir=blend_dir, media_out_dir=media_dir)

    with open(os.path.join(out_dir, "project.oxp.json"), "w", encoding="utf-8") as f:
        json.dump(project_doc, f, indent=2, ensure_ascii=False)
        f.write("\n")

    with open(os.path.join(scenes_dir, f"{scene_id}.json"), "w", encoding="utf-8") as f:
        json.dump(scene_doc, f, indent=2, ensure_ascii=False)
        f.write("\n")

    return report, out_dir
