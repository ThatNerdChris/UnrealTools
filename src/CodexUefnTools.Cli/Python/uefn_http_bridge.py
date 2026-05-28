import json
import os
import runpy
import sys
import threading
import time
import traceback
from collections import deque
from http.server import BaseHTTPRequestHandler, HTTPServer

APP_NAME = "CodexUefnTools Verification Bridge"
DEFAULT_PORT = __DEFAULT_PORT__
MAX_PORT = __MAX_PORT__


def _env_int(name, default, minimum=1, maximum=128):
    try:
        raw = os.environ.get(name, "")
        value = int(str(raw).strip()) if str(raw).strip() else int(default)
    except Exception:
        value = int(default)
    value = max(int(minimum), value)
    if maximum is not None:
        value = min(int(maximum), value)
    return value


TICK_BATCH_LIMIT = _env_int("CODEX_UEFN_HTTP_TICK_BATCH_LIMIT", 1, 1, 16)
MAX_QUEUE_DEPTH = _env_int("CODEX_UEFN_HTTP_MAX_QUEUE_DEPTH", 16, TICK_BATCH_LIMIT, 128)

_STATE = {
    "server": None,
    "server_thread": None,
    "tick_handle": None,
    "tick_api": "",
    "port": 0,
    "started_utc": "",
    "command_count": 0,
    "completed_count": 0,
    "failed_count": 0,
    "last_error": "",
    "last_event": "",
    "current_job": None,
    "last_job": None,
}
_QUEUE = deque()
_LOCK = threading.Lock()


def _utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def _script_dir():
    try:
        return os.path.dirname(os.path.abspath(__file__))
    except Exception:
        return os.getcwd()


def _status_path():
    return os.path.join(_script_dir(), "codex_uefn_verify_http_bridge_status.json")


def _json_default(value):
    try:
        return str(value)
    except Exception:
        return "<unserializable>"


def _write_json(path, payload):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True, default=_json_default)


def _log(message, level="log"):
    text = "[CodexUefnTools HTTP Bridge] " + str(message)
    try:
        import unreal
        if level == "error" and hasattr(unreal, "log_error"):
            unreal.log_error(text)
        elif level == "warning" and hasattr(unreal, "log_warning"):
            unreal.log_warning(text)
        else:
            unreal.log(text)
    except Exception:
        print(text, flush=True)


def _status_payload(event=None, extra=None):
    with _LOCK:
        queue_depth = len(_QUEUE)
        current_job = dict(_STATE.get("current_job") or {})
        active_job_count = 1 if current_job else 0
        last_job = dict(_STATE.get("last_job") or {})
        payload = {
            "schemaVersion": "1.0.0",
            "app": APP_NAME,
            "tool": "CodexUefnTools.Cli",
            "status": "running" if _STATE.get("server") is not None else "stopped",
            "event": event or _STATE.get("last_event") or "status",
            "updated_utc": _utc_now(),
            "started_utc": _STATE.get("started_utc", ""),
            "pid": os.getpid(),
            "port": _STATE.get("port", 0),
            "url": ("http://127.0.0.1:%s" % _STATE.get("port")) if _STATE.get("port") else "",
            "script": os.path.abspath(__file__),
            "script_dir": _script_dir(),
            "queue_depth": queue_depth,
            "active_job_count": active_job_count,
            "effective_queue_depth": queue_depth + active_job_count,
            "max_queue_depth": MAX_QUEUE_DEPTH,
            "tick_batch_limit": TICK_BATCH_LIMIT,
            "backpressure_policy": "http_503_when_active_plus_queued_jobs_reaches_max_queue_depth",
            "command_count": _STATE.get("command_count", 0),
            "completed_count": _STATE.get("completed_count", 0),
            "failed_count": _STATE.get("failed_count", 0),
            "tick_api": _STATE.get("tick_api", ""),
            "last_error": _STATE.get("last_error", ""),
            "current_job": current_job,
            "last_job": last_job,
        }
    if extra:
        payload["extra"] = extra
    return payload


def _write_status(event, extra=None):
    with _LOCK:
        _STATE["last_event"] = event
    try:
        _write_json(_status_path(), _status_payload(event, extra))
    except Exception:
        pass


def _write_failure_report(report_path, code, message, bridge=None):
    if not report_path:
        return
    if os.path.exists(report_path):
        return
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "uefn_editor_python_http_bridge",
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
        "bridge": bridge or {},
    }
    _write_json(report_path, report)


def _read_report_status(report_path):
    try:
        with open(report_path, "r", encoding="utf-8") as handle:
            report = json.load(handle)
        return str(report.get("status", ""))
    except Exception:
        return ""


def _make_job(payload):
    job_id = str(payload.get("request_id") or payload.get("job_id") or ("job-" + str(int(time.time() * 1000))))
    verifier_script = str(payload.get("verifier_script") or "")
    report_path = str(payload.get("report_path") or "")
    request_path = str(payload.get("request_path") or "")
    timeout_seconds = int(payload.get("timeout_seconds") or 1200)
    return {
        "job_id": job_id,
        "status": "queued",
        "queued_utc": _utc_now(),
        "request_path": request_path,
        "verifier_script": verifier_script,
        "report_path": report_path,
        "timeout_seconds": timeout_seconds,
    }


def _publish_job_environment(job):
    values = {
        "CODEX_UEFN_VERIFY_REQUEST": job.get("request_path", ""),
        "CODEX_UEFN_VERIFY_SCRIPT": job.get("verifier_script", ""),
        "CODEX_UEFN_VERIFY_REPORT": job.get("report_path", ""),
        "CODEX_UEFN_VERIFY_RUNTIME": "uefn_editor_python_http_bridge",
        "CODEX_UEFN_VERIFY_BRIDGE": "live_editor_http_tick_bridge",
        "CODEX_UEFN_VERIFY_ID": job.get("job_id", ""),
        "CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE": "http_bridge",
    }
    for name, value in values.items():
        if value:
            os.environ[name] = str(value)


def _finish_job(job, status, error=None):
    job["status"] = status
    job["completed_utc"] = _utc_now()
    if error:
        job["error"] = error
    with _LOCK:
        _STATE["current_job"] = None
        _STATE["last_job"] = dict(job)
        if status == "completed":
            _STATE["completed_count"] = int(_STATE.get("completed_count", 0)) + 1
        else:
            _STATE["failed_count"] = int(_STATE.get("failed_count", 0)) + 1
            _STATE["last_error"] = error or status


def _run_job(job):
    verifier_script = job.get("verifier_script", "")
    report_path = job.get("report_path", "")
    job["status"] = "running"
    job["started_utc"] = _utc_now()
    with _LOCK:
        _STATE["current_job"] = dict(job)
    _write_status("job_started", {"job": job})

    try:
        if not verifier_script or not os.path.exists(verifier_script):
            raise RuntimeError("verification script not found: " + str(verifier_script))
        if not report_path:
            raise RuntimeError("report_path is required")
        _publish_job_environment(job)
        runpy.run_path(verifier_script, run_name="__main__")
        if not os.path.exists(report_path):
            raise RuntimeError("verification script completed without writing report: " + str(report_path))
        report_status = _read_report_status(report_path)
        job["report_status"] = report_status
        _finish_job(job, "completed" if report_status.lower() == "passed" else "failed")
        _write_status("job_completed", {"job": job, "report_status": report_status})
    except Exception as exc:
        message = str(exc)
        trace = traceback.format_exc()
        _write_failure_report(
            report_path,
            "uefn.http_bridge_verification_exception",
            message,
            {
                "job": job,
                "traceback": trace,
                "status_path": _status_path(),
            },
        )
        _finish_job(job, "failed", message)
        _write_status("job_failed", {"job": job, "message": message, "traceback": trace})


def _tick(delta_time):
    processed = 0
    while processed < TICK_BATCH_LIMIT:
        job = None
        with _LOCK:
            if _STATE.get("current_job") is None and _QUEUE:
                job = _QUEUE.popleft()
                _STATE["current_job"] = dict(job)
        if job is None:
            break
        _run_job(job)
        processed += 1
    return True


def _register_tick_callback():
    import unreal
    if hasattr(unreal, "register_slate_post_tick_callback"):
        _STATE["tick_api"] = "register_slate_post_tick_callback"
        return unreal.register_slate_post_tick_callback(_tick)
    if hasattr(unreal, "register_slate_pre_tick_callback"):
        _STATE["tick_api"] = "register_slate_pre_tick_callback"
        return unreal.register_slate_pre_tick_callback(_tick)
    if hasattr(unreal, "register_ticker_callback"):
        _STATE["tick_api"] = "register_ticker_callback"
        return unreal.register_ticker_callback(_tick, 0.1)
    raise RuntimeError("UEFN Python does not expose a Slate or ticker callback API")


def _find_free_port():
    import socket
    for port in range(DEFAULT_PORT, MAX_PORT + 1):
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        try:
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            sock.bind(("127.0.0.1", port))
            return port
        except OSError:
            continue
        finally:
            try:
                sock.close()
            except Exception:
                pass
    raise RuntimeError("No free port in %s-%s" % (DEFAULT_PORT, MAX_PORT))


def _send(handler, status_code, payload):
    data = json.dumps(payload, sort_keys=True, default=_json_default).encode("utf-8")
    handler.send_response(status_code)
    handler.send_header("Content-Type", "application/json")
    handler.send_header("Content-Length", str(len(data)))
    handler.end_headers()
    handler.wfile.write(data)


class _Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        return

    def do_GET(self):
        _send(self, 200, _status_payload("http_get"))

    def do_POST(self):
        try:
            length = int(self.headers.get("Content-Length", "0") or "0")
            raw = self.rfile.read(length) if length > 0 else b"{}"
            payload = json.loads(raw.decode("utf-8") or "{}")
            command = str(payload.get("command") or payload.get("cmd") or "status").lower()
            if command in ("status", "ping"):
                _send(self, 200, _status_payload("http_status"))
                return
            if command in ("verify", "verify_async", "run_verifier"):
                job = _make_job(payload)
                rejection = None
                with _LOCK:
                    active_job_count = 1 if _STATE.get("current_job") is not None else 0
                    effective_queue_depth = len(_QUEUE) + active_job_count
                    if effective_queue_depth >= MAX_QUEUE_DEPTH:
                        _STATE["last_error"] = "verification queue saturated"
                        rejection = {
                            "status": "failed",
                            "code": "uefn.http_bridge_queue_saturated",
                            "error": "verification queue saturated",
                            "max_queue_depth": MAX_QUEUE_DEPTH,
                            "queue_depth": len(_QUEUE),
                            "active_job_count": active_job_count,
                            "effective_queue_depth": effective_queue_depth,
                            "tick_batch_limit": TICK_BATCH_LIMIT,
                            "job": job,
                        }
                    else:
                        _QUEUE.append(job)
                        _STATE["command_count"] = int(_STATE.get("command_count", 0)) + 1
                if rejection is not None:
                    _write_status("job_rejected_queue_saturated", rejection)
                    _send(self, 503, rejection)
                    return
                _write_status("job_queued", {"job": job})
                _send(self, 202, {"status": "accepted", "job": job, "bridge": _status_payload("job_queued")})
                return
            _send(self, 400, {"status": "failed", "error": "unknown command: " + command})
        except Exception as exc:
            trace = traceback.format_exc()
            with _LOCK:
                _STATE["last_error"] = str(exc)
            _write_status("http_post_exception", {"message": str(exc), "traceback": trace})
            _send(self, 500, {"status": "failed", "error": str(exc), "traceback": trace})


def status():
    payload = _status_payload("status")
    _write_status("status")
    return payload


def start(port=0):
    already_running = False
    with _LOCK:
        already_running = _STATE.get("server") is not None
    if already_running:
        payload = _status_payload("already_running")
        _write_status("already_running")
        return payload

    if _script_dir() not in sys.path:
        sys.path.insert(0, _script_dir())

    chosen_port = int(port or 0)
    if chosen_port <= 0:
        chosen_port = _find_free_port()

    server = HTTPServer(("127.0.0.1", chosen_port), _Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    tick_handle = _register_tick_callback()
    with _LOCK:
        _STATE["server"] = server
        _STATE["server_thread"] = thread
        _STATE["tick_handle"] = tick_handle
        _STATE["port"] = chosen_port
        _STATE["started_utc"] = _utc_now()
        _STATE["last_error"] = ""
    thread.start()
    _log("listener started on http://127.0.0.1:%s using %s; tick_batch_limit=%s max_queue_depth=%s" % (chosen_port, _STATE.get("tick_api", ""), TICK_BATCH_LIMIT, MAX_QUEUE_DEPTH))
    _write_status("started", {"port": chosen_port, "tick_batch_limit": TICK_BATCH_LIMIT, "max_queue_depth": MAX_QUEUE_DEPTH})
    return _status_payload("started")


def register():
    return start()


if __name__ == "__main__":
    print(json.dumps(start(), sort_keys=True, default=_json_default), flush=True)