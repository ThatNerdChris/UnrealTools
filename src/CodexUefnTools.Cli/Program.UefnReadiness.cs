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
    private static int UefnReadiness(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"UefnReadiness-{id}.json");
        var issues = new JsonArray();
        var warnings = new JsonArray();
        var checks = new JsonArray();
        var paths = new JsonObject();

        void AddIssue(string code, string message)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            });
        }

        void AddWarning(string code, string message)
        {
            warnings.Add(new JsonObject
            {
                ["severity"] = "warning",
                ["code"] = code,
                ["message"] = message
            });
        }

        void AddPathCheck(string name, string? path, bool shouldBeFile, bool required)
        {
            var exists = !string.IsNullOrWhiteSpace(path)
                && (shouldBeFile ? File.Exists(path) : Directory.Exists(path));
            checks.Add(new JsonObject
            {
                ["name"] = name,
                ["path"] = path,
                ["kind"] = shouldBeFile ? "file" : "directory",
                ["required"] = required,
                ["passed"] = exists
            });
            if (required && !exists)
            {
                AddIssue(
                    $"uefn.readiness_{name}_missing",
                    $"{name} is missing or inaccessible: {path}");
            }
        }

        var uefnProjectPath = (string?)config["uefnProject"];
        var uefnRoot = (string?)config["uefnRoot"];
        var contentPath = (string?)config["uefnContentPath"];
        paths["uefn_project"] = uefnProjectPath;
        paths["uefn_root"] = uefnRoot;
        paths["uefn_content_path"] = contentPath;
        AddPathCheck("uefn_project", uefnProjectPath, shouldBeFile: true, required: true);
        AddPathCheck("uefn_root", uefnRoot, shouldBeFile: false, required: true);
        AddPathCheck("uefn_content_path", contentPath, shouldBeFile: false, required: true);

        string? uefnExe = null;
        try
        {
            uefnExe = ResolveUefnEditorExe(config);
            paths["uefn_executable"] = uefnExe;
            AddPathCheck("uefn_executable", uefnExe, shouldBeFile: true, required: true);
        }
        catch (Exception ex)
        {
            AddIssue("uefn.readiness_uefn_executable_unresolved", ex.Message);
        }

        string? uefnPython = null;
        try
        {
            uefnPython = ResolveUefnPythonExe(config);
            paths["uefn_python"] = uefnPython;
            var pythonIsSpecificExecutable = Path.IsPathFullyQualified(uefnPython) && File.Exists(uefnPython);
            checks.Add(new JsonObject
            {
                ["name"] = "uefn_python",
                ["path"] = uefnPython,
                ["kind"] = "file",
                ["required"] = true,
                ["passed"] = pythonIsSpecificExecutable
            });
            if (!pythonIsSpecificExecutable)
            {
                AddIssue(
                    "uefn.readiness_uefn_python_missing",
                    $"UEFN-bundled Python could not be resolved to an existing python.exe: {uefnPython}");
            }
        }
        catch (Exception ex)
        {
            AddIssue("uefn.readiness_uefn_python_unresolved", ex.Message);
        }

        string? remoteExecutionPath = null;
        try
        {
            remoteExecutionPath = ResolveUefnRemoteExecutionPath(config);
            paths["remote_execution_py"] = remoteExecutionPath;
            AddPathCheck("remote_execution_py", remoteExecutionPath, shouldBeFile: true, required: true);
        }
        catch (Exception ex)
        {
            AddIssue("uefn.readiness_remote_execution_missing", ex.Message);
        }

        var projectPythonEnabled = ReadUefnProjectPythonEnabled(config);
        checks.Add(new JsonObject
        {
            ["name"] = "project_python_enabled",
            ["passed"] = projectPythonEnabled == true,
            ["value"] = projectPythonEnabled
        });
        if (projectPythonEnabled != true)
        {
            AddIssue(
                "uefn.readiness_project_python_not_enabled",
                "UEFN project Python is not enabled in the .uefnproject file.");
        }

        var localProjectPythonSetting = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        checks.Add(new JsonObject
        {
            ["name"] = "local_project_python_enabled",
            ["passed"] = (bool?)localProjectPythonSetting["enabled"] == true,
            ["value"] = (bool?)localProjectPythonSetting["enabled"],
            ["status"] = (string?)localProjectPythonSetting["status"],
            ["path"] = (string?)localProjectPythonSetting["settings_path"],
            ["project_id"] = (string?)localProjectPythonSetting["project_id"],
            ["raw_line"] = (string?)localProjectPythonSetting["raw_line"]
        });
        if ((bool?)localProjectPythonSetting["enabled"] != true)
        {
            var issue = ((string?)localProjectPythonSetting["issue"] ?? "").Trim();
            AddIssue(
                "uefn.readiness_local_project_python_not_enabled",
                issue.Length > 0
                    ? issue
                    : "UEFN local per-project Python is not enabled for the configured project.");
        }

        var revisionControlIgnore = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        paths["uefn_revision_control_ignore"] = (string?)revisionControlIgnore["path"];
        checks.Add(new JsonObject
        {
            ["name"] = "uefn_bridge_urcignore",
            ["path"] = (string?)revisionControlIgnore["path"],
            ["kind"] = "file",
            ["required"] = false,
            ["passed"] = UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore),
            ["status"] = (string?)revisionControlIgnore["status"],
            ["covers_content_python"] = (bool?)revisionControlIgnore["covers_content_python"]
        });
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            AddWarning(
                "uefn.readiness_bridge_urcignore_missing",
                "UEFN .urcignore does not yet ignore the verification-only Content/Python bridge files. Run prepare-uefn-bridge or uefn-bridge-command to align it.");
        }

        var remoteConfigPath = ResolveUefnPythonRemoteExecutionConfigPath(config);
        paths["remote_execution_config"] = remoteConfigPath;
        var configVerification = BuildUefnPythonConfigVerification(config, remoteConfigPath);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        paths["user_remote_execution_config"] = userRemoteConfigPath;
        var userConfigVerification = BuildUefnPythonConfigVerification(config, userRemoteConfigPath);
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        paths["legacy_user_remote_execution_config"] = legacyUserRemoteConfigPath;
        var legacyUserConfigVerification = BuildUefnPythonConfigVerification(config, legacyUserRemoteConfigPath);
        var userConfigMissingAllowed = UefnTransientUserConfigMissingIsAllowed(
            userConfigVerification,
            configVerification,
            legacyUserConfigVerification);
        if (!UefnPythonConfigVerificationPassed(configVerification)
            || (!UefnPythonConfigVerificationPassed(userConfigVerification) && !userConfigMissingAllowed)
            || !UefnPythonConfigVerificationPassed(legacyUserConfigVerification))
        {
            AddIssue(
                "uefn.readiness_bridge_config_failed",
                "UEFN Python remote-execution/startup config did not read back with every required setting in project, user, and legacy user config.");
        }
        if (userConfigMissingAllowed)
        {
            AddWarning(
                "uefn.readiness_transient_user_engine_config_removed",
                "UEFN removed the runtime user Engine.ini bridge section/file after launch; durable project config and legacy user DefaultEngine.ini still contain the required bridge settings.");
        }

        var startupBridgePath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_bridge.py");
        var startupScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_startup.py");
        var initPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "init_unreal.py");
        var packageInitPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify", "__init__.py");
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var activationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var manualBridgeScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge.py");
        var httpBridgeStatusPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge_status.json");
        paths["startup_bridge"] = startupBridgePath;
        paths["startup_script"] = startupScriptPath;
        paths["startup_init"] = initPath;
        paths["package_bridge_init"] = packageInitPath;
        paths["python_activation_probe_script"] = activationProbeScriptPath;
        paths["python_activation_probe_status"] = activationProbeStatusPath;
        paths["manual_bridge_script"] = manualBridgeScriptPath;
        paths["http_bridge_script"] = httpBridgeScriptPath;
        paths["http_bridge_status"] = httpBridgeStatusPath;
        AddPathCheck("startup_bridge", startupBridgePath, shouldBeFile: true, required: true);
        AddPathCheck("startup_script", startupScriptPath, shouldBeFile: true, required: true);
        AddPathCheck("startup_init", initPath, shouldBeFile: true, required: true);
        AddPathCheck("package_bridge_init", packageInitPath, shouldBeFile: true, required: true);
        AddPathCheck("python_activation_probe_script", activationProbeScriptPath, shouldBeFile: true, required: true);
        AddPathCheck("manual_bridge_script", manualBridgeScriptPath, shouldBeFile: true, required: true);
        AddPathCheck("http_bridge_script", httpBridgeScriptPath, shouldBeFile: true, required: true);

        var syntaxChecks = BuildUefnPythonSyntaxChecks(
            config,
            [
                ("startup_bridge_module", startupBridgePath),
                ("startup_script", startupScriptPath),
                ("startup_init_unreal", initPath),
                ("package_bridge_init", packageInitPath),
                ("python_activation_probe_script", activationProbeScriptPath),
                ("manual_bridge_script", manualBridgeScriptPath),
                ("http_verification_bridge_script", httpBridgeScriptPath)
            ]);
        if (!PythonSyntaxChecksPassed(syntaxChecks))
        {
            AddIssue(
                "uefn.readiness_bridge_python_syntax_failed",
                "UEFN startup bridge Python failed syntax compilation with the configured Python runtime.");
        }

        JsonObject? runtimeDiagnostics = null;
        var manualBridgeActivation = new JsonObject
        {
            ["status"] = "not_evaluated",
            ["can_run_in_current_editor"] = false,
            ["reason"] = "UEFN runtime diagnostics were not available."
        };
        var manualBridgeCanRunInCurrentEditor = false;
        var manualBridgeCanActivateInCurrentEditor = false;
        var startupOrRemoteRestartRequired = false;
        if (!string.IsNullOrWhiteSpace(uefnExe))
        {
            runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
            manualBridgeActivation = BuildUefnManualBridgeActivation(runtimeDiagnostics);
            manualBridgeCanRunInCurrentEditor = (bool?)manualBridgeActivation["can_run_in_current_editor"] == true;
            manualBridgeCanActivateInCurrentEditor = (bool?)manualBridgeActivation["can_activate_in_current_editor"] == true;
            startupOrRemoteRestartRequired = (bool?)runtimeDiagnostics["restart_required_for_running_processes"] == true;
            if (startupOrRemoteRestartRequired)
            {
                var restartReason = ((string?)runtimeDiagnostics["restart_reason"] ?? "").Trim();
                if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor)
                {
                        AddWarning(
                        "uefn.readiness_manual_bridge_available_current_editor",
                        manualBridgeCanRunInCurrentEditor
                            ? "Startup/remote auto bridge activation requires an editor restart, but the live UEFN log proves Python is initialized/enabled and the configured project is loaded. Use the manual Python-console bridge in the current editor instead of launching a fresh UEFN probe."
                            : "Startup/remote auto bridge activation requires an editor restart, but current evidence still does not prove an initialized Python surface. Keep package-load verification failed closed until a running bridge, Python remote node, or completed matching pending report exists.");
                }
                else
                {
                    AddIssue(
                        "uefn.readiness_requires_editor_restart",
                        string.IsNullOrWhiteSpace(restartReason)
                            ? "A running UEFN editor started before the latest bridge/config files and must be restarted before bridge verification can run."
                            : restartReason);
                }
            }
        }

        var currentCrashSession = BuildCurrentCrashSessionSummary(
            BuildRunningProcessDiagnosticsByProcessName("UnrealEditorFortnite-Win64-Shipping"),
            EnumerateUnrealCrashDumpDirectories(ResolveUnrealCrashDumpRoots(config)).ToList(),
            generatedAtUtc);
        var currentCrashLoopAssessment = currentCrashSession["crash_loop_assessment"] as JsonObject;
        var currentCrashLoopStatus = ((string?)currentCrashLoopAssessment?["status"] ?? "").Trim();
        if ((bool?)currentCrashLoopAssessment?["current_session_crash_loop_detected"] == true)
        {
            AddIssue(
                "uefn.readiness_current_session_crash_detected",
                "A UEFN crash dump is newer than the latest running UEFN process start. Treat this editor session as crashed until UEFN is reopened and crash-status is rechecked.");
        }
        else if (string.Equals(currentCrashLoopStatus, "running_not_all_responding", StringComparison.OrdinalIgnoreCase))
        {
            AddIssue(
                "uefn.readiness_uefn_process_not_responding",
                "A UEFN editor process is present but not every process reports responding. Do not run package-load verification against this session until liveness is restored.");
        }
        else if ((bool?)currentCrashLoopAssessment?["historical_repeated_uefn_crashes_detected"] == true)
        {
            AddWarning(
                "uefn.readiness_historical_uefn_crash_backlog",
                "Historical real UEFN crash dumps exist. This does not by itself prove the current editor is crash-looping; inspect currentCrashSession/current_crash_loop_status before any risky diagnostic.");
        }

        var pendingSummary = BuildUefnReadinessPendingSummary(config, options, AddIssue, AddWarning);
        var httpBridgeProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var httpBridgeReady = string.Equals((string?)httpBridgeProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var httpBridgeRuntimeState = string.IsNullOrWhiteSpace(uefnExe)
            ? new JsonObject
            {
                ["state"] = "uefn_executable_unresolved",
                ["http_bridge_running"] = httpBridgeReady,
                ["probe"] = httpBridgeProbe.DeepClone(),
                ["status_file"] = BuildJsonFileSnapshot(httpBridgeStatusPath)
            }
            : BuildUefnHttpBridgeRuntimeState(config, uefnExe, httpBridgeProbe, runtimeDiagnostics);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe ?? "", runtimeDiagnostics, httpBridgeProbe);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var pythonInterpreterNotInitialized = string.Equals(
            pythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationNotObserved = string.Equals(
            pythonActivationStatus,
            "python_available_activation_not_observed",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationProbeObserved = string.Equals(
            pythonActivationStatus,
            "python_probe_observed_bridge_not_started",
            StringComparison.OrdinalIgnoreCase);
        var runningRuntimeProcessCount = runtimeDiagnostics is null ? 0 : (int?)runtimeDiagnostics["running_uefn_process_count"] ?? 0;
        var runtimeMessageBusReady = runtimeDiagnostics is not null && (bool?)runtimeDiagnostics["remote_execution_message_bus_ready"] == true;
        var runtimePythonRemoteSocketBound = runtimeDiagnostics is not null && (bool?)runtimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var verseMessageServerDiagnostics = runtimeDiagnostics?["verse_message_server"] as JsonObject ?? new JsonObject();
        var verseMessageServerActive = string.Equals(
            (string?)verseMessageServerDiagnostics["status"],
            "verse_message_server_active",
            StringComparison.OrdinalIgnoreCase);
        if (verseMessageServerActive)
        {
            AddWarning(
                "uefn.readiness_verse_message_server_not_python_bridge",
                "The running UEFN editor exposes a Verse message server, proving live UEFN/Verse session activity, but this is not a Python interpreter, Python remote node, HTTP verification bridge, or package-load verifier.");
        }
        if (runningRuntimeProcessCount > 0
            && runtimeMessageBusReady
            && !runtimePythonRemoteSocketBound)
        {
            AddWarning(
                "uefn.readiness_python_remote_execution_socket_not_bound",
                "The running UEFN editor has Unreal message-bus evidence, but it is not bound to the configured Python remote-execution multicast port. Treat remote execution as unavailable until UEFN binds that socket or the HTTP/manual verifier is started inside UEFN.");
        }
        if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_python_interpreter_not_initialized",
                "UEFN has the Python setting enabled and the configured project loaded, but the live log does not show Python interpreter initialization, the startup-script runner, a Codex bridge marker, an HTTP listener, or a Python remote-execution marker. This is not ready for full package-load verification until a real in-editor Python activation surface runs.");
        }
        else if (string.Equals(pythonActivationStatus, "python_available_activation_not_observed", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_python_activation_not_observed",
                "UEFN Python is initialized/enabled and the configured project is loaded, but no Codex startup/init/manual bridge marker, HTTP listener, or Python remote-execution marker has been observed in the live UEFN session. This is ready for manual bridge activation, not a completed UEFN ingestion verification.");
        }
        else if (string.Equals(pythonActivationStatus, "not_proven", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_python_activation_not_proven",
                "UEFN Python activation could not be proven from the available host/runtime evidence. Do not treat readiness as UEFN package-load verification.");
        }
        else if (pythonActivationProbeObserved)
        {
            AddWarning(
                "uefn.readiness_python_probe_observed_bridge_not_started",
                "The minimal UEFN Python activation probe ran in the current session, but no HTTP bridge, Codex bridge marker, Python remote node, or completed package-load verification report exists yet.");
        }
        var cmdLinkActivationProbe = pythonActivationSurface["cmdlink_activation_probe"] as JsonObject;
        var cmdLinkClassification = ((string?)cmdLinkActivationProbe?["classification"] ?? "").Trim();
        if (cmdLinkClassification.Equals("cmdlink_unreal_console_only_python_deferred_or_uninitialized", StringComparison.OrdinalIgnoreCase)
            || cmdLinkClassification.Equals("cmdlink_cmd_executor_only_python_surface_not_proven", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_cmdlink_python_probe_not_package_load_proof",
                "UEFN CmdLink proved a live Unreal console command surface, but the minimal py activation probe did not write a current-session status file. Treat CmdLink as Cmd/UE console evidence only until Python input or the full verifier bridge is observed.");
        }
        var httpBridgeState = (string?)httpBridgeRuntimeState["state"] ?? "";
        if (string.Equals(httpBridgeState, "no_live_uefn_editor", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_no_live_uefn_editor",
                "No live UEFN editor process is running, so UEFN-side Python load verification cannot run until the configured project is open.");
        }
        else if (string.Equals(httpBridgeState, "stale_status_no_listener", StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.readiness_http_bridge_status_stale",
                "A UEFN HTTP bridge status file exists, but no localhost bridge listener responded. Treat the status as stale until the bridge is started again in the current UEFN editor.");
        }
        var requirePendingPass = Has(options, "require-pending-pass");
        if (requirePendingPass && (bool?)pendingSummary["passed"] != true)
        {
            AddIssue(
                "uefn.readiness_pending_verification_not_passed",
                "A passing queued startup verification was required but is missing, incomplete, or failed.");
        }
        var hostPreflightStatus = issues.Count == 0 ? "passed" : "failed";
        var pendingVerificationPassed = (bool?)pendingSummary["passed"] == true;
        var packageLoadVerificationRuntimeAvailable = httpBridgeReady || pendingVerificationPassed;
        var packageLoadVerificationReadinessStatus = issues.Count > 0
            ? "blocked_by_host_preflight"
            : pendingVerificationPassed
                ? "passed_pending_report"
                : httpBridgeReady
                    ? "http_bridge_running"
                    : manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor
                        ? "manual_bridge_activation_required"
                        : pythonActivationProbeObserved
                            ? "python_probe_observed_bridge_not_started"
                        : pythonInterpreterNotInitialized
                            ? "python_interpreter_not_initialized"
                            : pythonActivationNotObserved
                                ? "python_activation_not_observed"
                                : runningRuntimeProcessCount <= 0
                                    ? "needs_open_uefn_editor"
                                    : "not_available";
        var topLevelStatus = issues.Count > 0
            ? "failed"
            : packageLoadVerificationRuntimeAvailable
                ? "passed"
                : "attention";
        var packageLoadVerificationBlockingDiagnostics = new JsonArray();
        var packageLoadVerificationBlockingDiagnosticCodes = new JsonArray();
        var packageLoadVerificationBlockingDiagnosticCodeSet = new HashSet<string>(StringComparer.OrdinalIgnoreCase);

        void AddPackageLoadVerificationBlockingDiagnostic(string severity, string code, string message)
        {
            if (string.IsNullOrWhiteSpace(code) || !packageLoadVerificationBlockingDiagnosticCodeSet.Add(code))
            {
                return;
            }

            packageLoadVerificationBlockingDiagnostics.Add(new JsonObject
            {
                ["severity"] = severity,
                ["code"] = code,
                ["message"] = message
            });
            packageLoadVerificationBlockingDiagnosticCodes.Add(code);
        }

        void AddPackageLoadVerificationBlockingDiagnosticFrom(JsonObject diagnostic)
        {
            var code = ((string?)diagnostic["code"] ?? "").Trim();
            if (string.IsNullOrWhiteSpace(code) || !packageLoadVerificationBlockingDiagnosticCodeSet.Add(code))
            {
                return;
            }

            packageLoadVerificationBlockingDiagnostics.Add(diagnostic.DeepClone());
            packageLoadVerificationBlockingDiagnosticCodes.Add(code);
        }

        foreach (var issue in issues.OfType<JsonObject>())
        {
            AddPackageLoadVerificationBlockingDiagnosticFrom(issue);
        }

        var packageLoadRelevantWarningCodes = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
        {
            "uefn.readiness_pending_not_passed",
            "uefn.readiness_python_remote_execution_socket_not_bound",
            "uefn.readiness_python_interpreter_not_initialized",
            "uefn.readiness_python_activation_not_observed",
            "uefn.readiness_python_activation_not_proven",
            "uefn.readiness_python_probe_observed_bridge_not_started",
            "uefn.readiness_cmdlink_python_probe_not_package_load_proof",
            "uefn.readiness_verse_message_server_not_python_bridge",
            "uefn.readiness_no_live_uefn_editor",
            "uefn.readiness_http_bridge_status_stale"
        };
        foreach (var warning in warnings.OfType<JsonObject>())
        {
            var code = ((string?)warning["code"] ?? "").Trim();
            if (packageLoadRelevantWarningCodes.Contains(code))
            {
                AddPackageLoadVerificationBlockingDiagnosticFrom(warning);
            }
        }

        if (!packageLoadVerificationRuntimeAvailable)
        {
            switch (packageLoadVerificationReadinessStatus)
            {
                case "manual_bridge_activation_required":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_manual_bridge_activation_required",
                        "Host preflight passed and the current editor has initialized Python evidence for running the manual bridge, but no HTTP bridge listener or completed in-UEFN verification report exists yet.");
                    break;
                case "python_probe_observed_bridge_not_started":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_python_probe_observed_bridge_not_started",
                        "The minimal UEFN Python activation probe ran in the current session, but the full verification bridge has not run yet.");
                    break;
                case "needs_open_uefn_editor":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_no_live_uefn_editor",
                        "No live UEFN editor process is running, so UEFN-side package-load verification cannot run.");
                    break;
                case "not_available":
                    AddPackageLoadVerificationBlockingDiagnostic(
                        "warning",
                        "uefn.readiness_package_load_runtime_not_available",
                        "Host preflight passed, but no HTTP bridge, completed pending report, manual bridge path, initialized Python interpreter, or live UEFN package-load runtime is available.");
                    break;
            }
        }

        var nextActions = new JsonArray();
        if (issues.OfType<JsonObject>().Any(issue => string.Equals((string?)issue["code"], "uefn.readiness_requires_editor_restart", StringComparison.OrdinalIgnoreCase)))
        {
            nextActions.Add("Restart or open the configured UEFN project so it can load the current Python bridge config.");
            if (pythonInterpreterNotInitialized)
            {
                nextActions.Add("After the reopen, rerun uefn-readiness; do not run bridge commands unless the report proves Python interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.");
                nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence while the editor remains settings-only.");
            }
            else if (manualBridgeCanRunInCurrentEditor || manualBridgeCanActivateInCurrentEditor || pythonActivationNotObserved)
            {
                nextActions.Add("If no Python remote node appears after the reopen, start the HTTP/manual bridge only from a proven in-editor Python activation surface.");
            }
            else
            {
                nextActions.Add("After the reopen, rerun uefn-readiness and require a concrete runtime surface before package-load verification can pass.");
            }
            nextActions.Add("After restart, run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }
        else if (httpBridgeReady && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("Use pending-status only for an already queued startup/manual request.");
        }
        else if (manualBridgeCanRunInCurrentEditor && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Run httpBridgePythonConsoleCommand in the currently open UEFN Python-mode console surface to start the live HTTP verifier.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("Run manualBridgePythonConsoleCommand only in a Python-mode surface, or manualBridgeUnrealConsoleCommand only in the default Cmd/UE console command box.");
            nextActions.Add("Then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
            if (startupOrRemoteRestartRequired)
            {
                nextActions.Add("Restart UEFN only if you want startup/remote auto bridge activation instead of the manual console bridge.");
            }
        }
        else if (manualBridgeCanActivateInCurrentEditor && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Run packageBridgePythonConsoleCommand or httpBridgePythonConsoleCommand only from a UEFN console/output-log executor explicitly switched to Python mode; a default Cmd/UE console paste is not evidence that the Python command failed.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("If using a one-shot pending request instead of HTTP, run manualBridgePythonConsoleCommand in a proven Python-mode surface, then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
            if (startupOrRemoteRestartRequired)
            {
                nextActions.Add("Restart UEFN only if you want startup/remote auto bridge activation instead of the manual console bridge.");
            }
        }
        else if (pythonInterpreterNotInitialized && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Do not run the bridge command as if this editor is bridge-ready; current live evidence is only settings-level Python, not interpreter initialization.");
            nextActions.Add("Find or enable a real in-editor Python activation surface for this UEFN build, then rerun uefn-readiness and start the HTTP/manual bridge only after interpreter initialization is observed.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (pythonActivationNotObserved && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("UEFN Python appears initialized, but no Codex bridge, HTTP listener, or Python remote-execution marker has run in this session.");
            nextActions.Add("Start the HTTP/manual bridge from a real in-editor Python surface, then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("Use pending-status only to audit an already queued startup/manual request.");
        }
        else if (pythonActivationProbeObserved && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("The minimal Python activation probe ran in this UEFN session, so run httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand from the same Python surface.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("If the full bridge still fails, inspect pythonActivationProbeStatus and httpBridgeStatusPath instead of repeating fresh UEFN launches.");
        }
        else if (issues.Count == 0 && (bool?)pendingSummary["passed"] != true)
        {
            nextActions.Add("Open the configured UEFN project and run httpBridgePythonConsoleCommand only from a UEFN Python-mode console surface to start the live HTTP verifier.");
            nextActions.Add("Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge, or use --runtime auto to queue a pending request when no live bridge is running.");
            nextActions.Add("Inspect the result with: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "uefn_readiness",
            ["status"] = topLevelStatus,
            ["hostPreflightStatus"] = hostPreflightStatus,
            ["packageLoadVerificationReadiness"] = new JsonObject
            {
                ["status"] = packageLoadVerificationReadinessStatus,
                ["runtime_available_now"] = packageLoadVerificationRuntimeAvailable,
                ["pending_verification_passed"] = pendingVerificationPassed,
                ["http_bridge_running"] = httpBridgeReady,
                ["verse_message_server_active"] = verseMessageServerActive,
                ["verse_message_server_is_package_load_runtime"] = false,
                ["manual_bridge_can_run_in_current_editor"] = manualBridgeCanRunInCurrentEditor,
                ["manual_bridge_can_activate_in_current_editor"] = manualBridgeCanActivateInCurrentEditor,
                ["python_activation_status"] = pythonActivationStatus,
                ["cmdlink_status"] = (string?)cmdLinkActivationProbe?["status"] ?? "",
                ["cmdlink_classification"] = cmdLinkClassification,
                ["cmdlink_cmd_executor_proven"] = (bool?)cmdLinkActivationProbe?["cmd_executor_proven"] == true,
                ["cmdlink_python_input_reached_uefn"] = (bool?)cmdLinkActivationProbe?["python_input_reached_uefn"] == true,
                ["current_crash_loop_status"] = currentCrashLoopStatus,
                ["current_session_crash_loop_detected"] = (bool?)currentCrashLoopAssessment?["current_session_crash_loop_detected"],
                ["blocking_diagnostic_count"] = packageLoadVerificationBlockingDiagnostics.Count,
                ["blocking_diagnostic_codes"] = packageLoadVerificationBlockingDiagnosticCodes,
                ["blocking_diagnostics"] = packageLoadVerificationBlockingDiagnostics,
                ["reason"] = packageLoadVerificationReadinessStatus switch
                {
                    "passed_pending_report" => "A queued in-UEFN verification report has already passed with matching provenance.",
                    "http_bridge_running" => "The verification-only HTTP bridge is reachable for immediate package-load verification.",
                    "manual_bridge_activation_required" => "Host preflight passed and the current editor has initialized Python evidence for running the manual bridge, but the bridge has not run yet.",
                    "python_probe_observed_bridge_not_started" => "Host preflight passed and the minimal Python activation probe ran in this UEFN session, but the full verifier bridge has not run yet.",
                    "python_interpreter_not_initialized" => "Host preflight passed, but the live UEFN log only proves settings-level Python and not interpreter initialization.",
                    "python_activation_not_observed" => "Host preflight passed, but no Codex bridge, HTTP listener, or Python remote-execution marker has run inside UEFN.",
                    "needs_open_uefn_editor" => "Host preflight passed, but no live UEFN editor is available for package-load verification.",
                    "blocked_by_host_preflight" => "Host preflight has blocking issues that must be fixed before UEFN package-load verification can run.",
                    _ => "Host preflight passed, but no currently usable UEFN package-load verification runtime is available."
                }
            },
            ["generatedUtc"] = generatedAtUtc.ToString("O"),
            ["paths"] = paths,
            ["checks"] = checks,
            ["configVerification"] = configVerification,
            ["userConfigVerification"] = userConfigVerification,
            ["legacyUserConfigVerification"] = legacyUserConfigVerification,
            ["revisionControlIgnore"] = revisionControlIgnore,
            ["localProjectPythonUserSetting"] = localProjectPythonSetting,
            ["pythonSyntaxChecks"] = syntaxChecks,
            ["manualBridgeStartCommand"] = BuildUefnManualBridgeStartCommand(config),
            ["packageBridgePythonConsoleCommand"] = BuildUefnPackageBridgePythonConsoleCommand(config),
            ["packageBridgeInitPath"] = BuildUefnBridgePackageInitPath(config),
            ["pythonActivationProbePythonConsoleCommand"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["pythonActivationProbeUnrealConsoleCommand"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["pythonActivationProbeScriptPath"] = activationProbeScriptPath,
            ["pythonActivationProbeStatusPath"] = activationProbeStatusPath,
            ["pythonActivationProbeStatus"] = BuildJsonFileSnapshot(activationProbeStatusPath),
            ["manualBridgePythonConsoleCommand"] = BuildUefnManualBridgePythonConsoleCommand(config),
            ["manualBridgeUnrealConsoleCommand"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
            ["manualBridgeScriptPath"] = BuildUefnManualBridgeScriptPath(config),
            ["httpBridgePythonConsoleCommand"] = BuildUefnHttpBridgePythonConsoleCommand(config),
            ["httpBridgeUnrealConsoleCommand"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
            ["operatorActivationGuidance"] = BuildUefnBridgeOperatorActivationGuidance(config),
            ["httpBridgeScriptPath"] = BuildUefnHttpBridgeScriptPath(config),
            ["httpBridgeStatusPath"] = BuildUefnHttpBridgeStatusPath(config),
            ["httpBridgeStatusExists"] = !string.IsNullOrWhiteSpace(httpBridgeStatusPath) && File.Exists(httpBridgeStatusPath),
            ["httpBridgeProbe"] = httpBridgeProbe.DeepClone(),
            ["httpBridgeRuntimeState"] = httpBridgeRuntimeState,
            ["verseMessageServer"] = verseMessageServerDiagnostics.DeepClone(),
            ["pythonActivationSurface"] = pythonActivationSurface,
            ["bridgeCallbackPolicy"] = string.IsNullOrWhiteSpace(uefnExe) ? new JsonObject() : BuildUefnBridgeCallbackPolicy(uefnExe),
            ["runtimeDiagnostics"] = runtimeDiagnostics ?? new JsonObject(),
            ["currentCrashSession"] = currentCrashSession,
            ["manualBridgeActivation"] = manualBridgeActivation,
            ["verificationRuntimePath"] = new JsonObject
            {
                ["status"] = httpBridgeReady
                    ? "http_bridge_running"
                    : manualBridgeCanRunInCurrentEditor
                    ? "manual_current_editor_available"
                    : startupOrRemoteRestartRequired
                    ? "startup_or_remote_restart_required"
                    : pythonActivationProbeObserved
                    ? "python_probe_observed_bridge_not_started"
                    : pythonInterpreterNotInitialized
                    ? "python_interpreter_not_initialized"
                    : pythonActivationNotObserved
                    ? "python_activation_not_observed"
                    : "auto_or_pending_available",
                ["http_bridge_running"] = httpBridgeReady,
                ["manual_bridge_can_run_in_current_editor"] = manualBridgeCanRunInCurrentEditor,
                ["startup_or_remote_requires_restart"] = startupOrRemoteRestartRequired,
                ["python_activation_status"] = pythonActivationStatus,
                ["verse_message_server_active"] = verseMessageServerActive,
                ["verse_message_server_is_package_load_runtime"] = false,
                ["requires_editor_restart_for_manual_console"] = (bool?)manualBridgeActivation["requires_editor_restart_for_manual_console"] == true
            },
            ["pending"] = pendingSummary,
            ["requirePendingPass"] = requirePendingPass,
            ["issues"] = issues,
            ["warnings"] = warnings,
            ["nextActions"] = nextActions
        };

        SaveJson(reportPath, report);
        Console.WriteLine(reportPath);
        return string.Equals(topLevelStatus, "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

}
