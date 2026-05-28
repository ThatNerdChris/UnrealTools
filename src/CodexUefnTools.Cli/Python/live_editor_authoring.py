import json
import hashlib
import os
import traceback

import unreal

REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__


def write_report(report):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def fail(report, code, message, operation=None):
    report["status"] = "failed"
    report.setdefault("issues", []).append({
        "severity": "error",
        "code": code,
        "message": message,
        "operation": operation,
    })
    write_report(report)
    raise SystemExit(1)


def asset_folder_and_name(asset_path):
    if not isinstance(asset_path, str) or not asset_path.startswith("/Game/") or asset_path.endswith("/"):
        raise RuntimeError("asset_path must be a /Game/... asset path")
    folder, name = asset_path.rsplit("/", 1)
    if not folder or not name:
        raise RuntimeError("asset_path must include a folder and asset name")
    return folder, name


def set_editor_property_any(obj, names, value):
    errors = []
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return name
        except Exception as exc:
            errors.append(f"{name}: {exc}")
    raise RuntimeError("; ".join(errors))


def material_property(enum_name):
    candidates = [enum_name]
    if not enum_name.startswith("MP_"):
        candidates.append("MP_" + enum_name)
    for candidate in candidates:
        if hasattr(unreal.MaterialProperty, candidate):
            return getattr(unreal.MaterialProperty, candidate)
    raise RuntimeError(f"MaterialProperty enum not found: {enum_name}")


def save_asset(asset_path, asset):
    saved = False
    try:
        saved = bool(unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False))
    except TypeError:
        saved = bool(unreal.EditorAssetLibrary.save_loaded_asset(asset))
    except Exception:
        saved = False
    if not saved:
        saved = bool(unreal.EditorAssetLibrary.save_asset(asset_path, only_if_is_dirty=False))
    if not saved:
        raise RuntimeError(f"failed to save {asset_path}")


def create_material(op):
    if op.get("base_color_texture") or op.get("normal_texture") or op.get("orm_texture") or op.get("emissive_color") or op.get("opacity") is not None or op.get("opacity_mask") is not None or op.get("blend_mode") or op.get("world_position_offset"):
        raise RuntimeError("advanced material authoring requires the CodexAssetAutomation live editor C++ bridge")
    asset_path = op["asset_path"]
    folder, name = asset_folder_and_name(asset_path)
    replace_existing = bool(op.get("replace_existing", False))
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        if not replace_existing:
            raise RuntimeError(f"asset already exists: {asset_path}")
        if not unreal.EditorAssetLibrary.delete_asset(asset_path):
            raise RuntimeError(f"failed to delete existing asset: {asset_path}")

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError(f"failed to create material: {asset_path}")
    skeletal_usage_set = False
    if op.get("used_with_skeletal_mesh"):
        try:
            set_editor_property_any(material, ["used_with_skeletal_mesh", "b_used_with_skeletal_mesh"], True)
            skeletal_usage_set = True
        except Exception:
            skeletal_usage_set = False

    base_color = op.get("base_color", [0.8, 0.8, 0.8, 1.0])
    while len(base_color) < 4:
        base_color.append(1.0)
    roughness = float(op.get("roughness", 0.5))
    metallic = float(op.get("metallic", 0.0))

    base_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionVectorParameter, -420, -120)
    set_editor_property_any(base_expr, ["parameter_name"], "BaseColor")
    set_editor_property_any(base_expr, ["default_value"], unreal.LinearColor(
        float(base_color[0]), float(base_color[1]), float(base_color[2]), float(base_color[3])))
    unreal.MaterialEditingLibrary.connect_material_property(
        base_expr, "", material_property("MP_BASE_COLOR"))

    roughness_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionScalarParameter, -420, 40)
    set_editor_property_any(roughness_expr, ["parameter_name"], "Roughness")
    set_editor_property_any(roughness_expr, ["default_value"], roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        roughness_expr, "", material_property("MP_ROUGHNESS"))

    metallic_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionScalarParameter, -420, 200)
    set_editor_property_any(metallic_expr, ["parameter_name"], "Metallic")
    set_editor_property_any(metallic_expr, ["default_value"], metallic)
    unreal.MaterialEditingLibrary.connect_material_property(
        metallic_expr, "", material_property("MP_METALLIC"))

    try:
        unreal.MaterialEditingLibrary.layout_material_expressions(material)
    except Exception:
        pass
    try:
        unreal.MaterialEditingLibrary.recompile_material(material)
    except Exception:
        pass
    try:
        material.post_edit_change()
    except Exception:
        pass
    save_asset(asset_path, material)
    return {
        "operation": "create_material",
        "asset_path": asset_path,
        "class": material.get_class().get_name(),
        "expression_count": 3,
        "used_with_skeletal_mesh_requested": bool(op.get("used_with_skeletal_mesh")),
        "used_with_skeletal_mesh_set": skeletal_usage_set,
        "runtime": "live_unreal_editor_python",
    }


def create_material_instance(op):
    if op.get("texture_parameters"):
        raise RuntimeError("material instance texture overrides require the CodexAssetAutomation live editor C++ bridge")
    if op.get("world_position_offset"):
        raise RuntimeError("WorldPositionOffset material instance overrides require the CodexAssetAutomation live editor C++ bridge")
    asset_path = op["asset_path"]
    parent_path = op["parent"]
    folder, name = asset_folder_and_name(asset_path)
    replace_existing = bool(op.get("replace_existing", False))
    parent = unreal.load_asset(parent_path)
    if parent is None:
        raise RuntimeError(f"parent material could not be loaded: {parent_path}")
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        if not replace_existing:
            raise RuntimeError(f"asset already exists: {asset_path}")
        if not unreal.EditorAssetLibrary.delete_asset(asset_path):
            raise RuntimeError(f"failed to delete existing asset: {asset_path}")

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.MaterialInstanceConstantFactoryNew()
    instance = tools.create_asset(name, folder, unreal.MaterialInstanceConstant, factory)
    if instance is None:
        raise RuntimeError(f"failed to create material instance: {asset_path}")

    try:
        unreal.MaterialEditingLibrary.set_material_instance_parent(instance, parent)
    except Exception:
        set_editor_property_any(instance, ["parent"], parent)

    scalar_parameters = op.get("scalar_parameters") or {}
    for key, value in scalar_parameters.items():
        unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(
            instance, key, float(value))

    vector_parameters = op.get("vector_parameters") or {}
    for key, value in vector_parameters.items():
        values = list(value)
        while len(values) < 4:
            values.append(1.0)
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
            instance, key, unreal.LinearColor(float(values[0]), float(values[1]), float(values[2]), float(values[3])))

    try:
        instance.post_edit_change()
    except Exception:
        pass
    save_asset(asset_path, instance)
    return {
        "operation": "create_material_instance",
        "asset_path": asset_path,
        "parent": parent_path,
        "class": instance.get_class().get_name(),
        "scalar_parameter_count": len(scalar_parameters),
        "vector_parameter_count": len(vector_parameters),
        "runtime": "live_unreal_editor_python",
    }


def main():
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is not None and hasattr(bridge, "run_live_editor_authoring_request"):
        ok = bool(bridge.run_live_editor_authoring_request(REQUEST_PATH, REPORT_PATH))
        if not ok:
            raise SystemExit(1)
        return

    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "live_unreal_editor_python",
        "request_path": REQUEST_PATH,
        "status": "completed",
        "operations": [],
        "issues": [],
    }
    try:
        for op in request.get("operations", []):
            operation = op.get("operation")
            if operation == "create_material":
                report["operations"].append(create_material(op))
            elif operation == "create_material_instance":
                report["operations"].append(create_material_instance(op))
            else:
                fail(report, "authoring.unsupported_operation", f"unsupported live editor operation: {operation}", operation)
        write_report(report)
    except SystemExit:
        raise
    except Exception as exc:
        report["status"] = "failed"
        report.setdefault("issues", []).append({
            "severity": "error",
            "code": "authoring.exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        })
        write_report(report)
        raise


main()