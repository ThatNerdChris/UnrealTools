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
    aliases = {
        "basecolor": "MP_BASE_COLOR",
        "base_color": "MP_BASE_COLOR",
        "base color": "MP_BASE_COLOR",
        "roughness": "MP_ROUGHNESS",
        "metallic": "MP_METALLIC",
        "normal": "MP_NORMAL",
        "emissivecolor": "MP_EMISSIVE_COLOR",
        "emissive_color": "MP_EMISSIVE_COLOR",
        "emissive color": "MP_EMISSIVE_COLOR",
        "opacity": "MP_OPACITY",
        "opacitymask": "MP_OPACITY_MASK",
        "opacity_mask": "MP_OPACITY_MASK",
        "opacity mask": "MP_OPACITY_MASK",
        "worldpositionoffset": "MP_WORLD_POSITION_OFFSET",
        "world_position_offset": "MP_WORLD_POSITION_OFFSET",
        "world position offset": "MP_WORLD_POSITION_OFFSET",
        "ambientocclusion": "MP_AMBIENT_OCCLUSION",
        "ambient_occlusion": "MP_AMBIENT_OCCLUSION",
        "ambient occlusion": "MP_AMBIENT_OCCLUSION",
        "materialattributes": "MP_MATERIAL_ATTRIBUTES",
        "material_attributes": "MP_MATERIAL_ATTRIBUTES",
        "material attributes": "MP_MATERIAL_ATTRIBUTES",
    }
    normalized = str(enum_name).strip()
    alias = aliases.get(normalized.replace(" ", "").replace("-", "_").lower()) or aliases.get(normalized.lower())
    if alias:
        enum_name = alias
    candidates = [enum_name]
    if not enum_name.startswith("MP_"):
        candidates.append("MP_" + enum_name)
        candidates.append("MP_" + enum_name.upper())
    for candidate in candidates:
        if hasattr(unreal.MaterialProperty, candidate):
            return getattr(unreal.MaterialProperty, candidate)
    raise RuntimeError(f"MaterialProperty enum not found: {enum_name}")


def enum_value(enum_class, value):
    if not isinstance(value, str):
        return value
    candidates = [
        value,
        value.upper(),
        value.replace("-", "_"),
        value.replace("-", "_").upper(),
    ]
    for candidate in candidates:
        if hasattr(enum_class, candidate):
            return getattr(enum_class, candidate)
    raise RuntimeError(f"{enum_class.__name__} enum not found: {value}")


def expression_class(type_name):
    if not isinstance(type_name, str) or not type_name.strip():
        raise RuntimeError("material graph node type must be a non-empty string")
    aliases = {
        "abs": "MaterialExpressionAbs",
        "add": "MaterialExpressionAdd",
        "append": "MaterialExpressionAppendVector",
        "appendvector": "MaterialExpressionAppendVector",
        "clamp": "MaterialExpressionClamp",
        "componentmask": "MaterialExpressionComponentMask",
        "constant": "MaterialExpressionConstant",
        "constant2": "MaterialExpressionConstant2Vector",
        "constant2vector": "MaterialExpressionConstant2Vector",
        "constant3": "MaterialExpressionConstant3Vector",
        "constant3vector": "MaterialExpressionConstant3Vector",
        "constant4": "MaterialExpressionConstant4Vector",
        "constant4vector": "MaterialExpressionConstant4Vector",
        "cosine": "MaterialExpressionCosine",
        "custom": "MaterialExpressionCustom",
        "divide": "MaterialExpressionDivide",
        "dot": "MaterialExpressionDotProduct",
        "dotproduct": "MaterialExpressionDotProduct",
        "floor": "MaterialExpressionFloor",
        "frac": "MaterialExpressionFrac",
        "functioncall": "MaterialExpressionMaterialFunctionCall",
        "if": "MaterialExpressionIf",
        "lerp": "MaterialExpressionLinearInterpolate",
        "linearinterpolate": "MaterialExpressionLinearInterpolate",
        "materialfunctioncall": "MaterialExpressionMaterialFunctionCall",
        "multiply": "MaterialExpressionMultiply",
        "noise": "MaterialExpressionNoise",
        "oneminus": "MaterialExpressionOneMinus",
        "panner": "MaterialExpressionPanner",
        "power": "MaterialExpressionPower",
        "scalarparameter": "MaterialExpressionScalarParameter",
        "sine": "MaterialExpressionSine",
        "smoothstep": "MaterialExpressionSmoothStep",
        "step": "MaterialExpressionStep",
        "subtract": "MaterialExpressionSubtract",
        "texcoord": "MaterialExpressionTextureCoordinate",
        "texturecoordinate": "MaterialExpressionTextureCoordinate",
        "texturesample": "MaterialExpressionTextureSample",
        "texturesampleparameter2d": "MaterialExpressionTextureSampleParameter2D",
        "time": "MaterialExpressionTime",
        "transformposition": "MaterialExpressionTransformPosition",
        "vertexnormalws": "MaterialExpressionVertexNormalWS",
        "vectorparameter": "MaterialExpressionVectorParameter",
        "worldposition": "MaterialExpressionWorldPosition",
    }
    normalized = type_name.strip()
    class_name = normalized if normalized.startswith("MaterialExpression") else aliases.get(
        normalized.replace("_", "").replace("-", "").replace(" ", "").lower(),
        "MaterialExpression" + normalized)
    cls = getattr(unreal, class_name, None)
    if cls is None:
        raise RuntimeError(f"unknown material expression node type: {type_name}")
    return cls, class_name


def normalize_graph_token(value):
    return "".join(ch for ch in str(value or "").strip().lower() if ch.isalnum())


def is_material_attribute_layers_type(type_name):
    return normalize_graph_token(type_name) in (
        "materialattributelayers",
        "materialexpressionmaterialattributelayers",
        "layerstack",
        "materiallayerstack",
    )


def graph_requires_cpp_bridge(graph):
    if not isinstance(graph, dict):
        return False
    for node in graph.get("nodes") or []:
        if isinstance(node, dict) and is_material_attribute_layers_type(node.get("type")):
            return True
    return False


def linear_color(value):
    if not isinstance(value, list):
        raise RuntimeError("expected color array")
    values = list(value)
    while len(values) < 4:
        values.append(1.0)
    return unreal.LinearColor(float(values[0]), float(values[1]), float(values[2]), float(values[3]))


def vector4(value):
    values = list(value)
    while len(values) < 4:
        values.append(0.0)
    return unreal.Vector4(float(values[0]), float(values[1]), float(values[2]), float(values[3]))


def apply_material_settings(material, op, graph):
    blend_mode = op.get("blend_mode") or (graph.get("material") or {}).get("blend_mode")
    if blend_mode:
        set_editor_property_any(material, ["blend_mode"], enum_value(unreal.BlendMode, "BLEND_" + str(blend_mode).replace("-", "_").upper()))
    shading_model = op.get("shading_model") or (graph.get("material") or {}).get("shading_model")
    if shading_model:
        normalized = str(shading_model).replace("-", "_").upper()
        if normalized in ("DEFAULT_LIT", "LIT"):
            normalized = "MSM_DEFAULT_LIT"
        elif normalized == "UNLIT":
            normalized = "MSM_UNLIT"
        set_editor_property_any(material, ["shading_model"], enum_value(unreal.MaterialShadingModel, normalized))
    material_settings = graph.get("material") or {}
    if material_settings.get("use_material_attributes"):
        set_editor_property_any(material, ["use_material_attributes", "b_use_material_attributes"], True)


def set_expression_property(expr, class_name, name, value):
    prop = str(name)
    normalized = prop.replace("-", "_").lower()
    if normalized in ("parameter", "parameter_name"):
        set_editor_property_any(expr, ["parameter_name"], str(value))
        return "parameter_name"
    if normalized in ("desc", "description"):
        set_editor_property_any(expr, ["desc"], str(value))
        return "desc"
    if normalized in ("texture", "texture_path"):
        texture = unreal.load_asset(str(value))
        if texture is None:
            raise RuntimeError(f"texture property could not be loaded: {value}")
        set_editor_property_any(expr, ["texture"], texture)
        return "texture"
    if normalized in ("function", "material_function", "function_path"):
        function = unreal.load_asset(str(value))
        if function is None:
            raise RuntimeError(f"material function property could not be loaded: {value}")
        if hasattr(expr, "set_material_function"):
            ok = expr.set_material_function(function)
            if ok is False:
                raise RuntimeError(f"failed to set material function: {value}")
            return "material_function"
        set_editor_property_any(expr, ["material_function"], function)
        return "material_function"
    if normalized == "output_type":
        enum_class = getattr(unreal, "CustomMaterialOutputType", None)
        if enum_class is None:
            raise RuntimeError("CustomMaterialOutputType enum is not available")
        text = str(value)
        if not text.upper().startswith("CMOT_"):
            text = "CMOT_" + text.upper().replace("FLOAT", "FLOAT")
        set_editor_property_any(expr, ["output_type"], enum_value(enum_class, text))
        return "output_type"
    if normalized in ("default", "default_value", "value", "constant"):
        if "ScalarParameter" in class_name:
            set_editor_property_any(expr, ["default_value"], float(value))
            return "default_value"
        if "VectorParameter" in class_name:
            set_editor_property_any(expr, ["default_value"], linear_color(value))
            return "default_value"
        if class_name.endswith("Constant"):
            set_editor_property_any(expr, ["r"], float(value[0] if isinstance(value, list) else value))
            return "r"
        if "Constant2Vector" in class_name:
            set_editor_property_any(expr, ["r"], float(value[0]))
            set_editor_property_any(expr, ["g"], float(value[1]))
            return "r,g"
        if "Constant3Vector" in class_name or "Constant4Vector" in class_name:
            set_editor_property_any(expr, ["constant"], linear_color(value))
            return "constant"
    if normalized in ("code", "input_name", "output_name"):
        set_editor_property_any(expr, [normalized], str(value))
        return normalized
    if isinstance(value, bool):
        set_editor_property_any(expr, [prop, normalized], value)
        return prop
    if isinstance(value, (int, float)):
        set_editor_property_any(expr, [prop, normalized], float(value))
        return prop
    if isinstance(value, str):
        set_editor_property_any(expr, [prop, normalized], value)
        return prop
    if isinstance(value, list) and len(value) in (3, 4):
        set_editor_property_any(expr, [prop, normalized], linear_color(value))
        return prop
    raise RuntimeError(f"unsupported property value for {prop}")


def create_material_graph(op):
    graph = op.get("graph")
    if not isinstance(graph, dict):
        raise RuntimeError("create_material graph must be an object")
    if graph_requires_cpp_bridge(graph):
        raise RuntimeError("material layer-stack graph authoring requires the live editor C++ bridge")
    nodes = graph.get("nodes")
    if not isinstance(nodes, list) or not nodes:
        raise RuntimeError("material graph requires a non-empty nodes array")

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

    apply_material_settings(material, op, graph)

    node_lookup = {}
    node_records = []
    for index, node in enumerate(nodes):
        if not isinstance(node, dict):
            raise RuntimeError("material graph nodes must be objects")
        node_id = str(node.get("id") or "").strip()
        if not node_id:
            raise RuntimeError("material graph node id is required")
        if node_id in node_lookup:
            raise RuntimeError(f"duplicate material graph node id: {node_id}")
        cls, class_name = expression_class(node.get("type"))
        x = int(node.get("x", -400 + (index % 4) * 260))
        y = int(node.get("y", (index // 4) * 180))
        expr = unreal.MaterialEditingLibrary.create_material_expression(material, cls, x, y)
        if expr is None:
            raise RuntimeError(f"failed to create material graph node '{node_id}' of type {node.get('type')}")
        node_lookup[node_id] = expr

        applied = []
        properties = {}
        if isinstance(node.get("properties"), dict):
            properties.update(node.get("properties"))
        for convenience in ("parameter", "parameter_name", "default", "default_value", "value", "texture", "function", "material_function", "code", "output_type", "desc"):
            if convenience in node:
                properties[convenience] = node[convenience]
        for prop_name, prop_value in properties.items():
            applied.append(set_expression_property(expr, class_name, prop_name, prop_value))
        node_records.append({
            "id": node_id,
            "type": node.get("type"),
            "class": class_name,
            "editor_x": x,
            "editor_y": y,
            "properties_applied": applied,
        })

    connection_records = []
    for edge in graph.get("connections") or graph.get("edges") or []:
        if not isinstance(edge, dict):
            raise RuntimeError("material graph connections must be objects")
        from_id = str(edge.get("from") or "").strip()
        to_id = str(edge.get("to") or "").strip()
        input_name = str(edge.get("input") or "").strip()
        output_name = str(edge.get("output") or "")
        if from_id not in node_lookup:
            raise RuntimeError(f"material graph connection references unknown from node: {from_id}")
        if not input_name:
            raise RuntimeError(f"material graph connection from '{from_id}' to '{to_id}' requires input")
        from_expr = node_lookup[from_id]
        if to_id.lower() == "root":
            connected = unreal.MaterialEditingLibrary.connect_material_property(
                from_expr, output_name, material_property(input_name))
        else:
            if to_id not in node_lookup:
                raise RuntimeError(f"material graph connection references unknown to node: {to_id}")
            connected = unreal.MaterialEditingLibrary.connect_material_expressions(
                from_expr, output_name, node_lookup[to_id], input_name)
        if connected is False:
            raise RuntimeError(f"failed to connect material graph edge {from_id}.{output_name} -> {to_id}.{input_name}")
        connection_records.append({
            "from": from_id,
            "output": output_name,
            "to": to_id,
            "input": input_name,
        })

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
        "mode": "material_graph",
        "asset_path": asset_path,
        "class": material.get_class().get_name(),
        "node_count": len(node_records),
        "connection_count": len(connection_records),
        "nodes": node_records,
        "connections": connection_records,
        "runtime": "live_unreal_editor_python_graph",
    }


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
    if op.get("graph") is not None:
        return create_material_graph(op)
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
    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    contains_python_graph = any(
        isinstance(op, dict)
        and op.get("operation") == "create_material"
        and op.get("graph") is not None
        and not graph_requires_cpp_bridge(op.get("graph"))
        for op in request.get("operations", []))
    if not contains_python_graph and bridge is not None and hasattr(bridge, "run_live_editor_authoring_request"):
        ok = bool(bridge.run_live_editor_authoring_request(REQUEST_PATH, REPORT_PATH))
        if not ok:
            raise SystemExit(1)
        return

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
