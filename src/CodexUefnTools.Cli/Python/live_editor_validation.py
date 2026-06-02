import json
import hashlib
import os
import traceback

import unreal

REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__
STATIC_MESH_VERTEX_LIMIT = 20000


def write_report(report):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def add_issue(issues, severity, code, message):
    issues.append({
        "severity": severity,
        "code": code,
        "message": message,
    })


def normalize_package_name(asset_path):
    if "." in asset_path:
        return asset_path.split(".", 1)[0]
    return asset_path


def domain_for_asset(asset):
    if asset is None:
        return "unknown"
    class_name = asset.get_class().get_name()
    if class_name in ("Texture2D", "TextureCube") or "Texture" in class_name:
        return "textures"
    if "MaterialInstance" in class_name:
        return "material_instances"
    if "MaterialFunction" in class_name:
        return "material_functions"
    if class_name == "Material":
        return "materials"
    if class_name == "StaticMesh":
        return "static_meshes"
    if class_name == "SkeletalMesh":
        return "skeletal_meshes"
    if class_name == "AnimSequence":
        return "animations"
    if class_name == "SoundWave":
        return "audio"
    if "WidgetBlueprint" in class_name:
        return "widgets_ui"
    if "ControlRig" in class_name:
        return "control_rig"
    if class_name == "Blueprint" or class_name.endswith("Blueprint"):
        generated_class = getattr(asset, "generated_class", None)
        if callable(generated_class):
            generated_class = generated_class()
        generated_name = generated_class.get_name() if generated_class else ""
        parent_class = getattr(asset, "parent_class", None)
        if callable(parent_class):
            parent_class = parent_class()
        parent_name = parent_class.get_name() if parent_class else ""
        if "Actor" in generated_name or "Actor" in parent_name or "CodexVehicleShowcase" in asset.get_path_name():
            return "actor_blueprints"
    if "Niagara" in class_name:
        return "niagara_vfx"
    return "unknown"


def parse_report(report_text, domain, asset_path):
    try:
        parsed = json.loads(report_text)
        if isinstance(parsed, dict):
            return parsed
    except Exception:
        pass
    return {
        "domain": domain,
        "asset_path": asset_path,
        "status": "unknown",
        "reason": "Validator returned invalid JSON",
    }


def build_domain_report(asset, domain):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None:
        return {
            "domain": domain,
            "asset_path": asset.get_path_name() if asset else "",
            "status": "unknown",
            "reason": "CodexAssetAutomationBPLibrary is not available in the live editor runtime",
        }

    method_by_domain = {
        "static_meshes": "build_static_mesh_deep_report_json",
        "textures": "build_texture_report_json",
        "materials": "build_material_report_json",
        "material_instances": "build_material_report_json",
        "material_functions": "build_material_report_json",
        "skeletal_meshes": "build_skeletal_mesh_report_json",
        "animations": "build_animation_report_json",
        "control_rig": "build_control_rig_report_json",
        "niagara_vfx": "build_niagara_report_json",
        "audio": "build_audio_report_json",
        "widgets_ui": "build_widget_report_json",
        "actor_blueprints": "build_actor_blueprint_report_json",
    }
    method_name = method_by_domain.get(domain)
    if not method_name or not hasattr(bridge, method_name):
        if hasattr(bridge, "build_unknown_validator_json"):
            return parse_report(
                bridge.build_unknown_validator_json(domain, asset.get_path_name() if asset else "", "No deterministic validator exists for this asset class"),
                domain,
                asset.get_path_name() if asset else "",
            )
        return {
            "domain": "unknown",
            "asset_path": asset.get_path_name() if asset else "",
            "status": "unknown",
            "reason": "No deterministic validator exists for this asset class",
        }
    return parse_report(getattr(bridge, method_name)(asset), domain, asset.get_path_name())


def contains_unknown(value):
    if value is None:
        return True
    if isinstance(value, dict):
        status = str(value.get("status", ""))
        if "unknown" in status:
            return True
        if value.get("compile_status") == "unknown":
            return True
        return any(contains_unknown(v) for v in value.values())
    if isinstance(value, list):
        return any(contains_unknown(v) for v in value)
    if isinstance(value, str):
        return value == "unknown" or "unknown" in value
    return False


def contains_failed_status(value):
    if value is None:
        return True
    if isinstance(value, dict):
        if value.get("status") == "failed":
            return True
        return any(contains_failed_status(v) for v in value.values())
    if isinstance(value, list):
        return any(contains_failed_status(v) for v in value if isinstance(v, (dict, list)))
    return False


def add_policy_findings(domain_report, issues):
    if not isinstance(domain_report, dict):
        add_issue(issues, "error", "report.invalid", "Validator report is invalid")
        return

    domain = domain_report.get("domain", "unknown")
    if domain_report.get("status") == "unknown":
        add_issue(issues, "waiver_required", "validation.unknown", "Validator returned unknown status")
    if domain == "unknown":
        add_issue(issues, "error", "asset.unsupported_class", "Asset class is not in the supported UEFN export validator set")

    if domain == "static_meshes":
        vertex_count = float(domain_report.get("vertex_count", 0) or 0)
        if vertex_count > STATIC_MESH_VERTEX_LIMIT:
            add_issue(issues, "error", "uefn.static_mesh.vertex_limit", f"Static mesh has {vertex_count:.0f} vertices, above the UEFN static mesh policy limit of {STATIC_MESH_VERTEX_LIMIT}")
        if bool(domain_report.get("degenerate_triangles", False)):
            add_issue(issues, "error", "mesh.degenerate_triangles", "Static mesh contains degenerate triangles")
        if bool(domain_report.get("non_manifold_edges", False)):
            add_issue(issues, "warning", "mesh.non_manifold_edges", "Static mesh contains non-manifold edges")
        if bool(domain_report.get("flipped_normals", False)):
            add_issue(issues, "warning", "mesh.normal_orientation_mismatch", "Static mesh contains triangles whose geometric normal opposes the stored vertex normals")
        normals_tangents = domain_report.get("normals_tangents")
        if isinstance(normals_tangents, dict):
            invalid_normal_count = float(normals_tangents.get("invalid_normal_count", 0) or 0)
            invalid_tangent_count = float(normals_tangents.get("invalid_tangent_count", 0) or 0)
            if invalid_normal_count > 0:
                add_issue(issues, "error", "mesh.invalid_normals", f"Static mesh source MeshDescription contains {invalid_normal_count:.0f} non-finite or zero-length normals")
            if invalid_tangent_count > 0:
                add_issue(issues, "warning", "mesh.invalid_tangents", f"Static mesh source MeshDescription contains {invalid_tangent_count:.0f} non-finite or zero-length tangents; UE render data may rebuild tangents, but source data requires review")
        if float(domain_report.get("simple_collision_count", 1) or 0) <= 0:
            add_issue(issues, "warning", "collision.simple_missing", "Static mesh has no simple collision primitives")
        lightmap = domain_report.get("lightmap_uv_channel")
        if isinstance(lightmap, dict) and lightmap.get("status") == "failed":
            add_issue(issues, "error", "static_mesh.lightmap_uv_channel_unavailable", "Static mesh lightmap coordinate index is unavailable")

    elif domain == "textures":
        if domain_report.get("power_of_two") is False:
            add_issue(issues, "warning", "texture.non_power_of_two", "Texture dimensions are not power-of-two")
        dimensions = domain_report.get("dimensions")
        if isinstance(dimensions, dict) and (float(dimensions.get("width", 0) or 0) > 2048 or float(dimensions.get("height", 0) or 0) > 2048):
            add_issue(issues, "warning", "texture.switch_size_review", "Texture exceeds 2048 pixels on at least one axis; review Nintendo Switch budget")

    elif domain in ("materials", "material_instances"):
        compile_status = domain_report.get("compile_status")
        if compile_status and compile_status != "passed":
            add_issue(issues, "waiver_required" if compile_status == "unknown" else "error", "material.compile_status", f"Material compile status is {compile_status}")
        if domain == "materials":
            graph = domain_report.get("graph")
            if isinstance(graph, dict):
                node_count = float(graph.get("node_count", 0) or 0)
                inputs = graph.get("material_inputs") if isinstance(graph.get("material_inputs"), list) else []
                has_connected_input = any(bool(item.get("connected")) for item in inputs if isinstance(item, dict))
                if graph.get("status") == "extracted" and node_count <= 0 and not has_connected_input:
                    add_issue(issues, "error", "material.graph_empty", "Material graph has no nodes and no connected root inputs")
                layer_stack_count = float(graph.get("material_attribute_layer_stack_count", 0) or 0)
                valid_layer_stack_count = float(graph.get("valid_material_attribute_layer_stack_count", 0) or 0)
                if layer_stack_count > 0 and valid_layer_stack_count != layer_stack_count:
                    add_issue(issues, "error", "material.layer_stack_invalid", "Material layer-stack graph failed persisted count/invariant validation")

    elif domain == "material_functions":
        validation_status = domain_report.get("validation_status")
        if validation_status and validation_status != "passed":
            add_issue(issues, "error", "material_function.validation_status", f"Material function validation status is {validation_status}")
        graph = domain_report.get("graph")
        if isinstance(graph, dict):
            node_count = float(graph.get("node_count", 0) or 0)
            output_count = float(graph.get("function_output_count", 0) or 0)
            input_count = float(graph.get("function_input_count", 0) or 0)
            if graph.get("status") != "extracted":
                add_issue(issues, "error", "material_function.graph_unavailable", "Material function graph could not be extracted")
            if node_count <= 0:
                add_issue(issues, "error", "material_function.graph_empty", "Material function graph has no expression nodes")
            if output_count <= 0:
                add_issue(issues, "error", "material_function.output_missing", "Material function exposes no function output")
            if domain_report.get("usage") == "MaterialLayerBlend" and input_count < 2:
                add_issue(issues, "error", "material_function.layer_blend_inputs_missing", "Material layer blend function exposes fewer than two material-attribute inputs")
        else:
            add_issue(issues, "error", "material_function.graph_missing", "Material function report is missing graph data")

    elif domain == "skeletal_meshes":
        skin_weights = domain_report.get("skin_weights")
        if isinstance(skin_weights, dict) and float(skin_weights.get("unweighted_vertices", 0) or 0) > 0:
            add_issue(issues, "error", "skeletal.unweighted_vertices", "Skeletal mesh has unweighted vertices")
        if isinstance(skin_weights, dict) and float(skin_weights.get("non_normalized_weight_sum_vertices", 0) or 0) > 0:
            add_issue(issues, "error", "skeletal.non_normalized_skin_weights", f"Skeletal mesh has {float(skin_weights.get('non_normalized_weight_sum_vertices', 0) or 0):.0f} vertices whose skin weights do not sum to the expected normalized value")
        if isinstance(skin_weights, dict) and float(skin_weights.get("invalid_bone_map_influences", 0) or 0) > 0:
            add_issue(issues, "error", "skeletal.invalid_bone_map_influences", f"Skeletal mesh has {float(skin_weights.get('invalid_bone_map_influences', 0) or 0):.0f} skin-weight influences that reference invalid section bone-map entries")
        material_slots = domain_report.get("material_slots")
        if isinstance(material_slots, dict) and float(material_slots.get("unknown_material_triangle_count", 0) or 0) > 0:
            add_issue(issues, "warning", "skeletal.material_slots_unresolved", f"Skeletal mesh has {float(material_slots.get('unknown_material_triangle_count', 0) or 0):.0f} LOD0 triangles whose section material could not be resolved to a material asset")

    elif domain == "niagara_vfx":
        emitters = domain_report.get("emitters")
        if isinstance(emitters, dict) and emitters.get("status") == "failed":
            add_issue(
                issues,
                "error",
                emitters.get("issue_code") or "niagara.emitters_failed",
                emitters.get("reason") or "Niagara emitter validation failed")
        spawn_rate = domain_report.get("spawn_rate")
        if isinstance(spawn_rate, dict) and spawn_rate.get("status") == "failed":
            add_issue(
                issues,
                "error",
                spawn_rate.get("issue_code") or "niagara.spawn_rate_failed",
                spawn_rate.get("reason") or "Niagara spawn-rate validation failed")

    elif domain == "widgets_ui":
        navigation = domain_report.get("controller_navigation")
        if isinstance(navigation, dict):
            focusable_count = float(navigation.get("focusable_widget_count", 0) or 0)
            focusable_missing = float(navigation.get("focusable_without_explicit_navigation_count", 0) or 0)
            if navigation.get("status") == "checked_with_warnings" or (focusable_count > 1 and focusable_missing > 0):
                add_issue(
                    issues,
                    "warning",
                    "widget.controller_navigation_missing",
                    "Widget blueprint has multiple focusable widgets without explicit controller navigation coverage")

    if contains_unknown(domain_report):
        add_issue(issues, "waiver_required", "validation.unknown_fields", "Report contains one or more explicit unknown fields")
    if contains_failed_status(domain_report):
        add_issue(issues, "error", "validation.failed_fields", "Report contains one or more failed validator sections")


def count_issues(issues):
    return (
        sum(1 for issue in issues if issue.get("severity") == "error"),
        sum(1 for issue in issues if issue.get("severity") == "warning"),
        sum(1 for issue in issues if issue.get("severity") == "waiver_required"),
    )


def main():
    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)

    asset_paths = request.get("assets") or []
    report = {
        "schema_version": "1.0.0",
        "mode": "validate",
        "runtime": "live_unreal_editor_python",
        "engine_version": str(unreal.SystemLibrary.get_engine_version()),
        "unknown_is_pass": False,
        "global_issues": [],
        "assets": [],
        "root_packages": [],
        "dependency_packages": [],
        "external_dependency_packages": [],
    }
    total_errors = 0
    total_warnings = 0
    total_waivers = 0

    if not asset_paths:
        add_issue(report["global_issues"], "error", "request.assets_empty", "Request contains no assets")
        total_errors += 1

    for asset_path in asset_paths:
        asset_record = {"requested_path": asset_path}
        try:
            asset = unreal.load_asset(asset_path)
        except Exception:
            asset = None
        if asset is None:
            issues = []
            add_issue(issues, "error", "asset.load_failed", "Asset could not be resolved or loaded")
            asset_record.update({
                "status": "failed",
                "ready": False,
                "error_count": 1,
                "warning_count": 0,
                "waiver_required_count": 0,
                "issues": issues,
            })
            total_errors += 1
            report["assets"].append(asset_record)
            continue

        domain = domain_for_asset(asset)
        package_name = normalize_package_name(asset_path)
        if package_name not in report["root_packages"]:
            report["root_packages"].append(package_name)
        if package_name not in report["dependency_packages"]:
            report["dependency_packages"].append(package_name)

        domain_report = build_domain_report(asset, domain)
        issues = []
        add_policy_findings(domain_report, issues)
        errors, warnings, waivers = count_issues(issues)
        total_errors += errors
        total_warnings += warnings
        total_waivers += waivers
        asset_record.update({
            "package": package_name,
            "object_path": asset.get_path_name(),
            "asset_class": asset.get_class().get_name(),
            "domain": domain,
            "status": "failed" if errors else ("waiver_required" if waivers else "checked"),
            "ready": errors == 0 and waivers == 0,
            "error_count": errors,
            "warning_count": warnings,
            "waiver_required_count": waivers,
            "issues": issues,
            "domain_report": domain_report,
        })
        report["assets"].append(asset_record)

    report["status"] = "passed" if total_errors == 0 and total_waivers == 0 else ("waiver_required" if total_errors == 0 else "failed")
    report["ready"] = total_errors == 0 and total_waivers == 0
    report["error_count"] = total_errors
    report["warning_count"] = total_warnings
    report["waiver_required_count"] = total_waivers
    write_report(report)
    if report["status"] != "passed":
        raise SystemExit(1)


try:
    main()
except SystemExit:
    raise
except Exception as exc:
    failure = {
        "schema_version": "1.0.0",
        "mode": "validate",
        "runtime": "live_unreal_editor_python",
        "status": "failed",
        "ready": False,
        "error_count": 1,
        "warning_count": 0,
        "waiver_required_count": 0,
        "global_issues": [{
            "severity": "error",
            "code": "validation.exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        }],
        "assets": [],
    }
    write_report(failure)
    raise
