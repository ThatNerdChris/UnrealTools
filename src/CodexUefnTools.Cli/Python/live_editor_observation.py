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
        "reason": "Bridge returned invalid JSON",
    }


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


def build_domain_report(asset, domain):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    asset_path = asset.get_path_name() if asset else ""
    if bridge is None:
        return {
            "domain": domain,
            "asset_path": asset_path,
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
                bridge.build_unknown_validator_json(domain, asset_path, "No deterministic validator exists for this asset class"),
                domain,
                asset_path,
            )
        return {
            "domain": "unknown",
            "asset_path": asset_path,
            "status": "unknown",
            "reason": "No deterministic validator exists for this asset class",
        }
    return parse_report(getattr(bridge, method_name)(asset), domain, asset_path)


def render_widget_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_widget_preview_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "widget_umg_render",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_widget_preview_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_widget_preview_images_json(asset, output_dir), "widgets_ui", asset.get_path_name())


def render_material_visuals(asset, output_dir, domain):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_material_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "material_graph_summary",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_material_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_material_observation_images_json(asset, output_dir), domain, asset.get_path_name())


def render_niagara_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_niagara_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "niagara_system_summary",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_niagara_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_niagara_observation_images_json(asset, output_dir), "niagara_vfx", asset.get_path_name())


def render_animation_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_animation_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "animation_editor_thumbnail_render",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_animation_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_animation_observation_images_json(asset, output_dir), "animations", asset.get_path_name())


def render_audio_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_audio_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "sound_live_playback_probe",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_audio_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
            "playback_probe": {
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_audio_observation_images_json is unavailable",
            },
        }
    return parse_report(bridge.render_audio_observation_images_json(asset, output_dir), "audio", asset.get_path_name())


def render_actor_blueprint_visuals(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_actor_blueprint_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "actor_blueprint_lit_preview_scene",
                "asset": asset.get_path_name() if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_actor_blueprint_observation_images_json is unavailable",
            }],
            "visual_rendered_count": 0,
        }
    return parse_report(bridge.render_actor_blueprint_observation_images_json(asset, output_dir), "actor_blueprints", asset.get_path_name())


def is_rendered_visual(image):
    return isinstance(image, dict) and image.get("status") in ("rendered", "rendered_with_warnings")

def numeric_visual_field(image, key):
    try:
        return float(image.get(key) or 0.0)
    except Exception:
        return 0.0


def niagara_summary_has_non_empty_content(image):
    if not isinstance(image, dict):
        return False
    if image.get("kind") != "niagara_system_summary":
        return False
    if image.get("status") not in ("rendered", "rendered_with_warnings"):
        return False
    has_emitter = (
        numeric_visual_field(image, "emitter_count") > 0
        or numeric_visual_field(image, "enabled_emitter_count") > 0
        or numeric_visual_field(image, "stateless_emitter_count") > 0
        or numeric_visual_field(image, "stateful_emitter_count") > 0
        or numeric_visual_field(image, "inner_niagara_emitter_count") > 0
        or numeric_visual_field(image, "inner_stateless_emitter_count") > 0
    )
    has_renderer = numeric_visual_field(image, "renderer_count") > 0 or numeric_visual_field(image, "inner_renderer_count") > 0
    has_material = numeric_visual_field(image, "material_count") > 0
    has_spawn = numeric_visual_field(image, "spawn_parameter_count") > 0 and numeric_visual_field(image, "aggregate_spawn_rate") > 0
    has_bounds = image.get("fixed_bounds_valid") is True
    has_mismatch = image.get("zero_handle_inner_emitter_mismatch") is True
    return has_emitter and has_renderer and has_material and has_spawn and has_bounds and not has_mismatch


def niagara_actual_visual_checked(report):
    if not isinstance(report, dict):
        return False
    actual = report.get("actual_visual")
    if not isinstance(actual, dict):
        return False
    try:
        rendered = int(actual.get("rendered_frame_count") or 0)
        useful = int(actual.get("useful_frame_count") or 0)
        motion_pairs = int(actual.get("motion_pair_count") or 0)
        frame_rate = float(actual.get("frame_rate") or 0.0)
        changed_fraction = float(actual.get("max_changed_pixel_fraction") or 0.0)
    except Exception:
        return False
    renderer = str(actual.get("renderer") or "")
    return (
        actual.get("visual_kind") == "niagara_actual_visual"
        and actual.get("status") == "checked"
        and actual.get("direct_preview_scene_render") is True
        and actual.get("uses_real_niagara_component") is True
        and actual.get("uses_scene_capture_component") is True
        and "USceneCaptureComponent2D" in renderer
        and rendered >= 3
        and useful >= 3
        and motion_pairs >= 1
        and abs(frame_rate - 24.0) <= 0.01
        and changed_fraction > 0.0
    )


def main():
    try:
        with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
            request = json.load(handle)

        output_dir = request.get("observation_output_dir") or os.path.join(os.path.dirname(REPORT_PATH), "observations")
        os.makedirs(output_dir, exist_ok=True)
        requested_assets = request.get("assets") or []

        validation_assets = []
        root_packages = []
        dependency_packages = []
        global_issues = []
        visual_images = []
        assets_with_visuals = 0
        error_count = 0
        warning_count = 0
        waiver_required_count = 0

        for asset_path in requested_assets:
            package = normalize_package_name(asset_path)
            root_packages.append(package)
            dependency_packages.append(package)
            asset = unreal.load_asset(asset_path)
            issues = []

            if asset is None:
                add_issue(issues, "error", "asset.load_failed", f"Asset could not be loaded: {asset_path}")
                domain_report = {
                    "domain": "unknown",
                    "asset_path": asset_path,
                    "status": "failed",
                    "reason": "Asset could not be loaded",
                }
                domain = "unknown"
            else:
                domain = domain_for_asset(asset)
                domain_report = build_domain_report(asset, domain)
                if domain == "unknown":
                    add_issue(issues, "error", "asset.unsupported_class", "Asset class is not in the supported UEFN export validator set")
                if contains_unknown(domain_report):
                    add_issue(issues, "waiver_required", "validation.unknown", "Validator returned unknown status")
                if contains_failed_status(domain_report):
                    add_issue(issues, "error", "validation.failed_status", "Validator returned a failed status")

                visual_count_before_asset = len(visual_images)
                if domain == "widgets_ui":
                    widget_visual_report = render_widget_visuals(asset, output_dir)
                    runtime_navigation = widget_visual_report.get("runtime_navigation")
                    if isinstance(runtime_navigation, dict):
                        domain_report["runtime_navigation"] = runtime_navigation
                        if runtime_navigation.get("status") == "failed":
                            add_issue(
                                issues,
                                "error",
                                "widget.runtime_navigation_failed",
                                runtime_navigation.get("reason") or "Live Widget Blueprint controller navigation traversal failed",
                            )
                    else:
                        add_issue(
                            issues,
                            "error",
                            "widget.runtime_navigation_missing",
                            "Live Widget Blueprint observation did not return a runtime controller-navigation traversal report",
                        )
                    gameplay_viewport_input = widget_visual_report.get("gameplay_viewport_input")
                    if isinstance(gameplay_viewport_input, dict):
                        domain_report["gameplay_viewport_input"] = gameplay_viewport_input
                        gameplay_viewport_input_status = gameplay_viewport_input.get("status")
                        if gameplay_viewport_input_status == "failed":
                            add_issue(
                                issues,
                                "error",
                                "widget.gameplay_viewport_input_failed",
                                gameplay_viewport_input.get("reason") or "Live Widget Blueprint PIE gameplay viewport input probe did not pass",
                            )
                        elif gameplay_viewport_input_status == "quarantined":
                            add_issue(
                                issues,
                                "warning",
                                "widget.gameplay_viewport_input_quarantined",
                                gameplay_viewport_input.get("reason") or "Live Widget Blueprint PIE gameplay viewport input probe is quarantined by default",
                            )
                        elif gameplay_viewport_input_status not in ("checked", "not_applicable", "skipped"):
                            add_issue(
                                issues,
                                "error",
                                "widget.gameplay_viewport_input_unhandled_status",
                                f"Live Widget Blueprint PIE gameplay viewport input probe returned status {gameplay_viewport_input_status!r}",
                            )
                    else:
                        add_issue(
                            issues,
                            "error",
                            "widget.gameplay_viewport_input_missing",
                            "Live Widget Blueprint observation did not return a PIE gameplay viewport input report",
                        )
                    animation_state = widget_visual_report.get("animation_state")
                    if isinstance(animation_state, dict):
                        domain_report["animation_state"] = animation_state
                        if animation_state.get("status") == "failed":
                            add_issue(
                                issues,
                                "error",
                                "widget.animation_state_failed",
                                animation_state.get("reason") or "Live Widget Blueprint animation-state observation did not pass",
                            )
                    for image in widget_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain in ("materials", "material_instances", "material_functions"):
                    material_visual_report = render_material_visuals(asset, output_dir, domain)
                    for image in material_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain == "niagara_vfx":
                    niagara_visual_report = render_niagara_visuals(asset, output_dir)
                    actual_visual = niagara_visual_report.get("actual_visual")
                    if isinstance(actual_visual, dict):
                        domain_report["actual_visual"] = actual_visual
                    summary_images = [
                        image for image in niagara_visual_report.get("visual_images", [])
                        if niagara_summary_has_non_empty_content(image)
                    ]
                    preview_frames = [
                        image for image in niagara_visual_report.get("visual_images", [])
                        if isinstance(image, dict)
                        and image.get("kind") == "niagara_lit_preview_scene_frame"
                        and is_rendered_visual(image)
                    ]
                    if len(summary_images) < 1:
                        add_issue(
                            issues,
                            "error",
                            "niagara.non_empty_visual_missing",
                            "Live Niagara observation must include a non-empty emitter/renderer/material/spawn/bounds summary",
                        )
                    if len(preview_frames) < 3:
                        add_issue(
                            issues,
                            "error",
                            "niagara.preview_scene_frames_missing",
                            "Live Niagara observation must render three preview-scene frames at 24fps through UNiagaraComponent and USceneCaptureComponent2D",
                        )
                    if not niagara_actual_visual_checked(niagara_visual_report):
                        reason = actual_visual.get("reason") if isinstance(actual_visual, dict) else "actual_visual report missing"
                        add_issue(
                            issues,
                            "error",
                            "niagara.actual_visual_failed",
                            reason or "Live Niagara actual visual proof did not pass",
                        )
                    for image in niagara_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain == "animations":
                    animation_visual_report = render_animation_visuals(asset, output_dir)
                    for image in animation_visual_report.get("visual_images", []):
                        visual_images.append(image)
                    animation_preview_frames = [
                        image for image in animation_visual_report.get("visual_images", [])
                        if isinstance(image, dict)
                        and image.get("kind") == "animation_lit_preview_scene_frame"
                        and is_rendered_visual(image)
                    ]
                    if len(animation_preview_frames) < 3:
                        add_issue(
                            issues,
                            "error",
                            "animation.live_preview_scene_frames_missing",
                            "Live animation observation must render start/mid/end preview-scene frames through the editor C++ bridge",
                        )
                elif domain == "audio":
                    audio_visual_report = render_audio_visuals(asset, output_dir)
                    playback_probe = audio_visual_report.get("playback_probe")
                    if isinstance(playback_probe, dict):
                        domain_report["live_playback_probe"] = playback_probe
                        if playback_probe.get("status") != "checked":
                            add_issue(
                                issues,
                                "error",
                                "audio.live_playback_probe_failed",
                                playback_probe.get("reason") or "Live SoundWave playback probe did not pass",
                            )
                    else:
                        add_issue(
                            issues,
                            "error",
                            "audio.live_playback_probe_missing",
                            "Live SoundWave observation did not return a playback probe report",
                        )
                    for image in audio_visual_report.get("visual_images", []):
                        visual_images.append(image)
                elif domain == "actor_blueprints":
                    actor_visual_report = render_actor_blueprint_visuals(asset, output_dir)
                    actor_preview_frames = [
                        image for image in actor_visual_report.get("visual_images", [])
                        if isinstance(image, dict)
                        and image.get("kind") == "actor_blueprint_lit_preview_scene"
                        and is_rendered_visual(image)
                    ]
                    if len(actor_preview_frames) < 1:
                        add_issue(
                            issues,
                            "error",
                            "actor_blueprint.live_preview_scene_missing",
                            "Live Actor Blueprint observation must render the assembled Blueprint through the editor C++ preview-scene bridge",
                        )
                    for image in actor_visual_report.get("visual_images", []):
                        visual_images.append(image)
                has_rendered_visual = any(
                    is_rendered_visual(image)
                    for image in visual_images[visual_count_before_asset:]
                )
                if has_rendered_visual:
                    assets_with_visuals += 1

            for issue in issues:
                if issue.get("severity") == "error":
                    error_count += 1
                elif issue.get("severity") == "warning":
                    warning_count += 1
                elif issue.get("severity") == "waiver_required":
                    waiver_required_count += 1

            validation_assets.append({
                "requested_path": asset_path,
                "package": package,
                "object_path": asset.get_path_name() if asset else asset_path,
                "asset_class": asset.get_class().get_name() if asset else "",
                "domain": domain,
                "status": "checked" if asset else "failed",
                "ready": len([x for x in issues if x.get("severity") in ("error", "waiver_required")]) == 0,
                "error_count": len([x for x in issues if x.get("severity") == "error"]),
                "warning_count": len([x for x in issues if x.get("severity") == "warning"]),
                "waiver_required_count": len([x for x in issues if x.get("severity") == "waiver_required"]),
                "issues": issues,
                "domain_report": domain_report,
            })

        validation_ready = error_count == 0 and waiver_required_count == 0
        visual_rendered_count = len([x for x in visual_images if is_rendered_visual(x)])
        visual_warning_count = len([x for x in visual_images if isinstance(x, dict) and x.get("status") == "rendered_with_warnings"])
        failed_visuals = [x for x in visual_images if isinstance(x, dict) and not is_rendered_visual(x)]
        widget_assets = [x for x in validation_assets if x.get("domain") == "widgets_ui"]
        material_assets = [x for x in validation_assets if x.get("domain") in ("materials", "material_instances", "material_functions")]
        niagara_assets = [x for x in validation_assets if x.get("domain") == "niagara_vfx"]
        animation_assets = [x for x in validation_assets if x.get("domain") == "animations"]
        audio_assets = [x for x in validation_assets if x.get("domain") == "audio"]
        actor_blueprint_assets = [x for x in validation_assets if x.get("domain") == "actor_blueprints"]
        all_assets_have_visuals = assets_with_visuals == len(requested_assets) and assets_with_visuals > 0
        if not validation_ready:
            observation_status = "failed"
            observation_status_reason = "Validation has errors, waivers, or unknowns; observation bundles cannot pass without validation-ready assets."
        elif failed_visuals:
            observation_status = "failed"
            observation_status_reason = f"{len(failed_visuals)} visual evidence item(s) failed to render."
        elif not all_assets_have_visuals:
            observation_status = "failed"
            observation_status_reason = f"{assets_with_visuals} of {len(requested_assets)} requested asset(s) produced rendered visual evidence."
        elif visual_warning_count > 0:
            observation_status = "observation_bundle_ready_with_warnings"
            observation_status_reason = f"All requested assets produced rendered visual evidence, with {visual_warning_count} warning visual(s)."
        else:
            observation_status = "observation_bundle_ready"
            observation_status_reason = "Validation passed and every requested asset produced rendered visual evidence."

        report = {
            "schema_version": "1.0.0",
            "mode": "observe",
            "runtime": "live_unreal_editor_python",
            "status": observation_status,
            "status_reason": observation_status_reason,
            "validation": {
                "schema_version": "1.0.0",
                "mode": "validate",
                "runtime": "live_unreal_editor_python",
                "unknown_is_pass": False,
                "status": "passed" if validation_ready else "failed",
                "ready": validation_ready,
                "error_count": error_count,
                "warning_count": warning_count,
                "waiver_required_count": waiver_required_count,
                "global_issues": global_issues,
                "assets": validation_assets,
                "root_packages": sorted(set(root_packages)),
                "dependency_packages": sorted(set(dependency_packages)),
            },
            "observation_output_dir": output_dir,
            "thumbnail_images": [],
            "thumbnail_image_count": 0,
            "thumbnail_rendered_count": 0,
            "visual_images": visual_images,
            "visual_image_count": len(visual_images),
            "visual_rendered_count": visual_rendered_count,
            "visual_warning_count": visual_warning_count,
            "visual_failed_count": len(failed_visuals),
            "assets_with_visuals": assets_with_visuals,
            "visual_status": ("rendered_with_warnings" if visual_warning_count > 0 else "rendered") if all_assets_have_visuals and not failed_visuals else ("failed" if failed_visuals and visual_rendered_count == 0 else "partial"),
            "visual_reason": "Live editor observation uses the CodexAssetAutomation C++ bridge for material graph diagrams, UE material thumbnail previews, material preview-scene renders, material instance override/parent preview comparison diagrams, Niagara emitter/renderer/material/spawn/bounds summary diagrams plus direct 24fps Niagara preview-scene frames through UNiagaraComponent and USceneCaptureComponent2D, UMG FWidgetRenderer Widget Blueprint rendered previews, live Slate virtual-window controller navigation traversal, a quarantined/manual-opt-in PIE gameplay-viewport Widget Blueprint input probe, AnimSequence editor thumbnail renders, explicit start/mid/end animation preview-scene frames through a real USkeletalMeshComponent single-node playback path, Actor Blueprint assembled preview-scene renders through a generated actor instance, and opt-in SoundWave UAudioComponent playback probes when the editor is launched without -NoSound. Other non-editor-only observation views remain covered by commandlet observe.",
            "required_visual_views": [
                "front",
                "back",
                "left",
                "right",
                "top",
                "bottom",
                "three_quarter",
                "wireframe",
                "collision",
                "uv",
                "material_graph",
                "material_instance_parameters",
                "material_preview_thumbnail",
                "material_preview_scene_render",
                "material_instance_parent_preview_comparison",
                "niagara_system_summary",
                "niagara_emitters_renderers_spawn",
                "niagara_lit_preview_scene_frame",
                "animation_editor_thumbnail_render",
                "animation_lit_preview_scene_frame",
                "sound_live_playback_probe",
                "widget_render_1280x720",
                "widget_render_1920x1080",
                "actor_blueprint_lit_preview_scene",
            ],
            "widget_asset_count": len(widget_assets),
            "material_asset_count": len(material_assets),
            "niagara_asset_count": len(niagara_assets),
            "animation_asset_count": len(animation_assets),
            "audio_asset_count": len(audio_assets),
            "actor_blueprint_asset_count": len(actor_blueprint_assets),
            "enable_audio_playback": bool(request.get("enable_audio_playback")),
        }
        write_report(report)
    except Exception:
        write_report({
            "schema_version": "1.0.0",
            "mode": "observe",
            "runtime": "live_unreal_editor_python",
            "status": "failed",
            "error": traceback.format_exc(),
        })
        raise


main()