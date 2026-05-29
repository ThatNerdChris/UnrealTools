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


def normalize_asset_path(asset_path):
    if "." in asset_path.rsplit("/", 1)[-1]:
        return asset_path.rsplit(".", 1)[0]
    return asset_path


def unique(values):
    seen = set()
    result = []
    for value in values:
        if not value:
            continue
        key = value.lower()
        if key in seen:
            continue
        seen.add(key)
        result.append(value)
    return result


def normalize_mount(mount):
    return str(mount or "").strip().strip("/")


def expected_mounts_lower(request):
    return set(
        normalize_mount(mount).lower()
        for mount in request.get("uefn_project_mounts", [])
        if normalize_mount(mount)
    )


def safe_scan_directory(directory, request):
    normalized = "/" + str(directory or "").strip("/")
    parts = [part for part in normalized.strip("/").split("/") if part]
    if len(parts) < 2:
        return False, "refusing_broad_mount_root_scan"
    expected = expected_mounts_lower(request)
    if expected and parts[0].lower() not in expected:
        return False, "directory_not_under_expected_project_mount"
    return True, ""


def asset_path_candidates(asset_path, request):
    normalized = normalize_asset_path(asset_path)
    candidates = []
    if normalized.startswith("/Game/"):
        relative_path = normalized[len("/Game/"):]
        for mount in request.get("uefn_project_mounts", []):
            mount_name = normalize_mount(mount)
            if mount_name:
                candidates.append(f"/{mount_name}/{relative_path}")
    candidates.append(normalized)
    return unique(candidates)


def object_path_candidates(package_path):
    name = package_path.rsplit("/", 1)[-1]
    return unique([package_path, package_path + "." + name])


def scan_candidate_paths(candidates, request):
    directories = unique([candidate.rsplit("/", 1)[0] for candidate in candidates if "/" in candidate])
    results = []
    if not directories:
        return results
    for directory in directories:
        safe, reason = safe_scan_directory(directory, request)
        result = {
            "directory": directory,
            "safe": safe,
            "skipped": not safe,
            "reason": reason,
        }
        if safe:
            try:
                registry = unreal.AssetRegistryHelpers.get_asset_registry()
                registry.scan_paths_synchronous([directory], False)
                result["scan_succeeded"] = True
            except Exception as exc:
                result["scan_succeeded"] = False
                result["scan_error"] = str(exc)
        results.append(result)
    return results


def load_asset(candidates):
    for base_candidate in candidates:
        for candidate in object_path_candidates(base_candidate):
            try:
                loaded = unreal.load_asset(candidate)
                if loaded is not None:
                    return loaded, candidate
            except Exception:
                pass
            try:
                loaded = unreal.EditorAssetLibrary.load_asset(candidate)
                if loaded is not None:
                    return loaded, candidate
            except Exception:
                pass
    return None, candidates[0] if candidates else ""


def path_is_under(path, root):
    if not path or not root:
        return False
    try:
        return os.path.commonpath([os.path.abspath(path), os.path.abspath(root)]) == os.path.abspath(root)
    except Exception:
        return False


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        while True:
            chunk = handle.read(1024 * 1024)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def normalize_fs_path(path):
    if not path:
        return ""
    try:
        return os.path.normcase(os.path.abspath(os.path.normpath(path)))
    except Exception:
        return str(path).replace("\\", "/").rstrip("/").lower()


def paths_equal(left, right):
    return bool(left and right and normalize_fs_path(left) == normalize_fs_path(right))


def call_unreal_path(names):
    for name in names:
        try:
            func = getattr(unreal.Paths, name, None)
            if callable(func):
                value = func()
                if value:
                    return str(value)
        except Exception:
            pass
    return ""


def read_json_file(path):
    if not path or not os.path.exists(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)
    except Exception:
        return None


def build_project_context(request):
    expected_project = request.get("uefn_project") or ""
    expected_content = request.get("uefn_content_path") or ""
    expected_mounts = [normalize_mount(mount) for mount in request.get("uefn_project_mounts", [])]
    expected_mounts = [mount for mount in expected_mounts if mount]
    requested_bridge = request.get("verification_bridge") or {}
    bridge_status_path = requested_bridge.get("http_bridge_status_path") or ""
    bridge_status = read_json_file(bridge_status_path)
    bridge_script = ""
    bridge_script_dir = ""
    if isinstance(bridge_status, dict):
        bridge_script = str(bridge_status.get("script") or "")
        bridge_script_dir = str(bridge_status.get("script_dir") or "")
    bridge_script_under_expected_content = False
    if expected_content and bridge_script_dir:
        bridge_script_under_expected_content = path_is_under(bridge_script_dir, expected_content)
    if expected_content and bridge_script and not bridge_script_under_expected_content:
        bridge_script_under_expected_content = path_is_under(bridge_script, expected_content)
    project_file = call_unreal_path(["project_file_path", "get_project_file_path"])
    project_dir = call_unreal_path(["project_dir", "get_project_dir"])
    project_content = call_unreal_path(["project_content_dir", "get_project_content_dir"])
    identity_verified = False
    identity_reason = ""
    mount_checks = []
    if expected_project and project_file and paths_equal(project_file, expected_project):
        identity_verified = True
        identity_reason = "project_file_path"
    elif expected_content and project_content and paths_equal(project_content, expected_content):
        identity_verified = True
        identity_reason = "project_content_dir"
    elif expected_project and project_dir and paths_equal(project_dir, os.path.dirname(expected_project)):
        identity_verified = True
        identity_reason = "project_dir"
    elif bridge_script_under_expected_content:
        identity_verified = True
        identity_reason = "http_bridge_script_under_expected_content"
    if not identity_verified:
        for mount_name in expected_mounts:
            root = "/" + mount_name
            check = {
                "mount": mount_name,
                "root": root,
                "probe_policy": "skipped",
                "reason": "broad UEFN mount Asset Registry and EditorAssetLibrary probes are disabled because they can freeze or crash pak-heavy UEFN projects",
            }
            mount_checks.append(check)

    return {
        "expected_project": expected_project,
        "expected_content_path": expected_content,
        "expected_content_path_exists": os.path.isdir(expected_content) if expected_content else False,
        "expected_project_file_exists": os.path.isfile(expected_project) if expected_project else False,
        "expected_mounts": expected_mounts,
        "bridge_status_path": bridge_status_path,
        "bridge_status_exists": bridge_status is not None,
        "bridge_script": bridge_script,
        "bridge_script_dir": bridge_script_dir,
        "bridge_script_under_expected_content": bridge_script_under_expected_content,
        "mount_probe_policy": "no_broad_mount_asset_registry_scans",
        "mount_checks": mount_checks,
        "project_file_path": project_file,
        "project_dir": project_dir,
        "project_content_dir": project_content,
        "identity_verified": identity_verified,
        "identity_reason": identity_reason,
    }


def check_asset_load(asset_path, request, role):
    candidates = asset_path_candidates(asset_path, request)
    scan_results = scan_candidate_paths(candidates, request)
    exists = False
    exists_path = ""
    for candidate in candidates:
        try:
            exists = bool(unreal.EditorAssetLibrary.does_asset_exist(candidate))
            if exists:
                exists_path = candidate
                break
        except Exception:
            exists = False
    loaded, loaded_path = load_asset(candidates)
    check = {
        "role": role,
        "asset": asset_path,
        "candidate_asset_paths": candidates,
        "scan_results": scan_results,
        "editor_asset_library_exists": exists,
        "editor_asset_library_path": exists_path,
        "load_path": loaded_path,
        "load_succeeded": loaded is not None,
    }
    if loaded is not None:
        check["class"] = loaded.get_class().get_name()
        try:
            check["package_name"] = loaded.get_outermost().get_name()
        except Exception:
            pass
    return check


def main():
    with open(REQUEST_PATH, "r", encoding="utf-8") as handle:
        request = json.load(handle)
    content_root = request.get("uefn_content_path") or ""
    requested_bridge = request.get("verification_bridge") or {}
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": os.environ.get("CODEX_UEFN_VERIFY_RUNTIME") or request.get("verification_runtime") or "uefn_editor_python_remote_execution",
        "request_path": REQUEST_PATH,
        "uefn_project": request.get("uefn_project"),
        "uefn_project_mounts": request.get("uefn_project_mounts", []),
        "bridge": {
            "mode": os.environ.get("CODEX_UEFN_VERIFY_BRIDGE") or requested_bridge.get("mode", ""),
            "selection": requested_bridge.get("selection", ""),
            "activation_source": os.environ.get("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE") or requested_bridge.get("activation_source", ""),
            "running_process_ids": requested_bridge.get("running_process_ids", []),
            "request_id": os.environ.get("CODEX_UEFN_VERIFY_ID", ""),
            "process_log": os.environ.get("CODEX_UEFN_VERIFY_PROCESS_LOG", ""),
            "pending_file": os.environ.get("CODEX_UEFN_VERIFY_PENDING_FILE", ""),
        },
        "status": "passed",
        "unknown_is_pass": False,
        "project_context": {},
        "asset_checks": [],
        "package_asset_checks": [],
        "file_checks": [],
        "issues": [],
    }
    try:
        report["project_context"] = build_project_context(request)
        if not report["project_context"].get("identity_verified"):
            report["status"] = "failed"
            report["issues"].append({
                "severity": "error",
                "code": "uefn.project_identity_unverified",
                "message": "UEFN Python did not prove that the running project matches the configured UEFN project.",
            })

        for file_entry in request.get("package_files", []):
            destination = file_entry.get("destination_file") or ""
            expected_sha256 = file_entry.get("expected_destination_sha256") or ""
            expected_size_bytes = file_entry.get("expected_destination_size_bytes")
            check = {
                "package": file_entry.get("package"),
                "destination_file": destination,
                "inside_uefn_content": path_is_under(destination, content_root),
                "exists": os.path.exists(destination),
                "expected_sha256": expected_sha256,
                "expected_size_bytes": expected_size_bytes,
                "expected_hash_source": file_entry.get("expected_destination_hash_source") or "",
            }
            if not expected_sha256:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.expected_file_hash_missing",
                    "message": f"post-export expected file hash is missing for: {destination}",
                })
            if check["exists"]:
                check["size_bytes"] = os.path.getsize(destination)
                actual_sha256 = sha256_file(destination)
                check["sha256"] = actual_sha256
                if expected_sha256:
                    check["sha256_matches_expected"] = actual_sha256.lower() == str(expected_sha256).lower()
                    if not check["sha256_matches_expected"]:
                        report["status"] = "failed"
                        report["issues"].append({
                            "severity": "error",
                            "code": "uefn.file_hash_mismatch",
                            "message": f"migrated file hash does not match the post-export hash: {destination}",
                        })
                if expected_size_bytes is not None:
                    try:
                        check["size_matches_expected"] = int(check["size_bytes"]) == int(expected_size_bytes)
                    except Exception:
                        check["size_matches_expected"] = False
                    if not check["size_matches_expected"]:
                        report["status"] = "failed"
                        report["issues"].append({
                            "severity": "error",
                            "code": "uefn.file_size_mismatch",
                            "message": f"migrated file size does not match the post-export size: {destination}",
                        })
            else:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.file_missing",
                    "message": f"expected migrated file missing: {destination}",
                })
            if not check["inside_uefn_content"]:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.path_outside_content",
                    "message": f"destination is outside configured UEFN Content: {destination}",
                })
            report["file_checks"].append(check)

        for asset_path in request.get("assets", []):
            check = check_asset_load(asset_path, request, "requested_root_asset")
            if not check["load_succeeded"]:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.asset_load_failed",
                    "message": f"asset was not loadable in UEFN: {asset_path}",
                })
            report["asset_checks"].append(check)

        seen_packages = set()
        for file_entry in request.get("package_files", []):
            package_path = file_entry.get("package") or ""
            package_key = package_path.lower()
            if not package_path or package_key in seen_packages:
                continue
            seen_packages.add(package_key)
            check = check_asset_load(package_path, request, "migrated_package_or_dependency")
            check["destination_file"] = file_entry.get("destination_file") or ""
            if not check["load_succeeded"]:
                report["status"] = "failed"
                report["issues"].append({
                    "severity": "error",
                    "code": "uefn.package_asset_load_failed",
                    "message": f"migrated package was not loadable in UEFN: {package_path}",
                })
            report["package_asset_checks"].append(check)

        write_report(report)
    except Exception as exc:
        report["status"] = "failed"
        report.setdefault("issues", []).append({
            "severity": "error",
            "code": "uefn.verification_exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        })
        write_report(report)
        raise


main()
