import json
import os
import time
import traceback

import unreal

BRIDGE_PATH = __BRIDGE_PATH__
REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__

def _write_bootstrap_failure(exc):
    data = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_visible_editor_bootstrap",
        "status": "failed",
        "requestPath": REQUEST_PATH,
        "reportPath": REPORT_PATH,
        "bridgePath": BRIDGE_PATH,
        "issues": [{
            "severity": "error",
            "code": "visible_editor_bootstrap.exception",
            "message": str(exc),
            "traceback": traceback.format_exc(),
        }],
    }
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=2)

def _set_python_script_keep_alive(value):
    for library_name in ("EditorPythonScripting", "EditorPythonScriptingLibrary"):
        library = getattr(unreal, library_name, None)
        if library is None:
            continue
        setter = getattr(library, "set_keep_python_script_alive", None)
        if setter is None:
            continue
        try:
            setter(bool(value))
            return True
        except Exception:
            pass
    return False

try:
    namespace = {"__name__": "__codex_ue5_editor_visible_bootstrap__"}
    with open(BRIDGE_PATH, "r", encoding="utf-8") as handle:
        exec(handle.read(), namespace)
    if not os.path.exists(REPORT_PATH):
        namespace["run_request"](REQUEST_PATH)
except Exception as exc:
    _write_bootstrap_failure(exc)
    raise
finally:
    _set_python_script_keep_alive(False)