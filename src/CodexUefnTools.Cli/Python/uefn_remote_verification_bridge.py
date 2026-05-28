import json
import os
import subprocess
import sys
import time
import traceback

UEFN_EXE = __UEFN_EXE__
UEFN_PROJECT = __UEFN_PROJECT__
REMOTE_EXECUTION_PATH = __REMOTE_EXECUTION_PATH__
VERIFY_SCRIPT = __VERIFY_SCRIPT__
REPORT_PATH = __REPORT_PATH__
UEFN_PROCESS_LOG_PATH = __UEFN_PROCESS_LOG_PATH__
PROJECT_MARKERS = __PROJECT_MARKERS__
TIMEOUT_SECONDS = __TIMEOUT_SECONDS__


def normalize_text(value):
    return str(value or "").replace("\\", "/").lower()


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
    write_failure_report(code, message, extra)
    print(json.dumps({"status": "failed", "code": code, "message": message, "extra": extra or {}}, sort_keys=True), flush=True)
    return 1


def node_text(node):
    try:
        return normalize_text(json.dumps(node, sort_keys=True, default=str))
    except Exception:
        return normalize_text(node)


def select_matching_node(nodes, started_pid):
    markers = [normalize_text(marker) for marker in PROJECT_MARKERS if normalize_text(marker)]
    for node in nodes:
        text = node_text(node)
        if str(started_pid) in text:
            node["_selection_reason"] = "process_id"
            return node
        for marker in markers:
            if marker in text:
                node["_selection_reason"] = f"marker:{marker}"
                return node
    return None


def read_report_status():
    if not os.path.exists(REPORT_PATH):
        return None
    with open(REPORT_PATH, "r", encoding="utf-8") as handle:
        return json.load(handle)


def main():
    if not os.path.exists(UEFN_EXE):
        return fail("uefn.executable_missing", f"UEFN executable not found: {UEFN_EXE}")
    if not os.path.exists(UEFN_PROJECT):
        return fail("uefn.project_missing", f"UEFN project not found: {UEFN_PROJECT}")
    if not os.path.exists(REMOTE_EXECUTION_PATH):
        return fail("uefn.remote_execution_missing", f"remote_execution.py not found: {REMOTE_EXECUTION_PATH}")
    if not os.path.exists(VERIFY_SCRIPT):
        return fail("uefn.verify_script_missing", f"verification script not found: {VERIFY_SCRIPT}")

    sys.path.insert(0, os.path.dirname(REMOTE_EXECUTION_PATH))
    import remote_execution

    timeout_seconds = TIMEOUT_SECONDS if TIMEOUT_SECONDS > 0 else 1200
    fallback_seconds = min(120, max(45, timeout_seconds // 4))
    os.makedirs(os.path.dirname(UEFN_PROCESS_LOG_PATH), exist_ok=True)
    log_handle = open(UEFN_PROCESS_LOG_PATH, "w", encoding="utf-8", errors="replace")
    process = None
    remote_exec = None

    try:
        creationflags = 0
        if os.name == "nt":
            creationflags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
        process = subprocess.Popen(
            [UEFN_EXE, UEFN_PROJECT, "-NoSplash", "-NoSound", "-unattended"],
            cwd=os.path.dirname(UEFN_PROJECT),
            stdout=log_handle,
            stderr=subprocess.STDOUT,
            creationflags=creationflags,
        )
        print(json.dumps({"status": "launching", "pid": process.pid, "uefn_log": UEFN_PROCESS_LOG_PATH}), flush=True)

        config = remote_execution.RemoteExecutionConfig()
        config.multicast_bind_address = "127.0.0.1"
        config.multicast_group_endpoint = ("239.0.0.1", 6766)
        config.command_endpoint = ("127.0.0.1", 6776)

        remote_exec = remote_execution.RemoteExecution(config)
        remote_exec.start()

        started = time.time()
        deadline = started + timeout_seconds
        selected = None
        last_nodes = []
        while time.time() < deadline:
            if process.poll() is not None:
                return fail(
                    "uefn.exited_before_verification",
                    f"UEFN exited before verification could run, exit code {process.returncode}",
                    {"uefn_process_log": UEFN_PROCESS_LOG_PATH, "nodes": last_nodes},
                )
            nodes = list(remote_exec.remote_nodes)
            if nodes:
                last_nodes = nodes
                selected = select_matching_node(nodes, process.pid)
                if selected is not None:
                    break
                if len(nodes) == 1 and (time.time() - started) >= fallback_seconds:
                    selected = nodes[0]
                    selected["_selection_reason"] = "single_node_after_launch"
                    break
            time.sleep(1.0)

        if selected is None:
            return fail(
                "uefn.remote_node_not_found",
                "UEFN Python remote execution node was not discovered for the target project",
                {"uefn_process_log": UEFN_PROCESS_LOG_PATH, "nodes": last_nodes},
            )

        print(json.dumps({"status": "node_selected", "node": selected}, sort_keys=True, default=str), flush=True)
        remote_exec.open_command_connection(selected["node_id"])
        command = VERIFY_SCRIPT.replace("\\", "/")
        result = remote_exec.run_command(command, unattended=True, exec_mode=remote_execution.MODE_EXEC_FILE, raise_on_failure=False)
        print(json.dumps({"status": "command_result", "result": result}, sort_keys=True, default=str), flush=True)

        report = read_report_status()
        if report is None:
            for _ in range(30):
                time.sleep(1.0)
                report = read_report_status()
                if report is not None:
                    break

        if report is None:
            return fail(
                "uefn.report_missing",
                "UEFN verification command finished without writing a report",
                {"uefn_process_log": UEFN_PROCESS_LOG_PATH, "remote_result": result, "node": selected},
            )

        if not result.get("success", False):
            return 1

        return 0 if str(report.get("status", "")).lower() == "passed" else 1
    except Exception as exc:
        return fail(
            "uefn.remote_verification_exception",
            str(exc),
            {"traceback": traceback.format_exc(), "uefn_process_log": UEFN_PROCESS_LOG_PATH},
        )
    finally:
        try:
            if remote_exec is not None:
                remote_exec.stop()
        except Exception:
            pass
        try:
            if process is not None and process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=30)
                except Exception:
                    process.kill()
        except Exception:
            pass
        try:
            log_handle.close()
        except Exception:
            pass


sys.exit(main())