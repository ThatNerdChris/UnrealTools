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
    private static int PrepareUefnBridge(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"PrepareUefnBridge-{id}.json");
        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var pythonProjectAlreadyEnabled = EnsureUefnProjectPythonEnabled(config);
        var localProjectPythonUserSetting = EnsureUefnLocalProjectPythonUserSetting(config);
        var remoteConfigPath = EnsureUefnPythonRemoteExecutionConfig(config);
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var configVerification = BuildUefnPythonConfigVerification(config, remoteConfigPath);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        var userConfigVerification = BuildUefnPythonConfigVerification(config, userRemoteConfigPath);
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        var legacyUserConfigVerification = BuildUefnPythonConfigVerification(config, legacyUserRemoteConfigPath);
        var configVerified =
            string.Equals((string?)configVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)userConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)legacyUserConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase);
        var startupBridgePath = EnsureUefnStartupVerificationBridge(config);
        var pythonDir = Path.GetDirectoryName(startupBridgePath) ?? "";
        var initPath = Path.Combine(pythonDir, "init_unreal.py");
        var startupScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_startup.py");
        var manualBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var activationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var packageInitPath = BuildUefnBridgePackageInitPath(config);
        var manualBridgeStartCommand = BuildUefnManualBridgeStartCommand(config);
        var packageBridgePythonConsoleCommand = BuildUefnPackageBridgePythonConsoleCommand(config);
        var manualBridgePythonConsoleCommand = BuildUefnManualBridgePythonConsoleCommand(config);
        var manualBridgeUnrealConsoleCommand = BuildUefnManualBridgeUnrealConsoleCommand(config);
        var httpBridgePythonConsoleCommand = BuildUefnHttpBridgePythonConsoleCommand(config);
        var httpBridgeUnrealConsoleCommand = BuildUefnHttpBridgeUnrealConsoleCommand(config);
        var activationProbePythonConsoleCommand = BuildUefnPythonActivationProbePythonConsoleCommand(config);
        var activationProbeUnrealConsoleCommand = BuildUefnPythonActivationProbeUnrealConsoleCommand(config);
        var operatorActivationGuidance = BuildUefnBridgeOperatorActivationGuidance(config);
        var callbackPolicy = BuildUefnBridgeCallbackPolicy(uefnExe);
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
        var syntaxPassed = PythonSyntaxChecksPassed(syntaxChecks);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, runtimeDiagnostics);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var fullPackageLoadVerificationAvailable = (bool?)pythonActivationSurface["full_package_load_verification_available"] == true;
        var pythonRemoteExecutionSocketStatus = ((string?)runtimeDiagnostics["python_remote_execution_socket_status"] ?? "").Trim();
        var pythonRemoteExecutionSocketBound = (bool?)runtimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var localProjectPythonSettingReloadRequired = (bool?)runtimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var nextActions = new JsonArray();
        if (fullPackageLoadVerificationAvailable)
        {
            nextActions.Add("A bridge-capable UEFN runtime is already proven. Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge, or pending-status for an already queued request.");
        }
        else if (localProjectPythonSettingReloadRequired)
        {
            nextActions.Add("Restart or reopen the configured UEFN project so it can load the current local per-project Python permission and bridge config.");
            nextActions.Add("After the reopen, rerun uefn-readiness; do not run bridge commands until interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface is proven.");
        }
        else if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("Do not run package/manual/HTTP bridge commands as if this editor is bridge-ready; current live evidence is settings-level Python without interpreter initialization.");
            nextActions.Add("Find or enable a real in-editor Python activation surface, then rerun uefn-readiness before package-load verification.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (string.Equals(pythonActivationStatus, "python_available_activation_not_observed", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("Start the HTTP or package bridge from a real loaded-editor Python surface, then rerun verify-uefn with --runtime http-bridge or pending-status.");
        }
        else if (string.Equals(pythonActivationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("The minimal Python activation probe ran in this UEFN session. Start httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand from the same Python surface, then run verify-uefn --packet <packet-id-or-path> --runtime http-bridge.");
        }
        else if (string.Equals(pythonActivationStatus, "needs_open_uefn_editor", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("Open the configured UEFN project, then rerun uefn-readiness before using the generated bridge commands.");
        }
        else
        {
            nextActions.Add("UEFN Python activation is not proven; do not treat bridge preparation as UEFN ingestion verification.");
        }
        if (((int?)runtimeDiagnostics["running_uefn_process_count"] ?? 0) > 0
            && !pythonRemoteExecutionSocketBound)
        {
            nextActions.Add("Do not use Python remote execution for this live UEFN session until pythonRemoteExecutionSocketStatus reports bound_by_uefn; UdpMessaging alone is not enough.");
        }
        var issues = new JsonArray();
        if (!syntaxPassed)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_python_syntax_failed",
                ["message"] = "UEFN startup bridge Python failed syntax compilation with the UEFN-bundled Python runtime."
            });
        }
        if (!configVerified)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_config_verification_failed",
                ["message"] = "UEFN project Python bridge config was written but did not read back with all required settings."
            });
        }
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_revision_control_ignore_failed",
                ["message"] = "UEFN .urcignore could not be aligned to keep verification-only Content/Python bridge files out of UEFN revision control."
            });
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "prepare_uefn_bridge",
            ["status"] = syntaxPassed && configVerified && UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore) ? "completed" : "failed",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnProject"] = uefnProjectPath,
            ["pythonProjectAlreadyEnabled"] = pythonProjectAlreadyEnabled,
            ["localProjectPythonUserSetting"] = localProjectPythonUserSetting,
            ["remoteExecutionConfigPath"] = remoteConfigPath,
            ["remoteExecutionUserConfigPath"] = userRemoteConfigPath,
            ["remoteExecutionLegacyUserConfigPath"] = legacyUserRemoteConfigPath,
            ["configVerification"] = configVerification,
            ["userConfigVerification"] = userConfigVerification,
            ["legacyUserConfigVerification"] = legacyUserConfigVerification,
            ["revisionControlIgnore"] = revisionControlIgnore,
            ["startupBridgePath"] = startupBridgePath,
            ["startupScriptPath"] = startupScriptPath,
            ["startupInitPath"] = initPath,
            ["packageBridgeInitPath"] = packageInitPath,
            ["pythonActivationProbeScriptPath"] = activationProbeScriptPath,
            ["pythonActivationProbeStatusPath"] = activationProbeStatusPath,
            ["pythonActivationProbeStatus"] = BuildJsonFileSnapshot(activationProbeStatusPath),
            ["manualBridgeScriptPath"] = manualBridgeScriptPath,
            ["httpBridgeScriptPath"] = httpBridgeScriptPath,
            ["manualBridgeStartCommand"] = manualBridgeStartCommand,
            ["packageBridgePythonConsoleCommand"] = packageBridgePythonConsoleCommand,
            ["manualBridgePythonConsoleCommand"] = manualBridgePythonConsoleCommand,
            ["manualBridgeUnrealConsoleCommand"] = manualBridgeUnrealConsoleCommand,
            ["httpBridgePythonConsoleCommand"] = httpBridgePythonConsoleCommand,
            ["httpBridgeUnrealConsoleCommand"] = httpBridgeUnrealConsoleCommand,
            ["pythonActivationProbePythonConsoleCommand"] = activationProbePythonConsoleCommand,
            ["pythonActivationProbeUnrealConsoleCommand"] = activationProbeUnrealConsoleCommand,
            ["operatorActivationGuidance"] = operatorActivationGuidance,
            ["bridgeCallbackPolicy"] = callbackPolicy,
            ["pythonSyntaxChecks"] = syntaxChecks,
            ["remoteExecutionSettings"] = new JsonObject
            {
                ["section"] = "/Script/PythonScriptPlugin.PythonScriptPluginSettings",
                ["bRemoteExecution"] = true,
                ["RemoteExecutionMulticastGroupEndpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
                ["RemoteExecutionMulticastBindAddress"] = UefnPythonRemoteExecutionMulticastBindAddress,
                ["RemoteExecutionMulticastTtl"] = 0,
                ["bRunPipInstallOnStartup"] = false,
                ["additionalPath"] = string.IsNullOrWhiteSpace((string?)config["uefnContentPath"])
                    ? null
                    : ToUnrealConfigPath(Path.Combine((string?)config["uefnContentPath"] ?? "", "Python")),
                ["startupScriptFile"] = "codex_uefn_verify_startup.py",
                ["startupScriptCommand"] = UefnStartupScriptConfigCommand
            },
            ["runningUefnProcessIds"] = runningUefnProcesses,
            ["runtimeDiagnostics"] = runtimeDiagnostics,
            ["pythonActivationStatus"] = pythonActivationStatus,
            ["fullPackageLoadVerificationAvailable"] = fullPackageLoadVerificationAvailable,
            ["pythonRemoteExecutionSocketStatus"] = pythonRemoteExecutionSocketStatus,
            ["pythonRemoteExecutionSocketBoundByUefn"] = pythonRemoteExecutionSocketBound,
            ["pythonActivationSurface"] = pythonActivationSurface,
            ["requiresEditorRestart"] = (bool?)runtimeDiagnostics["restart_required_for_running_processes"] == true,
            ["issues"] = issues,
            ["nextActions"] = nextActions,
            ["nextVerificationCommand"] = "verify-uefn --packet <packet-id-or-path> --runtime auto",
            ["manualBridgeInstructions"] = new JsonArray
            {
                "These commands are generated for a real loaded-editor Python surface; bridge preparation alone does not prove UEFN package ingestion.",
                "If the UEFN command surface is uncertain, run pythonActivationProbePythonConsoleCommand or pythonActivationProbeUnrealConsoleCommand first and rerun uefn-readiness; a current-session probe only proves Python input reached UEFN, not package-load verification.",
                "Run httpBridgePythonConsoleCommand, packageBridgePythonConsoleCommand, or manualBridgePythonConsoleCommand only after uefn-readiness proves Python interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.",
                "If readiness remains settings-only, keep package-load verification failed closed and use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence."
            }
        };
        SaveJson(reportPath, report);
        Console.WriteLine(reportPath);
        if (!syntaxPassed || !configVerified || !UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            return 1;
        }
        if (runningUefnProcesses.Count > 0)
        {
            Console.WriteLine(fullPackageLoadVerificationAvailable
                ? "UEFN is already running and bridge-capable runtime evidence is available; run verify-uefn with http-bridge or pending-status."
                : $"UEFN is already running, but bridge activation is not proven ({pythonActivationStatus}). Do not run package/manual/HTTP bridge commands until uefn-readiness proves interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.");
        }
        return 0;
    }

    private static int UefnBridgeCommand(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"UefnBridgeCommand-{id}.json");
        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnContentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var uefnExe = ResolveUefnEditorExe(config);
        var pythonProjectAlreadyEnabled = EnsureUefnProjectPythonEnabled(config);
        var localProjectPythonUserSetting = EnsureUefnLocalProjectPythonUserSetting(config);
        var remoteConfigPath = EnsureUefnPythonRemoteExecutionConfig(config);
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var configVerification = BuildUefnPythonConfigVerification(config, remoteConfigPath);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        var userConfigVerification = BuildUefnPythonConfigVerification(config, userRemoteConfigPath);
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        var legacyUserConfigVerification = BuildUefnPythonConfigVerification(config, legacyUserRemoteConfigPath);
        var startupBridgePath = EnsureUefnStartupVerificationBridge(config);
        var pythonDir = Path.GetDirectoryName(startupBridgePath) ?? Path.Combine(uefnContentPath, "Python");
        var startupScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_startup.py");
        var initPath = Path.Combine(pythonDir, "init_unreal.py");
        var manualBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_manual.py");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var activationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var activationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var packageInitPath = BuildUefnBridgePackageInitPath(config);
        var httpBridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge_status.json");
        var pendingPath = Path.Combine(pythonDir, "codex_uefn_verify_pending.json");
        var bridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_bridge_status.json");
        var manualBridgeStartCommand = BuildUefnManualBridgeStartCommand(config);
        var packageBridgePythonConsoleCommand = BuildUefnPackageBridgePythonConsoleCommand(config);
        var manualBridgePythonConsoleCommand = BuildUefnManualBridgePythonConsoleCommand(config);
        var manualBridgeUnrealConsoleCommand = BuildUefnManualBridgeUnrealConsoleCommand(config);
        var httpBridgePythonConsoleCommand = BuildUefnHttpBridgePythonConsoleCommand(config);
        var httpBridgeUnrealConsoleCommand = BuildUefnHttpBridgeUnrealConsoleCommand(config);
        var activationProbePythonConsoleCommand = BuildUefnPythonActivationProbePythonConsoleCommand(config);
        var activationProbeUnrealConsoleCommand = BuildUefnPythonActivationProbeUnrealConsoleCommand(config);
        var operatorActivationGuidance = BuildUefnBridgeOperatorActivationGuidance(config);
        var callbackPolicy = BuildUefnBridgeCallbackPolicy(uefnExe);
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
        var syntaxPassed = PythonSyntaxChecksPassed(syntaxChecks);
        var configVerified =
            string.Equals((string?)configVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)userConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)legacyUserConfigVerification["status"], "passed", StringComparison.OrdinalIgnoreCase);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, runtimeDiagnostics);
        var pythonActivationStatus = ((string?)pythonActivationSurface["status"] ?? "").Trim();
        var pythonInterpreterNotInitialized = string.Equals(
            pythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);
        var pythonActivationNotObserved = string.Equals(
            pythonActivationStatus,
            "python_available_activation_not_observed",
            StringComparison.OrdinalIgnoreCase);
        var manualBridgeActivation = BuildUefnManualBridgeActivation(runtimeDiagnostics);
        var manualBridgeActivationStatus = ((string?)manualBridgeActivation["status"] ?? "").Trim();
        var manualBridgeCanActivate = (bool?)manualBridgeActivation["can_activate_in_current_editor"] == true;
        var fullPackageLoadVerificationAvailable = (bool?)pythonActivationSurface["full_package_load_verification_available"] == true;
        var pythonRemoteExecutionSocketStatus = ((string?)runtimeDiagnostics["python_remote_execution_socket_status"] ?? "").Trim();
        var pythonRemoteExecutionSocketBound = (bool?)runtimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var localProjectPythonSettingReloadRequired = (bool?)runtimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var nextActions = new JsonArray();
        if (fullPackageLoadVerificationAvailable)
        {
            nextActions.Add("Run verify-uefn --packet <packet-id-or-path> --runtime http-bridge for live package-load verification, or pending-status to audit an already queued request.");
        }
        else if (localProjectPythonSettingReloadRequired)
        {
            nextActions.Add("The local UEFN per-project Python permission was written after the current editor process started; restart/reopen the configured UEFN project before treating this session as Python-capable.");
            nextActions.Add("After the reopen, rerun uefn-readiness and require Python interpreter initialization or a running HTTP/manual bridge before package-load verification can pass.");
        }
        else if (manualBridgeCanActivate)
        {
            nextActions.Add("Run packageBridgePythonConsoleCommand or httpBridgePythonConsoleCommand only from a UEFN console/output-log executor that is explicitly in Python mode, then rerun readiness before claiming bridge activation.");
            nextActions.Add("Then run: verify-uefn --packet <packet-id-or-path> --runtime http-bridge");
            nextActions.Add("If using the one-shot pending verifier instead of HTTP, run manualBridgePythonConsoleCommand in a proven Python-mode console surface, then run: verify-uefn --runtime pending-status --wait-seconds 30 --poll-seconds 2");
        }
        else if (pythonInterpreterNotInitialized)
        {
            nextActions.Add("Current UEFN log evidence proves the Python setting is enabled and the target project is loaded, but it does not prove the Python interpreter initialized.");
            nextActions.Add("Do not run the bridge command as if this editor is bridge-ready; find or enable a real in-editor Python activation surface first, then rerun uefn-readiness.");
            nextActions.Add("Use verify-uefn --runtime reflection only as partial UEFN-generated visibility evidence until full package-load verification is available.");
        }
        else if (pythonActivationNotObserved)
        {
            nextActions.Add("Current UEFN log evidence proves Python is initialized/enabled and the target project is loaded, but it does not prove the Codex bridge has executed.");
            nextActions.Add("Start httpBridgePythonConsoleCommand or manualBridgePythonConsoleCommand from a real in-editor Python surface; if none is exposed, keep full package-load verification failed closed.");
        }
        else if (string.Equals(pythonActivationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("The minimal Python activation probe ran in the current UEFN session. Start httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand from the same Python surface, then rerun verify-uefn with --runtime http-bridge.");
        }
        else if (string.Equals(pythonActivationStatus, "needs_open_uefn_editor", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("No live UEFN editor is available for package-load verification; open the configured project before running the bridge command.");
            nextActions.Add("Then start the HTTP/manual bridge from a real in-editor Python activation surface.");
        }
        else if (string.Equals(pythonActivationStatus, "not_proven", StringComparison.OrdinalIgnoreCase))
        {
            nextActions.Add("UEFN Python activation is not proven from host evidence; do not treat bridge preparation as UEFN ingestion verification.");
        }
        if (((int?)runtimeDiagnostics["running_uefn_process_count"] ?? 0) > 0
            && !pythonRemoteExecutionSocketBound)
        {
            nextActions.Add("Do not use Python remote execution for this live UEFN session until pythonRemoteExecutionSocketStatus reports bound_by_uefn; UdpMessaging alone is not enough.");
        }
        var issues = new JsonArray();
        if (!syntaxPassed)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_python_syntax_failed",
                ["message"] = "UEFN bridge Python failed syntax compilation with the UEFN-bundled Python runtime."
            });
        }
        if (!configVerified)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_config_verification_failed",
                ["message"] = "UEFN project Python bridge config was written but did not read back with all required settings."
            });
        }
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = "uefn.bridge_revision_control_ignore_failed",
                ["message"] = "UEFN .urcignore could not be aligned to keep verification-only Content/Python bridge files out of UEFN revision control."
            });
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "uefn_bridge_command",
            ["status"] = syntaxPassed && configVerified && UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore) ? "passed" : "failed",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnProject"] = uefnProjectPath,
            ["uefnContentPath"] = uefnContentPath,
            ["pythonProjectAlreadyEnabled"] = pythonProjectAlreadyEnabled,
            ["localProjectPythonUserSetting"] = localProjectPythonUserSetting,
            ["remoteExecutionConfigPath"] = remoteConfigPath,
            ["remoteExecutionUserConfigPath"] = userRemoteConfigPath,
            ["remoteExecutionLegacyUserConfigPath"] = legacyUserRemoteConfigPath,
            ["configVerification"] = configVerification,
            ["userConfigVerification"] = userConfigVerification,
            ["legacyUserConfigVerification"] = legacyUserConfigVerification,
            ["revisionControlIgnore"] = revisionControlIgnore,
            ["startupBridgePath"] = startupBridgePath,
            ["startupScriptPath"] = startupScriptPath,
            ["startupInitPath"] = initPath,
            ["packageBridgeInitPath"] = packageInitPath,
            ["pythonActivationProbeScriptPath"] = activationProbeScriptPath,
            ["pythonActivationProbeStatusPath"] = activationProbeStatusPath,
            ["pythonActivationProbeStatus"] = BuildJsonFileSnapshot(activationProbeStatusPath),
            ["manualBridgeScriptPath"] = manualBridgeScriptPath,
            ["httpBridgeScriptPath"] = httpBridgeScriptPath,
            ["httpBridgeStatusPath"] = httpBridgeStatusPath,
            ["httpBridgeStatusExists"] = File.Exists(httpBridgeStatusPath),
            ["pendingRequestPath"] = pendingPath,
            ["pendingRequestExists"] = File.Exists(pendingPath),
            ["bridgeStatusPath"] = bridgeStatusPath,
            ["bridgeStatusExists"] = File.Exists(bridgeStatusPath),
            ["manualBridgeStartCommand"] = manualBridgeStartCommand,
            ["packageBridgePythonConsoleCommand"] = packageBridgePythonConsoleCommand,
            ["manualBridgePythonConsoleCommand"] = manualBridgePythonConsoleCommand,
            ["manualBridgeUnrealConsoleCommand"] = manualBridgeUnrealConsoleCommand,
            ["httpBridgePythonConsoleCommand"] = httpBridgePythonConsoleCommand,
            ["httpBridgeUnrealConsoleCommand"] = httpBridgeUnrealConsoleCommand,
            ["pythonActivationProbePythonConsoleCommand"] = activationProbePythonConsoleCommand,
            ["pythonActivationProbeUnrealConsoleCommand"] = activationProbeUnrealConsoleCommand,
            ["operatorActivationGuidance"] = operatorActivationGuidance,
            ["bridgeCallbackPolicy"] = callbackPolicy,
            ["pythonSyntaxChecks"] = syntaxChecks,
            ["runningUefnProcessIds"] = runningUefnProcesses,
            ["runtimeDiagnostics"] = runtimeDiagnostics,
            ["pythonActivationStatus"] = pythonActivationStatus,
            ["manualBridgeActivationStatus"] = manualBridgeActivationStatus,
            ["manualBridgeActivation"] = manualBridgeActivation,
            ["fullPackageLoadVerificationAvailable"] = fullPackageLoadVerificationAvailable,
            ["pythonRemoteExecutionSocketStatus"] = pythonRemoteExecutionSocketStatus,
            ["pythonRemoteExecutionSocketBoundByUefn"] = pythonRemoteExecutionSocketBound,
            ["pythonActivationSurface"] = pythonActivationSurface,
            ["issues"] = issues,
            ["nextActions"] = nextActions
        };
        SaveJson(reportPath, report);

        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"Report: {reportPath}");
            Console.WriteLine($"Manual Python console command: {manualBridgePythonConsoleCommand}");
            Console.WriteLine($"Manual UE console command: {manualBridgeUnrealConsoleCommand}");
            Console.WriteLine($"Package Python console command: {packageBridgePythonConsoleCommand}");
            Console.WriteLine($"Inline Python fallback: {manualBridgeStartCommand}");
            Console.WriteLine($"HTTP bridge Python console command: {httpBridgePythonConsoleCommand}");
            Console.WriteLine($"HTTP bridge UE console command: {httpBridgeUnrealConsoleCommand}");
            Console.WriteLine($"Python activation probe command: {activationProbePythonConsoleCommand}");
            Console.WriteLine($"Python activation probe UE command: {activationProbeUnrealConsoleCommand}");
            Console.WriteLine($"UEFN Python activation status: {pythonActivationStatus}");
            Console.WriteLine($"Manual bridge activation status: {manualBridgeActivationStatus}");
            Console.WriteLine($"Full package-load verification available: {fullPackageLoadVerificationAvailable}");
            Console.WriteLine($"Python remote-execution socket: {pythonRemoteExecutionSocketStatus} (bound by UEFN: {pythonRemoteExecutionSocketBound})");
            if (string.Equals(pythonActivationStatus, "python_enabled_interpreter_not_initialized", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("UEFN has the Python setting enabled and the project loaded, but the log does not prove the Python interpreter initialized; no bridge-capable Python surface has run yet.");
            }
            else if (string.Equals(pythonActivationStatus, "python_available_activation_not_observed", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("UEFN Python is initialized/enabled and the project is loaded, but no Codex bridge marker/listener has executed yet.");
            }
            else if (string.Equals(pythonActivationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("The minimal UEFN Python activation probe ran, but the full verification bridge has not started yet.");
            }
            Console.WriteLine($"Pending request: {pendingPath}");
            Console.WriteLine($"Bridge status: {bridgeStatusPath}");
            Console.WriteLine("Next actions:");
            foreach (var action in nextActions)
            {
                var actionText = action?.GetValue<string>();
                if (!string.IsNullOrWhiteSpace(actionText))
                {
                    Console.WriteLine($"- {actionText}");
                }
            }
        }

        return syntaxPassed && configVerified && UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore) ? 0 : 1;
    }

}
