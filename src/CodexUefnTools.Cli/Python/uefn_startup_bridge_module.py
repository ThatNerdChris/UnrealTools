import json
import os
import runpy
import time
import traceback

_STATE = {
    "handle": None,
    "callback": None,
    "callback_api": "",
    "callback_interval_seconds": 1.0,
    "started": 0.0,
    "ran": False,
    "last_error": "",
    "active": None,
}


def _env(name, default=""):
    return os.environ.get(name, default)


def _int_value(value, default):
    try:
        return int(value)
    except Exception:
        return default


def _int_setting(active, key, env_name, default):
    value = _env(env_name, "")
    if value:
        return _int_value(value, default)
    return _int_value((active or {}).get(key, default), default)


def _bool_value(value, default=False):
    if isinstance(value, bool):
        return value
    if value is None:
        return default
    return str(value).strip().lower() in ("1", "true", "yes", "on")


def _pending_path():
    try:
        return os.path.join(os.path.dirname(os.path.abspath(__file__)), "codex_uefn_verify_pending.json")
    except Exception:
        return "codex_uefn_verify_pending.json"


def _status_path():
    try:
        return os.path.join(os.path.dirname(os.path.abspath(__file__)), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _active_summary(active):
    active = active or {}
    return {
        "source": active.get("source", ""),
        "activation_source": active.get("activation_source", ""),
        "request_id": active.get("request_id", ""),
        "request_path": active.get("request_path", ""),
        "verifier_script": active.get("verifier_script", ""),
        "report_path": active.get("report_path", ""),
        "runtime": active.get("runtime", ""),
        "bridge_mode": active.get("bridge_mode", ""),
        "timeout_seconds": active.get("timeout_seconds", ""),
        "min_wait_seconds": active.get("min_wait_seconds", ""),
        "pending_path": active.get("_pending_path", ""),
    }


def _write_bridge_status(event, active=None, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _utc_now(),
            "process_id": os.getpid(),
            "script_dir": os.path.dirname(os.path.abspath(__file__)),
            "pending_path": _pending_path(),
            "last_error": _STATE.get("last_error", ""),
            "ran": bool(_STATE.get("ran", False)),
            "active": _active_summary(active or _STATE.get("active")),
        }
        if extra:
            payload["extra"] = extra
        with open(_status_path(), "w", encoding="utf-8") as handle:
            json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _load_pending():
    path = _pending_path()
    if not os.path.exists(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            pending = json.load(handle)
    except Exception as exc:
        _STATE["last_error"] = "pending read failed: " + str(exc)
        _write_bridge_status("pending_read_failed", None, {"message": str(exc)})
        return None
    status = str(pending.get("status", "")).strip().lower()
    if status not in ("queued", "pending", "retry", "running"):
        return None
    if not pending.get("verifier_script") or not pending.get("report_path"):
        _STATE["last_error"] = "pending verifier request is missing verifier_script or report_path"
        _write_bridge_status("pending_invalid", pending, {"message": _STATE["last_error"]})
        return None
    pending["_pending_path"] = path
    pending["source"] = "pending_file"
    return pending


def _active_config():
    script = _env("CODEX_UEFN_VERIFY_SCRIPT", "")
    report = _env("CODEX_UEFN_VERIFY_REPORT", "")
    activation_source = _env("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE", "")
    if script and report:
        return {
            "source": "environment",
            "activation_source": activation_source or "process_environment",
            "request_path": _env("CODEX_UEFN_VERIFY_REQUEST", ""),
            "verifier_script": script,
            "report_path": report,
            "request_id": _env("CODEX_UEFN_VERIFY_ID", ""),
            "runtime": _env("CODEX_UEFN_VERIFY_RUNTIME", "uefn_editor_python_startup_bridge"),
            "bridge_mode": _env("CODEX_UEFN_VERIFY_BRIDGE", "project_startup_init_unreal_ue_pythonpath"),
            "timeout_seconds": _int_setting({}, "timeout_seconds", "CODEX_UEFN_VERIFY_TIMEOUT_SECONDS", 1200),
            "min_wait_seconds": _int_setting({}, "min_wait_seconds", "CODEX_UEFN_VERIFY_MIN_WAIT_SECONDS", 30),
            "quit_editor_after_verify": True,
        }
    pending = _load_pending() or {}
    if pending:
        pending["activation_source"] = activation_source or pending.get("activation_source") or pending.get("source") or "pending_file"
    return pending


def _mark_pending(active, status, extra=None):
    if not active or active.get("source") != "pending_file":
        return
    path = active.get("_pending_path") or _pending_path()
    try:
        current = {}
        if os.path.exists(path):
            with open(path, "r", encoding="utf-8") as handle:
                current = json.load(handle)
        current["status"] = status
        current["updated_utc"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
        if status in ("completed", "failed"):
            current["completed_utc"] = current["updated_utc"]
        if extra:
            current["last_result"] = extra
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(current, handle, indent=2, sort_keys=True)
        _write_bridge_status("pending_marked_" + status, active, {"last_result": extra or {}})
    except Exception as exc:
        _STATE["last_error"] = "pending update failed: " + str(exc)
        _write_bridge_status("pending_update_failed", active, {"message": str(exc)})


def _write_failure_report(code, message, active=None, extra=None):
    active = active or _active_config()
    report_path = active.get("report_path") or _env("CODEX_UEFN_VERIFY_REPORT")
    if not report_path:
        return
    os.makedirs(os.path.dirname(report_path), exist_ok=True)
    previous = None
    if os.path.exists(report_path):
        try:
            with open(report_path, "r", encoding="utf-8") as handle:
                existing = json.load(handle)
            previous = {
                "status": existing.get("status", ""),
                "runtime": existing.get("runtime", ""),
                "issue_count": len(existing.get("issues", []) or []),
            }
        except Exception as exc:
            previous = {
                "read_error": str(exc),
            }
    bridge = extra or {}
    bridge.setdefault("activation_source", active.get("activation_source") or os.environ.get("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE", ""))
    bridge.setdefault("active_source", active.get("source", ""))
    if previous is not None:
        bridge["previous_report"] = previous
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": active.get("runtime") or os.environ.get("CODEX_UEFN_VERIFY_RUNTIME", "uefn_editor_python_startup_bridge"),
        "status": "failed",
        "asset_checks": [],
        "file_checks": [],
        "issues": [
            {
                "severity": "error",
                "code": code,
                "message": message,
            }
        ],
        "bridge": bridge,
    }
    with open(report_path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)
    _write_bridge_status("failure_report_written", active, {"code": code, "message": message, "report_path": report_path})


def _request(active):
    request_path = (active or {}).get("request_path") or _env("CODEX_UEFN_VERIFY_REQUEST")
    if not request_path or not os.path.exists(request_path):
        return None
    with open(request_path, "r", encoding="utf-8") as handle:
        return json.load(handle)


def _normalize_fs_path(value):
    try:
        return os.path.abspath(str(value or "")).replace("\\", "/").rstrip("/")
    except Exception:
        return ""


def _path_is_under(path, root):
    path = _normalize_fs_path(path)
    root = _normalize_fs_path(root)
    if not path or not root:
        return False
    lower_path = path.lower()
    lower_root = root.lower()
    return lower_path == lower_root or lower_path.startswith(lower_root + "/")


def _project_root_visible(unreal, request):
    # Do not probe UEFN project roots with EditorAssetLibrary or AssetRegistry here.
    # Broad UEFN mount/root probes can freeze or crash pak-heavy projects.
    content_path = str((request or {}).get("uefn_content_path") or "")
    script_path = globals().get("__file__", "")
    active = _STATE.get("active") or {}
    pending_path = str(active.get("_pending_path") or os.environ.get("CODEX_UEFN_VERIFY_PENDING_FILE") or "")
    _STATE["project_root_probe_policy"] = "no_broad_mount_unreal_api_probes"
    if content_path and _path_is_under(script_path, content_path):
        _STATE["project_root_visible_reason"] = "startup_bridge_script_under_expected_content"
        return True
    if content_path and _path_is_under(pending_path, content_path):
        _STATE["project_root_visible_reason"] = "pending_file_under_expected_content"
        return True
    if content_path and os.path.isdir(content_path):
        _STATE["project_root_visible_reason"] = "expected_content_directory_exists"
        return True
    return False


def _asset_registry_loading(unreal):
    try:
        registry = unreal.AssetRegistryHelpers.get_asset_registry()
        return bool(registry.is_loading_assets())
    except Exception as exc:
        _STATE["last_error"] = str(exc)
        return False


def _ready_to_verify(unreal, elapsed, active, request):
    min_wait = _int_setting(active, "min_wait_seconds", "CODEX_UEFN_VERIFY_MIN_WAIT_SECONDS", 30)
    timeout_seconds = _int_setting(active, "timeout_seconds", "CODEX_UEFN_VERIFY_TIMEOUT_SECONDS", 1200)
    mount_wait = min(180, max(60, timeout_seconds // 4))
    if timeout_seconds > 0:
        ready_bound = max(0, timeout_seconds - 5)
        min_wait = min(min_wait, ready_bound)
        mount_wait = min(mount_wait, ready_bound)
    registry_wait = max(mount_wait, min_wait + 90)
    if timeout_seconds > 0:
        registry_wait = min(registry_wait, max(0, timeout_seconds - 5))
    if elapsed < min_wait:
        return False
    if request is None:
        return False
    if not _project_root_visible(unreal, request) and elapsed < mount_wait:
        return False
    if _asset_registry_loading(unreal) and elapsed < registry_wait:
        return False
    return True


def _request_editor_quit(unreal, active):
    if not _bool_value((active or {}).get("quit_editor_after_verify"), False):
        return
    try:
        unreal.SystemLibrary.quit_editor()
        return
    except Exception:
        pass
    try:
        unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
    except Exception:
        pass


def _publish_active_environment(active):
    values = {
        "CODEX_UEFN_VERIFY_REQUEST": active.get("request_path", ""),
        "CODEX_UEFN_VERIFY_SCRIPT": active.get("verifier_script", ""),
        "CODEX_UEFN_VERIFY_REPORT": active.get("report_path", ""),
        "CODEX_UEFN_VERIFY_RUNTIME": active.get("runtime", "uefn_editor_python_startup_pending_bridge"),
        "CODEX_UEFN_VERIFY_BRIDGE": active.get("bridge_mode", "project_startup_pending_json_init_unreal"),
        "CODEX_UEFN_VERIFY_ID": active.get("request_id", ""),
        "CODEX_UEFN_VERIFY_PENDING_FILE": active.get("_pending_path", ""),
        "CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE": active.get("activation_source", active.get("source", "")),
    }
    for name, value in values.items():
        if value:
            os.environ[name] = str(value)


def _report_status(report_path):
    try:
        with open(report_path, "r", encoding="utf-8") as handle:
            report = json.load(handle)
        return str(report.get("status", ""))
    except Exception:
        return ""


def _unregister_callback(unreal):
    handle = _STATE.get("handle")
    callback_api = _STATE.get("callback_api", "")
    if not handle:
        return
    try:
        if callback_api == "slate_pre_tick" and hasattr(unreal, "unregister_slate_pre_tick_callback"):
            unreal.unregister_slate_pre_tick_callback(handle)
        elif callback_api == "slate_post_tick" and hasattr(unreal, "unregister_slate_post_tick_callback"):
            unreal.unregister_slate_post_tick_callback(handle)
        elif callback_api == "ticker" and hasattr(unreal, "unregister_ticker_callback"):
            unreal.unregister_ticker_callback(handle)
    except Exception as exc:
        _STATE["last_error"] = "callback unregister failed: " + str(exc)
    finally:
        _STATE["handle"] = None
        _STATE["callback"] = None
        _STATE["callback_api"] = ""


def _register_callback(unreal, callback):
    if hasattr(unreal, "register_slate_pre_tick_callback"):
        _STATE["callback_api"] = "slate_pre_tick"
        _STATE["callback_interval_seconds"] = 0.0
        return unreal.register_slate_pre_tick_callback(callback)
    if hasattr(unreal, "register_ticker_callback"):
        _STATE["callback_api"] = "ticker"
        _STATE["callback_interval_seconds"] = 1.0
        return unreal.register_ticker_callback(callback, 1.0)
    if hasattr(unreal, "register_slate_post_tick_callback"):
        _STATE["callback_api"] = "slate_post_tick"
        _STATE["callback_interval_seconds"] = 0.0
        return unreal.register_slate_post_tick_callback(callback)
    raise RuntimeError("UEFN Python does not expose a supported tick callback registration API")


def _tick(delta_seconds):
    import unreal

    if _STATE["ran"]:
        _unregister_callback(unreal)
        return False

    active = _STATE.get("active") or _active_config()
    _STATE["active"] = active
    if not active:
        _STATE["ran"] = True
        _write_bridge_status("tick_no_active_request")
        _unregister_callback(unreal)
        return False

    started = _STATE["started"]
    elapsed = time.time() - started
    timeout_seconds = _int_setting(active, "timeout_seconds", "CODEX_UEFN_VERIFY_TIMEOUT_SECONDS", 1200)
    verifier_script = active.get("verifier_script", "")
    report_path = active.get("report_path", "")

    if elapsed > timeout_seconds:
        _STATE["ran"] = True
        _write_failure_report(
            "uefn.startup_bridge_timeout",
            "UEFN startup Python bridge timed out before the project became ready for verification",
            active,
            {
                "elapsed_seconds": elapsed,
                "last_error": _STATE.get("last_error", ""),
                "request_path": active.get("request_path", ""),
                "verifier_script": verifier_script,
            },
        )
        _mark_pending(active, "failed", {"code": "uefn.startup_bridge_timeout", "report_path": report_path})
        _request_editor_quit(unreal, active)
        _unregister_callback(unreal)
        return False

    request = _request(active)
    if not _ready_to_verify(unreal, elapsed, active, request):
        return True

    _STATE["ran"] = True
    try:
        if not verifier_script or not os.path.exists(verifier_script):
            raise RuntimeError("verification script not found: " + str(verifier_script))
        _publish_active_environment(active)
        _write_bridge_status(
            "verifier_starting",
            active,
            {
                "elapsed_seconds": elapsed,
                "request_path": active.get("request_path", ""),
                "verifier_script": verifier_script,
            },
        )
        _mark_pending(active, "running", {"started_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())})
        runpy.run_path(verifier_script, run_name="__main__")
        if not report_path or not os.path.exists(report_path):
            raise RuntimeError("verification script completed without writing report: " + str(report_path))
        status = _report_status(report_path)
        _mark_pending(active, "completed" if status.lower() == "passed" else "failed", {"report_status": status, "report_path": report_path})
        _write_bridge_status("verifier_completed", active, {"report_status": status, "report_path": report_path})
    except Exception as exc:
        _write_failure_report(
            "uefn.startup_bridge_exception",
            str(exc),
            active,
            {
                "traceback": traceback.format_exc(),
                "request_path": active.get("request_path", ""),
                "verifier_script": verifier_script,
            },
        )
        _mark_pending(active, "failed", {"code": "uefn.startup_bridge_exception", "message": str(exc), "report_path": report_path})
        _write_bridge_status("verifier_exception", active, {"message": str(exc), "report_path": report_path})
    finally:
        _request_editor_quit(unreal, active)
        _unregister_callback(unreal)
    return False


def bootstrap(activation_source=None):
    active = _active_config()
    if active:
        active["activation_source"] = activation_source or active.get("activation_source") or os.environ.get("CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE", "") or active.get("source", "")
    if not active or not active.get("verifier_script") or not active.get("report_path"):
        _write_bridge_status("bootstrap_no_active_request", active)
        return
    try:
        import unreal
        _unregister_callback(unreal)
        _STATE["started"] = time.time()
        _STATE["active"] = active
        _STATE["ran"] = False
        _STATE["last_error"] = ""
        _STATE["callback"] = _tick
        _STATE["handle"] = _register_callback(unreal, _STATE["callback"])
        _write_bridge_status(
            "callback_registered",
            active,
            {
                "callback_api": _STATE.get("callback_api", ""),
                "callback_interval_seconds": _STATE.get("callback_interval_seconds", 0.0),
            },
        )
    except Exception as exc:
        _write_failure_report(
            "uefn.startup_bridge_bootstrap_failed",
            str(exc),
            active,
            {"traceback": traceback.format_exc()},
        )
        _mark_pending(active, "failed", {"code": "uefn.startup_bridge_bootstrap_failed", "message": str(exc)})
        _write_bridge_status("bootstrap_failed", active, {"message": str(exc)})