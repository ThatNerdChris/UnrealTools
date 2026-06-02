import json
import os
import time
import traceback

import unreal

BRIDGE_DIR = os.path.join(unreal.Paths.project_saved_dir(), "CodexUe5EditorBridge")
PENDING_REQUEST_PATH = os.path.join(BRIDGE_DIR, "pending_request.txt")
STATUS_PATH = os.path.join(BRIDGE_DIR, "status.json")

def _is_commandlet_process():
    if os.environ.get("CODEX_UE5_COMMANDLET") == "1":
        return True
    try:
        command_line = str(unreal.SystemLibrary.get_command_line()).lower()
    except Exception:
        command_line = ""
    return "-run=" in command_line or "pythonscriptcommandlet" in command_line or "-allowcommandletrendering" in command_line

def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())

def _write_json(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=2)

def _normalize_path(path):
    return os.path.abspath(str(path or "")).replace("\\", "/").rstrip("/").lower()

def _project_file_path():
    for name in ("get_project_file_path", "project_file_path"):
        getter = getattr(unreal.Paths, name, None)
        if getter is None:
            continue
        try:
            value = getter() if callable(getter) else getter
            if value:
                return str(value)
        except Exception:
            pass
    return ""

def _current_project_identity():
    project_dir = str(unreal.Paths.project_dir())
    project_file = _project_file_path()
    return {
        "projectDir": project_dir,
        "projectFile": project_file,
        "projectName": os.path.splitext(os.path.basename(project_file))[0] if project_file else os.path.basename(project_dir.rstrip("/\\")),
    }

def _write_bridge_status(status, extra=None):
    identity = _current_project_identity()
    payload = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_editor_bridge_status",
        "status": status,
        "bridgeReady": status == "ready",
        "createdUtc": _utc_now(),
        "projectDir": identity["projectDir"],
        "projectFile": identity["projectFile"],
        "projectName": identity["projectName"],
        "source": "inside_unreal_editor",
    }
    if extra:
        payload.update(extra)
    _write_json(STATUS_PATH, payload)
    return payload

def _expected_project_dir(request):
    expected = str(request.get("project") or request.get("projectFile") or "")
    if not expected:
        return ""
    if expected.lower().endswith(".uproject"):
        return os.path.dirname(expected)
    return expected

def _request_project_matches_loaded_project(request):
    expected_dir = _expected_project_dir(request)
    if not expected_dir:
        return True
    current = _current_project_identity()
    if _normalize_path(current.get("projectDir")) == _normalize_path(expected_dir):
        return True
    expected_project = str(request.get("project") or request.get("projectFile") or "")
    current_project = current.get("projectFile") or ""
    return bool(expected_project and current_project and _normalize_path(current_project) == _normalize_path(expected_project))

def _fail_wrong_project(request_path, request):
    report_path = request.get("reportPath") or request.get("report_path")
    identity = _current_project_identity()
    report = {
        "schemaVersion": "1.0.0",
        "mode": request.get("mode") or "ue5_editor_bridge_request",
        "status": "failed",
        "createdUtc": _utc_now(),
        "requestPath": request_path,
        "project": request.get("project"),
        "projectDir": identity["projectDir"],
        "projectFile": identity["projectFile"],
        "issues": [{
            "severity": "error",
            "code": "ue5.bridge.wrong_project",
            "message": "Unreal is loaded on a different project; command was not executed.",
        }],
    }
    if report_path:
        _write_json(report_path, report)
    _write_bridge_status("wrong_project", {"lastRejectedRequestPath": request_path})
    return report

def _run_ready_probe(request_path, request):
    if not _request_project_matches_loaded_project(request):
        return _fail_wrong_project(request_path, request)
    report_path = request["reportPath"]
    status = _write_bridge_status("ready", {"lastReadyProbeRequestPath": request_path})
    report = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_bridge_ready_probe",
        "status": "passed",
        "createdUtc": _utc_now(),
        "requestPath": request_path,
        "reportPath": report_path,
        "project": request.get("project"),
        "projectDir": status["projectDir"],
        "projectFile": status["projectFile"],
        "bridgeReadyEvent": status,
    }
    _write_json(report_path, report)
    return report

def _load_asset(asset_path):
    try:
        return unreal.EditorAssetLibrary.load_asset(asset_path)
    except Exception:
        return unreal.load_asset(asset_path)

def _asset_class_name(asset):
    try:
        return asset.get_class().get_name()
    except Exception:
        return type(asset).__name__

def _asset_path_name(asset):
    try:
        return asset.get_path_name()
    except Exception:
        return str(asset)

def _try_set_label(actor, label):
    try:
        actor.set_actor_label(label)
    except Exception:
        pass

def _clear_existing_preview_actors(report):
    try:
        actors = unreal.EditorLevelLibrary.get_all_level_actors()
    except Exception as exc:
        report.setdefault("issues", []).append({
            "severity": "warning",
            "code": "ue5.inspect.preview_actor_scan_failed",
            "message": str(exc),
        })
        return
    removed = 0
    for actor in actors:
        try:
            label = actor.get_actor_label()
        except Exception:
            label = ""
        if label.startswith("CodexUE5Inspect_"):
            try:
                unreal.EditorLevelLibrary.destroy_actor(actor)
                removed += 1
            except Exception as exc:
                report.setdefault("issues", []).append({
                    "severity": "warning",
                    "code": "ue5.inspect.preview_actor_destroy_failed",
                    "actor": label,
                    "message": str(exc),
                })
    report["previousPreviewActorsRemoved"] = removed

def _set_material_on_actor(actor, material):
    for attr_name in ("static_mesh_component", "StaticMeshComponent"):
        try:
            component = getattr(actor, attr_name)
            if component:
                component.set_material(0, material)
                return True
        except Exception:
            pass
    try:
        components = actor.get_components_by_class(unreal.StaticMeshComponent)
        if components:
            components[0].set_material(0, material)
            return True
    except Exception:
        pass
    return False

def _set_skeletal_mesh(actor, mesh):
    component = None
    for attr_name in ("skeletal_mesh_component", "SkeletalMeshComponent"):
        try:
            component = getattr(actor, attr_name)
            if component:
                break
        except Exception:
            component = None
    if component is None:
        try:
            components = actor.get_components_by_class(unreal.SkeletalMeshComponent)
            component = components[0] if components else None
        except Exception:
            component = None
    if component is None:
        return False
    for method_name in ("set_skeletal_mesh_asset", "set_skeletal_mesh"):
        try:
            getattr(component, method_name)(mesh)
            return True
        except Exception:
            pass
    try:
        component.set_editor_property("skeletal_mesh_asset", mesh)
        return True
    except Exception:
        return False

def _set_niagara_system(actor, system):
    component = None
    for attr_name in ("niagara_component", "NiagaraComponent"):
        try:
            component = getattr(actor, attr_name)
            if component:
                break
        except Exception:
            component = None
    if component is None:
        try:
            components = actor.get_components_by_class(unreal.NiagaraComponent)
            component = components[0] if components else None
        except Exception:
            component = None
    if component is None:
        return False
    for method_name in ("set_asset", "set_niagara_system"):
        try:
            getattr(component, method_name)(system)
            return True
        except Exception:
            pass
    try:
        component.set_editor_property("asset", system)
        return True
    except Exception:
        return False

def _set_sound(actor, sound):
    component = None
    for attr_name in ("audio_component", "AudioComponent"):
        try:
            component = getattr(actor, attr_name)
            if component:
                break
        except Exception:
            component = None
    if component is None:
        try:
            components = actor.get_components_by_class(unreal.AudioComponent)
            component = components[0] if components else None
        except Exception:
            component = None
    if component is None:
        return False
    try:
        component.set_sound(sound)
        return True
    except Exception:
        try:
            component.set_editor_property("sound", sound)
            return True
        except Exception:
            return False

def _spawn_actor_from_class(class_obj, location, rotation):
    return unreal.EditorLevelLibrary.spawn_actor_from_class(class_obj, location, rotation)

def _spawn_actor_from_object(asset, location, rotation):
    return unreal.EditorLevelLibrary.spawn_actor_from_object(asset, location, rotation)

def _arrange_preview_actors(loaded_assets, report, observation_dir=None):
    if not loaded_assets:
        return
    _clear_existing_preview_actors(report)
    sphere = _load_asset("/Engine/BasicShapes/Sphere.Sphere")
    cube = _load_asset("/Engine/BasicShapes/Cube.Cube")
    spawned = []
    columns = 4
    spacing = 300.0
    for index, item in enumerate(loaded_assets):
        asset = item["asset"]
        asset_path = item["assetPath"]
        class_name = item["className"]
        x = (index % columns) * spacing
        y = (index // columns) * spacing
        location = unreal.Vector(x, y, 90.0)
        rotation = unreal.Rotator(0.0, 0.0, 0.0)
        preview = {
            "assetPath": asset_path,
            "className": class_name,
            "status": "opened_only",
        }
        try:
            actor = None
            if class_name == "StaticMesh":
                actor = _spawn_actor_from_object(asset, location, rotation)
                preview["status"] = "spawned_static_mesh"
            elif class_name == "SkeletalMesh":
                actor = _spawn_actor_from_class(unreal.SkeletalMeshActor, location, rotation)
                preview["status"] = "spawned_skeletal_mesh" if _set_skeletal_mesh(actor, asset) else "spawned_skeletal_actor_without_mesh_assignment"
            elif class_name in ("Material", "MaterialInstanceConstant", "MaterialInstance"):
                if sphere is None:
                    raise RuntimeError("Engine sphere mesh was not available for material preview.")
                actor = _spawn_actor_from_object(sphere, location, rotation)
                preview["status"] = "spawned_material_preview" if _set_material_on_actor(actor, asset) else "spawned_material_preview_without_assignment"
            elif class_name == "NiagaraSystem":
                preview["status"] = "native_cpp_niagara_visual_evidence_requested"
                preview["actorPlacement"] = "not_required_native_visual_evidence"
                preview["reason"] = "Niagara visible inspection is represented by native C++ bridge visual evidence instead of bootstrap-time NiagaraComponent.SetAsset."
                try:
                    if not observation_dir:
                        raise RuntimeError("observation_dir is required for native Niagara visual evidence.")
                    evidence = _render_niagara_evidence(asset, observation_dir)
                except Exception as evidence_exc:
                    evidence = {
                        "domain": "niagara_vfx",
                        "asset_path": asset_path,
                        "status": "failed",
                        "reason": str(evidence_exc),
                        "traceback": traceback.format_exc(),
                        "visual_images": [],
                        "visual_image_count": 0,
                        "visual_rendered_count": 0,
                    }
                preview["nativeVisualEvidence"] = evidence
                report.setdefault("nativeNiagaraEvidence", []).append(evidence)
                if _niagara_evidence_is_rendered(evidence) and _niagara_evidence_has_content(evidence):
                    preview["status"] = "native_cpp_niagara_visual_evidence_rendered"
                    preview["visualEvidenceStatus"] = evidence.get("status")
                elif _niagara_evidence_is_rendered(evidence):
                    preview["status"] = "native_cpp_niagara_visual_evidence_empty"
                    preview["visualEvidenceStatus"] = evidence.get("status")
                    report.setdefault("issues", []).append({
                        "severity": "error",
                        "code": "ue5.inspect.niagara_native_visual_evidence_empty",
                        "assetPath": asset_path,
                        "message": "Native Niagara visual evidence rendered but did not prove a non-empty emitter/renderer/material/spawn setup plus direct rendered 24fps preview frames with motion.",
                    })
                else:
                    preview["status"] = "native_cpp_niagara_visual_evidence_failed"
                    message = evidence.get("reason") if isinstance(evidence, dict) else "Native Niagara evidence did not render."
                    report.setdefault("issues", []).append({
                        "severity": "error",
                        "code": "ue5.inspect.niagara_native_visual_evidence_failed",
                        "assetPath": asset_path,
                        "message": message or "Native Niagara evidence did not render.",
                    })
                if preview["status"] != "native_cpp_niagara_visual_evidence_rendered":
                    try:
                        actor = _spawn_actor_from_object(asset, location, rotation)
                        preview["actorPlacement"] = "spawned_niagara_actor_from_asset_for_viewport_review"
                        preview["viewportReviewStatus"] = "spawned"
                    except Exception as spawn_exc:
                        preview["viewportReviewStatus"] = "spawn_failed"
                        preview["viewportReviewError"] = str(spawn_exc)
            elif class_name in ("SoundWave", "SoundCue", "MetaSoundSource") and hasattr(unreal, "AmbientSound"):
                actor = _spawn_actor_from_class(unreal.AmbientSound, location, rotation)
                preview["status"] = "spawned_ambient_sound" if _set_sound(actor, asset) else "spawned_ambient_sound_without_assignment"
            elif cube is not None and class_name in ("Texture2D", "TextureCube"):
                actor = _spawn_actor_from_object(cube, location, rotation)
                preview["status"] = "spawned_texture_placeholder"
            if actor is not None:
                label = "CodexUE5Inspect_{0}_{1}".format(index + 1, os.path.basename(asset_path).replace(".", "_"))
                _try_set_label(actor, label)
                preview["actorLabel"] = label
        except Exception as exc:
            preview["status"] = "preview_failed"
            preview["error"] = str(exc)
            preview["traceback"] = traceback.format_exc()
            report.setdefault("issues", []).append({
                "severity": "warning",
                "code": "ue5.inspect.preview_actor_failed",
                "assetPath": asset_path,
                "message": str(exc),
            })
        spawned.append(preview)
    report["previewActors"] = spawned
    try:
        camera_location = unreal.Vector(450.0, -1000.0, 420.0)
        camera_rotation = unreal.Rotator(pitch=-22.0, yaw=90.0, roll=0.0)
        unreal.EditorLevelLibrary.set_level_viewport_camera_info(camera_location, camera_rotation)
        report["viewportCamera"] = {
            "location": [camera_location.x, camera_location.y, camera_location.z],
            "rotation": [camera_rotation.pitch, camera_rotation.yaw, camera_rotation.roll],
        }
    except Exception as exc:
        report.setdefault("issues", []).append({
            "severity": "warning",
            "code": "ue5.inspect.viewport_camera_failed",
            "message": str(exc),
        })

def _open_asset_editors(assets, report):
    if not assets:
        return
    filtered_assets = []
    native_visual_assets = []
    for asset in assets:
        class_name = _asset_class_name(asset)
        if class_name == "NiagaraSystem":
            asset_path = _asset_path_name(asset)
            native_visual_assets.append({
                "assetPath": asset_path,
                "className": class_name,
                "status": "covered_by_native_visual_evidence",
                "reason": "Niagara editor review is represented by native C++ bridge evidence in this visible inspection report.",
            })
        else:
            filtered_assets.append(asset)
    if native_visual_assets:
        report["nativeVisualEvidenceAssetEditors"] = native_visual_assets
    assets = filtered_assets
    if not assets:
        return
    if not hasattr(unreal, "AssetEditorSubsystem"):
        report.setdefault("issues", []).append({
            "severity": "warning",
            "code": "ue5.inspect.asset_editor_subsystem_missing",
            "message": "AssetEditorSubsystem was not exposed to Python.",
        })
        return
    try:
        subsystem = unreal.get_editor_subsystem(unreal.AssetEditorSubsystem)
        closed = []
        for asset in assets:
            try:
                subsystem.close_all_editors_for_asset(asset)
                closed.append(_asset_path_name(asset))
            except Exception:
                pass
        if closed:
            report["closedExistingAssetEditorsBeforeOpen"] = closed
        subsystem.open_editor_for_assets(assets)
        report["openedAssetEditors"] = [_asset_path_name(asset) for asset in assets]
    except Exception as bulk_exc:
        opened = []
        for asset in assets:
            try:
                subsystem.open_editor_for_asset(asset)
                opened.append(_asset_path_name(asset))
            except Exception as exc:
                report.setdefault("issues", []).append({
                    "severity": "error",
                    "code": "ue5.inspect.open_asset_editor_failed",
                    "assetPath": _asset_path_name(asset),
                    "message": str(exc),
                })
        report["openedAssetEditors"] = opened
        if not opened:
            report.setdefault("issues", []).append({
                "severity": "error",
                "code": "ue5.inspect.open_asset_editors_bulk_failed",
                "message": str(bulk_exc),
            })

def _sync_content_browser(asset_paths, assets, report):
    if not asset_paths:
        return
    if _is_commandlet_process():
        report["contentBrowserSync"] = {
            "status": "skipped_commandlet_no_slate",
            "assetPaths": asset_paths,
        }
        return
    try:
        unreal.EditorAssetLibrary.sync_browser_to_objects(asset_paths)
        report["contentBrowserSync"] = {
            "status": "synced_by_path",
            "assetPaths": asset_paths,
        }
        return
    except Exception:
        pass
    try:
        unreal.EditorUtilityLibrary.sync_browser_to_objects(assets)
        report["contentBrowserSync"] = {
            "status": "synced_by_object",
            "assetPaths": asset_paths,
        }
    except Exception as exc:
        report.setdefault("issues", []).append({
            "severity": "warning",
            "code": "ue5.inspect.content_browser_sync_failed",
            "message": str(exc),
        })

def _add_issue(report, severity, code, message, **extra):
    issue = {
        "severity": severity,
        "code": code,
        "message": message,
    }
    issue.update(extra)
    report.setdefault("issues", []).append(issue)

def _asset_folder_and_name(asset_path):
    if not isinstance(asset_path, str) or not asset_path.startswith("/Game/") or asset_path.endswith("/"):
        raise RuntimeError("materialPath must be a /Game/... asset path")
    folder, name = asset_path.rsplit("/", 1)
    if not folder or not name:
        raise RuntimeError("materialPath must include a folder and asset name")
    return folder, name

def _set_editor_property_any(obj, names, value):
    errors = []
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return name
        except Exception as exc:
            errors.append("{0}: {1}".format(name, exc))
    raise RuntimeError("; ".join(errors))

def _try_set_editor_property_any(obj, names, value):
    try:
        return _set_editor_property_any(obj, names, value)
    except Exception:
        return None

def _material_property(enum_name):
    candidates = [enum_name]
    if not enum_name.startswith("MP_"):
        candidates.append("MP_" + enum_name)
    for candidate in candidates:
        if hasattr(unreal.MaterialProperty, candidate):
            return getattr(unreal.MaterialProperty, candidate)
    raise RuntimeError("MaterialProperty enum not found: {0}".format(enum_name))

def _save_asset(asset_path, asset):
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
        raise RuntimeError("failed to save {0}".format(asset_path))

def _production_material_palette(style):
    normalized = str(style or "hero-sci-fi-panel").lower()
    palettes = {
        "hero-sci-fi-panel": {
            "display_name": "Layered sci-fi hero panel",
            "base_deep": [0.018, 0.026, 0.032, 1.0],
            "base_mid": [0.12, 0.16, 0.18, 1.0],
            "edge": [0.85, 0.62, 0.28, 1.0],
            "accent": [0.02, 0.55, 0.95, 1.0],
            "emissive": [0.00, 0.25, 0.55, 1.0],
            "rough_low": 0.22,
            "rough_high": 0.84,
            "metallic": 0.72,
            "specular": 0.62,
            "relief": 0.08,
            "emissive_strength": 1.75,
        },
        "oxidized-copper": {
            "display_name": "Oxidized copper and worn bronze",
            "base_deep": [0.035, 0.13, 0.11, 1.0],
            "base_mid": [0.33, 0.17, 0.07, 1.0],
            "edge": [0.92, 0.67, 0.32, 1.0],
            "accent": [0.00, 0.78, 0.64, 1.0],
            "emissive": [0.00, 0.10, 0.07, 1.0],
            "rough_low": 0.28,
            "rough_high": 0.91,
            "metallic": 0.84,
            "specular": 0.55,
            "relief": 0.06,
            "emissive_strength": 0.65,
        },
        "opal-ceramic": {
            "display_name": "Pearlescent opal ceramic",
            "base_deep": [0.43, 0.52, 0.58, 1.0],
            "base_mid": [0.88, 0.92, 0.88, 1.0],
            "edge": [0.98, 0.56, 0.76, 1.0],
            "accent": [0.08, 0.68, 0.82, 1.0],
            "emissive": [0.16, 0.08, 0.28, 1.0],
            "rough_low": 0.18,
            "rough_high": 0.62,
            "metallic": 0.0,
            "specular": 0.86,
            "relief": 0.045,
            "emissive_strength": 0.55,
        },
        "animated-subsurface-car-paint": {
            "display_name": "Animated layered subsurface magenta vehicle paint",
            "base_deep": [0.030, 0.000, 0.16, 1.0],
            "base_mid": [0.38, 0.000, 0.62, 1.0],
            "edge": [0.88, 0.04, 0.74, 1.0],
            "accent": [0.10, 0.70, 0.92, 1.0],
            "emissive": [0.24, 0.00, 0.26, 1.0],
            "subsurface": [0.62, 0.00, 0.44, 1.0],
            "rough_low": 0.16,
            "rough_high": 0.56,
            "metallic": 0.04,
            "specular": 0.68,
            "relief": 0.035,
            "emissive_strength": 0.24,
            "output_base_color_gain": 0.84,
            "output_emissive_gain": 0.26,
            "output_relief_gain": 0.42,
            "animation_speed": 0.62,
        },
    }
    if normalized == "animated-subsurface-layered-paint":
        normalized = "animated-subsurface-car-paint"
    return palettes.get(normalized, palettes["hero-sci-fi-panel"])

def _linear_color(values):
    padded = list(values)
    while len(padded) < 4:
        padded.append(1.0)
    return unreal.LinearColor(float(padded[0]), float(padded[1]), float(padded[2]), float(padded[3]))

def _create_material_expression(material, class_name, x, y, label, group, nodes, node_lookup, report, required=True):
    cls = getattr(unreal, class_name, None)
    if cls is None:
        message = "Unreal Python class is unavailable: {0}".format(class_name)
        if required:
            raise RuntimeError(message)
        _add_issue(report, "warning", "material.expression_class_missing", message, className=class_name)
        return None
    expr = unreal.MaterialEditingLibrary.create_material_expression(material, cls, int(x), int(y))
    if expr is None:
        message = "Failed to create material expression: {0}".format(class_name)
        if required:
            raise RuntimeError(message)
        _add_issue(report, "warning", "material.expression_create_failed", message, className=class_name)
        return None
    _try_set_editor_property_any(expr, ["desc"], label)
    _try_set_editor_property_any(expr, ["material_expression_editor_x"], int(x))
    _try_set_editor_property_any(expr, ["material_expression_editor_y"], int(y))
    node = {
        "name": label,
        "class": class_name,
        "group": group,
        "editor_x": int(x),
        "editor_y": int(y),
        "object_path": _asset_path_name(expr),
    }
    nodes.append(node)
    node_lookup[id(expr)] = node
    return expr

def _create_material_comment(material, x, y, width, height, text, nodes, node_lookup, report):
    comment = _create_material_expression(
        material,
        "MaterialExpressionComment",
        x,
        y,
        text,
        "graph_comments",
        nodes,
        node_lookup,
        report,
        required=False)
    if comment is None:
        return None
    _try_set_editor_property_any(comment, ["text"], text)
    _try_set_editor_property_any(comment, ["size_x"], int(width))
    _try_set_editor_property_any(comment, ["size_y"], int(height))
    node_lookup[id(comment)]["comment_size"] = [int(width), int(height)]
    return comment

def _scalar_parameter(material, x, y, name, default_value, group, nodes, node_lookup, report):
    expr = _create_material_expression(material, "MaterialExpressionScalarParameter", x, y, name, group, nodes, node_lookup, report)
    _set_editor_property_any(expr, ["parameter_name"], name)
    _set_editor_property_any(expr, ["default_value"], float(default_value))
    return expr

def _vector_parameter(material, x, y, name, values, group, nodes, node_lookup, report):
    expr = _create_material_expression(material, "MaterialExpressionVectorParameter", x, y, name, group, nodes, node_lookup, report)
    _set_editor_property_any(expr, ["parameter_name"], name)
    _set_editor_property_any(expr, ["default_value"], _linear_color(values))
    return expr

def _noise_expression(material, x, y, name, scale, levels, group, nodes, node_lookup, report):
    expr = _create_material_expression(material, "MaterialExpressionNoise", x, y, name, group, nodes, node_lookup, report)
    _try_set_editor_property_any(expr, ["scale"], float(scale))
    _try_set_editor_property_any(expr, ["levels"], int(levels))
    _try_set_editor_property_any(expr, ["quality"], 3)
    _try_set_editor_property_any(expr, ["output_min"], 0.0)
    _try_set_editor_property_any(expr, ["output_max"], 1.0)
    return expr

def _constant_expression(material, x, y, name, value, group, nodes, node_lookup, report):
    expr = _create_material_expression(material, "MaterialExpressionConstant", x, y, name, group, nodes, node_lookup, report)
    _set_editor_property_any(expr, ["r"], float(value))
    return expr

def _component_mask_expression(material, x, y, name, r, g, b, a, group, nodes, node_lookup, report):
    expr = _create_material_expression(material, "MaterialExpressionComponentMask", x, y, name, group, nodes, node_lookup, report)
    _set_editor_property_any(expr, ["r", "R"], bool(r))
    _set_editor_property_any(expr, ["g", "G"], bool(g))
    _set_editor_property_any(expr, ["b", "B"], bool(b))
    _set_editor_property_any(expr, ["a", "A"], bool(a))
    return expr

def _sine_expression(material, x, y, name, group, nodes, node_lookup, report):
    expr = _create_material_expression(material, "MaterialExpressionSine", x, y, name, group, nodes, node_lookup, report)
    _try_set_editor_property_any(expr, ["period"], 1.0)
    return expr

def _abs_expression(material, x, y, name, group, nodes, node_lookup, report):
    return _create_material_expression(material, "MaterialExpressionAbs", x, y, name, group, nodes, node_lookup, report)

def _connect_expr(source, source_output, target, target_input, edges, node_lookup, report, required=True):
    aliases = {
        "A": ["A", ""],
        "B": ["B", ""],
        "Alpha": ["Alpha", ""],
        "Base": ["Base", ""],
        "Exp": ["Exp", "Exponent", "B", ""],
        "Input": ["Input", "In", ""],
        "Position": ["Position", "Coordinates", "UVs", ""],
    }
    candidates = aliases.get(target_input, [target_input])
    errors = []
    for candidate in candidates:
        try:
            ok = unreal.MaterialEditingLibrary.connect_material_expressions(source, source_output or "", target, candidate)
            if ok is False:
                raise RuntimeError("MaterialEditingLibrary returned false")
            from_node = node_lookup.get(id(source), {})
            to_node = node_lookup.get(id(target), {})
            edges.append({
                "from": from_node.get("name", _asset_path_name(source)),
                "to": to_node.get("name", _asset_path_name(target)),
                "input": candidate,
                "requested_input": target_input,
                "from_x": from_node.get("editor_x"),
                "to_x": to_node.get("editor_x"),
            })
            return True
        except Exception as exc:
            errors.append("{0}: {1}".format(candidate, exc))
    severity = "error" if required else "warning"
    _add_issue(
        report,
        severity,
        "material.graph_connect_failed",
        "; ".join(errors),
        source=_asset_path_name(source),
        target=_asset_path_name(target),
        targetInput=target_input)
    if required:
        raise RuntimeError("failed to connect material expressions: {0}".format("; ".join(errors)))
    return False

def _connect_property(source, source_output, property_name, edges, node_lookup, report, required=True):
    try:
        unreal.MaterialEditingLibrary.connect_material_property(source, source_output or "", _material_property(property_name))
        from_node = node_lookup.get(id(source), {})
        edges.append({
            "from": from_node.get("name", _asset_path_name(source)),
            "to": "Material.{0}".format(property_name),
            "input": property_name,
            "from_x": from_node.get("editor_x"),
            "to_x": 120,
            "root": True,
        })
        return True
    except Exception as exc:
        severity = "error" if required else "warning"
        _add_issue(report, severity, "material.root_connect_failed", str(exc), property=property_name)
        if required:
            raise
        return False

def _evaluate_production_material_layout(nodes, edges):
    expression_nodes = [node for node in nodes if node.get("class") != "MaterialExpressionComment"]
    group_counts = {}
    for node in expression_nodes:
        group = node.get("group") or "ungrouped"
        group_counts[group] = group_counts.get(group, 0) + 1

    overlaps = []
    min_dx = 205
    min_dy = 92
    for index, left in enumerate(expression_nodes):
        for right in expression_nodes[index + 1:]:
            if abs(int(left["editor_x"]) - int(right["editor_x"])) < min_dx and abs(int(left["editor_y"]) - int(right["editor_y"])) < min_dy:
                overlaps.append({
                    "a": left["name"],
                    "b": right["name"],
                })

    backwards_edges = [
        edge for edge in edges
        if edge.get("from_x") is not None
        and edge.get("to_x") is not None
        and int(edge["from_x"]) > int(edge["to_x"]) + 40
    ]
    columns = sorted(set(int(node["editor_x"]) for node in expression_nodes))
    required_groups = [
        "01_controls",
        "02_coordinates",
        "03_procedural_masks",
        "04_surface_composition",
        "05_outputs",
    ]
    missing_groups = [group for group in required_groups if group_counts.get(group, 0) == 0]
    passed = (
        len(expression_nodes) >= 32
        and len(columns) >= 5
        and not overlaps
        and not backwards_edges
        and not missing_groups
    )
    return {
        "status": "passed" if passed else "failed",
        "node_count": len(expression_nodes),
        "edge_count": len(edges),
        "column_count": len(columns),
        "columns": columns,
        "group_counts": group_counts,
        "overlap_count": len(overlaps),
        "overlaps": overlaps[:12],
        "backwards_edge_count": len(backwards_edges),
        "backwards_edges": backwards_edges[:12],
        "missing_groups": missing_groups,
        "rules": {
            "minimum_expression_nodes": 32,
            "minimum_columns": 5,
            "overlap_threshold": [min_dx, min_dy],
            "left_to_right_edges_required": True,
        },
    }

def _parse_bridge_report(report_text, domain, asset_path):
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

def _build_material_domain_report(asset):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "build_material_report_json"):
        return {
            "domain": "materials",
            "asset_path": _asset_path_name(asset) if asset else "",
            "status": "unknown",
            "reason": "CodexAssetAutomationBPLibrary.build_material_report_json is unavailable",
        }
    return _parse_bridge_report(bridge.build_material_report_json(asset), "materials", _asset_path_name(asset))

def _render_material_evidence(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    if bridge is None or not hasattr(bridge, "render_material_observation_images_json"):
        return {
            "status": "failed",
            "visual_images": [{
                "kind": "material_graph_summary",
                "asset": _asset_path_name(asset) if asset else "",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_material_observation_images_json is unavailable",
            }],
        }
    return _parse_bridge_report(
        bridge.render_material_observation_images_json(asset, output_dir),
        "materials",
        _asset_path_name(asset))

def _render_niagara_evidence(asset, output_dir):
    bridge = getattr(unreal, "CodexAssetAutomationBPLibrary", None)
    asset_path = _asset_path_name(asset) if asset else ""
    if bridge is None or not hasattr(bridge, "render_niagara_observation_images_json"):
        return {
            "domain": "niagara_vfx",
            "asset_path": asset_path,
            "status": "failed",
            "reason": "CodexAssetAutomationBPLibrary.render_niagara_observation_images_json is unavailable",
            "visual_images": [{
                "kind": "niagara_system_summary",
                "asset": asset_path,
                "view": "emitters_renderers_spawn",
                "status": "failed",
                "reason": "CodexAssetAutomationBPLibrary.render_niagara_observation_images_json is unavailable",
            }],
            "visual_image_count": 1,
            "visual_rendered_count": 0,
        }
    return _parse_bridge_report(
        bridge.render_niagara_observation_images_json(asset, output_dir),
        "niagara_vfx",
        asset_path)

def _is_rendered_visual(image):
    return isinstance(image, dict) and image.get("status") in ("rendered", "rendered_with_warnings")

def _rendered_visual_count(report):
    if not isinstance(report, dict):
        return 0
    try:
        return int(report.get("visual_rendered_count") or 0)
    except Exception:
        return 0

def _niagara_evidence_is_rendered(evidence):
    if not isinstance(evidence, dict):
        return False
    if evidence.get("status") not in ("rendered", "rendered_with_warnings"):
        return False
    if _rendered_visual_count(evidence) > 0:
        return True
    for image in evidence.get("visual_images") or []:
        if _is_rendered_visual(image):
            return True
    return False

def _numeric_visual_field(image, key):
    try:
        return float(image.get(key) or 0.0)
    except Exception:
        return 0.0

def _niagara_image_has_non_empty_content(image):
    if not isinstance(image, dict):
        return False
    if image.get("kind") != "niagara_system_summary":
        return False
    if image.get("status") not in ("rendered", "rendered_with_warnings"):
        return False
    has_emitter = (
        _numeric_visual_field(image, "emitter_count") > 0
        or _numeric_visual_field(image, "enabled_emitter_count") > 0
        or _numeric_visual_field(image, "stateless_emitter_count") > 0
        or _numeric_visual_field(image, "stateful_emitter_count") > 0
        or _numeric_visual_field(image, "inner_niagara_emitter_count") > 0
        or _numeric_visual_field(image, "inner_stateless_emitter_count") > 0
    )
    has_renderer = _numeric_visual_field(image, "renderer_count") > 0 or _numeric_visual_field(image, "inner_renderer_count") > 0
    has_material = _numeric_visual_field(image, "material_count") > 0
    has_spawn = _numeric_visual_field(image, "spawn_parameter_count") > 0 and _numeric_visual_field(image, "aggregate_spawn_rate") > 0
    has_bounds = image.get("fixed_bounds_valid") is True
    has_mismatch = image.get("zero_handle_inner_emitter_mismatch") is True
    return has_emitter and has_renderer and has_material and has_spawn and has_bounds and not has_mismatch

def _niagara_actual_visual_checked(evidence):
    if not isinstance(evidence, dict):
        return False
    actual = evidence.get("actual_visual")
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

def _niagara_evidence_has_content(evidence):
    if not isinstance(evidence, dict):
        return False
    has_non_empty_summary = False
    for image in evidence.get("visual_images") or []:
        if _niagara_image_has_non_empty_content(image):
            has_non_empty_summary = True
            break
    return has_non_empty_summary and _niagara_actual_visual_checked(evidence)

def _production_material_visual_quality(image):
    result = {
        "status": "missing",
        "passed": False,
        "reason": "material_preview_scene_render was not found",
    }
    if not isinstance(image, dict):
        return result
    try:
        red = float(image.get("average_red") or 0.0)
        green = float(image.get("average_green") or 0.0)
        blue = float(image.get("average_blue") or 0.0)
        luma_std = float(image.get("luma_std_dev") or 0.0)
    except Exception:
        result["status"] = "invalid"
        result["reason"] = "preview image did not expose numeric color statistics"
        return result
    colorfulness = max(red, green, blue) - min(red, green, blue)
    passed = colorfulness >= 8.0 and luma_std >= 18.0
    result.update({
        "status": "evaluated",
        "passed": passed,
        "average_red": red,
        "average_green": green,
        "average_blue": blue,
        "luma_std_dev": luma_std,
        "average_rgb_colorfulness": colorfulness,
        "minimum_average_rgb_colorfulness": 8.0,
        "minimum_luma_std_dev": 18.0,
        "reason": "passed" if passed else "preview is too close to a gray/default material render",
    })
    return result

def _production_material_preview_instance_path(material_path):
    folder, name = _asset_folder_and_name(material_path)
    preview_stem = name[2:] if name.startswith("M_") else name
    return "{0}/MI_{1}_Preview".format(folder, preview_stem)

def _production_material_preview_overrides(style):
    normalized = str(style or "hero-sci-fi-panel").lower()
    overrides = {
        "hero-sci-fi-panel": {
            "scalars": {
                "MacroScale": 6.0,
                "MicroDetailScale": 72.0,
                "AccentStripeScale": 24.0,
                "MicroPittingContrast": 5.0,
                "EdgeWearContrast": 4.4,
                "OutputBaseColorGain": 1.45,
                "OutputEmissiveGain": 0.85,
                "OutputReliefGain": 0.7,
            },
            "vectors": {},
        },
        "oxidized-copper": {
            "scalars": {
                "MacroScale": 5.4,
                "MicroDetailScale": 52.0,
                "AccentStripeScale": 18.0,
                "MicroPittingContrast": 4.8,
                "EdgeWearContrast": 4.25,
                "EmissiveStrength": 0.16,
                "OutputBaseColorGain": 1.5,
                "OutputEmissiveGain": 0.25,
                "OutputReliefGain": 0.65,
                "ReliefStrength": 0.042,
            },
            "vectors": {
                "BaseDeepColor": [0.02, 0.075, 0.062, 1.0],
                "BaseMidColor": [0.42, 0.21, 0.075, 1.0],
                "EdgeWearColor": [0.95, 0.72, 0.38, 1.0],
                "AccentLineColor": [0.0, 0.42, 0.34, 1.0],
                "EmissiveTint": [0.0, 0.035, 0.028, 1.0],
            },
        },
        "opal-ceramic": {
            "scalars": {
                "MacroScale": 4.8,
                "MicroDetailScale": 64.0,
                "AccentStripeScale": 15.0,
                "MicroPittingContrast": 3.6,
                "EdgeWearContrast": 3.2,
                "OutputBaseColorGain": 1.2,
                "OutputEmissiveGain": 0.45,
                "OutputReliefGain": 0.45,
            },
            "vectors": {},
        },
        "animated-subsurface-car-paint": {
            "scalars": {
                "MacroScale": 5.8,
                "MicroDetailScale": 88.0,
                "AccentStripeScale": 28.0,
                "MicroPittingContrast": 5.4,
                "EdgeWearContrast": 4.2,
                "AnimationSpeed": 0.86,
                "OutputBaseColorGain": 0.84,
                "OutputEmissiveGain": 0.26,
                "OutputReliefGain": 0.42,
            },
            "vectors": {
                "BaseDeepColor": [0.030, 0.0, 0.16, 1.0],
                "BaseMidColor": [0.38, 0.0, 0.62, 1.0],
                "EdgeWearColor": [0.88, 0.04, 0.74, 1.0],
                "AccentLineColor": [0.10, 0.70, 0.92, 1.0],
                "EmissiveTint": [0.24, 0.0, 0.26, 1.0],
                "SubsurfaceBloomTint": [0.62, 0.0, 0.44, 1.0],
            },
        },
    }
    if normalized == "animated-subsurface-layered-paint":
        normalized = "animated-subsurface-car-paint"
    return overrides.get(normalized, overrides["hero-sci-fi-panel"])

def _create_production_preview_instance(material, material_path, style, replace_existing, report):
    preview_path = _production_material_preview_instance_path(material_path)
    folder, name = _asset_folder_and_name(preview_path)
    if unreal.EditorAssetLibrary.does_asset_exist(preview_path):
        if not replace_existing:
            raise RuntimeError("preview material instance already exists: {0}".format(preview_path))
        if not unreal.EditorAssetLibrary.delete_asset(preview_path):
            raise RuntimeError("failed to delete existing preview material instance: {0}".format(preview_path))

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    instance = tools.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if instance is None:
        raise RuntimeError("failed to create preview material instance: {0}".format(preview_path))

    try:
        unreal.MaterialEditingLibrary.set_material_instance_parent(instance, material)
    except Exception:
        _set_editor_property_any(instance, ["parent"], material)

    overrides = _production_material_preview_overrides(style)
    scalar_overrides = overrides.get("scalars") or {}
    vector_overrides = overrides.get("vectors") or {}
    for key, value in scalar_overrides.items():
        unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(instance, key, float(value))
    for key, value in vector_overrides.items():
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(instance, key, _linear_color(value))

    try:
        instance.post_edit_change()
    except Exception:
        pass
    _save_asset(preview_path, instance)
    report["previewMaterialPath"] = preview_path
    report["previewMaterialInstance"] = {
        "assetPath": preview_path,
        "parent": material_path,
        "className": _asset_class_name(instance),
        "scalarParameterOverrideCount": len(scalar_overrides),
        "vectorParameterOverrideCount": len(vector_overrides),
        "scalarParameterOverrides": scalar_overrides,
        "vectorParameterOverrides": vector_overrides,
        "purpose": "persistent artist-review instance used for rendered quality validation and level preview",
    }
    return preview_path, instance

def _create_production_material_graph(material, style, report):
    palette = _production_material_palette(style)
    normalized_style = str(style or "hero-sci-fi-panel").lower()
    if normalized_style == "animated-subsurface-layered-paint":
        normalized_style = "animated-subsurface-car-paint"
    is_animated_subsurface = normalized_style == "animated-subsurface-car-paint"
    nodes = []
    node_lookup = {}
    edges = []

    _create_material_comment(material, -1900, -560, 340, 2620, "01 Artist Controls", nodes, node_lookup, report)
    _create_material_comment(material, -1460, -560, 340, 2620, "02 UV Wave Coordinates", nodes, node_lookup, report)
    _create_material_comment(material, -1040, -560, 340, 2900, "03 Procedural Masks", nodes, node_lookup, report)
    _create_material_comment(material, -620, -560, 350, 2360, "04 Surface Composition", nodes, node_lookup, report)
    _create_material_comment(material, -190, -560, 300, 2360, "05 Material Outputs", nodes, node_lookup, report)

    base_deep = _vector_parameter(material, -1820, -440, "BaseDeepColor", palette["base_deep"], "01_controls", nodes, node_lookup, report)
    base_mid = _vector_parameter(material, -1820, -300, "BaseMidColor", palette["base_mid"], "01_controls", nodes, node_lookup, report)
    edge_color = _vector_parameter(material, -1820, -160, "EdgeWearColor", palette["edge"], "01_controls", nodes, node_lookup, report)
    accent_color = _vector_parameter(material, -1820, -20, "AccentLineColor", palette["accent"], "01_controls", nodes, node_lookup, report)
    emissive_tint = _vector_parameter(material, -1820, 120, "EmissiveTint", palette["emissive"], "01_controls", nodes, node_lookup, report)
    macro_scale = _scalar_parameter(material, -1820, 260, "MacroScale", 7.5, "01_controls", nodes, node_lookup, report)
    detail_scale = _scalar_parameter(material, -1820, 400, "MicroDetailScale", 96.0, "01_controls", nodes, node_lookup, report)
    stripe_scale = _scalar_parameter(material, -1820, 540, "AccentStripeScale", 41.0, "01_controls", nodes, node_lookup, report)
    rough_low = _scalar_parameter(material, -1820, 680, "RoughnessLow", palette["rough_low"], "01_controls", nodes, node_lookup, report)
    rough_high = _scalar_parameter(material, -1820, 820, "RoughnessHigh", palette["rough_high"], "01_controls", nodes, node_lookup, report)
    metallic = _scalar_parameter(material, -1820, 960, "Metallic", palette["metallic"], "01_controls", nodes, node_lookup, report)
    specular = _scalar_parameter(material, -1820, 1100, "Specular", palette["specular"], "01_controls", nodes, node_lookup, report)
    relief = _scalar_parameter(material, -1820, 1240, "ReliefStrength", palette["relief"], "01_controls", nodes, node_lookup, report)
    emissive_strength = _scalar_parameter(material, -1820, 1380, "EmissiveStrength", palette["emissive_strength"], "01_controls", nodes, node_lookup, report)
    macro_contrast = _scalar_parameter(material, -1820, 1520, "MacroContrast", 1.35, "01_controls", nodes, node_lookup, report)
    detail_contrast = _scalar_parameter(material, -1820, 1660, "MicroPittingContrast", 7.5, "01_controls", nodes, node_lookup, report)
    edge_contrast = _scalar_parameter(material, -1820, 1800, "EdgeWearContrast", 5.8, "01_controls", nodes, node_lookup, report)
    animation_speed = None
    subsurface_tint = None
    if is_animated_subsurface:
        animation_speed = _scalar_parameter(material, -1820, 1940, "AnimationSpeed", palette.get("animation_speed", 0.62), "01_controls", nodes, node_lookup, report)
        subsurface_tint = _vector_parameter(material, -1820, 2080, "SubsurfaceBloomTint", palette.get("subsurface", palette["emissive"]), "01_controls", nodes, node_lookup, report)

    texcoord = _create_material_expression(material, "MaterialExpressionTextureCoordinate", -1400, -420, "SurfaceUVs", "02_coordinates", nodes, node_lookup, report)
    u_mask = _component_mask_expression(material, -1400, -260, "UCoordinate", True, False, False, False, "02_coordinates", nodes, node_lookup, report)
    v_mask = _component_mask_expression(material, -1400, -100, "VCoordinate", False, True, False, False, "02_coordinates", nodes, node_lookup, report)
    macro_u_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -1400, 80, "MacroUWaveScale", "02_coordinates", nodes, node_lookup, report)
    macro_v_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -1400, 240, "MacroVWaveScale", "02_coordinates", nodes, node_lookup, report)
    macro_u_wave = _sine_expression(material, -1400, 400, "MacroUWave", "02_coordinates", nodes, node_lookup, report)
    macro_v_wave = _sine_expression(material, -1400, 560, "MacroVWave", "02_coordinates", nodes, node_lookup, report)
    detail_u_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -1400, 740, "MicroUWaveScale", "02_coordinates", nodes, node_lookup, report)
    detail_v_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -1400, 900, "MicroVWaveScale", "02_coordinates", nodes, node_lookup, report)
    detail_u_wave = _sine_expression(material, -1400, 1060, "MicroUWave", "02_coordinates", nodes, node_lookup, report)
    detail_v_wave = _sine_expression(material, -1400, 1220, "MicroVWave", "02_coordinates", nodes, node_lookup, report)
    stripe_u_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -1400, 1400, "StripeUDirectionScale", "02_coordinates", nodes, node_lookup, report)
    stripe_v_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -1400, 1560, "StripeVDirectionScale", "02_coordinates", nodes, node_lookup, report)
    stripe_axis = _create_material_expression(material, "MaterialExpressionAdd", -1400, 1720, "DiagonalStripeAxis", "02_coordinates", nodes, node_lookup, report)
    stripe_wave = _sine_expression(material, -1400, 1880, "AccentStripeWave", "02_coordinates", nodes, node_lookup, report)
    stripe_abs = _abs_expression(material, -1400, 2040, "AbsoluteStripeWave", "02_coordinates", nodes, node_lookup, report)

    _connect_expr(texcoord, "", u_mask, "Input", edges, node_lookup, report)
    _connect_expr(texcoord, "", v_mask, "Input", edges, node_lookup, report)
    _connect_expr(u_mask, "", macro_u_scaled, "A", edges, node_lookup, report)
    _connect_expr(macro_scale, "", macro_u_scaled, "B", edges, node_lookup, report)
    _connect_expr(v_mask, "", macro_v_scaled, "A", edges, node_lookup, report)
    _connect_expr(stripe_scale, "", macro_v_scaled, "B", edges, node_lookup, report)
    _connect_expr(macro_u_scaled, "", macro_u_wave, "Input", edges, node_lookup, report)
    _connect_expr(macro_v_scaled, "", macro_v_wave, "Input", edges, node_lookup, report)
    _connect_expr(u_mask, "", detail_u_scaled, "A", edges, node_lookup, report)
    _connect_expr(detail_scale, "", detail_u_scaled, "B", edges, node_lookup, report)
    _connect_expr(v_mask, "", detail_v_scaled, "A", edges, node_lookup, report)
    _connect_expr(detail_scale, "", detail_v_scaled, "B", edges, node_lookup, report)
    _connect_expr(detail_u_scaled, "", detail_u_wave, "Input", edges, node_lookup, report)
    _connect_expr(detail_v_scaled, "", detail_v_wave, "Input", edges, node_lookup, report)
    _connect_expr(u_mask, "", stripe_u_scaled, "A", edges, node_lookup, report)
    _connect_expr(stripe_scale, "", stripe_u_scaled, "B", edges, node_lookup, report)
    _connect_expr(v_mask, "", stripe_v_scaled, "A", edges, node_lookup, report)
    _connect_expr(detail_scale, "", stripe_v_scaled, "B", edges, node_lookup, report)
    _connect_expr(stripe_u_scaled, "", stripe_axis, "A", edges, node_lookup, report)
    _connect_expr(stripe_v_scaled, "", stripe_axis, "B", edges, node_lookup, report)
    _connect_expr(stripe_axis, "", stripe_wave, "Input", edges, node_lookup, report)
    _connect_expr(stripe_wave, "", stripe_abs, "Input", edges, node_lookup, report)

    wave_bias = _constant_expression(material, -980, -520, "WavePositiveBias", 2.0, "03_procedural_masks", nodes, node_lookup, report)
    wave_quarter = _constant_expression(material, -980, -380, "WaveNormalizeQuarter", 0.25, "03_procedural_masks", nodes, node_lookup, report)
    edge_gain = _constant_expression(material, -980, 1180, "EdgeWearMaskGain", 0.62, "03_procedural_masks", nodes, node_lookup, report)
    macro_sum = _create_material_expression(material, "MaterialExpressionAdd", -980, -220, "MacroWaveSum", "03_procedural_masks", nodes, node_lookup, report)
    macro_biased = _create_material_expression(material, "MaterialExpressionAdd", -980, -60, "MacroWaveBiasedPositive", "03_procedural_masks", nodes, node_lookup, report)
    macro_normalized = _create_material_expression(material, "MaterialExpressionMultiply", -980, 100, "MacroWaveNormalized", "03_procedural_masks", nodes, node_lookup, report)
    macro_power = _create_material_expression(material, "MaterialExpressionPower", -980, 260, "MacroContrastPower", "03_procedural_masks", nodes, node_lookup, report)
    macro_mask = _create_material_expression(material, "MaterialExpressionClamp", -980, 420, "MacroPatinaMask", "03_procedural_masks", nodes, node_lookup, report)
    detail_multiply = _create_material_expression(material, "MaterialExpressionMultiply", -980, 600, "MicroCrossWaveMultiply", "03_procedural_masks", nodes, node_lookup, report)
    detail_abs = _abs_expression(material, -980, 760, "MicroPittingAbsolute", "03_procedural_masks", nodes, node_lookup, report)
    detail_power = _create_material_expression(material, "MaterialExpressionPower", -980, 920, "MicroPittingPower", "03_procedural_masks", nodes, node_lookup, report)
    detail_mask = _create_material_expression(material, "MaterialExpressionClamp", -980, 1080, "MicroDetailMask", "03_procedural_masks", nodes, node_lookup, report)
    edge_raw = _create_material_expression(material, "MaterialExpressionAdd", -980, 1320, "CombinedEdgeWearRaw", "03_procedural_masks", nodes, node_lookup, report)
    edge_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -980, 1480, "CombinedEdgeWearScaled", "03_procedural_masks", nodes, node_lookup, report)
    edge_power = _create_material_expression(material, "MaterialExpressionPower", -980, 1640, "EdgeWearPower", "03_procedural_masks", nodes, node_lookup, report)
    edge_mask = _create_material_expression(material, "MaterialExpressionClamp", -980, 1800, "EdgeWearMask", "03_procedural_masks", nodes, node_lookup, report)
    stripe_power = _create_material_expression(material, "MaterialExpressionPower", -980, 1960, "AccentStripePower", "03_procedural_masks", nodes, node_lookup, report)
    stripe_mask = _create_material_expression(material, "MaterialExpressionClamp", -980, 2120, "AccentStripeMask", "03_procedural_masks", nodes, node_lookup, report)
    edge_inverse = _create_material_expression(material, "MaterialExpressionOneMinus", -980, 2280, "MetalExposedInverse", "03_procedural_masks", nodes, node_lookup, report)

    _connect_expr(macro_u_wave, "", macro_sum, "A", edges, node_lookup, report)
    _connect_expr(macro_v_wave, "", macro_sum, "B", edges, node_lookup, report)
    _connect_expr(macro_sum, "", macro_biased, "A", edges, node_lookup, report)
    _connect_expr(wave_bias, "", macro_biased, "B", edges, node_lookup, report)
    _connect_expr(macro_biased, "", macro_normalized, "A", edges, node_lookup, report)
    _connect_expr(wave_quarter, "", macro_normalized, "B", edges, node_lookup, report)
    _connect_expr(macro_normalized, "", macro_power, "Base", edges, node_lookup, report)
    _connect_expr(macro_contrast, "", macro_power, "Exp", edges, node_lookup, report)
    _connect_expr(macro_power, "", macro_mask, "Input", edges, node_lookup, report)
    _connect_expr(detail_u_wave, "", detail_multiply, "A", edges, node_lookup, report)
    _connect_expr(detail_v_wave, "", detail_multiply, "B", edges, node_lookup, report)
    _connect_expr(detail_multiply, "", detail_abs, "Input", edges, node_lookup, report)
    _connect_expr(detail_abs, "", detail_power, "Base", edges, node_lookup, report)
    _connect_expr(detail_contrast, "", detail_power, "Exp", edges, node_lookup, report)
    _connect_expr(detail_power, "", detail_mask, "Input", edges, node_lookup, report)
    _connect_expr(macro_mask, "", edge_raw, "A", edges, node_lookup, report)
    _connect_expr(detail_mask, "", edge_raw, "B", edges, node_lookup, report)
    _connect_expr(edge_raw, "", edge_scaled, "A", edges, node_lookup, report)
    _connect_expr(edge_gain, "", edge_scaled, "B", edges, node_lookup, report)
    _connect_expr(edge_scaled, "", edge_power, "Base", edges, node_lookup, report)
    _connect_expr(edge_contrast, "", edge_power, "Exp", edges, node_lookup, report)
    _connect_expr(edge_power, "", edge_mask, "Input", edges, node_lookup, report)
    _connect_expr(stripe_abs, "", stripe_power, "Base", edges, node_lookup, report)
    _connect_expr(edge_contrast, "", stripe_power, "Exp", edges, node_lookup, report)
    _connect_expr(stripe_power, "", stripe_mask, "Input", edges, node_lookup, report)
    _connect_expr(edge_mask, "", edge_inverse, "Input", edges, node_lookup, report)

    base_blend = _create_material_expression(material, "MaterialExpressionLinearInterpolate", -560, -420, "BlendDeepAndMidBase", "04_surface_composition", nodes, node_lookup, report)
    edge_blend = _create_material_expression(material, "MaterialExpressionLinearInterpolate", -560, -250, "ApplyWornHighlightedEdges", "04_surface_composition", nodes, node_lookup, report)
    accent_mul = _create_material_expression(material, "MaterialExpressionMultiply", -560, -70, "AccentColorTimesMask", "04_surface_composition", nodes, node_lookup, report)
    final_color = _create_material_expression(material, "MaterialExpressionAdd", -560, 90, "LayeredFinalBaseColor", "04_surface_composition", nodes, node_lookup, report)
    roughness_lerp = _create_material_expression(material, "MaterialExpressionLinearInterpolate", -560, 270, "DetailDrivenRoughness", "04_surface_composition", nodes, node_lookup, report)
    metallic_mul = _create_material_expression(material, "MaterialExpressionMultiply", -560, 450, "MetallicReducedByWear", "04_surface_composition", nodes, node_lookup, report)
    ao_low = _scalar_parameter(material, -560, 610, "OccludedCreviceAO", 0.58, "04_surface_composition", nodes, node_lookup, report)
    ao_high = _scalar_parameter(material, -560, 750, "OpenSurfaceAO", 1.0, "04_surface_composition", nodes, node_lookup, report)
    ao_lerp = _create_material_expression(material, "MaterialExpressionLinearInterpolate", -560, 900, "DetailAmbientOcclusion", "04_surface_composition", nodes, node_lookup, report)
    emissive_color_mul = _create_material_expression(material, "MaterialExpressionMultiply", -560, 1080, "EmissiveTintTimesAccentMask", "04_surface_composition", nodes, node_lookup, report)
    emissive_final = _create_material_expression(material, "MaterialExpressionMultiply", -560, 1240, "ScaledEmissiveAccents", "04_surface_composition", nodes, node_lookup, report)
    relief_height = _create_material_expression(material, "MaterialExpressionMultiply", -560, 1420, "ReliefHeightFromDetail", "04_surface_composition", nodes, node_lookup, report)
    vertex_normal = _create_material_expression(material, "MaterialExpressionVertexNormalWS", -560, 1600, "WorldVertexNormal", "04_surface_composition", nodes, node_lookup, report)
    wpo_vector = _create_material_expression(material, "MaterialExpressionMultiply", -560, 1760, "NormalDirectedWorldOffset", "04_surface_composition", nodes, node_lookup, report)
    animated_emissive_strength = emissive_strength
    subsurface_output = None
    if is_animated_subsurface:
        time_node = _create_material_expression(material, "MaterialExpressionTime", -560, 1940, "TimeDrivenPaintPulse", "04_surface_composition", nodes, node_lookup, report)
        time_scaled = _create_material_expression(material, "MaterialExpressionMultiply", -560, 2100, "AnimationSpeedScale", "04_surface_composition", nodes, node_lookup, report)
        pulse_sine = _sine_expression(material, -560, 2260, "AnimatedSubsurfacePulseSine", "04_surface_composition", nodes, node_lookup, report)
        pulse_bias = _constant_expression(material, -560, 2420, "PulsePositiveBias", 1.0, "04_surface_composition", nodes, node_lookup, report)
        pulse_half = _constant_expression(material, -560, 2580, "PulseHalfScale", 0.5, "04_surface_composition", nodes, node_lookup, report)
        pulse_biased = _create_material_expression(material, "MaterialExpressionAdd", -560, 2740, "PulseBiasedPositive", "04_surface_composition", nodes, node_lookup, report)
        pulse_normalized = _create_material_expression(material, "MaterialExpressionMultiply", -560, 2900, "PulseNormalized", "04_surface_composition", nodes, node_lookup, report)
        animated_emissive_strength = _create_material_expression(material, "MaterialExpressionMultiply", -560, 3060, "AnimatedEmissiveStrength", "04_surface_composition", nodes, node_lookup, report)
        subsurface_blend = _create_material_expression(material, "MaterialExpressionLinearInterpolate", -560, 3220, "SubsurfaceLayerBlend", "04_surface_composition", nodes, node_lookup, report)
        subsurface_pulse = _create_material_expression(material, "MaterialExpressionMultiply", -560, 3380, "AnimatedSubsurfaceTint", "04_surface_composition", nodes, node_lookup, report)

        _connect_expr(time_node, "", time_scaled, "A", edges, node_lookup, report)
        _connect_expr(animation_speed, "", time_scaled, "B", edges, node_lookup, report)
        _connect_expr(time_scaled, "", pulse_sine, "Input", edges, node_lookup, report)
        _connect_expr(pulse_sine, "", pulse_biased, "A", edges, node_lookup, report)
        _connect_expr(pulse_bias, "", pulse_biased, "B", edges, node_lookup, report)
        _connect_expr(pulse_biased, "", pulse_normalized, "A", edges, node_lookup, report)
        _connect_expr(pulse_half, "", pulse_normalized, "B", edges, node_lookup, report)
        _connect_expr(emissive_strength, "", animated_emissive_strength, "A", edges, node_lookup, report)
        _connect_expr(pulse_normalized, "", animated_emissive_strength, "B", edges, node_lookup, report)
        _connect_expr(base_mid, "", subsurface_blend, "A", edges, node_lookup, report)
        _connect_expr(subsurface_tint, "", subsurface_blend, "B", edges, node_lookup, report)
        _connect_expr(macro_mask, "", subsurface_blend, "Alpha", edges, node_lookup, report)
        _connect_expr(subsurface_blend, "", subsurface_pulse, "A", edges, node_lookup, report)
        _connect_expr(pulse_normalized, "", subsurface_pulse, "B", edges, node_lookup, report)
        subsurface_output = subsurface_pulse
    base_color_gain = _scalar_parameter(material, -340, -560, "OutputBaseColorGain", palette.get("output_base_color_gain", 1.35), "05_outputs", nodes, node_lookup, report)
    emissive_output_gain = _scalar_parameter(material, -340, 1120, "OutputEmissiveGain", palette.get("output_emissive_gain", 1.0), "05_outputs", nodes, node_lookup, report)
    relief_output_gain = _scalar_parameter(material, -340, 1640, "OutputReliefGain", palette.get("output_relief_gain", 1.0), "05_outputs", nodes, node_lookup, report)
    base_color_output = _create_material_expression(material, "MaterialExpressionMultiply", -160, -420, "OutputBaseColorVectorGain", "05_outputs", nodes, node_lookup, report)
    roughness_output = _create_material_expression(material, "MaterialExpressionClamp", -160, 270, "OutputRoughnessClamp", "05_outputs", nodes, node_lookup, report)
    metallic_output = _create_material_expression(material, "MaterialExpressionClamp", -160, 450, "OutputMetallicClamp", "05_outputs", nodes, node_lookup, report)
    specular_output = _create_material_expression(material, "MaterialExpressionClamp", -160, 610, "OutputSpecularClamp", "05_outputs", nodes, node_lookup, report)
    ao_output = _create_material_expression(material, "MaterialExpressionClamp", -160, 900, "OutputAmbientOcclusionClamp", "05_outputs", nodes, node_lookup, report)
    emissive_output = _create_material_expression(material, "MaterialExpressionMultiply", -160, 1240, "OutputEmissive", "05_outputs", nodes, node_lookup, report)
    wpo_output = _create_material_expression(material, "MaterialExpressionMultiply", -160, 1760, "OutputWorldPositionOffset", "05_outputs", nodes, node_lookup, report)

    _connect_expr(base_deep, "", base_blend, "A", edges, node_lookup, report)
    _connect_expr(base_mid, "", base_blend, "B", edges, node_lookup, report)
    _connect_expr(macro_mask, "", base_blend, "Alpha", edges, node_lookup, report)
    _connect_expr(base_blend, "", edge_blend, "A", edges, node_lookup, report)
    _connect_expr(edge_color, "", edge_blend, "B", edges, node_lookup, report)
    _connect_expr(edge_mask, "", edge_blend, "Alpha", edges, node_lookup, report)
    _connect_expr(accent_color, "", accent_mul, "A", edges, node_lookup, report)
    _connect_expr(stripe_mask, "", accent_mul, "B", edges, node_lookup, report)
    _connect_expr(edge_blend, "", final_color, "A", edges, node_lookup, report)
    _connect_expr(accent_mul, "", final_color, "B", edges, node_lookup, report)
    _connect_expr(rough_low, "", roughness_lerp, "A", edges, node_lookup, report)
    _connect_expr(rough_high, "", roughness_lerp, "B", edges, node_lookup, report)
    _connect_expr(detail_mask, "", roughness_lerp, "Alpha", edges, node_lookup, report)
    _connect_expr(metallic, "", metallic_mul, "A", edges, node_lookup, report)
    _connect_expr(edge_inverse, "", metallic_mul, "B", edges, node_lookup, report)
    _connect_expr(ao_high, "", ao_lerp, "A", edges, node_lookup, report)
    _connect_expr(ao_low, "", ao_lerp, "B", edges, node_lookup, report)
    _connect_expr(detail_mask, "", ao_lerp, "Alpha", edges, node_lookup, report)
    _connect_expr(emissive_tint, "", emissive_color_mul, "A", edges, node_lookup, report)
    _connect_expr(stripe_mask, "", emissive_color_mul, "B", edges, node_lookup, report)
    _connect_expr(emissive_color_mul, "", emissive_final, "A", edges, node_lookup, report)
    _connect_expr(animated_emissive_strength, "", emissive_final, "B", edges, node_lookup, report)
    _connect_expr(detail_mask, "", relief_height, "A", edges, node_lookup, report)
    _connect_expr(relief, "", relief_height, "B", edges, node_lookup, report)
    _connect_expr(vertex_normal, "", wpo_vector, "A", edges, node_lookup, report)
    _connect_expr(relief_height, "", wpo_vector, "B", edges, node_lookup, report)
    _connect_expr(final_color, "", base_color_output, "A", edges, node_lookup, report)
    _connect_expr(base_color_gain, "", base_color_output, "B", edges, node_lookup, report)
    _connect_expr(roughness_lerp, "", roughness_output, "Input", edges, node_lookup, report)
    _connect_expr(metallic_mul, "", metallic_output, "Input", edges, node_lookup, report)
    _connect_expr(specular, "", specular_output, "Input", edges, node_lookup, report)
    _connect_expr(ao_lerp, "", ao_output, "Input", edges, node_lookup, report)
    _connect_expr(emissive_final, "", emissive_output, "A", edges, node_lookup, report)
    _connect_expr(emissive_output_gain, "", emissive_output, "B", edges, node_lookup, report)
    _connect_expr(wpo_vector, "", wpo_output, "A", edges, node_lookup, report)
    _connect_expr(relief_output_gain, "", wpo_output, "B", edges, node_lookup, report)

    _connect_property(base_color_output, "", "MP_BASE_COLOR", edges, node_lookup, report)
    _connect_property(roughness_output, "", "MP_ROUGHNESS", edges, node_lookup, report)
    _connect_property(metallic_output, "", "MP_METALLIC", edges, node_lookup, report)
    _connect_property(specular_output, "", "MP_SPECULAR", edges, node_lookup, report)
    _connect_property(ao_output, "", "MP_AMBIENT_OCCLUSION", edges, node_lookup, report, required=False)
    _connect_property(emissive_output, "", "MP_EMISSIVE_COLOR", edges, node_lookup, report)
    _connect_property(wpo_output, "", "MP_WORLD_POSITION_OFFSET", edges, node_lookup, report, required=False)
    if is_animated_subsurface and subsurface_output is not None:
        _connect_property(subsurface_output, "", "MP_SUBSURFACE_COLOR", edges, node_lookup, report, required=False)

    return {
        "style": style,
        "style_display_name": palette["display_name"],
        "features": {
            "animated": bool(is_animated_subsurface),
            "subsurface": bool(is_animated_subsurface),
            "layered": True,
        },
        "nodes": nodes,
        "edges": edges,
        "layout": _evaluate_production_material_layout(nodes, edges),
    }

def _float_list(values, fallback):
    if not isinstance(values, list) or len(values) != 3:
        return list(fallback)
    result = []
    for index in range(3):
        try:
            result.append(float(values[index]))
        except Exception:
            result.append(float(fallback[index]))
    return result

def _make_translation_transform(values):
    x, y, z = _float_list(values, [0.0, 0.0, 0.0])
    return unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(0.0, 0.0, 0.0), unreal.Vector(1.0, 1.0, 1.0))

def _vector_to_list(value):
    if value is None:
        return [0.0, 0.0, 0.0]
    result = []
    for attr in ("x", "y", "z"):
        try:
            result.append(float(getattr(value, attr)))
        except Exception:
            result.append(0.0)
    return result

def _transform_translation(transform):
    for name in ("translation", "location"):
        try:
            value = getattr(transform, name)
            return _vector_to_list(value)
        except Exception:
            pass
    for property_name in ("translation", "location"):
        try:
            return _vector_to_list(transform.get_editor_property(property_name))
        except Exception:
            pass
    return [0.0, 0.0, 0.0]

def _distance(values):
    try:
        return math.sqrt(sum(float(value) * float(value) for value in values))
    except Exception:
        return 0.0

def _choose_existing_bone(bone_names, requested):
    if requested:
        for bone_name in bone_names:
            if str(bone_name).lower() == str(requested).lower():
                return str(bone_name)
    preferred = ["Head", "head", "root", "Root", "pelvis", "Hips", "Hips1"]
    for candidate in preferred:
        for bone_name in bone_names:
            if str(bone_name).lower() == candidate.lower():
                return str(bone_name)
    return str(bone_names[0]) if bone_names else ""

def _safe_delete_asset(asset_path, report):
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        if not unreal.EditorAssetLibrary.delete_asset(asset_path):
            _add_issue(report, "error", "skeleton_edit.delete_failed", "Existing target asset could not be deleted.", assetPath=asset_path)
            return False
    return True

def _run_author_skeleton_edit(request_path, request):
    report_path = request["reportPath"]
    observation_dir = request["observationDir"]
    source_path = request["sourceAssetPath"]
    target_path = request["targetAssetPath"]
    report = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_author_skeleton_edit",
        "status": "failed",
        "createdUtc": _utc_now(),
        "requestPath": request_path,
        "projectDir": unreal.Paths.project_dir(),
        "observationDir": observation_dir,
        "sourceAssetPath": source_path,
        "targetAssetPath": target_path,
        "issues": [],
        "measurements": {},
        "operations": [],
    }
    try:
        source_asset = _load_asset(source_path)
        if source_asset is None or "SkeletalMesh" not in _asset_class_name(source_asset):
            raise RuntimeError("source asset is not a loadable SkeletalMesh: {0}".format(source_path))

        replace_existing = bool(request.get("replaceExisting", False))
        if unreal.EditorAssetLibrary.does_asset_exist(target_path):
            if not replace_existing:
                raise RuntimeError("target asset already exists: {0}".format(target_path))
            if not _safe_delete_asset(target_path, report):
                raise RuntimeError("failed to delete existing target asset: {0}".format(target_path))

        duplicated = unreal.EditorAssetLibrary.duplicate_asset(source_path, target_path)
        if duplicated is None:
            raise RuntimeError("failed to duplicate skeletal mesh from {0} to {1}".format(source_path, target_path))
        target_asset = _load_asset(target_path)
        if target_asset is None:
            raise RuntimeError("duplicated target asset could not be loaded: {0}".format(target_path))

        modifier_type = getattr(unreal, "SkeletonModifier", None)
        if modifier_type is None:
            raise RuntimeError("unreal.SkeletonModifier is unavailable; enable the MeshModelingToolset/SkeletalMeshModifiers editor module.")
        modifier = modifier_type()
        if not modifier.set_skeletal_mesh(target_asset):
            raise RuntimeError("SkeletonModifier.set_skeletal_mesh failed for {0}".format(target_path))

        before_bones = [str(name) for name in modifier.get_all_bone_names()]
        parent_bone = _choose_existing_bone(before_bones, request.get("parentBone"))
        if not parent_bone:
            raise RuntimeError("target skeletal mesh has no editable bones")

        new_bone = str(request.get("newBoneName") or "CodexMeasuredBone")
        renamed_bone = str(request.get("renamedBoneName") or (new_bone + "_Edited"))
        tip_bone = str(request.get("tipBoneName") or (renamed_bone + "_Tip"))
        initial_translation = _float_list(request.get("initialTranslation"), [0.0, 0.0, 18.0])
        modified_translation = _float_list(request.get("modifiedTranslation"), [0.0, 0.0, 32.0])
        tip_translation = _float_list(request.get("tipTranslation"), [0.0, 0.0, 12.0])

        add_ok = modifier.add_bone(new_bone, parent_bone, _make_translation_transform(initial_translation))
        report["operations"].append({
            "operation": "add_bone",
            "bone": new_bone,
            "parent": parent_bone,
            "local_translation": initial_translation,
            "passed": bool(add_ok),
        })
        if not add_ok:
            raise RuntimeError("SkeletonModifier.add_bone failed for {0}".format(new_bone))

        initial_local = _transform_translation(modifier.get_bone_transform(new_bone, False))
        set_ok = modifier.set_bone_transform(new_bone, _make_translation_transform(modified_translation), True)
        report["operations"].append({
            "operation": "set_bone_transform",
            "bone": new_bone,
            "move_children": True,
            "local_translation": modified_translation,
            "passed": bool(set_ok),
        })
        if not set_ok:
            raise RuntimeError("SkeletonModifier.set_bone_transform failed for {0}".format(new_bone))

        rename_ok = modifier.rename_bone(new_bone, renamed_bone)
        report["operations"].append({
            "operation": "rename_bone",
            "old_bone": new_bone,
            "new_bone": renamed_bone,
            "passed": bool(rename_ok),
        })
        if not rename_ok:
            raise RuntimeError("SkeletonModifier.rename_bone failed for {0}".format(new_bone))

        tip_add_ok = modifier.add_bone(tip_bone, parent_bone, _make_translation_transform([0.0, 0.0, 1.0]))
        report["operations"].append({
            "operation": "add_bone",
            "bone": tip_bone,
            "parent": parent_bone,
            "local_translation": [0.0, 0.0, 1.0],
            "passed": bool(tip_add_ok),
        })
        if not tip_add_ok:
            raise RuntimeError("SkeletonModifier.add_bone failed for {0}".format(tip_bone))

        parent_ok = modifier.parent_bone(tip_bone, renamed_bone)
        set_tip_ok = modifier.set_bone_transform(tip_bone, _make_translation_transform(tip_translation), False)
        report["operations"].append({
            "operation": "parent_bone",
            "bone": tip_bone,
            "parent": renamed_bone,
            "passed": bool(parent_ok),
        })
        report["operations"].append({
            "operation": "set_bone_transform",
            "bone": tip_bone,
            "move_children": False,
            "local_translation": tip_translation,
            "passed": bool(set_tip_ok),
        })
        if not parent_ok or not set_tip_ok:
            raise RuntimeError("SkeletonModifier parent/set transform failed for child bone {0}".format(tip_bone))

        edited_local = _transform_translation(modifier.get_bone_transform(renamed_bone, False))
        tip_local = _transform_translation(modifier.get_bone_transform(tip_bone, False))
        commit_ok = modifier.commit_skeleton_to_skeletal_mesh()
        report["operations"].append({
            "operation": "commit_skeleton_to_skeletal_mesh",
            "passed": bool(commit_ok),
        })
        if not commit_ok:
            raise RuntimeError("SkeletonModifier.commit_skeleton_to_skeletal_mesh failed for {0}".format(target_path))

        material_path = request.get("materialPath")
        if material_path:
            material_asset = _load_asset(material_path)
            if material_asset is None or "Material" not in _asset_class_name(material_asset):
                raise RuntimeError("materialPath is not a loadable MaterialInterface asset: {0}".format(material_path))
            material_slot_index = int(request.get("materialSlotIndex", 0))
            skeletal_materials = list(target_asset.get_editor_property("materials"))
            if material_slot_index < 0 or material_slot_index >= len(skeletal_materials):
                raise RuntimeError("material slot index {0} is outside skeletal material slot count {1}".format(material_slot_index, len(skeletal_materials)))
            previous_material = str(skeletal_materials[material_slot_index].material_interface)
            skeletal_materials[material_slot_index].material_interface = material_asset
            target_asset.set_editor_property("materials", skeletal_materials)
            assigned_materials = list(target_asset.get_editor_property("materials"))
            report["operations"].append({
                "operation": "assign_material_slot",
                "slot_index": material_slot_index,
                "material": material_path,
                "previous_material": previous_material,
                "assigned_material": str(assigned_materials[material_slot_index].material_interface),
                "passed": material_path in str(assigned_materials[material_slot_index].material_interface),
            })
            if material_path not in str(assigned_materials[material_slot_index].material_interface):
                raise RuntimeError("material assignment did not persist in-memory for slot {0}: {1}".format(material_slot_index, material_path))

        _save_asset(target_path, target_asset)
        post_modifier = modifier_type()
        post_modifier.set_skeletal_mesh(target_asset)
        after_bones = [str(name) for name in post_modifier.get_all_bone_names()]
        edited_parent = str(post_modifier.get_parent_name(renamed_bone))
        tip_parent = str(post_modifier.get_parent_name(tip_bone))
        post_edited_local = _transform_translation(post_modifier.get_bone_transform(renamed_bone, False))
        post_tip_local = _transform_translation(post_modifier.get_bone_transform(tip_bone, False))

        edited_error = [post_edited_local[i] - modified_translation[i] for i in range(3)]
        tip_error = [post_tip_local[i] - tip_translation[i] for i in range(3)]
        report["measurements"] = {
            "source_bone_count": len(before_bones),
            "edited_bone_count": len(after_bones),
            "expected_bone_count_delta": 2,
            "actual_bone_count_delta": len(after_bones) - len(before_bones),
            "parent_bone": parent_bone,
            "created_then_renamed_bone": renamed_bone,
            "tip_bone": tip_bone,
            "initial_created_local_translation_cm": initial_local,
            "precommit_edited_local_translation_cm": edited_local,
            "postcommit_edited_local_translation_cm": post_edited_local,
            "expected_edited_local_translation_cm": modified_translation,
            "edited_translation_error_cm": edited_error,
            "edited_translation_error_magnitude_cm": _distance(edited_error),
            "postcommit_tip_local_translation_cm": post_tip_local,
            "expected_tip_local_translation_cm": tip_translation,
            "tip_translation_error_cm": tip_error,
            "tip_translation_error_magnitude_cm": _distance(tip_error),
            "edited_parent": edited_parent,
            "tip_parent": tip_parent,
        }

        if len(after_bones) - len(before_bones) != 2:
            _add_issue(report, "error", "skeleton_edit.bone_count_delta", "Edited skeleton did not retain the two authored bones.", before=len(before_bones), after=len(after_bones))
        if edited_parent != parent_bone:
            _add_issue(report, "error", "skeleton_edit.parent_mismatch", "Edited bone parent did not match requested parent.", expected=parent_bone, actual=edited_parent)
        if tip_parent != renamed_bone:
            _add_issue(report, "error", "skeleton_edit.child_parent_mismatch", "Tip bone was not parented to the renamed edited bone.", expected=renamed_bone, actual=tip_parent)
        if _distance(edited_error) > 0.01 or _distance(tip_error) > 0.01:
            _add_issue(report, "error", "skeleton_edit.measurement_mismatch", "Committed bone transforms differ from requested centimeter measurements.", editedError=edited_error, tipError=tip_error)

        loaded_item = {
            "assetPath": target_path,
            "asset": target_asset,
            "className": _asset_class_name(target_asset),
        }
        if request.get("syncContentBrowser", True):
            _sync_content_browser([target_path], [target_asset], report)
        if request.get("arrangePreviewActors", True):
            _arrange_preview_actors([loaded_item], report)
        if request.get("openAssetEditor", True):
            _open_asset_editors([target_asset], report)
        if request.get("takeScreenshot", True):
            _take_screenshot(observation_dir, report)
        _prepare_asset_editor_shutdown([target_asset], report)

        error_count = len([issue for issue in report["issues"] if issue.get("severity") == "error"])
        warning_count = len([issue for issue in report["issues"] if issue.get("severity") == "warning"])
        report["errorCount"] = error_count
        report["warningCount"] = warning_count
        report["status"] = "passed" if error_count == 0 else "failed"
        _write_json(report_path, report)
        return report
    except Exception as exc:
        report["status"] = "failed"
        _add_issue(report, "error", "skeleton_edit.exception", str(exc), traceback=traceback.format_exc())
        _write_json(report_path, report)
        raise

def _run_author_production_material(request_path, request):
    report_path = request["reportPath"]
    observation_dir = request["observationDir"]
    material_path = request["materialPath"]
    report = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_author_production_material",
        "status": "failed",
        "createdUtc": _utc_now(),
        "requestPath": request_path,
        "projectDir": unreal.Paths.project_dir(),
        "observationDir": observation_dir,
        "materialPath": material_path,
        "issues": [],
        "visual_images": [],
    }
    try:
        folder, name = _asset_folder_and_name(material_path)
        replace_existing = bool(request.get("replaceExisting", False))
        if unreal.EditorAssetLibrary.does_asset_exist(material_path):
            if not replace_existing:
                raise RuntimeError("asset already exists: {0}".format(material_path))
            if not unreal.EditorAssetLibrary.delete_asset(material_path):
                raise RuntimeError("failed to delete existing asset: {0}".format(material_path))

        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
        if material is None:
            raise RuntimeError("failed to create material: {0}".format(material_path))
        _try_set_editor_property_any(material, ["blend_mode"], unreal.BlendMode.BLEND_OPAQUE)
        style_normalized = str(request.get("style") or "hero-sci-fi-panel").lower()
        if style_normalized == "animated-subsurface-layered-paint":
            style_normalized = "animated-subsurface-car-paint"
        skeletal_usage_set = False
        if style_normalized == "animated-subsurface-car-paint":
            skeletal_usage_set = _try_set_editor_property_any(
                material,
                ["used_with_skeletal_mesh", "b_used_with_skeletal_mesh"],
                True) is not None
            shading_set = False
            try:
                shading_enum = getattr(getattr(unreal, "MaterialShadingModel"), "MSM_SUBSURFACE")
                _try_set_editor_property_any(material, ["shading_model"], shading_enum)
                shading_set = True
            except Exception as exc:
                _add_issue(report, "warning", "material.subsurface_shading_model_set_warning", str(exc))
            report["requested_material_features"] = {
                "style": style_normalized,
                "animated": True,
                "subsurface": True,
                "layered": True,
                "used_with_skeletal_mesh_requested": True,
                "used_with_skeletal_mesh_property_set": skeletal_usage_set,
                "shading_model_property_set": shading_set,
            }

        graph_result = _create_production_material_graph(material, request.get("style"), report)
        report["graph_authoring"] = {
            "style": graph_result["style"],
            "style_display_name": graph_result["style_display_name"],
            "features": graph_result.get("features", {}),
            "authored_node_count": len([node for node in graph_result["nodes"] if node.get("class") != "MaterialExpressionComment"]),
            "authored_comment_count": len([node for node in graph_result["nodes"] if node.get("class") == "MaterialExpressionComment"]),
            "authored_edge_count": len(graph_result["edges"]),
            "layout": graph_result["layout"],
            "workflow": {
                "authoring_runtime": "visible_ue5_editor_remote_python_bridge",
                "arrangement": "manual left-to-right columns with comment lanes; auto-layout is intentionally not used for the production example",
                "visual_inspection_required": [
                    "material_graph_summary PNG from the C++ bridge",
                    "material_preview_scene_render PNG from the persistent MI_*_Preview instance",
                    "material_instance_parent_preview_comparison PNG",
                    "host-visible Unreal material editor screenshot",
                ],
            },
        }

        try:
            unreal.MaterialEditingLibrary.recompile_material(material)
        except Exception as exc:
            _add_issue(report, "warning", "material.recompile_warning", str(exc))
        try:
            material.post_edit_change()
        except Exception:
            pass
        _save_asset(material_path, material)

        preview_instance_path, preview_instance = _create_production_preview_instance(
            material,
            material_path,
            graph_result["style"],
            replace_existing,
            report)

        domain_report = _build_material_domain_report(material)
        base_visual_report = _render_material_evidence(material, observation_dir)
        base_visual_images = base_visual_report.get("visual_images", []) if isinstance(base_visual_report, dict) else []
        preview_visual_report = _render_material_evidence(preview_instance, observation_dir)
        preview_visual_images = preview_visual_report.get("visual_images", []) if isinstance(preview_visual_report, dict) else []
        base_graph_images = [image for image in base_visual_images if isinstance(image, dict) and image.get("kind") == "material_graph_summary"]
        preview_primary_images = [image for image in preview_visual_images if isinstance(image, dict) and image.get("kind") != "material_graph_summary"]
        visual_images = base_graph_images + preview_primary_images
        report["validation"] = domain_report
        report["base_visual_evidence"] = base_visual_report
        report["preview_visual_evidence"] = preview_visual_report
        report["visual_evidence"] = {
            "domain": "materials",
            "status": "assembled",
            "baseMaterialPath": material_path,
            "previewMaterialPath": preview_instance_path,
            "baseGraphImageCount": len(base_graph_images),
            "previewVisualImageCount": len(preview_primary_images),
            "visual_images": visual_images,
            "note": "Primary evidence combines the base material graph with the persistent preview instance renders so raw-material preview fallbacks cannot mask authored material quality.",
        }
        report["visual_images"] = visual_images

        graph = domain_report.get("graph") if isinstance(domain_report, dict) else None
        if domain_report.get("compile_status") != "passed":
            _add_issue(report, "error", "material.compile_not_passed", "Production material compile status did not pass.", compileStatus=domain_report.get("compile_status"))
        if isinstance(graph, dict) and int(graph.get("node_count") or 0) < 32:
            _add_issue(report, "error", "material.graph_too_small", "Production material graph has fewer than 32 expression nodes after reload.", nodeCount=graph.get("node_count"))
        if graph_result["layout"].get("status") != "passed":
            _add_issue(report, "error", "material.graph_layout_failed", "Production material graph layout rules did not pass.", layout=graph_result["layout"])

        rendered_kinds = sorted(set(image.get("kind") for image in visual_images if _is_rendered_visual(image)))
        base_rendered_kinds = sorted(set(image.get("kind") for image in base_visual_images if _is_rendered_visual(image)))
        preview_rendered_kinds = sorted(set(image.get("kind") for image in preview_visual_images if _is_rendered_visual(image)))
        report["rendered_visual_kinds"] = rendered_kinds
        report["base_rendered_visual_kinds"] = base_rendered_kinds
        report["preview_rendered_visual_kinds"] = preview_rendered_kinds
        if "material_graph_summary" not in base_rendered_kinds:
            _add_issue(report, "error", "material.visual_missing", "Required base material graph evidence did not render.", visualKind="material_graph_summary")
        if "material_preview_scene_render" not in preview_rendered_kinds:
            _add_issue(report, "error", "material.visual_missing", "Required preview material render evidence did not render.", visualKind="material_preview_scene_render")
        preview_scene_image = None
        for image in preview_visual_images:
            if isinstance(image, dict) and image.get("kind") == "material_preview_scene_render":
                preview_scene_image = image
                break
        visual_quality = _production_material_visual_quality(preview_scene_image)
        visual_quality["preview_material_path"] = preview_instance_path
        report["visual_quality_gate"] = visual_quality
        if not visual_quality.get("passed"):
            _add_issue(
                report,
                "error",
                "material.preview_quality_failed",
                "Production material preview did not show enough authored color/detail to reject a gray/default-material render.",
                visualQuality=visual_quality)

        preview_loaded_item = {
            "assetPath": preview_instance_path,
            "asset": preview_instance,
            "className": _asset_class_name(preview_instance),
        }
        if request.get("syncContentBrowser", True):
            _sync_content_browser([material_path, preview_instance_path], [material, preview_instance], report)
        if request.get("arrangePreviewActors", True):
            _arrange_preview_actors([preview_loaded_item], report)
        if request.get("openAssetEditor", True):
            _open_asset_editors([material], report)
        if request.get("takeScreenshot", True):
            _take_screenshot(observation_dir, report)
        _prepare_asset_editor_shutdown([material], report)

        error_count = len([issue for issue in report["issues"] if issue.get("severity") == "error"])
        warning_count = len([issue for issue in report["issues"] if issue.get("severity") == "warning"])
        report["errorCount"] = error_count
        report["warningCount"] = warning_count
        report["status"] = "passed" if error_count == 0 else "failed"
        _write_json(report_path, report)
        return report
    except Exception as exc:
        report["status"] = "failed"
        _add_issue(report, "error", "material.production_authoring_exception", str(exc), traceback=traceback.format_exc())
        _write_json(report_path, report)
        raise

def _take_screenshot(observation_dir, report):
    os.makedirs(observation_dir, exist_ok=True)
    screenshot_path = os.path.join(observation_dir, "ue5-editor-viewport.png").replace("\\", "/")
    try:
        unreal.AutomationLibrary.take_high_res_screenshot(1920, 1080, screenshot_path)
        report.setdefault("screenshots", []).append({
            "kind": "unreal_high_res_screenshot_request",
            "path": screenshot_path,
        })
    except Exception as exc:
        report.setdefault("issues", []).append({
            "severity": "warning",
            "code": "ue5.inspect.high_res_screenshot_failed",
            "message": str(exc),
            "fallback": "Use the host-visible-editor screenshot captured by the CLI run.",
        })

def _prepare_asset_editor_shutdown(assets, report):
    result = {
        "attempted": True,
        "closedAssets": [],
        "globalCloseMethod": None,
        "garbageCollected": False,
        "warnings": [],
    }
    try:
        subsystem = unreal.get_editor_subsystem(unreal.AssetEditorSubsystem) if hasattr(unreal, "AssetEditorSubsystem") else None
    except Exception as exc:
        subsystem = None
        result["warnings"].append("AssetEditorSubsystem unavailable: {0}".format(exc))
    if subsystem is not None:
        for asset in assets or []:
            try:
                subsystem.close_all_editors_for_asset(asset)
                result["closedAssets"].append(_asset_path_name(asset))
            except Exception as exc:
                result["warnings"].append("close_all_editors_for_asset failed for {0}: {1}".format(_asset_path_name(asset), exc))
        for close_name in ("close_all_asset_editors", "close_all_editors"):
            close_fn = getattr(subsystem, close_name, None)
            if close_fn is None:
                continue
            try:
                close_fn()
                result["globalCloseMethod"] = close_name
                break
            except Exception as exc:
                result["warnings"].append("{0} failed: {1}".format(close_name, exc))
    try:
        unreal.SystemLibrary.collect_garbage()
        result["garbageCollected"] = True
    except Exception as exc:
        result["warnings"].append("collect_garbage failed: {0}".format(exc))
    if result["warnings"]:
        for warning in result["warnings"]:
            report.setdefault("issues", []).append({
                "severity": "warning",
                "code": "ue5.inspect.asset_editor_shutdown_warning",
                "message": warning,
            })
    report["assetEditorShutdownPreparation"] = result
    try:
        time.sleep(1.0)
    except Exception:
        pass

def run_request(request_path):
    with open(request_path, "r", encoding="utf-8") as handle:
        request = json.load(handle)
    if request.get("mode") == "ue5_bridge_ready_probe":
        return _run_ready_probe(request_path, request)
    if not _request_project_matches_loaded_project(request):
        return _fail_wrong_project(request_path, request)
    if request.get("mode") == "ue5_author_production_material":
        return _run_author_production_material(request_path, request)
    if request.get("mode") == "ue5_author_skeleton_edit":
        return _run_author_skeleton_edit(request_path, request)
    report_path = request["reportPath"]
    observation_dir = request["observationDir"]
    report = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_editor_inspect",
        "status": "failed",
        "createdUtc": _utc_now(),
        "requestPath": request_path,
        "projectDir": unreal.Paths.project_dir(),
        "observationDir": observation_dir,
        "loadedAssets": [],
        "issues": [],
    }
    try:
        loaded_items = []
        for asset_path in request.get("assets", []):
            asset = _load_asset(asset_path)
            if asset is None:
                report["issues"].append({
                    "severity": "error",
                    "code": "ue5.inspect.asset_load_failed",
                    "assetPath": asset_path,
                    "message": "Asset did not load in the visible UE5 editor.",
                })
                continue
            class_name = _asset_class_name(asset)
            asset_info = {
                "assetPath": asset_path,
                "objectPath": _asset_path_name(asset),
                "className": class_name,
            }
            report["loadedAssets"].append(asset_info)
            loaded_items.append({
                "assetPath": asset_path,
                "asset": asset,
                "className": class_name,
            })

        assets = [item["asset"] for item in loaded_items]
        asset_paths = [item["assetPath"] for item in loaded_items]
        if request.get("syncContentBrowser", True):
            _sync_content_browser(asset_paths, assets, report)
        if request.get("arrangePreviewActors", True):
            _arrange_preview_actors(loaded_items, report, observation_dir)
        if request.get("openAssetEditors", True):
            _open_asset_editors(assets, report)
        if request.get("takeScreenshot", True):
            _take_screenshot(observation_dir, report)
        _prepare_asset_editor_shutdown(assets, report)

        error_count = len([issue for issue in report["issues"] if issue.get("severity") == "error"])
        report["loadedAssetCount"] = len(report["loadedAssets"])
        report["requestedAssetCount"] = len(request.get("assets", []))
        report["warningCount"] = len([issue for issue in report["issues"] if issue.get("severity") == "warning"])
        report["errorCount"] = error_count
        report["status"] = "passed" if error_count == 0 and report["loadedAssetCount"] == report["requestedAssetCount"] else "failed"
        _write_json(report_path, report)
        return report
    except Exception as exc:
        report["status"] = "failed"
        report["issues"].append({
            "severity": "error",
            "code": "ue5.inspect.bridge_exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        })
        _write_json(report_path, report)
        raise

def _main():
    if _is_commandlet_process():
        return
    _write_bridge_status("ready")
    request_path = None
    if os.path.exists(PENDING_REQUEST_PATH):
        with open(PENDING_REQUEST_PATH, "r", encoding="utf-8-sig") as handle:
            request_path = handle.read().strip()
    if request_path:
        try:
            run_request(request_path)
        finally:
            try:
                os.remove(PENDING_REQUEST_PATH)
            except Exception:
                pass

_main()
