# <codex-uefn-verify-bridge>
import importlib as _codex_importlib
import json as _codex_json
import os as _codex_os
import runpy as _codex_runpy
import sys as _codex_sys
import time as _codex_time
import traceback as _codex_traceback


def _codex_status_path():
    try:
        return _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_verify_bridge_status.json")
    except Exception:
        return "codex_uefn_verify_bridge_status.json"


def _codex_write_status(event, extra=None):
    try:
        payload = {
            "schemaVersion": "1.0.0",
            "tool": "CodexUefnTools.Cli",
            "status": "observed",
            "event": event,
            "updated_utc": _codex_time.strftime("%Y-%m-%dT%H:%M:%SZ", _codex_time.gmtime()),
            "script": "init_unreal.py",
        }
        if extra:
            payload["extra"] = extra
        with open(_codex_status_path(), "w", encoding="utf-8") as handle:
            _codex_json.dump(payload, handle, indent=2, sort_keys=True)
    except Exception:
        pass


def _codex_load_registered_packages(python_dir, skipped_names=None, unreal_module=None):
    skipped_names = set(skipped_names or [])
    loaded = []
    skipped = []
    failed = []
    try:
        entries = sorted(_codex_os.listdir(python_dir))
    except Exception as _codex_list_exc:
        return {
            "loaded": loaded,
            "skipped": skipped,
            "failed": [{"package": "<listdir>", "message": str(_codex_list_exc)}],
        }
    for _codex_name in entries:
        if _codex_name.startswith(".") or _codex_name.startswith("__"):
            continue
        _codex_pkg_path = _codex_os.path.join(python_dir, _codex_name)
        if not _codex_os.path.isdir(_codex_pkg_path):
            continue
        if not _codex_os.path.exists(_codex_os.path.join(_codex_pkg_path, "__init__.py")):
            continue
        if _codex_name in skipped_names:
            skipped.append({"package": _codex_name, "reason": "reserved_for_explicit_codex_bootstrap"})
            continue
        try:
            _codex_mod = _codex_importlib.import_module(_codex_name)
            _codex_register = getattr(_codex_mod, "register", None)
            if callable(_codex_register):
                _codex_register()
                loaded.append(_codex_name)
            else:
                skipped.append({"package": _codex_name, "reason": "no_register_function"})
        except Exception as _codex_pkg_exc:
            failed.append({
                "package": _codex_name,
                "message": str(_codex_pkg_exc),
                "traceback": _codex_traceback.format_exc(),
            })
            if unreal_module:
                try:
                    unreal_module.log_error("[CodexUefnTools] Content/Python package loader failed for %s: %s" % (_codex_name, _codex_pkg_exc))
                except Exception:
                    pass
    return {"loaded": loaded, "skipped": skipped, "failed": failed}


def _codex_run_activation_probe():
    try:
        _codex_probe_path = _codex_os.path.join(_codex_os.path.dirname(_codex_os.path.abspath(__file__)), "codex_uefn_python_probe.py")
        if _codex_os.path.exists(_codex_probe_path):
            _codex_runpy.run_path(_codex_probe_path, run_name="__codex_uefn_python_probe__")
        else:
            _codex_write_status("activation_probe_missing", {"path": _codex_probe_path})
    except Exception as _codex_probe_exc:
        _codex_write_status("activation_probe_exception", {"message": str(_codex_probe_exc), "traceback": _codex_traceback.format_exc()})


_codex_write_status("init_unreal_entered")
try:
    _codex_run_activation_probe()
    _codex_dir = _codex_os.path.dirname(_codex_os.path.abspath(__file__))
    if _codex_dir and _codex_dir not in _codex_sys.path:
        _codex_sys.path.insert(0, _codex_dir)
    _codex_unreal = None
    try:
        import unreal as _codex_unreal_module
        _codex_unreal = _codex_unreal_module
        _codex_unreal_module.log("[CodexUefnTools] init_unreal.py entered")
    except Exception:
        pass
    _codex_os.environ["CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE"] = "init_unreal"
    _codex_loader_status = _codex_load_registered_packages(_codex_dir, {"codex_uefn_verify"}, _codex_unreal)
    _codex_write_status("package_loader_completed", _codex_loader_status)
    try:
        import codex_uefn_verify_http_bridge as _codex_http_bridge
        _codex_http_bridge.start()
        _codex_write_status("http_bridge_started", _codex_http_bridge.status())
    except Exception as _codex_http_exc:
        _codex_write_status("http_bridge_exception", {"message": str(_codex_http_exc), "traceback": _codex_traceback.format_exc()})
    import codex_uefn_verify_bridge
    _codex_write_status("bridge_module_imported")
    codex_uefn_verify_bridge.bootstrap("init_unreal")
except Exception as _codex_exc:
    _codex_write_status("init_unreal_exception", {"message": str(_codex_exc), "traceback": _codex_traceback.format_exc()})
    _codex_traceback.print_exc()
# </codex-uefn-verify-bridge>