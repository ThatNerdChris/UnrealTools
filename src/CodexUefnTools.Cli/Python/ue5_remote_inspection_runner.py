import json
import math
import os
import sys
import time
import traceback

REMOTE_EXECUTION_DIR = __REMOTE_EXECUTION_DIR__
PROJECT_PATH = __PROJECT_PATH__
BRIDGE_PATH = __BRIDGE_PATH__
REQUEST_PATH = __REQUEST_PATH__
REPORT_PATH = __REPORT_PATH__

def write_report(data):
    os.makedirs(os.path.dirname(REPORT_PATH), exist_ok=True)
    with open(REPORT_PATH, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=2)

def main():
    sys.path.insert(0, REMOTE_EXECUTION_DIR)
    import remote_execution

    report = {
        "schemaVersion": "1.0.0",
        "mode": "ue5_editor_remote_inspection_dispatch",
        "status": "no_nodes",
        "createdUtc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "projectPath": PROJECT_PATH,
        "bridgePath": BRIDGE_PATH,
        "requestPath": REQUEST_PATH,
    }
    remote_exec = remote_execution.RemoteExecution()
    try:
        remote_exec.start()
        deadline = time.time() + 10.0
        nodes = []
        while time.time() < deadline:
            nodes = list(remote_exec.remote_nodes)
            if nodes:
                break
            time.sleep(0.25)
        report["remoteNodes"] = nodes
        if not nodes:
            write_report(report)
            return 2

        normalized_project = PROJECT_PATH.replace("\\", "/").lower()
        project_name = os.path.splitext(os.path.basename(PROJECT_PATH))[0].lower()
        selected = None
        for node in nodes:
            blob = json.dumps(node, sort_keys=True).replace("\\", "/").lower()
            if normalized_project in blob or project_name in blob:
                selected = node
                break
        if selected is None:
            selected = nodes[0]
        report["selectedNode"] = selected

        remote_exec.open_command_connection(selected["node_id"])
        command = (
            "namespace = {'__name__': '__codex_ue5_editor_bridge_remote__'}\n"
            "exec(open(r%r, 'r', encoding='utf-8').read(), namespace)\n"
            "namespace['run_request'](r%r)\n"
        ) % (BRIDGE_PATH, REQUEST_PATH)
        result = remote_exec.run_command(command, unattended=False, exec_mode=remote_execution.MODE_EXEC_FILE)
        report["commandResult"] = result
        report["status"] = "command_sent" if result.get("success") else "command_failed"
        write_report(report)
        return 0 if result.get("success") else 1
    except Exception as exc:
        report["status"] = "exception"
        report["error"] = str(exc)
        report["traceback"] = traceback.format_exc()
        write_report(report)
        return 1
    finally:
        try:
            remote_exec.stop()
        except Exception:
            pass

if __name__ == "__main__":
    raise SystemExit(main())