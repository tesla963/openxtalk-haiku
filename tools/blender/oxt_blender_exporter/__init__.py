# Copyright (C) 2026 OpenXTalk-Beyond Haiku Contributors.
# Licensed under GNU GPL v3.
"""Blender 3.3 (Haiku OS) Add-on: Export scenes to OpenXTalk-Beyond (.oxp v1 + glTF 2.0 .glb)."""

bl_info = {
    "name": "OpenXTalk-Beyond Scene Exporter (.oxp)",
    "author": "OpenXTalk-Beyond Haiku Contributors",
    "version": (0, 1, 0),
    "blender": (3, 3, 0),
    "location": "File > Export > OpenXTalk Scene (.oxp) & 3D View > Sidebar > OpenXTalk",
    "description": "Exports Blender 3.3 (Haiku OS) scenes to glTF 2.0 (.glb, Y-up) + OpenXTalk-Beyond .oxp JSON v1 sidecar",
    "category": "Import-Export",
}

import os
import bpy
from bpy.props import StringProperty
from bpy_extras.io_utils import ExportHelper

from .oxp_writer import export_oxp
from .validator import validate_scene


class OXT_OT_export_scene(bpy.types.Operator, ExportHelper):
    """Export current Blender scene to OpenXTalk-Beyond (.oxp + .glb)"""
    bl_idname = "export_scene.oxt_oxp"
    bl_label = "Export OpenXTalk Scene (.oxp)"
    filename_ext = ".oxp"
    filter_glob: StringProperty(default="*.oxp", options={"HIDDEN"})

    def execute(self, context):
        report, out_dir = export_oxp(context, self.filepath)
        for w in report.warnings:
            self.report({"WARNING"}, w.format_line())
        if not report.ok:
            for e in report.errors:
                self.report({"ERROR"}, e.format_line())
            return {"CANCELLED"}
        self.report({"INFO"}, f"Exportado correctamente a: {out_dir}")
        return {"FINISHED"}


class OXT_OT_validate_scene(bpy.types.Operator):
    """Validate scene before exporting to OpenXTalk-Beyond"""
    bl_idname = "oxt.validate_scene"
    bl_label = "Validar escena (.oxp)"

    def execute(self, context):
        blend_dir = os.path.dirname(bpy.data.filepath) if bpy.data.filepath else ""
        report = validate_scene(context.scene, blend_dir=blend_dir)
        for w in report.warnings:
            self.report({"WARNING"}, w.format_line())
        if not report.ok:
            for e in report.errors:
                self.report({"ERROR"}, e.format_line())
            return {"CANCELLED"}
        self.report({"INFO"}, f"Validacion OK: 0 errores, {len(report.warnings)} avisos.")
        return {"FINISHED"}


class OXT_OT_apply_preset(bpy.types.Operator):
    """Apply oxt_* custom properties preset to the active object"""
    bl_idname = "oxt.apply_preset"
    bl_label = "Aplicar preset OXT"
    preset: StringProperty(default="cuerpo")

    def execute(self, context):
        obj = context.active_object
        if obj is None:
            self.report({"ERROR"}, "Selecciona un objeto primero.")
            return {"CANCELLED"}
        if self.preset == "cuerpo":
            obj["oxt_kind"] = "cuerpo"
            obj["oxt_mass"] = 1.0
            obj["oxt_shape"] = "caja"
            obj["oxt_friction"] = 0.4
            obj["oxt_restitution"] = 0.6
        elif self.preset == "hotspot":
            obj["oxt_kind"] = "hotspot"
            obj["oxt_hotspot_label"] = obj.name
            obj["oxt_hotspot_text"] = "Descripcion del punto de interes"
        elif self.preset == "waypoint":
            obj["oxt_kind"] = "waypoint"
            obj["oxt_waypoint_order"] = 1
            obj["oxt_waypoint_duration"] = 2.0
            obj["oxt_waypoint_target"] = ""
        self.report({"INFO"}, f"Preset '{self.preset}' aplicado a {obj.name}")
        return {"FINISHED"}


class OXT_PT_sidebar(bpy.types.Panel):
    """OpenXTalk-Beyond panel in 3D View Sidebar (N)"""
    bl_label = "OpenXTalk-Beyond"
    bl_idname = "OXT_PT_sidebar"
    bl_space_type = "VIEW_3D"
    bl_region_type = "UI"
    bl_category = "OpenXTalk"

    def draw(self, context):
        layout = self.layout
        layout.label(text="Presets para objeto activo:")
        row = layout.row(align=True)
        op = row.operator("oxt.apply_preset", text="Cuerpo")
        op.preset = "cuerpo"
        op = row.operator("oxt.apply_preset", text="Hot Spot")
        op.preset = "hotspot"
        op = row.operator("oxt.apply_preset", text="Waypoint")
        op.preset = "waypoint"

        layout.separator()
        layout.operator("oxt.validate_scene", icon="CHECKMARK")
        layout.operator("export_scene.oxt_oxp", text="Exportar a .oxp", icon="EXPORT")


def menu_func_export(self, context):
    self.layout.operator(OXT_OT_export_scene.bl_idname, text="OpenXTalk Scene (.oxp)")


CLASSES = (
    OXT_OT_export_scene,
    OXT_OT_validate_scene,
    OXT_OT_apply_preset,
    OXT_PT_sidebar,
)


def register():
    for cls in CLASSES:
        bpy.utils.register_class(cls)
    bpy.types.TOPBAR_MT_file_export.append(menu_func_export)


def unregister():
    bpy.types.TOPBAR_MT_file_export.remove(menu_func_export)
    for cls in reversed(CLASSES):
        bpy.utils.unregister_class(cls)
