import json
import os
import sys
import time
import traceback

REMOTE_EXECUTION_PATH = __REMOTE_EXECUTION_PATH__
VERIFY_SCRIPT = __VERIFY_SCRIPT__
REPORT_PATH = __REPORT_PATH__
BRIDGE_LOG_PATH = __BRIDGE_LOG_PATH__
PROJECT_MARKERS = __PROJECT_MARKERS__
TIMEOUT_SECONDS = __TIMEOUT_SECONDS__


def normalize_text(value):
    return str(value or "").replace("\\", "/").lower()


def write_bridge_log(payload):
    os.makedirs(os.path.dirname(BRIDGE_LOG_PATH), exist_ok=True)
    with open(BRIDGE_LOG_PATH, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True, default=str)


def write_failure_report(code, message, extra=None):
    if os.path.exists(REPORT_PATH):
        return
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    report = {
        "schemaVersion": "1.0.0",
        "tool": "CodexUefnTools.Cli",
        "runtime": "uefn_editor_python_remote_execution",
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
        "bridge": extra or {},
    }
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)


def fail(code, message, extra=None):
    payload = {"status": "failed", "code": code, "message": message, "extra": extra or {}}
    write_bridge_log(payload)
    write_failure_report(code, message, extra)
    print(json.dumps(payload, sort_keys=True, default=str), flush=True)
    return 1


def node_text(node):
    try:
        return normalize_text(json.dumps(node, sort_keys=True, default=str))
    except Exception:
        return normalize_text(node)


def select_matching_node(nodes):
    markers = [normalize_text(marker) for marker in PROJECT_MARKERS if normalize_text(marker)]
    for node in nodes:
        text = node_text(node)
        for marker in markers:
            if marker in text:
                selected = dict(node)
                selected["_selection_reason"] = "marker:" + marker
                return selected
    if len(nodes) == 1:
        selected = dict(nodes[0])
        selected["_selection_reason"] = "single_live_node"
        return selected
    return None


def make_remote_exec(remote_execution, bind_address):
    config = remote_execution.RemoteExecutionConfig()
    config.multicast_bind_address = bind_address
    config.multicast_group_endpoint = ("239.0.0.1", 6766)
    config.command_endpoint = ("127.0.0.1", 6776)
    return remote_execution.RemoteExecution(config)


def try_discover(remote_execution, bind_address, discovery_seconds):
    attempt = {
        "bind_address": bind_address,
        "multicast_group_endpoint": "239.0.0.1:6766",
        "command_endpoint": "127.0.0.1:6776",
        "nodes": [],
        "selected": None,
        "error": None,
    }
    remote_exec = None
    try:
        remote_exec = make_remote_exec(remote_execution, bind_address)
        remote_exec.start()
        started = time.time()
        deadline = started + discovery_seconds
        selected = None
        last_nodes = []
        while time.time() < deadline:
            nodes = list(remote_exec.remote_nodes)
            if nodes:
                last_nodes = nodes
                selected = select_matching_node(nodes)
                if selected is not None:
                    break
            time.sleep(1.0)
        attempt["nodes"] = last_nodes
        attempt["selected"] = selected
        if selected is not None:
            return remote_exec, attempt
    except Exception as exc:
        attempt["error"] = str(exc)
        attempt["traceback"] = traceback.format_exc()

    try:
        if remote_exec is not None:
            remote_exec.stop()
    except Exception:
        pass
    return None, attempt


def read_report():
    if not os.path.exists(REPORT_PATH):
        return None
    with open(REPORT_PATH, "r", encoding="utf-8") as handle:
        return json.load(handle)


def main():
    if not os.path.exists(REMOTE_EXECUTION_PATH):
        return fail("uefn.remote_execution_missing", "remote_execution.py not found: " + REMOTE_EXECUTION_PATH)
    if not os.path.exists(VERIFY_SCRIPT):
        return fail("uefn.verify_script_missing", "verification script not found: " + VERIFY_SCRIPT)

    sys.path.insert(0, os.path.dirname(REMOTE_EXECUTION_PATH))
    import remote_execution

    timeout_seconds = TIMEOUT_SECONDS if TIMEOUT_SECONDS > 0 else 1200
    discovery_seconds = min(timeout_seconds, max(15, min(60, timeout_seconds // 4)))
    remote_exec = None
    try:
        selected = None
        discovery_attempts = []
        for bind_address in ["127.0.0.1", "0.0.0.0"]:
            remote_exec, attempt = try_discover(remote_execution, bind_address, discovery_seconds)
            discovery_attempts.append(attempt)
            selected = attempt.get("selected")
            if remote_exec is not None and selected is not None:
                break

        if selected is None:
            all_nodes = []
            for attempt in discovery_attempts:
                all_nodes.extend(attempt.get("nodes") or [])
            last_nodes = all_nodes
            if not last_nodes:
                return fail(
                    "uefn.remote_node_not_found",
                    "Live UEFN Python remote execution was not discovered. Prepare the UEFN bridge, open the configured UEFN project, run the manual bridge command in the UEFN Python console if needed, then use --runtime pending-status. The UEFN commandlet runtime is diagnostic-only.",
                    {
                        "bridge_log": BRIDGE_LOG_PATH,
                        "discovery_seconds": discovery_seconds,
                        "discovery_attempts": discovery_attempts,
                        "project_markers": PROJECT_MARKERS,
                        "nodes": [],
                    },
                )
            return fail(
                "uefn.remote_node_ambiguous",
                "Multiple Python remote execution nodes were discovered but none matched the configured UEFN project.",
                {
                    "bridge_log": BRIDGE_LOG_PATH,
                    "discovery_attempts": discovery_attempts,
                    "project_markers": PROJECT_MARKERS,
                    "nodes": last_nodes,
                },
            )

        write_bridge_log({"status": "node_selected", "node": selected, "discovery_attempts": discovery_attempts})
        remote_exec.open_command_connection(selected["node_id"])
        command = VERIFY_SCRIPT.replace("\\", "/")
        result = remote_exec.run_command(command, unattended=True, exec_mode=remote_execution.MODE_EXEC_FILE, raise_on_failure=False)
        report = read_report()
        if report is None:
            for _ in range(30):
                time.sleep(1.0)
                report = read_report()
                if report is not None:
                    break

        if report is None:
            return fail(
                "uefn.report_missing",
                "Live UEFN verification finished without writing a report.",
                {"bridge_log": BRIDGE_LOG_PATH, "remote_result": result, "node": selected},
            )

        write_bridge_log({"status": "completed", "node": selected, "remote_result": result, "report_status": report.get("status")})
        if not result.get("success", False):
            return 1
        return 0 if str(report.get("status", "")).lower() == "passed" else 1
    except Exception as exc:
        return fail(
            "uefn.remote_verification_exception",
            str(exc),
            {"traceback": traceback.format_exc(), "bridge_log": BRIDGE_LOG_PATH},
        )
    finally:
        try:
            remote_exec.stop()
        except Exception:
            pass


sys.exit(main())