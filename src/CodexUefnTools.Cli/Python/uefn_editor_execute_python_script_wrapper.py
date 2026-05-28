import json
import os
import runpy
import time
import traceback

VERIFIER_SCRIPT = __VERIFIER_SCRIPT__
REPORT_PATH = __REPORT_PATH__
WRAPPER_STATUS_PATH = __WRAPPER_STATUS_PATH__


def write_status(status, **fields):
    payload = {
        "status": status,
        "time": time.time(),
        "verifier_script": VERIFIER_SCRIPT,
        "report_path": REPORT_PATH,
        "report_exists": os.path.exists(REPORT_PATH),
    }
    payload.update(fields)
    os.makedirs(os.path.dirname(WRAPPER_STATUS_PATH), exist_ok=True)
    with open(WRAPPER_STATUS_PATH, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True)


write_status("started")
try:
    runpy.run_path(VERIFIER_SCRIPT, run_name="__main__")
    write_status("completed")
except BaseException as exc:
    write_status(
        "failed",
        exception_type=type(exc).__name__,
        exception=str(exc),
        traceback=traceback.format_exc(),
    )
    raise