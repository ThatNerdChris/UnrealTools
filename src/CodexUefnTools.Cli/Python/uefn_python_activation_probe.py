import json
import os
import platform
import sys
import time
import traceback


def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _script_dir():
    try:
        return os.path.dirname(os.path.abspath(__file__))
    except Exception:
        return os.getcwd()


def _status_path():
    return os.path.join(_script_dir(), "codex_uefn_python_probe_status.json")


def _json_default(value):
    try:
        return str(value)
    except Exception:
        return "<unserializable>"


def _write_status(event, status="observed", details=None):
    payload = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "status": status,
        "event": event,
        "updated_utc": _utc_now(),
        "script": os.path.abspath(__file__),
        "script_dir": _script_dir(),
        "pid": os.getpid(),
        "cwd": os.getcwd(),
        "python_version": sys.version,
        "python_executable": sys.executable,
        "platform": platform.platform(),
        "sys_path_head": list(sys.path[:8]),
        "is_full_package_load_verification": False,
    }
    if details is not None:
        payload["details"] = details
    with open(_status_path(), "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True, default=_json_default)
    return payload


def _safe_unreal_path_call(unreal_module, name):
    try:
        paths = getattr(unreal_module, "Paths", None)
        if paths is None:
            return {"status": "missing_paths_type"}
        func = getattr(paths, name, None)
        if not callable(func):
            return {"status": "missing_function"}
        return {"status": "passed", "value": func()}
    except Exception as exc:
        return {"status": "failed", "error": "%s: %s" % (type(exc).__name__, exc)}


_write_status("probe_script_entered")
try:
    details = {
        "activation_surface": "minimal_python_probe",
        "unreal_import_status": "not_attempted",
        "unreal_paths": {},
    }
    try:
        import unreal
        details["unreal_import_status"] = "available"
        details["unreal_module_file"] = getattr(unreal, "__file__", "")
        try:
            unreal.log("[CodexUefnTools] codex_uefn_python_probe.py entered")
        except Exception as log_exc:
            details["unreal_log_status"] = "failed: %s" % log_exc
        for path_name in ("project_dir", "project_content_dir", "project_saved_dir"):
            details["unreal_paths"][path_name] = _safe_unreal_path_call(unreal, path_name)
    except Exception as import_exc:
        details["unreal_import_status"] = "failed"
        details["unreal_import_error"] = "%s: %s" % (type(import_exc).__name__, import_exc)
        details["unreal_import_traceback"] = traceback.format_exc()
    final_status = "passed" if details.get("unreal_import_status") == "available" else "partial"
    _write_status("probe_completed", final_status, details)
except Exception as exc:
    try:
        _write_status("probe_exception", "failed", {
            "error": "%s: %s" % (type(exc).__name__, exc),
            "traceback": traceback.format_exc(),
        })
    except Exception:
        pass
    raise