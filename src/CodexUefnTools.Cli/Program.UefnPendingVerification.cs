using System.Diagnostics;
using System.Globalization;
using System.IO.Pipes;
using System.Net.Http;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;
using System.Threading;
using System.Xml.Linq;

namespace CodexUefnTools.Cli;

internal static partial class Program
{
    private static int ReportUefnPendingStartupVerificationStatus(JsonObject config, Dictionary<string, List<string>> options)
    {
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"VerifyUefnPendingStatus-{id}.json");
        var contentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var pendingPathOption = Get(options, "pending-path") ?? Get(options, "pending");
        var pendingPath = string.IsNullOrWhiteSpace(pendingPathOption)
            ? Path.Combine(contentPath, "Python", "codex_uefn_verify_pending.json")
            : pendingPathOption;
        if (!Path.IsPathRooted(pendingPath))
        {
            pendingPath = Path.GetFullPath(Path.Combine(WorkspaceRoot(), pendingPath));
        }

        var waitSeconds = ParseIntOption(Get(options, "wait-seconds") ?? Get(options, "watch-seconds") ?? "0", "--wait-seconds");
        if (waitSeconds < 0)
        {
            throw new InvalidOperationException("--wait-seconds must be zero or greater.");
        }
        var pollSeconds = ParseIntOption(Get(options, "poll-seconds") ?? "5", "--poll-seconds");
        if (pollSeconds < 1)
        {
            throw new InvalidOperationException("--poll-seconds must be at least 1.");
        }

        var uefnExe = ResolveUefnEditorExe(config);
        var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var revisionControlIgnore = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var restartReason = ((string?)hostRuntimeDiagnostics["restart_reason"] ?? "").Trim();
        var manualBridgeCanRunInCurrentEditor = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var manualBridgeCanActivateInCurrentEditor = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);

        DateTimeOffset? waitStartedUtc = null;
        DateTimeOffset? waitEndedUtc = null;
        var waitPollCount = 0;
        var waitOutcome = waitSeconds > 0 ? "timeout" : "not_requested";
        if (waitSeconds > 0)
        {
            waitStartedUtc = DateTimeOffset.UtcNow;
            var deadlineUtc = waitStartedUtc.Value.AddSeconds(waitSeconds);
            while (true)
            {
                waitPollCount++;
                var snapshot = ReadUefnPendingStartupVerificationSnapshot(pendingPath);
                if (snapshot.Passed)
                {
                    waitOutcome = "passed";
                    break;
                }
                if (snapshot.TerminalFailure)
                {
                    waitOutcome = "terminal_failure";
                    break;
                }
                if (restartRequired && !manualBridgeCanActivateInCurrentEditor)
                {
                    waitOutcome = "blocked_restart_required";
                    break;
                }

                var now = DateTimeOffset.UtcNow;
                if (now >= deadlineUtc)
                {
                    waitOutcome = "timeout";
                    break;
                }

                var sleepSeconds = Math.Min(pollSeconds, Math.Max(1, (int)Math.Ceiling((deadlineUtc - now).TotalSeconds)));
                System.Threading.Thread.Sleep(TimeSpan.FromSeconds(sleepSeconds));
            }
            waitEndedUtc = DateTimeOffset.UtcNow;
        }

        if (waitSeconds > 0)
        {
            hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
            restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
            localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
            restartReason = ((string?)hostRuntimeDiagnostics["restart_reason"] ?? "").Trim();
            manualBridgeCanRunInCurrentEditor = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
            manualBridgeCanActivateInCurrentEditor = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);
        }

        var pendingDirectory = Path.GetDirectoryName(pendingPath) ?? Path.Combine(contentPath, "Python");
        var bridgeStatusPath = Path.Combine(pendingDirectory, "codex_uefn_verify_bridge_status.json");
        var httpBridgeStatusPath = BuildUefnHttpBridgeStatusPath(config);
        var httpBridgeProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var httpBridgeReady = string.Equals((string?)httpBridgeProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var httpBridgeRuntimeState = BuildUefnHttpBridgeRuntimeState(config, uefnExe, httpBridgeProbe, hostRuntimeDiagnostics);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, hostRuntimeDiagnostics, httpBridgeProbe);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var pythonInterpreterNotInitialized = string.Equals(
            pythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationNotObserved = string.Equals(
            pythonActivationStatus,
            "python_available_activation_not_observed",
            StringComparison.OrdinalIgnoreCase);
        var issues = new JsonArray();
        var nextActions = new JsonArray();
        var manualBridgeActivation = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics);
        var restartGate = new JsonObject
        {
            ["status"] = restartRequired
                ? manualBridgeCanRunInCurrentEditor
                    ? "manual_bridge_available"
                    : manualBridgeCanActivateInCurrentEditor
                        ? "manual_bridge_activation_available"
                        : "blocked"
                : "clear",
            ["restart_required"] = restartRequired,
            ["reason"] = restartRequired ? restartReason : "",
            ["running_uefn_process_count"] = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0,
            ["startup_reload_cutoff_utc"] = (string?)hostRuntimeDiagnostics["startup_reload_cutoff_utc"],
            ["startup_or_remote_requires_restart"] = restartRequired,
            ["local_project_python_permission_reload_required"] = localProjectPythonReloadRequired,
            ["manual_bridge_can_run_without_restart"] = manualBridgeCanRunInCurrentEditor,
            ["manual_bridge_can_activate_without_restart"] = manualBridgeCanActivateInCurrentEditor,
            ["manual_bridge_status"] = (string?)manualBridgeActivation["status"],
            ["can_complete_pending_startup_without_editor_restart"] = !restartRequired || manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor
        };
        if (restartRequired)
        {
            restartGate["next_safe_command_after_restart"] = "verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2";
        }

        var bridge = new JsonObject
        {
            ["host_runtime_diagnostics"] = hostRuntimeDiagnostics,
            ["startup_restart_gate"] = restartGate,
            ["manual_bridge_activation"] = manualBridgeActivation,
            ["revision_control_ignore"] = revisionControlIgnore,
            ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
            ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
            ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
            ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
            ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
            ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
            ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
            ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
            ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
            ["http_bridge_status_path"] = httpBridgeStatusPath,
            ["http_bridge_status_exists"] = !string.IsNullOrWhiteSpace(httpBridgeStatusPath) && File.Exists(httpBridgeStatusPath),
            ["http_bridge_probe"] = httpBridgeProbe.DeepClone(),
            ["http_bridge_runtime_state"] = httpBridgeRuntimeState,
            ["python_activation_surface"] = pythonActivationSurface,
            ["bridge_callback_policy"] = BuildUefnBridgeCallbackPolicy(uefnExe),
            ["startup_bridge_status_path"] = bridgeStatusPath,
            ["startup_bridge_status_exists"] = File.Exists(bridgeStatusPath)
        };
        if (File.Exists(bridgeStatusPath))
        {
            try
            {
                bridge["startup_bridge_status"] = JsonNode.Parse(File.ReadAllText(bridgeStatusPath))?.DeepClone();
            }
            catch (Exception ex)
            {
                bridge["startup_bridge_status_read_error"] = ex.Message;
            }
        }
        if (!string.IsNullOrWhiteSpace(httpBridgeStatusPath) && File.Exists(httpBridgeStatusPath))
        {
            try
            {
                bridge["http_bridge_status"] = JsonNode.Parse(File.ReadAllText(httpBridgeStatusPath))?.DeepClone();
            }
            catch (Exception ex)
            {
                bridge["http_bridge_status_read_error"] = ex.Message;
            }
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "verify_uefn_pending_status",
            ["runtime"] = "uefn_editor_python_startup_pending_status",
            ["status"] = "failed",
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["pending_path"] = pendingPath,
            ["pending_exists"] = File.Exists(pendingPath),
            ["bridge"] = bridge,
            ["startup_restart_gate"] = restartGate.DeepClone(),
            ["issues"] = issues,
            ["nextActions"] = nextActions
        };
        if (waitSeconds > 0)
        {
            report["wait"] = new JsonObject
            {
                ["requested_seconds"] = waitSeconds,
                ["poll_seconds"] = pollSeconds,
                ["poll_count"] = waitPollCount,
                ["started_utc"] = waitStartedUtc?.ToString("O"),
                ["ended_utc"] = waitEndedUtc?.ToString("O"),
                ["outcome"] = waitOutcome
            };
        }

        void AddIssue(string code, string message)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            });
        }

        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            AddIssue(
                "uefn.pending_bridge_revision_control_ignore_missing",
                "The queued/manual UEFN verification bridge uses Content/Python files, but the UEFN project .urcignore does not cover Content/Python. Run prepare-uefn-bridge before treating pending bridge verification as production-safe.");
        }

        if (!File.Exists(pendingPath))
        {
            AddIssue("uefn.pending_startup_verification_missing", "No queued UEFN startup verification request exists at the pending bridge path.");
            SaveJson(reportPath, report);
            Console.WriteLine(reportPath);
            return 1;
        }

        JsonObject? pending = null;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch (Exception ex)
        {
            AddIssue("uefn.pending_startup_verification_unreadable", $"Queued UEFN startup verification JSON could not be read: {ex.Message}");
        }

        if (pending is null)
        {
            SaveJson(reportPath, report);
            Console.WriteLine(reportPath);
            return 1;
        }

        report["pending"] = pending.DeepClone();
        var pendingStatus = ((string?)pending["status"] ?? "").Trim().ToLowerInvariant();
        var pendingSyntaxStatus = ((string?)pending["python_syntax_status"] ?? "").Trim().ToLowerInvariant();
        if (pendingSyntaxStatus == "failed")
        {
            AddIssue("uefn.pending_startup_python_syntax_failed", "The queued UEFN startup verifier or bridge failed syntax compilation before UEFN startup verification could run.");
        }
        var requestId = (string?)pending["request_id"] ?? "";
        var expectedRequestId = Get(options, "request-id");
        if (!string.IsNullOrWhiteSpace(expectedRequestId) && !string.Equals(expectedRequestId, requestId, StringComparison.OrdinalIgnoreCase))
        {
            AddIssue("uefn.pending_startup_verification_request_mismatch", $"Queued UEFN startup verification request_id '{requestId}' does not match expected request_id '{expectedRequestId}'.");
        }

        var linkedReportPath = (string?)pending["report_path"] ?? "";
        JsonObject? linkedReport = null;
        if (!string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath))
        {
            try
            {
                linkedReport = JsonNode.Parse(File.ReadAllText(linkedReportPath))?.AsObject();
            }
            catch (Exception ex)
            {
                AddIssue("uefn.pending_startup_verification_report_unreadable", $"Linked UEFN verification report could not be read: {ex.Message}");
            }
        }

        var linkedStatus = (string?)linkedReport?["status"] ?? "";
        var linkedPendingProvenancePassed = PendingStartupReportProvenancePassed(
            pending,
            linkedReport,
            pendingPath,
            out var linkedPendingProvenanceReason);
        report["linked_report"] = new JsonObject
        {
            ["path"] = linkedReportPath,
            ["exists"] = !string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath),
            ["status"] = linkedStatus,
            ["runtime"] = (string?)linkedReport?["runtime"],
            ["bridge_mode"] = (string?)linkedReport?["bridge"]?["mode"],
            ["request_id"] = (string?)linkedReport?["bridge"]?["request_id"],
            ["pending_file"] = (string?)linkedReport?["bridge"]?["pending_file"],
            ["issue_count"] = linkedReport?["issues"] is JsonArray linkedIssues ? linkedIssues.Count : null,
            ["pending_provenance_passed"] = linkedPendingProvenancePassed,
            ["pending_provenance_reason"] = linkedPendingProvenanceReason
        };

        if (pendingStatus is "queued" or "pending" or "retry")
        {
            AddIssue("uefn.pending_startup_verification_not_completed", "The UEFN startup verification request is still queued and has not produced a passing in-UEFN report.");
            var runningEditorCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0;
            if ((bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true)
            {
                if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor)
                {
                    AddIssue(
                        manualBridgeCanRunInCurrentEditor
                            ? "uefn.pending_manual_bridge_required_current_editor"
                            : "uefn.pending_manual_bridge_activation_required",
                        manualBridgeCanRunInCurrentEditor
                            ? "The open UEFN editor predates the latest startup/remote bridge config, but its live log shows Python initialized/enabled and the configured project loaded. Run package_bridge_python_console_command or manual_bridge_python_console_command in the currently open UEFN Python console, or manual_bridge_unreal_console_command in UE's console command box; restart is only required for the startup/remote auto path."
                            : "The open UEFN editor predates the latest startup/remote bridge config and does not have a proven initialized Python surface. Keep the pending verifier failed closed until interpreter initialization, a running HTTP bridge, a Python remote node, or a matching in-UEFN bridge report is observed.");
                }
                else if ((bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true)
                {
                    AddIssue(
                        "uefn.pending_local_project_python_permission_reload_required",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor started before the local Valkyrie per-project Python permission was enabled for this project id; reopen the configured UEFN project before expecting the queued verifier, Python interpreter initialization, or manual bridge activation."
                            : restartReason);
                    AddIssue(
                        "uefn.pending_startup_verification_requires_editor_restart",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor must be restarted before the queued startup verifier can be expected to run inside UEFN."
                            : restartReason);
                }
                else
                {
                    AddIssue(
                        "uefn.pending_startup_verification_requires_editor_restart",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor must be restarted before the queued startup verifier can be expected to run inside UEFN."
                            : restartReason);
                }
            }
            else if (runningEditorCount <= 0 && !httpBridgeReady)
            {
                AddIssue(
                    "uefn.pending_bridge_requires_open_uefn_editor",
                    "No running UEFN editor or live HTTP verification bridge is available to execute the queued verifier. Open the configured UEFN project and start the HTTP bridge or manual pending bridge from UEFN.");
            }
            else if ((bool?)bridge["startup_bridge_status_exists"] != true
                && runningEditorCount > 0
                && hostRuntimeDiagnostics["editor_log_evidence"] is JsonObject logEvidence
                && (bool?)logEvidence["python_enabled"] == true
                && (bool?)logEvidence["startup_script_logged"] != true
                && (bool?)logEvidence["init_unreal_logged"] != true
                && (bool?)logEvidence["codex_bridge_logged"] != true
                && (bool?)logEvidence["python_remote_execution_logged"] != true)
            {
                if ((bool?)logEvidence["python_interpreter_initialized"] != true)
                {
                    if (manualBridgeCanActivateInCurrentEditor)
                    {
                        AddIssue(
                            "uefn.pending_manual_bridge_activation_required",
                            "UEFN is running and its log shows the Python setting enabled, but this session did not log Python interpreter initialization, the startup-script runner, the configured Codex startup/init bridge, or Python remote execution. Do not treat settings-level Python as a bridge-capable runtime; package-load verification remains failed until UEFN writes a matching bridge result.");
                    }
                    else
                    {
                        AddIssue(
                            "uefn.pending_python_interpreter_not_initialized",
                            "UEFN is running and its log shows the Python setting enabled, but this session did not log Python interpreter initialization, the startup-script runner, the configured Codex startup/init bridge, or Python remote execution. This is a settings-only Python state, not a bridge-capable runtime.");
                    }
                }
                else
                {
                    AddIssue(
                        "uefn.pending_startup_bridge_not_loaded_by_uefn",
                        "UEFN is running and its log shows Python initialized/enabled, but this session did not log the configured Codex startup/init bridge and did not advertise Python remote execution. This is a UEFN runtime activation limitation for the current install; run the package or manual bridge command inside UEFN's Python console instead of using crash-prone fresh-launch diagnostics.");
                }
            }
        }
        else if (pendingStatus == "running")
        {
            AddIssue("uefn.pending_startup_verification_running", "The UEFN startup verification request is marked running and has not produced a passing in-UEFN report yet.");
        }
        else if (pendingStatus == "failed")
        {
            AddIssue("uefn.pending_startup_verification_failed", "The UEFN startup verification request completed with failure status.");
        }
        else if (pendingStatus == "completed")
        {
            if (linkedReport is null)
            {
                AddIssue("uefn.pending_startup_verification_report_missing", "The pending request is completed but the linked UEFN verification report is missing.");
            }
            else if (!string.Equals(linkedStatus, "passed", StringComparison.OrdinalIgnoreCase))
            {
                AddIssue("uefn.pending_startup_verification_report_failed", $"The pending request is completed but the linked UEFN verification report status is '{linkedStatus}'.");
            }
            else if (!linkedPendingProvenancePassed)
            {
                AddIssue(
                    "uefn.pending_startup_verification_report_provenance_failed",
                    $"The pending request is completed and the linked report is passed, but the linked report does not prove it came from the queued UEFN startup bridge: {linkedPendingProvenanceReason}");
            }
        }
        else
        {
            AddIssue("uefn.pending_startup_verification_status_unknown", $"Queued UEFN startup verification has unrecognized status '{pendingStatus}'.");
        }

        if (issues.Count == 0)
        {
            report["status"] = "passed";
        }
        else if (httpBridgeReady)
        {
            nextActions.Add("Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge for a live in-UEFN verification through the running HTTP bridge.");
            nextActions.Add("For this already queued startup/manual request, run the manual bridge command or queue a fresh http-bridge verification for the same packet.");
        }
        else if (manualBridgeCanRunInCurrentEditor)
        {
            nextActions.Add("Run http_bridge_python_console_command in the currently open UEFN Python console to start the live HTTP verifier, then run verify-uefn --packet <packet-id-or-path> --runtime http-bridge.");
            nextActions.Add("Run package_bridge_python_console_command or manual_bridge_python_console_command in the currently open UEFN Python console, or manual_bridge_unreal_console_command in UE's console command box.");
            nextActions.Add("Then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
            if (restartRequired)
            {
                nextActions.Add("Restart UEFN only if you want startup/remote auto bridge activation instead of the manual console bridge.");
            }
        }
        else if (restartRequired)
        {
            nextActions.Add("Restart or open the configured UEFN project so it can load the current Python bridge config.");
            if (pythonInterpreterNotInitialized)
            {
                nextActions.Add("After the reopen, rerun uefn-readiness; do not run package/manual bridge commands unless the report proves Python interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.");
                nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence while the editor remains settings-only.");
            }
            else if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor || pythonActivationNotObserved)
            {
                nextActions.Add("If no Python remote node appears after the reopen, start package/manual/HTTP bridge verification only from a proven in-editor Python activation surface.");
            }
            else
            {
                nextActions.Add("After the reopen, rerun uefn-readiness and require a concrete runtime surface before package-load verification can pass.");
            }
            nextActions.Add("After restart, run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }
        else if (pythonInterpreterNotInitialized)
        {
            nextActions.Add("Do not run package/manual bridge commands as if this editor is bridge-ready; current live evidence is settings-level Python without interpreter initialization.");
            nextActions.Add("Find or enable a real in-editor Python activation surface, then rerun uefn-readiness and start HTTP/manual bridge verification only after that surface is proven.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (pendingStatus is "queued" or "pending" or "retry")
        {
            nextActions.Add("Open the configured UEFN project and run http_bridge_python_console_command in UEFN's Python console, then use verify-uefn --packet <packet-id-or-path> --runtime http-bridge.");
            nextActions.Add("Alternatively, run package_bridge_python_console_command or manual_bridge_python_console_command in UEFN's Python console, or manual_bridge_unreal_console_command in UE's console command box to complete this queued pending request, but only when the editor exposes a real initialized Python surface.");
            nextActions.Add("Then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }

        SaveJson(reportPath, report);
        Console.WriteLine(reportPath);
        return string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static UefnPendingStartupVerificationSnapshot ReadUefnPendingStartupVerificationSnapshot(string pendingPath)
    {
        if (!File.Exists(pendingPath))
        {
            return new UefnPendingStartupVerificationSnapshot(false, false);
        }

        JsonObject? pending;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch
        {
            return new UefnPendingStartupVerificationSnapshot(false, false);
        }

        if (pending is null)
        {
            return new UefnPendingStartupVerificationSnapshot(false, false);
        }

        var pendingSyntaxStatus = ((string?)pending["python_syntax_status"] ?? "").Trim();
        if (pendingSyntaxStatus.Equals("failed", StringComparison.OrdinalIgnoreCase))
        {
            return new UefnPendingStartupVerificationSnapshot(false, true);
        }

        var pendingStatus = ((string?)pending["status"] ?? "").Trim();
        var linkedReportPath = (string?)pending["report_path"] ?? "";
        JsonObject? linkedReport = null;
        if (!string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath))
        {
            try
            {
                linkedReport = JsonNode.Parse(File.ReadAllText(linkedReportPath))?.AsObject();
            }
            catch
            {
                linkedReport = null;
            }
        }

        if (pendingStatus.Equals("completed", StringComparison.OrdinalIgnoreCase))
        {
            var passed = PendingStartupReportProvenancePassed(
                pending,
                linkedReport,
                pendingPath,
                out _);
            return new UefnPendingStartupVerificationSnapshot(passed, !passed);
        }

        if (pendingStatus.Equals("failed", StringComparison.OrdinalIgnoreCase))
        {
            return new UefnPendingStartupVerificationSnapshot(false, true);
        }

        return new UefnPendingStartupVerificationSnapshot(false, false);
    }

    private readonly record struct UefnPendingStartupVerificationSnapshot(bool Passed, bool TerminalFailure);

    private static bool PendingStartupReportProvenancePassed(
        JsonObject? pending,
        JsonObject? linkedReport,
        string pendingPath,
        out string reason)
    {
        reason = "";
        if (pending is null)
        {
            reason = "pending request is missing";
            return false;
        }
        if (linkedReport is null)
        {
            reason = "linked report is missing";
            return false;
        }

        var linkedStatus = ((string?)linkedReport["status"] ?? "").Trim();
        if (!linkedStatus.Equals("passed", StringComparison.OrdinalIgnoreCase))
        {
            reason = $"linked report status is '{linkedStatus}'";
            return false;
        }

        var pendingRuntime = ((string?)pending["runtime"] ?? "").Trim();
        var linkedRuntime = ((string?)linkedReport["runtime"] ?? "").Trim();
        if (!pendingRuntime.Equals("uefn_editor_python_startup_pending_bridge", StringComparison.OrdinalIgnoreCase)
            || !linkedRuntime.Equals(pendingRuntime, StringComparison.OrdinalIgnoreCase))
        {
            reason = $"runtime mismatch pending='{pendingRuntime}' linked='{linkedRuntime}'";
            return false;
        }

        var pendingBridgeMode = ((string?)pending["bridge_mode"] ?? "").Trim();
        var linkedBridgeMode = ((string?)linkedReport["bridge"]?["mode"] ?? "").Trim();
        if (!pendingBridgeMode.Equals("project_startup_pending_json_init_unreal", StringComparison.OrdinalIgnoreCase)
            || !linkedBridgeMode.Equals(pendingBridgeMode, StringComparison.OrdinalIgnoreCase))
        {
            reason = $"bridge mode mismatch pending='{pendingBridgeMode}' linked='{linkedBridgeMode}'";
            return false;
        }

        var pendingRequestId = ((string?)pending["request_id"] ?? "").Trim();
        var linkedRequestId = ((string?)linkedReport["bridge"]?["request_id"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(pendingRequestId)
            || !linkedRequestId.Equals(pendingRequestId, StringComparison.OrdinalIgnoreCase))
        {
            reason = $"request id mismatch pending='{pendingRequestId}' linked='{linkedRequestId}'";
            return false;
        }

        var pendingRequestPath = ((string?)pending["request_path"] ?? "").Trim();
        var linkedRequestPath = ((string?)linkedReport["request_path"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(pendingRequestPath)
            || string.IsNullOrWhiteSpace(linkedRequestPath)
            || !NormalizeHostPathKey(linkedRequestPath).Equals(NormalizeHostPathKey(pendingRequestPath), StringComparison.OrdinalIgnoreCase))
        {
            reason = $"request path mismatch pending='{pendingRequestPath}' linked='{linkedRequestPath}'";
            return false;
        }

        var linkedPendingFile = ((string?)linkedReport["bridge"]?["pending_file"] ?? "").Trim();
        if (string.IsNullOrWhiteSpace(linkedPendingFile)
            || !NormalizeHostPathKey(linkedPendingFile).Equals(NormalizeHostPathKey(pendingPath), StringComparison.OrdinalIgnoreCase))
        {
            reason = $"pending file mismatch expected='{pendingPath}' linked='{linkedPendingFile}'";
            return false;
        }

        if ((bool?)linkedReport["unknown_is_pass"] != false)
        {
            reason = "linked report did not preserve unknown_is_pass=false";
            return false;
        }

        if ((bool?)linkedReport["project_context"]?["identity_verified"] != true)
        {
            reason = "linked report did not verify the UEFN project identity";
            return false;
        }

        reason = "passed";
        return true;
    }

    private static bool ReportHasIssue(JsonObject report, string code)
    {
        return ((report["issues"] as JsonArray) ?? [])
            .OfType<JsonObject>()
            .Any(issue => string.Equals((string?)issue["code"], code, StringComparison.OrdinalIgnoreCase));
    }

    private static string NormalizeUefnVerificationRuntime(string runtime)
    {
        var normalized = runtime.Trim().ToLowerInvariant();
        return normalized switch
        {
            "" or "auto" => "auto",
            "commandlet" or "python-commandlet" or "python_script_commandlet" => "commandlet",
            "http-bridge" or "http" or "live-http" or "live-bridge" or "verification-bridge" or "uefn-http-bridge" => "http-bridge",
            "reflection" or "asset-reflection" or "verse-reflection" or "verse-digest" or "asset-digest" => "reflection",
            "asset-registry" or "registry" or "uefn-asset-registry" or "asset-registry-cache" or "cached-asset-registry" => "asset-registry",
            "cmdlink-asset-registry" or "cmdlink-registry" or "live-asset-registry" or "uefn-live-asset-registry" or "live-registry" => "cmdlink-asset-registry",
            "remote" or "live" or "editor" or "live-editor" or "remote-execution" => "remote",
            "editor-script" or "execute-python-script" or "execute-python" or "editor-execute-python" or "editor-exec" => "editor-script",
            "startup" or "startup-bridge" or "editor-startup" => "startup",
            "pending" or "manual" or "manual-bridge" or "manual-pending" or "defer" or "deferred" or "startup-pending" or "pending-startup" => "pending",
            "pending-status" or "status" or "startup-status" or "pending_startup_status" => "pending-status",
            _ => throw new InvalidOperationException($"Unsupported --runtime for verify-uefn: {runtime}. Use auto, http-bridge, remote, reflection, asset-registry, cmdlink-asset-registry, manual, pending, pending-status, editor-script, startup, or commandlet.")
        };
    }

    private static string UefnVerificationRuntimeName(string runtime)
        => runtime switch
        {
            "commandlet" => "uefn_python_script_commandlet",
            "http-bridge" => "uefn_editor_python_http_bridge",
            "reflection" => "uefn_generated_verse_asset_reflection",
            "asset-registry" => "uefn_generated_asset_registry_cache",
            "cmdlink-asset-registry" => "uefn_live_cmdlink_asset_registry",
            "remote" => "uefn_editor_python_remote_execution",
            "editor-script" => "uefn_editor_execute_python_script",
            "startup" => "uefn_editor_python_startup_bridge",
            "pending" => "uefn_editor_python_startup_pending_bridge",
            "pending-status" => "uefn_editor_python_startup_pending_status",
            _ => runtime
        };

    private static bool IsFreshUefnLaunchRuntime(string runtime)
        => runtime.Equals("commandlet", StringComparison.OrdinalIgnoreCase)
           || runtime.Equals("editor-script", StringComparison.OrdinalIgnoreCase)
           || runtime.Equals("startup", StringComparison.OrdinalIgnoreCase);

    private static JsonObject BuildUefnBridgeCallbackPolicy(string uefnExe)
    {
        var policy = new JsonObject
        {
            ["status"] = "configured",
            ["purpose"] = "verification-only pending/manual UEFN bridge scheduling",
            ["preferred_runtime_api"] = "unreal.register_slate_pre_tick_callback",
            ["fallback_runtime_apis"] = new JsonArray(
                "unreal.register_ticker_callback",
                "unreal.register_slate_post_tick_callback"),
            ["registered_status_event"] = "callback_registered",
            ["registered_status_fields"] = new JsonArray("callback_api", "callback_interval_seconds"),
            ["unregisters_callback_after_terminal_state"] = true,
            ["unsupported_behavior"] = "fail closed with uefn.startup_bridge_bootstrap_failed"
        };

        var typeHintPath = ResolveUefnPythonTypeHintPath(uefnExe);
        var typeHintCheck = new JsonObject
        {
            ["path"] = typeHintPath,
            ["exists"] = !string.IsNullOrWhiteSpace(typeHintPath) && File.Exists(typeHintPath)
        };

        if (!string.IsNullOrWhiteSpace(typeHintPath) && File.Exists(typeHintPath))
        {
            try
            {
                var text = File.ReadAllText(typeHintPath, Encoding.UTF8);
                typeHintCheck["register_slate_pre_tick_callback"] = text.Contains("register_slate_pre_tick_callback", StringComparison.Ordinal);
                typeHintCheck["unregister_slate_pre_tick_callback"] = text.Contains("unregister_slate_pre_tick_callback", StringComparison.Ordinal);
                typeHintCheck["register_slate_post_tick_callback"] = text.Contains("register_slate_post_tick_callback", StringComparison.Ordinal);
                typeHintCheck["unregister_slate_post_tick_callback"] = text.Contains("unregister_slate_post_tick_callback", StringComparison.Ordinal);
                typeHintCheck["register_ticker_callback"] = text.Contains("register_ticker_callback", StringComparison.Ordinal);
                typeHintCheck["evidence"] = "local_installed_uefn_python_type_hints";
            }
            catch (Exception ex)
            {
                typeHintCheck["read_error"] = ex.Message;
            }
        }

        policy["local_type_hint_check"] = typeHintCheck;
        return policy;
    }

}
