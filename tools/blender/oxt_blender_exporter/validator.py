# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Scene validator for Blender 3.3 (Haiku OS) -> OpenXTalk-Beyond (.oxp v1)."""

import os
from dataclasses import dataclass, field
from typing import Dict, List

from .coords import sanitize_id

VALID_KINDS = {"objeto", "cuerpo", "hotspot", "waypoint"}
VALID_SHAPES = {"esfera", "caja", "capsula", "malla_estatica"}
UNSUPPORTED_SHADER_NODES = {
    "ShaderNodeTexNoise",
    "ShaderNodeTexVoronoi",
    "ShaderNodeTexWave",
    "ShaderNodeTexMusgrave",
    "ShaderNodeBsdfGlass",
    "ShaderNodeBsdfRefraction",
    "ShaderNodeSubsurfaceScattering",
    "ShaderNodeVolumePrincipled",
}


@dataclass
class ValidationIssue:
    severity: str  # "ERROR" | "WARNING"
    object_name: str
    code: str
    message: str
    action: str

    def format_line(self) -> str:
        return f"[{self.severity}] ({self.code}) {self.object_name}: {self.message} -> Accion: {self.action}"


@dataclass
class ValidationReport:
    errors: List[ValidationIssue] = field(default_factory=list)
    warnings: List[ValidationIssue] = field(default_factory=list)

    def add_error(self, obj_name: str, code: str, message: str, action: str) -> None:
        self.errors.append(ValidationIssue("ERROR", obj_name, code, message, action))

    def add_warning(self, obj_name: str, code: str, message: str, action: str) -> None:
        self.warnings.append(ValidationIssue("WARNING", obj_name, code, message, action))

    @property
    def ok(self) -> bool:
        return len(self.errors) == 0


def _is_unit_scale(scale, tol: float = 1e-4) -> bool:
    return all(abs(float(s) - 1.0) <= tol for s in scale)


def validate_scene(scene, blend_dir: str = "") -> ValidationReport:
    """Validate a Blender scene before exporting to .oxp v1 + .glb."""
    report = ValidationReport()

    # 1. Scene units (SI meters)
    us = scene.unit_settings
    if us.system not in ("METRIC", "NONE") or abs(float(us.scale_length) - 1.0) > 1e-4:
        report.add_error(
            scene.name,
            "OXP_ERR_UNIT",
            f"Unidades de escena no estan en metros SI (system={us.system}, scale_length={us.scale_length}).",
            "En Scene Properties > Units, selecciona Metric con Unit Scale = 1.0.",
        )

    # 2. Fixed physics step
    fixed_step = scene.get("oxt_fixed_step", 0.005)
    try:
        if float(fixed_step) <= 0.0:
            raise ValueError()
    except (TypeError, ValueError):
        report.add_error(
            scene.name,
            "OXP_ERR_RANGE",
            f"oxt_fixed_step invalido ({fixed_step}).",
            "Define oxt_fixed_step > 0 (ej. 0.005 o 0.001).",
        )

    # 3. Active camera check
    cameras = [o for o in scene.objects if o.type == "CAMERA"]
    if scene.camera is None and not cameras:
        report.add_error(
            scene.name,
            "OXP_ERR_MISSING_FIELD",
            "La escena no tiene ninguna camara.",
            "Anade una Camera y marcala como camara activa de la escena.",
        )

    seen_ids: Dict[str, str] = {}

    for obj in scene.objects:
        # 4. Duplicate sanitized IDs
        oid = sanitize_id(obj.name)
        if oid in seen_ids:
            report.add_error(
                obj.name,
                "OXP_ERR_DUP_ID",
                f"ID duplicado '{oid}' (colisiona con '{seen_ids[oid]}').",
                "Renombra uno de los objetos para que su ID sanitizado sea unico.",
            )
        else:
            seen_ids[oid] = obj.name

        # 5. Armature / skinning check
        if obj.type == "ARMATURE" or any(m.type == "ARMATURE" for m in getattr(obj, "modifiers", [])):
            report.add_warning(
                obj.name,
                "OXP_WARN_ARMATURE",
                "Se detecto Armature / skinning por huesos (no soportado en v1).",
                "Usa animacion por objeto (TRS) o exporta en pose estatica.",
            )

        # 6. oxt_kind check when oxt_* properties are present
        raw_kind = obj.get("oxt_kind", None)
        has_phys_props = any(k in obj.keys() for k in ("oxt_mass", "oxt_shape", "oxt_friction", "oxt_restitution"))
        has_hs_props = any(k in obj.keys() for k in ("oxt_hotspot_label", "oxt_hotspot_text", "oxt_hotspot_audio"))
        has_wp_props = any(k in obj.keys() for k in ("oxt_waypoint_order", "oxt_waypoint_duration", "oxt_waypoint_target"))

        if raw_kind is None and (has_phys_props or has_hs_props or has_wp_props):
            report.add_error(
                obj.name,
                "OXP_ERR_MISSING_KIND",
                "Tiene propiedades oxt_* pero le falta 'oxt_kind'.",
                "Anade la Custom Property oxt_kind con valor 'cuerpo', 'hotspot' o 'waypoint'.",
            )
            continue

        kind = str(raw_kind).strip().lower() if raw_kind is not None else "objeto"
        if kind not in VALID_KINDS:
            report.add_error(
                obj.name,
                "OXP_ERR_RANGE",
                f"Valor de oxt_kind no reconocido: '{kind}'.",
                f"Usa uno de: {', '.join(sorted(VALID_KINDS))}.",
            )

        # 7. Unapplied scale check
        if obj.type == "MESH" and not _is_unit_scale(obj.scale):
            if kind == "cuerpo":
                report.add_error(
                    obj.name,
                    "OXP_ERR_UNAPPLIED_SCALE",
                    f"Cuerpo fisico con escala sin aplicar ({tuple(round(s, 3) for s in obj.scale)}).",
                    "Selecciona el objeto en Blender y pulsa Ctrl+A -> Scale antes de exportar.",
                )
            else:
                report.add_warning(
                    obj.name,
                    "OXP_WARN_UNAPPLIED_SCALE",
                    f"Objeto visual con escala sin aplicar ({tuple(round(s, 3) for s in obj.scale)}).",
                    "Recomendado pulsar Ctrl+A -> Scale para evitar sorpresas en el visor 3D.",
                )

        # 8. Physics value ranges
        if kind == "cuerpo":
            mass = float(obj.get("oxt_mass", 0.0))
            if mass < 0.0:
                report.add_error(
                    obj.name,
                    "OXP_ERR_RANGE",
                    f"oxt_mass negativo ({mass}).",
                    "Usa 0.0 para cuerpo estatico o un valor > 0 en kg.",
                )
            shape = str(obj.get("oxt_shape", "caja")).strip().lower()
            if shape not in VALID_SHAPES:
                report.add_error(
                    obj.name,
                    "OXP_ERR_RANGE",
                    f"oxt_shape invalido ('{shape}').",
                    f"Usa uno de: {', '.join(sorted(VALID_SHAPES))}.",
                )
            rest = float(obj.get("oxt_restitution", 0.5))
            if not (0.0 <= rest <= 1.0):
                report.add_error(
                    obj.name,
                    "OXP_ERR_RANGE",
                    f"oxt_restitution fuera de rango [0, 1] ({rest}).",
                    "Ajusta oxt_restitution entre 0.0 y 1.0.",
                )

        # 9. Hotspot audio existence
        if kind == "hotspot":
            audio = obj.get("oxt_hotspot_audio", "")
            if audio and blend_dir:
                abs_audio = audio if os.path.isabs(audio) else os.path.join(blend_dir, audio)
                if not os.path.exists(abs_audio):
                    report.add_error(
                        obj.name,
                        "OXP_ERR_BROKEN_REF",
                        f"Audio referenciado no encontrado: '{audio}'.",
                        "Corrige la ruta de oxt_hotspot_audio o coloca el archivo junto al .blend.",
                    )

        # 10. Material check (Principled BSDF compatibility)
        if obj.type == "MESH" and obj.data and hasattr(obj.data, "materials"):
            for mat in obj.data.materials:
                if mat is None:
                    continue
                if not mat.use_nodes or mat.node_tree is None:
                    report.add_warning(
                        obj.name,
                        "OXP_WARN_MATERIAL",
                        f"Material '{mat.name}' no usa nodos Principled BSDF.",
                        "Activa Use Nodes con Principled BSDF para compatibilidad glTF 2.0.",
                    )
                    continue
                node_types = {n.bl_idname for n in mat.node_tree.nodes}
                if "ShaderNodeBsdfPrincipled" not in node_types:
                    report.add_warning(
                        obj.name,
                        "OXP_WARN_MATERIAL",
                        f"Material '{mat.name}' no contiene Principled BSDF.",
                        "Reemplaza el shader por Principled BSDF para exportar a glTF 2.0.",
                    )
                bad = node_types.intersection(UNSUPPORTED_SHADER_NODES)
                if bad:
                    report.add_warning(
                        obj.name,
                        "OXP_WARN_SHADER_NODES",
                        f"Material '{mat.name}' usa nodos procedurales/avanzados ({', '.join(sorted(bad))}).",
                        "Hornea (bake) el material a textura PNG antes de exportar para fidelidad visual.",
                    )

    return report
