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
    private static string ResolveUefnPythonTypeHintPath(string uefnExe)
    {
        try
        {
            if (string.IsNullOrWhiteSpace(uefnExe))
            {
                return "";
            }

            var win64Dir = Path.GetDirectoryName(uefnExe);
            var binariesDir = win64Dir is null ? null : Directory.GetParent(win64Dir);
            var fortniteGameDir = binariesDir?.Parent;
            var fortniteRoot = fortniteGameDir?.Parent;
            if (fortniteRoot is null)
            {
                return "";
            }

            return Path.Combine(
                fortniteRoot.FullName,
                "Engine",
                "Plugins",
                "Experimental",
                "PythonScriptPlugin",
                "Content",
                "Python",
                "test_type_hints.py");
        }
        catch
        {
            return "";
        }
    }

    private static JsonObject BuildUefnPythonActivationSurfaceDiagnostics(
        JsonObject config,
        string uefnExe,
        JsonObject? hostRuntimeDiagnostics = null,
        JsonObject? httpBridgeProbe = null,
        bool allowCmdLinkPythonActivationProbe = true)
    {
        var effectiveHostDiagnostics = hostRuntimeDiagnostics ?? BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var effectiveHttpProbe = httpBridgeProbe ?? ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var logEvidence = effectiveHostDiagnostics["editor_log_evidence"] as JsonObject;
        var runningEditorCount = (int?)effectiveHostDiagnostics["running_uefn_process_count"] ?? 0;
        var pythonEnabled = (bool?)logEvidence?["python_enabled"] == true;
        var pythonInterpreterInitialized = (bool?)logEvidence?["python_interpreter_initialized"] == true;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var pythonLifecycleDynamic = (bool?)logEvidence?["python_lifecycle_dynamic_config_logged"] == true;
        var pythonLifecycleStatic = (bool?)logEvidence?["python_lifecycle_static_config_logged"] == true;
        var pythonLifecycleEffectiveLogState = (string?)logEvidence?["python_lifecycle_effective_log_state"] ?? "not_logged";
        var pythonLifecycleStaticOverriddenByDynamic = (bool?)logEvidence?["python_lifecycle_static_overridden_by_later_dynamic_log"] == true;
        var pythonEnabledViaUserSettingsLog = (bool?)logEvidence?["python_enabled_via_user_settings_log"] == true;
        var pythonEnabledViaEnableCommandLineLog = (bool?)logEvidence?["python_enabled_via_enable_command_line_log"] == true;
        var pythonEnabledViaForceCommandLineLog = (bool?)logEvidence?["python_enabled_via_force_command_line_log"] == true;
        var startupScriptsRunnerLogged = (bool?)logEvidence?["python_startup_scripts_runner_logged"] == true;
        var startupScriptLogged = (bool?)logEvidence?["startup_script_logged"] == true;
        var initUnrealLogged = (bool?)logEvidence?["init_unreal_logged"] == true;
        var codexBridgeLogged = (bool?)logEvidence?["codex_bridge_logged"] == true;
        var manualCommandObserved = (bool?)logEvidence?["manual_python_command_observed"] == true;
        var remoteExecutionLogged = (bool?)logEvidence?["python_remote_execution_logged"] == true;
        var remoteExecutionErrorLogged = (bool?)logEvidence?["python_remote_execution_error_logged"] == true;
        var remoteExecutionBroadcastFailed = (bool?)logEvidence?["python_remote_execution_broadcast_failed"] == true;
        var pythonPluginInitializationWarningLogged = (bool?)logEvidence?["python_plugin_initialization_warning_logged"] == true;
        var pythonStartupScriptErrorLogged = (bool?)logEvidence?["python_startup_script_error_logged"] == true;
        var httpBridgeRunning = string.Equals((string?)effectiveHttpProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var verseMessageServer = effectiveHostDiagnostics["verse_message_server"] as JsonObject ?? new JsonObject();
        var verseMessageServerActive = string.Equals((string?)verseMessageServer["status"], "verse_message_server_active", StringComparison.OrdinalIgnoreCase);
        var packagedAutomationSurface = effectiveHostDiagnostics["packaged_uefn_automation_surface"] as JsonObject
            ?? BuildUefnPackagedAutomationSurfaceDiagnostics(config, effectiveHostDiagnostics);
        var pythonRemoteExecutionSocketStatus = (string?)effectiveHostDiagnostics["python_remote_execution_socket_status"] ?? "";
        var pythonRemoteExecutionSocketBound = (bool?)effectiveHostDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var pythonRemoteExecutionSocketIssue = (string?)effectiveHostDiagnostics["python_remote_execution_socket_issue"] ?? "";
        var localProjectPythonSetting = effectiveHostDiagnostics["local_project_python_user_setting"] as JsonObject
            ?? BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var localProjectPythonEnabled = (bool?)localProjectPythonSetting["enabled"];
        var localProjectPythonStatus = (string?)localProjectPythonSetting["status"] ?? "";
        var localEditorPythonMode = effectiveHostDiagnostics["local_editor_python_mode"] as JsonObject
            ?? BuildUefnLocalEditorPythonModeDiagnostics();
        var valkyrieRestrictiveMode = (bool?)localEditorPythonMode["bValkyrieRestrictiveMode"];
        var valkyrieMode = (bool?)localEditorPythonMode["bValkyrieMode"];
        var enablePythonOverride = (string?)localEditorPythonMode["enablePythonOverride"] ?? "";
        var runningProcessesWithEnablePythonArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_enable_python_arg_count"] ?? 0;
        var runningProcessesWithForceEnablePythonArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_force_enable_python_arg_count"] ?? 0;
        var runningProcessesWithDisablePythonArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_disable_python_arg_count"] ?? 0;
        var runningProcessesWithExecutePythonScriptArg = (int?)effectiveHostDiagnostics["running_uefn_processes_with_execute_python_script_arg_count"] ?? 0;
        var remoteExecutionActivationObserved = remoteExecutionLogged && !remoteExecutionErrorLogged;
        var fullPackageLoadVerificationAvailable = httpBridgeRunning || codexBridgeLogged;
        var cmdLinkActivationProbe = effectiveHostDiagnostics["cmdlink_activation_probe"] as JsonObject;
        if (cmdLinkActivationProbe is null)
        {
            cmdLinkActivationProbe = BuildUefnCmdLinkActivationProbeDiagnostics(
                config,
                effectiveHostDiagnostics,
                allowCmdLinkPythonActivationProbe);
            effectiveHostDiagnostics["cmdlink_activation_probe"] = cmdLinkActivationProbe.DeepClone();
        }
        var pythonActivationProbe = BuildUefnPythonActivationProbeEvidence(config, effectiveHostDiagnostics);
        effectiveHostDiagnostics["python_activation_probe"] = pythonActivationProbe.DeepClone();
        var pythonActivationProbeObserved = string.Equals((string?)pythonActivationProbe["status"], "observed_current_session", StringComparison.OrdinalIgnoreCase)
            && (bool?)pythonActivationProbe["current_session_observed"] == true
            && (bool?)pythonActivationProbe["probe_failed"] != true;

        var activationObserved = startupScriptLogged
            || initUnrealLogged
            || codexBridgeLogged
            || (manualCommandObserved && codexBridgeLogged)
            || remoteExecutionActivationObserved
            || pythonActivationProbeObserved;
        var status = httpBridgeRunning
            ? "http_bridge_running"
            : startupScriptLogged
                || initUnrealLogged
                || codexBridgeLogged
                || (manualCommandObserved && codexBridgeLogged)
                || remoteExecutionActivationObserved
                ? "python_activation_observed"
                : pythonActivationProbeObserved
                    ? "python_probe_observed_bridge_not_started"
                    : runningEditorCount <= 0
                        ? "needs_open_uefn_editor"
                        : pythonEnabled && targetProjectLogged && !pythonInterpreterInitialized
                            ? "python_enabled_interpreter_not_initialized"
                        : pythonEnabled && targetProjectLogged
                            ? "python_available_activation_not_observed"
                            : "not_proven";
        var coldBootActivationEvidence = BuildUefnPythonColdBootActivationEvidence(
            effectiveHostDiagnostics,
            pythonInterpreterInitialized,
            startupScriptsRunnerLogged,
            startupScriptLogged,
            initUnrealLogged,
            codexBridgeLogged,
            httpBridgeRunning);
        var activationBlockerClassification = BuildUefnPythonActivationBlockerClassification(
            status,
            runningEditorCount,
            pythonEnabled,
            pythonInterpreterInitialized,
            targetProjectLogged,
            pythonLifecycleDynamic,
            pythonEnabledViaUserSettingsLog,
            pythonEnabledViaEnableCommandLineLog,
            pythonEnabledViaForceCommandLineLog,
            startupScriptsRunnerLogged,
            startupScriptLogged,
            initUnrealLogged,
            codexBridgeLogged,
            manualCommandObserved,
            remoteExecutionLogged,
            remoteExecutionErrorLogged,
            remoteExecutionBroadcastFailed,
            httpBridgeRunning,
            pythonRemoteExecutionSocketStatus,
            pythonRemoteExecutionSocketBound,
            runningProcessesWithEnablePythonArg,
            runningProcessesWithForceEnablePythonArg,
            runningProcessesWithExecutePythonScriptArg,
            localProjectPythonEnabled,
            valkyrieRestrictiveMode);
        activationBlockerClassification["cold_boot_activation_evidence"] = coldBootActivationEvidence.DeepClone();
        if ((bool?)coldBootActivationEvidence["init_unreal_not_executed_after_cold_boot"] == true)
        {
            activationBlockerClassification["local_blocker"] =
                "The live UEFN process started after the generated Content/Python bridge files were written, but the log/status files still do not prove Python interpreter initialization, init_unreal.py execution, or bridge startup.";
        }
        activationBlockerClassification["verse_message_server"] = verseMessageServer.DeepClone();
        activationBlockerClassification["verse_message_server_is_package_load_runtime"] = false;
        activationBlockerClassification["packaged_uefn_automation_surface"] = packagedAutomationSurface.DeepClone();
        activationBlockerClassification["cmdlink_activation_probe"] = cmdLinkActivationProbe.DeepClone();

        var manualUiProbeArtifacts = BuildLatestUefnActivationUiArtifacts();
        var manualUiProbeEvidence = BuildUefnActivationUiProbeEvidence(manualUiProbeArtifacts);
        activationBlockerClassification["manual_ui_probe_evidence"] = manualUiProbeEvidence.DeepClone();

        var result = new JsonObject
        {
            ["status"] = status,
            ["purpose"] = "diagnose the local UEFN Python activation surface for verification-only package-load checks",
            ["uefn_executable"] = uefnExe,
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["installed_uefn_python_plugin"] = BuildInstalledUefnPythonPluginDiagnostics(config),
            ["reference_unreal_python_plugin_source"] = BuildReferenceUnrealPythonPluginSourceDiagnostics(config),
            ["researched_open_source_agent_bridge_modes"] = BuildUefnOpenSourceBridgeRuntimeComparison(),
            ["packaged_uefn_automation_surface"] = packagedAutomationSurface.DeepClone(),
            ["live_editor_evidence"] = new JsonObject
            {
                ["running_uefn_process_count"] = runningEditorCount,
                ["project_python_enabled"] = (bool?)effectiveHostDiagnostics["project_python_enabled"],
                ["local_project_python_enabled"] = localProjectPythonEnabled,
                ["local_project_python_status"] = localProjectPythonStatus,
                ["local_project_python_user_setting"] = localProjectPythonSetting.DeepClone(),
                ["local_editor_python_mode"] = localEditorPythonMode.DeepClone(),
                ["valkyrie_mode"] = valkyrieMode,
                ["valkyrie_restrictive_mode"] = valkyrieRestrictiveMode,
                ["enable_python_override"] = enablePythonOverride,
                ["python_script_plugin_mounted"] = (bool?)logEvidence?["python_script_plugin_mounted"] == true,
                ["python_enabled"] = pythonEnabled,
                ["python_enabled_via_user_settings_log"] = pythonEnabledViaUserSettingsLog,
                ["python_enabled_via_enable_command_line_log"] = pythonEnabledViaEnableCommandLineLog,
                ["python_enabled_via_force_command_line_log"] = pythonEnabledViaForceCommandLineLog,
                ["python_interpreter_initialized"] = pythonInterpreterInitialized,
                ["python_lifecycle_dynamic_config_logged"] = pythonLifecycleDynamic,
                ["python_lifecycle_static_config_logged"] = pythonLifecycleStatic,
                ["python_lifecycle_effective_log_state"] = pythonLifecycleEffectiveLogState,
                ["python_lifecycle_last_logged_value"] = (string?)logEvidence?["python_lifecycle_last_logged_value"] ?? "",
                ["python_lifecycle_last_logged_line_number"] = (int?)logEvidence?["python_lifecycle_last_logged_line_number"],
                ["python_lifecycle_static_overridden_by_later_dynamic_log"] = pythonLifecycleStaticOverriddenByDynamic,
                ["target_project_logged"] = targetProjectLogged,
                ["udp_messaging_logged"] = (bool?)logEvidence?["udp_messaging_logged"] == true,
                ["unreal_message_bus_ready"] = (bool?)logEvidence?["unreal_message_bus_ready"] == true,
                ["python_startup_scripts_runner_logged"] = startupScriptsRunnerLogged,
                ["startup_script_logged"] = startupScriptLogged,
                ["init_unreal_logged"] = initUnrealLogged,
                ["codex_bridge_logged"] = codexBridgeLogged,
                ["manual_python_command_observed"] = manualCommandObserved,
                ["python_activation_probe_observed_current_session"] = pythonActivationProbeObserved,
                ["python_remote_execution_logged"] = remoteExecutionLogged,
                ["python_remote_execution_error_logged"] = remoteExecutionErrorLogged,
                ["python_remote_execution_broadcast_failed"] = remoteExecutionBroadcastFailed,
                ["python_plugin_initialization_warning_logged"] = pythonPluginInitializationWarningLogged,
                ["python_startup_script_error_logged"] = pythonStartupScriptErrorLogged,
                ["python_remote_execution_activation_observed"] = remoteExecutionActivationObserved,
                ["cmdlink_status"] = (string?)cmdLinkActivationProbe["status"] ?? "",
                ["cmdlink_classification"] = (string?)cmdLinkActivationProbe["classification"] ?? "",
                ["cmdlink_cmd_executor_proven"] = (bool?)cmdLinkActivationProbe["cmd_executor_proven"] == true,
                ["cmdlink_python_input_reached_uefn"] = (bool?)cmdLinkActivationProbe["python_input_reached_uefn"] == true,
                ["log_summary"] = (string?)logEvidence?["summary"] ?? "",
                ["remote_execution_message_bus_status"] = (string?)effectiveHostDiagnostics["remote_execution_message_bus_status"] ?? "",
                ["remote_execution_message_bus_ready"] = (bool?)effectiveHostDiagnostics["remote_execution_message_bus_ready"] == true,
                ["remote_execution_message_bus_ready_source"] = (string?)effectiveHostDiagnostics["remote_execution_message_bus_ready_source"] ?? "",
                ["verse_message_server_active"] = verseMessageServerActive,
                ["verse_message_server_is_package_load_runtime"] = false,
                ["verse_message_server_status"] = (string?)verseMessageServer["status"] ?? "",
                ["live_uefn_endpoint_surface"] = effectiveHostDiagnostics["live_uefn_endpoint_surface"]?.DeepClone(),
                ["python_remote_execution_socket_status"] = pythonRemoteExecutionSocketStatus,
                ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
                ["python_remote_execution_socket_issue"] = pythonRemoteExecutionSocketIssue,
                ["python_remote_execution_expected_multicast_group_endpoint"] = (string?)effectiveHostDiagnostics["python_remote_execution_expected_multicast_group_endpoint"] ?? "",
                ["python_remote_execution_expected_multicast_bind_address"] = (string?)effectiveHostDiagnostics["python_remote_execution_expected_multicast_bind_address"] ?? "",
                ["python_remote_execution_expected_multicast_port"] = (int?)effectiveHostDiagnostics["python_remote_execution_expected_multicast_port"],
                ["running_uefn_processes_with_enable_python_arg_count"] = runningProcessesWithEnablePythonArg,
                ["running_uefn_processes_with_force_enable_python_arg_count"] = runningProcessesWithForceEnablePythonArg,
                ["running_uefn_processes_with_disable_python_arg_count"] = runningProcessesWithDisablePythonArg,
                ["running_uefn_processes_with_execute_python_script_arg_count"] = runningProcessesWithExecutePythonScriptArg,
                ["restart_required_for_running_processes"] = (bool?)effectiveHostDiagnostics["restart_required_for_running_processes"] == true
            },
            ["http_bridge_probe"] = effectiveHttpProbe.DeepClone(),
            ["cmdlink_activation_probe"] = cmdLinkActivationProbe.DeepClone(),
            ["python_activation_probe"] = pythonActivationProbe.DeepClone(),
            ["python_activation_probe_observed_current_session"] = pythonActivationProbeObserved,
            ["pythonActivationProbePythonConsoleCommand"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["pythonActivationProbeUnrealConsoleCommand"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["manual_ui_probe_artifacts"] = manualUiProbeArtifacts,
            ["manual_ui_probe_evidence"] = manualUiProbeEvidence,
            ["activation_observed"] = activationObserved,
            ["http_bridge_running"] = httpBridgeRunning,
            ["verse_message_server"] = verseMessageServer.DeepClone(),
            ["full_package_load_verification_available"] = fullPackageLoadVerificationAvailable,
            ["cold_boot_activation_evidence"] = coldBootActivationEvidence,
            ["activation_blocker_classification"] = activationBlockerClassification,
            ["python_runtime_activation_diagnosis"] = BuildUefnPythonRuntimeActivationDiagnosis(
                runningEditorCount,
                pythonEnabled,
                pythonInterpreterInitialized,
                targetProjectLogged,
                httpBridgeRunning,
                codexBridgeLogged,
                manualCommandObserved,
                remoteExecutionLogged,
                remoteExecutionErrorLogged,
                remoteExecutionBroadcastFailed,
                pythonPluginInitializationWarningLogged,
                pythonStartupScriptErrorLogged,
                pythonLifecycleDynamic,
                pythonEnabledViaUserSettingsLog,
                pythonEnabledViaEnableCommandLineLog,
                pythonEnabledViaForceCommandLineLog,
                runningProcessesWithEnablePythonArg,
                runningProcessesWithForceEnablePythonArg,
                runningProcessesWithDisablePythonArg,
                runningProcessesWithExecutePythonScriptArg,
                pythonRemoteExecutionSocketStatus,
                pythonRemoteExecutionSocketBound,
                pythonRemoteExecutionSocketIssue,
                localProjectPythonEnabled,
                localProjectPythonStatus,
                valkyrieRestrictiveMode,
                enablePythonOverride)
        };

        result["conclusion"] = status switch
        {
            "http_bridge_running" => "The verification-only UEFN HTTP bridge is reachable; run verify-uefn --runtime http-bridge for package-load checks.",
            "python_activation_observed" => "UEFN log evidence shows Python activation, but a reachable HTTP verifier was not confirmed; use pending-status or start the HTTP bridge before claiming full package-load verification.",
            "python_probe_observed_bridge_not_started" => "The minimal UEFN Python activation probe executed in the current session, but no Codex bridge marker, HTTP listener, or completed package-load verification exists yet. Start the HTTP/manual bridge from the same in-editor Python surface before claiming UEFN package-load verification.",
            "python_enabled_interpreter_not_initialized" => localProjectPythonEnabled == false
                ? "The live UEFN session has stock Python settings enabled and the configured project loaded, but UEFN's Valkyrie local per-project Python toggle is disabled for this project id. Full package-load verification remains non-pass until that local gate is enabled and the project is reopened."
                : pythonLifecycleStaticOverriddenByDynamic
                    ? "The live UEFN session loaded a requested Engine.Python.IsPythonLifeCycleDynamic:0 value and then reset it to :1 before Python enabled through user settings; the log still does not prove interpreter initialization. Full package-load verification remains non-pass until a real in-editor Python activation surface initializes Python and runs the bridge."
                : pythonLifecycleDynamic
                    ? "The live UEFN session has Engine.Python.IsPythonLifeCycleDynamic:1, the Python setting enabled, and the configured project loaded, but the log does not prove the Python interpreter initialized. Full package-load verification remains non-pass until a real in-editor Python activation surface initializes Python and runs the bridge."
                    : "The live UEFN session has the Python setting enabled and the configured project loaded, but the log does not prove the Python interpreter initialized. Full package-load verification remains non-pass until a real in-editor Python activation surface runs the bridge.",
            "python_available_activation_not_observed" => pythonRemoteExecutionSocketBound
                ? "The live UEFN session has Python enabled, the configured project loaded, and the Python remote-execution socket is bound, but no Codex startup/init/manual bridge marker or completed package-load verification was observed. Full package-load verification remains non-pass until a bridge activation surface runs inside UEFN."
                : "The live UEFN session has Python initialized/enabled and the configured project loaded, but no Codex startup/init/manual bridge marker was observed and the configured Python remote-execution socket is not bound by UEFN. Full package-load verification remains non-pass until a bridge activation surface runs inside UEFN.",
            "needs_open_uefn_editor" => "No live UEFN editor is running; open the configured project and start the verification bridge from an in-editor Python activation surface.",
            _ => "The local UEFN Python activation surface is not proven. Keep UEFN package-load verification failed closed."
        };

        return result;
    }

    private static JsonObject BuildUefnPythonColdBootActivationEvidence(
        JsonObject hostRuntimeDiagnostics,
        bool pythonInterpreterInitialized,
        bool startupScriptsRunnerLogged,
        bool startupScriptLogged,
        bool initUnrealLogged,
        bool codexBridgeLogged,
        bool httpBridgeRunning)
    {
        var runningProcesses = hostRuntimeDiagnostics["running_uefn_processes"] as JsonArray ?? new JsonArray();
        var runningEditorCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? runningProcesses.Count;
        var startedBeforeBridgeConfigCount = 0;
        var startedAfterBridgeConfigCount = 0;
        var unknownStartCutoffCount = 0;
        var processSummaries = new JsonArray();

        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var startedBeforeBridgeConfig = (bool?)process["started_before_latest_uefn_python_bridge_config"];
            if (startedBeforeBridgeConfig == true)
            {
                startedBeforeBridgeConfigCount++;
            }
            else if (startedBeforeBridgeConfig == false)
            {
                startedAfterBridgeConfigCount++;
            }
            else
            {
                unknownStartCutoffCount++;
            }

            processSummaries.Add(new JsonObject
            {
                ["process_id"] = (int?)process["process_id"],
                ["process_name"] = (string?)process["process_name"] ?? "",
                ["start_time_utc"] = (string?)process["start_time_utc"] ?? "",
                ["responding"] = (bool?)process["responding"],
                ["started_before_latest_uefn_python_bridge_config"] = startedBeforeBridgeConfig,
                ["messaging_arg_present"] = (bool?)process["messaging_arg_present"],
                ["enable_python_arg_present"] = (bool?)process["enable_python_arg_present"],
                ["force_enable_python_arg_present"] = (bool?)process["force_enable_python_arg_present"],
                ["python_remote_execution_socket_bound"] = (bool?)process["python_remote_execution_socket_bound"]
            });
        }

        var startupInitExists = (bool?)hostRuntimeDiagnostics["startup_init_exists"] == true;
        var startupBridgeExists = (bool?)hostRuntimeDiagnostics["startup_bridge_exists"] == true;
        var startupScriptExists = (bool?)hostRuntimeDiagnostics["startup_script_exists"] == true;
        var startupStatusExists = (bool?)hostRuntimeDiagnostics["startup_status_exists"] == true;
        var restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var allKnownRunningProcessesStartedAfterBridgeConfig = runningEditorCount > 0
            && startedBeforeBridgeConfigCount == 0
            && unknownStartCutoffCount == 0;
        var coldBootAfterGeneratedBridgeFiles = startupInitExists
            && startupBridgeExists
            && startupScriptExists
            && allKnownRunningProcessesStartedAfterBridgeConfig
            && !restartRequired;
        var initUnrealNotExecutedAfterColdBoot = coldBootAfterGeneratedBridgeFiles
            && !pythonInterpreterInitialized
            && !startupScriptsRunnerLogged
            && !startupScriptLogged
            && !initUnrealLogged
            && !codexBridgeLogged
            && !httpBridgeRunning
            && !startupStatusExists;

        return new JsonObject
        {
            ["status"] = initUnrealNotExecutedAfterColdBoot
                ? "cold_boot_without_python_init_or_init_unreal_execution"
                : coldBootAfterGeneratedBridgeFiles
                    ? "cold_boot_after_bridge_files_observed"
                    : "not_cold_boot_proven",
            ["purpose"] = "distinguish stale-editor bridge reload problems from a live UEFN session that started after the generated Content/Python bridge files but still did not initialize Python",
            ["cold_boot_after_generated_bridge_files"] = coldBootAfterGeneratedBridgeFiles,
            ["init_unreal_not_executed_after_cold_boot"] = initUnrealNotExecutedAfterColdBoot,
            ["all_known_running_processes_started_after_bridge_config"] = allKnownRunningProcessesStartedAfterBridgeConfig,
            ["running_uefn_process_count"] = runningEditorCount,
            ["started_before_bridge_config_count"] = startedBeforeBridgeConfigCount,
            ["started_after_bridge_config_count"] = startedAfterBridgeConfigCount,
            ["unknown_start_cutoff_count"] = unknownStartCutoffCount,
            ["restart_required_for_running_processes"] = restartRequired,
            ["startup_reload_cutoff_utc"] = (string?)hostRuntimeDiagnostics["startup_reload_cutoff_utc"] ?? "",
            ["startup_init_path"] = (string?)hostRuntimeDiagnostics["startup_init_path"] ?? "",
            ["startup_init_exists"] = startupInitExists,
            ["startup_init_last_write_utc"] = (string?)hostRuntimeDiagnostics["startup_init_last_write_utc"] ?? "",
            ["startup_bridge_path"] = (string?)hostRuntimeDiagnostics["startup_bridge_path"] ?? "",
            ["startup_bridge_exists"] = startupBridgeExists,
            ["startup_bridge_last_write_utc"] = (string?)hostRuntimeDiagnostics["startup_bridge_last_write_utc"] ?? "",
            ["startup_script_path"] = (string?)hostRuntimeDiagnostics["startup_script_path"] ?? "",
            ["startup_script_exists"] = startupScriptExists,
            ["startup_script_last_write_utc"] = (string?)hostRuntimeDiagnostics["startup_script_last_write_utc"] ?? "",
            ["startup_status_path"] = (string?)hostRuntimeDiagnostics["startup_status_path"] ?? "",
            ["startup_status_exists"] = startupStatusExists,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized,
            ["startup_scripts_runner_logged"] = startupScriptsRunnerLogged,
            ["startup_script_logged"] = startupScriptLogged,
            ["init_unreal_logged"] = initUnrealLogged,
            ["codex_bridge_logged"] = codexBridgeLogged,
            ["http_bridge_running"] = httpBridgeRunning,
            ["running_processes"] = processSummaries,
            ["diagnosis"] = initUnrealNotExecutedAfterColdBoot
                ? "The generated bridge files were present before the current UEFN process started, so this is not just a stale-file reload problem. The missing evidence is UEFN Python interpreter initialization and startup script execution."
                : "Cold-boot evidence does not independently prove that UEFN skipped init_unreal.py after the generated bridge files were available."
        };
    }

    private static JsonObject BuildUefnPythonActivationBlockerClassification(
        string activationStatus,
        int runningEditorCount,
        bool pythonEnabled,
        bool pythonInterpreterInitialized,
        bool targetProjectLogged,
        bool pythonLifecycleDynamic,
        bool pythonEnabledViaUserSettingsLog,
        bool pythonEnabledViaEnableCommandLineLog,
        bool pythonEnabledViaForceCommandLineLog,
        bool startupScriptsRunnerLogged,
        bool startupScriptLogged,
        bool initUnrealLogged,
        bool codexBridgeLogged,
        bool manualCommandObserved,
        bool remoteExecutionLogged,
        bool remoteExecutionErrorLogged,
        bool remoteExecutionBroadcastFailed,
        bool httpBridgeRunning,
        string pythonRemoteExecutionSocketStatus,
        bool pythonRemoteExecutionSocketBound,
        int runningProcessesWithEnablePythonArg,
        int runningProcessesWithForceEnablePythonArg,
        int runningProcessesWithExecutePythonScriptArg,
        bool? localProjectPythonEnabled,
        bool? valkyrieRestrictiveMode)
    {
        var fullPackageLoadRuntimeAvailable = httpBridgeRunning || codexBridgeLogged;
        var status = fullPackageLoadRuntimeAvailable
            ? "full_package_load_runtime_available"
            : runningEditorCount <= 0
                ? "no_live_loaded_uefn_editor"
                : pythonEnabled && targetProjectLogged && !pythonInterpreterInitialized
                    ? "settings_level_python_without_interpreter_initialization"
                    : pythonEnabled && targetProjectLogged && !pythonRemoteExecutionSocketBound
                        ? "live_python_without_remote_or_codex_bridge"
                        : "uefn_activation_surface_not_proven";

        var localBlocker = status switch
        {
            "full_package_load_runtime_available" => "A running HTTP bridge or Codex bridge marker is present; package-load verification can use the live bridge path.",
            "no_live_loaded_uefn_editor" => "No loaded UEFN editor is available to initialize Python or run the verification bridge.",
            "settings_level_python_without_interpreter_initialization" => "The live UEFN session proves project load plus Python settings, but not Python interpreter initialization.",
            "live_python_without_remote_or_codex_bridge" => "UEFN has some Python/project evidence, but no running HTTP bridge, Codex bridge marker, or UEFN-owned Python remote-execution socket.",
            _ => "The UEFN bridge activation surface has not produced enough evidence for full package-load verification."
        };

        var present = new JsonArray();
        void AddPresent(string value, bool include)
        {
            if (include)
            {
                present.Add(value);
            }
        }

        AddPresent("live_uefn_process", runningEditorCount > 0);
        AddPresent("target_project_logged", targetProjectLogged);
        AddPresent("python_setting_enabled", pythonEnabled);
        AddPresent("python_lifecycle_dynamic_config_logged", pythonLifecycleDynamic);
        AddPresent("python_enabled_via_user_settings_log", pythonEnabledViaUserSettingsLog);
        AddPresent("python_enabled_via_enable_command_line_log", pythonEnabledViaEnableCommandLineLog);
        AddPresent("python_enabled_via_force_command_line_log", pythonEnabledViaForceCommandLineLog);
        AddPresent("enable_python_command_line_arg_present", runningProcessesWithEnablePythonArg > 0);
        AddPresent("force_enable_python_command_line_arg_present", runningProcessesWithForceEnablePythonArg > 0);
        AddPresent("execute_python_script_command_line_arg_present", runningProcessesWithExecutePythonScriptArg > 0);
        AddPresent("local_project_python_enabled", localProjectPythonEnabled == true);
        AddPresent("valkyrie_restrictive_mode_true", valkyrieRestrictiveMode == true);
        AddPresent("startup_scripts_runner_logged", startupScriptsRunnerLogged);
        AddPresent("startup_script_logged", startupScriptLogged);
        AddPresent("init_unreal_logged", initUnrealLogged);
        AddPresent("codex_bridge_logged", codexBridgeLogged);
        AddPresent("manual_python_command_observed", manualCommandObserved);
        AddPresent("python_activation_probe_observed_current_session", string.Equals(activationStatus, "python_probe_observed_bridge_not_started", StringComparison.OrdinalIgnoreCase));
        AddPresent("python_remote_execution_logged", remoteExecutionLogged);
        AddPresent("python_remote_execution_socket_bound_by_uefn", pythonRemoteExecutionSocketBound);
        AddPresent("http_bridge_running", httpBridgeRunning);

        var missing = new JsonArray();
        void AddMissing(string value, bool include)
        {
            if (include)
            {
                missing.Add(value);
            }
        }

        AddMissing("live_uefn_process", runningEditorCount <= 0);
        AddMissing("target_project_logged", !targetProjectLogged);
        AddMissing("python_setting_enabled", !pythonEnabled);
        AddMissing("python_interpreter_initialized", !pythonInterpreterInitialized);
        AddMissing("startup_scripts_runner_logged", !startupScriptsRunnerLogged);
        AddMissing("init_unreal_logged", !initUnrealLogged);
        AddMissing("codex_bridge_marker", !codexBridgeLogged);
        AddMissing("manual_or_package_bridge_command_observed", !manualCommandObserved);
        AddMissing("http_bridge_listener", !httpBridgeRunning);
        AddMissing("uefn_owned_python_remote_execution_socket", !pythonRemoteExecutionSocketBound);
        AddMissing("clean_python_remote_execution_log", remoteExecutionErrorLogged || remoteExecutionBroadcastFailed);

        return new JsonObject
        {
            ["status"] = status,
            ["activation_surface_status"] = activationStatus,
            ["runtime_mode_others_use"] = "live_loaded_editor_python_bridge",
            ["runtime_mode_this_project_should_use_for_uefn_verification"] = "verification_only_live_uefn_python_http_or_pending_bridge",
            ["ue_authoring_export_runtime_is_wrong"] = false,
            ["wrong_runtime_scope"] = "Direct/fresh UEFN script execution is the wrong production verification gate; UE commandlets/live UE remain the right authoring/export runtime.",
            ["full_package_load_runtime_available_now"] = fullPackageLoadRuntimeAvailable,
            ["settings_level_python_is_sufficient"] = false,
            ["udp_messaging_is_sufficient"] = false,
            ["command_line_python_flags_are_sufficient"] = false,
            ["reflection_is_full_package_load_proof"] = false,
            ["local_blocker"] = localBlocker,
            ["present_runtime_evidence"] = present,
            ["missing_runtime_evidence"] = missing,
            ["python_remote_execution_socket_status"] = pythonRemoteExecutionSocketStatus,
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
            ["python_remote_execution_logged"] = remoteExecutionLogged,
            ["python_remote_execution_error_logged"] = remoteExecutionErrorLogged,
            ["python_remote_execution_broadcast_failed"] = remoteExecutionBroadcastFailed,
            ["working_project_runtime_requirements"] = new JsonArray(
                "loaded UEFN editor",
                "initialized UEFN Python interpreter",
                "Content/Python package, init_unreal.py, Python console/dashboard import, or Python remote-execution node",
                "loopback HTTP/socket bridge or completed pending bridge report",
                "Unreal API work dispatched from the live editor thread or tick callbacks"),
            ["applied_open_source_findings"] = new JsonArray(
                "Content/Python codex_uefn_verify package entrypoint",
                "loopback HTTP verification bridge",
                "queued Unreal API work drained on editor ticks",
                "targeted package checks only; no broad UEFN root scans",
                ".urcignore coverage for verification-only Content/Python files"),
            ["must_remain_failed_until"] = "a running HTTP bridge, Python remote node, Codex bridge marker, or completed matching pending report proves package-load execution inside the loaded UEFN project"
        };
    }

    private static JsonObject BuildUefnPythonRuntimeActivationDiagnosis(
        int runningEditorCount,
        bool pythonEnabled,
        bool pythonInterpreterInitialized,
        bool targetProjectLogged,
        bool httpBridgeRunning,
        bool codexBridgeLogged,
        bool manualCommandObserved,
        bool remoteExecutionLogged,
        bool remoteExecutionErrorLogged,
        bool remoteExecutionBroadcastFailed,
        bool pythonPluginInitializationWarningLogged,
        bool pythonStartupScriptErrorLogged,
        bool pythonLifecycleDynamic,
        bool pythonEnabledViaUserSettingsLog,
        bool pythonEnabledViaEnableCommandLineLog,
        bool pythonEnabledViaForceCommandLineLog,
        int runningProcessesWithEnablePythonArg,
        int runningProcessesWithForceEnablePythonArg,
        int runningProcessesWithDisablePythonArg,
        int runningProcessesWithExecutePythonScriptArg,
        string pythonRemoteExecutionSocketStatus,
        bool pythonRemoteExecutionSocketBound,
        string pythonRemoteExecutionSocketIssue,
        bool? localProjectPythonEnabled,
        string localProjectPythonStatus,
        bool? valkyrieRestrictiveMode,
        string enablePythonOverride)
    {
        var status = "not_proven";
        var issue = "UEFN has not produced evidence that a verification bridge ran inside the live editor.";
        var nextAction = "Open the configured UEFN project and start the reported HTTP/manual bridge from a loaded editor Python surface, then rerun verify-uefn.";

        if (httpBridgeRunning)
        {
            status = "http_bridge_running";
            issue = "The loopback HTTP verifier is reachable.";
            nextAction = "Run verify-uefn --runtime http-bridge for package-load checks.";
        }
        else if (runningEditorCount <= 0)
        {
            status = "no_running_uefn_editor";
            issue = "No UEFN editor process is running, so live Python activation cannot be observed.";
        }
        else if (!pythonEnabled)
        {
            status = "python_not_enabled_or_not_logged";
            issue = "The live UEFN log does not prove Python is enabled in this session.";
            nextAction = "Enable Python for the configured UEFN project, restart if required, and rerun uefn-readiness.";
        }
        else if (!targetProjectLogged)
        {
            status = "target_project_not_observed";
            issue = "The live UEFN log does not prove the configured target project is loaded.";
            nextAction = "Open the configured UEFN project, then rerun uefn-readiness.";
        }
        else if (!pythonInterpreterInitialized)
        {
            if (localProjectPythonEnabled == false)
            {
                status = "uefn_local_project_python_disabled";
                issue = "The live UEFN log proves the target project is loaded and stock Python settings are enabled, but UEFN's Valkyrie local per-project Python setting is disabled for this project id. That matches the observed runtime: no interpreter initialization, no startup-script runner, and no remote-execution socket.";
                nextAction = "Enable Python locally for this UEFN project, then restart/reopen the project before expecting startup scripts, remote execution, or the verification bridge to initialize.";
            }
            else
            {
                status = "python_enabled_interpreter_not_initialized";
                issue = pythonLifecycleDynamic
                    ? "The live UEFN log proves the target project is loaded and records Engine.Python.IsPythonLifeCycleDynamic:1 plus a Python-enabled setting, but it does not show the Python interpreter initialization line or startup-script runner. Treat this as a dynamic/settings-only Python state that still needs an in-editor activation step."
                    : "The live UEFN log proves the Python setting is enabled and the target project is loaded, but it does not show the Python interpreter initialization line or startup-script runner. Treat this as a settings-only Python state that still needs an in-editor activation step.";
                if (valkyrieRestrictiveMode == true)
                {
                    issue += " The local editor profile also has bValkyrieRestrictiveMode=True; this is recorded as a relevant remaining gate, but the tool does not mutate it or claim it alone proves the blocker.";
                }
                nextAction = localProjectPythonEnabled == true
                    ? valkyrieRestrictiveMode == true
                        ? "Find or enable a real in-editor Python activation surface before running bridge commands. If testing Valkyrie restrictive mode, do it as an explicit, reversible local-setting experiment and require bridge-result evidence before claiming package-load verification."
                        : "Find or enable a real in-editor Python activation surface before running bridge commands, then require interpreter, HTTP bridge, or completed pending-report evidence before claiming package-load verification."
                    : "Resolve the UEFN local per-project Python setting state, then start the HTTP/manual bridge and rerun uefn-readiness.";
            }
        }
        else if (remoteExecutionBroadcastFailed)
        {
            status = "python_remote_execution_broadcast_failed";
            issue = "UEFN logged a Python remote-execution broadcast-channel failure; the remote node cannot be treated as usable.";
        }
        else if (pythonPluginInitializationWarningLogged)
        {
            status = "python_command_before_plugin_initialized";
            issue = "UEFN logged a Python command before PythonScriptPlugin initialization; this early command path is not a reliable bridge activation surface.";
        }
        else if (pythonStartupScriptErrorLogged)
        {
            status = "python_startup_or_codex_bridge_error_logged";
            issue = "UEFN logged an error or warning involving the startup/init/Codex bridge path.";
        }
        else if (codexBridgeLogged)
        {
            status = "codex_bridge_marker_observed";
            issue = "The live log contains a Codex bridge marker, but no running HTTP verifier was reached in the host probe.";
            nextAction = "Run verify-uefn --runtime pending-status or restart the reported HTTP bridge if full package-load verification is still unavailable.";
        }
        else if (remoteExecutionLogged && remoteExecutionErrorLogged)
        {
            status = "python_remote_execution_logged_errors";
            issue = "UEFN logged Python remote-execution activity with errors, so the remote path is not proven usable.";
        }
        else if (pythonRemoteExecutionSocketBound && remoteExecutionLogged)
        {
            status = "remote_socket_bound_without_codex_bridge";
            issue = "The Python remote-execution socket/logging exists, but no Codex bridge marker or package-load verifier result was observed.";
        }
        else if (!pythonRemoteExecutionSocketBound)
        {
            status = "python_remote_execution_socket_not_bound_by_uefn";
            issue = string.IsNullOrWhiteSpace(pythonRemoteExecutionSocketIssue)
                ? "UEFN has Python enabled and the project loaded, but the configured Python remote-execution UDP socket is not owned by the UEFN process."
                : pythonRemoteExecutionSocketIssue;
            nextAction = "Use the HTTP/manual in-editor bridge path; do not treat UdpMessaging alone as Python remote-execution readiness.";
        }
        else if (manualCommandObserved && !codexBridgeLogged)
        {
            status = "manual_python_command_observed_without_codex_bridge_marker";
            issue = "The log shows a Python command, but not the Codex bridge marker required for package-load verification.";
        }

        return new JsonObject
        {
            ["status"] = status,
            ["runtime_mode"] = "live_loaded_uefn_editor_python_bridge",
            ["issue"] = issue,
            ["next_action"] = nextAction,
            ["expected_python_remote_execution_multicast_port"] = 6766,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized,
            ["python_lifecycle_dynamic_config_logged"] = pythonLifecycleDynamic,
            ["python_enabled_via_user_settings_log"] = pythonEnabledViaUserSettingsLog,
            ["python_enabled_via_enable_command_line_log"] = pythonEnabledViaEnableCommandLineLog,
            ["python_enabled_via_force_command_line_log"] = pythonEnabledViaForceCommandLineLog,
            ["local_project_python_enabled"] = localProjectPythonEnabled,
            ["local_project_python_status"] = localProjectPythonStatus,
            ["valkyrie_restrictive_mode"] = valkyrieRestrictiveMode,
            ["enable_python_override"] = enablePythonOverride,
            ["valkyrie_restrictive_mode_can_prove_blocker"] = false,
            ["running_uefn_processes_with_enable_python_arg_count"] = runningProcessesWithEnablePythonArg,
            ["running_uefn_processes_with_force_enable_python_arg_count"] = runningProcessesWithForceEnablePythonArg,
            ["running_uefn_processes_with_disable_python_arg_count"] = runningProcessesWithDisablePythonArg,
            ["running_uefn_processes_with_execute_python_script_arg_count"] = runningProcessesWithExecutePythonScriptArg,
            ["command_line_python_flags_assessment"] = BuildUefnCommandLinePythonFlagsAssessment(
                runningProcessesWithEnablePythonArg,
                runningProcessesWithForceEnablePythonArg,
                runningProcessesWithDisablePythonArg,
                runningProcessesWithExecutePythonScriptArg,
                pythonEnabledViaEnableCommandLineLog,
                pythonEnabledViaForceCommandLineLog,
                pythonInterpreterInitialized),
            ["python_remote_execution_socket_status"] = pythonRemoteExecutionSocketStatus,
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
            ["manual_python_command_observed_without_codex_bridge_marker"] = manualCommandObserved && !codexBridgeLogged,
            ["full_package_load_requires"] = "running HTTP bridge or a completed Codex pending/manual bridge report with matching provenance"
        };
    }

    private static JsonObject BuildUefnCommandLinePythonFlagsAssessment(
        int runningProcessesWithEnablePythonArg,
        int runningProcessesWithForceEnablePythonArg,
        int runningProcessesWithDisablePythonArg,
        int runningProcessesWithExecutePythonScriptArg,
        bool pythonEnabledViaEnableCommandLineLog,
        bool pythonEnabledViaForceCommandLineLog,
        bool pythonInterpreterInitialized)
    {
        var status = "not_present";
        var reason = "No running UEFN process command line was observed with -EnablePython, -ForceEnablePython, or -ExecutePythonScript.";
        if (runningProcessesWithDisablePythonArg > 0)
        {
            status = "disable_python_present";
            reason = "At least one running UEFN process command line includes -DisablePython, which overrides normal Python activation.";
        }
        else if (pythonInterpreterInitialized)
        {
            status = "interpreter_initialized";
            reason = "The live log proves the Python interpreter initialized.";
        }
        else if (runningProcessesWithForceEnablePythonArg > 0 && !pythonEnabledViaForceCommandLineLog)
        {
            status = "force_enable_arg_present_without_force_enable_log";
            reason = "The running UEFN command line includes -ForceEnablePython, but the live log does not contain the normal force-enable Python log or interpreter initialization evidence.";
        }
        else if (runningProcessesWithEnablePythonArg > 0 && !pythonEnabledViaEnableCommandLineLog)
        {
            status = "enable_arg_present_without_enable_log";
            reason = "The running UEFN command line includes -EnablePython, but the live log does not contain the normal command-line enable Python log or interpreter initialization evidence.";
        }
        else if (runningProcessesWithExecutePythonScriptArg > 0)
        {
            status = "execute_python_script_arg_present_without_initialization";
            reason = "The running UEFN command line includes -ExecutePythonScript, but the live log does not prove interpreter initialization.";
        }
        else if (runningProcessesWithForceEnablePythonArg > 0 || runningProcessesWithEnablePythonArg > 0)
        {
            status = "python_args_present_without_initialization";
            reason = "The running UEFN command line contains Python enable flags, but the live log does not prove interpreter initialization.";
        }

        return new JsonObject
        {
            ["status"] = status,
            ["reason"] = reason,
            ["enable_python_arg_process_count"] = runningProcessesWithEnablePythonArg,
            ["force_enable_python_arg_process_count"] = runningProcessesWithForceEnablePythonArg,
            ["disable_python_arg_process_count"] = runningProcessesWithDisablePythonArg,
            ["execute_python_script_arg_process_count"] = runningProcessesWithExecutePythonScriptArg,
            ["python_enabled_via_enable_command_line_log"] = pythonEnabledViaEnableCommandLineLog,
            ["python_enabled_via_force_command_line_log"] = pythonEnabledViaForceCommandLineLog,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized
        };
    }

    private static JsonObject BuildInstalledUefnPythonPluginDiagnostics(JsonObject config)
    {
        var result = new JsonObject();
        try
        {
            var installRoot = ResolveUefnInstallRoot(config);
            var pluginRoot = Path.Combine(installRoot, "Engine", "Plugins", "Experimental", "PythonScriptPlugin");
            var contentPythonPath = Path.Combine(pluginRoot, "Content", "Python");
            var commonEditorDll = Path.Combine(installRoot, "FortniteGame", "Binaries", "Win64", "UnrealEditorFortnite-Common-Win64-Shipping.dll");
            result["uefn_install_root"] = installRoot;
            result["plugin_root"] = pluginRoot;
            result["exists"] = Directory.Exists(pluginRoot);
            result["content_python_path"] = contentPythonPath;
            result["content_python_exists"] = Directory.Exists(contentPythonPath);
            result["remote_execution_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "remote_execution.py"));
            result["type_hints_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "test_type_hints.py"));
            result["unreal_core_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "unreal_core.py"));
            result["debugpy_unreal_py"] = BuildFilePresenceCheck(Path.Combine(contentPythonPath, "debugpy_unreal.py"));
            result["source_dir_exists"] = Directory.Exists(Path.Combine(pluginRoot, "Source"));
            result["uplugin_exists"] = File.Exists(Path.Combine(pluginRoot, "PythonScriptPlugin.uplugin"));
            result["valkyrie_local_python_binary_evidence"] = BuildValkyrieLocalPythonBinaryEvidence(commonEditorDll);
            result["runtime_force_enable_binary_evidence"] = BuildUefnPythonRuntimeForceEnableBinaryEvidence(commonEditorDll);
            result["execute_python_icon_exists"] = Directory.Exists(pluginRoot)
                && Directory.EnumerateFiles(pluginRoot, "*ExecutePython*", SearchOption.AllDirectories).Any();
            result["installed_runtime_surface"] = "packaged_uefn_python_content";
            result["note"] = "Installed UEFN exposes Python runtime helper files; menu/console activation still depends on the live editor UI/runtime surface.";
        }
        catch (Exception ex)
        {
            result["exists"] = false;
            result["error"] = ex.Message;
        }

        return result;
    }

    private static JsonObject BuildReferenceUnrealPythonPluginSourceDiagnostics(JsonObject config)
    {
        var pluginRoot = ResolveReferenceUnrealPythonScriptPluginPath(config);
        var pluginSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptPlugin.cpp");
        var publicPluginHeader = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Public", "IPythonScriptPlugin.h");
        var librarySource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptLibrary.cpp");
        var commandletSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptCommandlet.cpp");
        var remoteSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptRemoteExecution.cpp");
        var settingsHeader = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptPluginSettings.h");
        var settingsSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "PythonScriptPluginSettings.cpp");
        var editorPythonExecuterHeader = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "EditorUtilities", "EditorPythonExecuter.h");
        var editorPythonExecuterSource = Path.Combine(pluginRoot, "Source", "PythonScriptPlugin", "Private", "EditorUtilities", "EditorPythonExecuter.cpp");
        var engineRoot = ((string?)config["engineRoot"] ?? "").Trim();
        var parseExecCommandsSource = Path.Combine(engineRoot, "Source", "Runtime", "Engine", "Private", "ParseExecCommands.cpp");
        var unrealEngineSource = Path.Combine(engineRoot, "Source", "Runtime", "Engine", "Private", "UnrealEngine.cpp");
        var cmdLinkSource = Path.Combine(engineRoot, "Plugins", "CmdLinkServer", "Source", "CmdLinkServer", "Private", "CmdLinkServer.cpp");
        var consoleCommandExecutorSource = Path.Combine(engineRoot, "Source", "Editor", "UnrealEd", "Private", "Toolkits", "FConsoleCommandExecutor.cpp");

        return new JsonObject
        {
            ["plugin_root"] = pluginRoot,
            ["exists"] = !string.IsNullOrWhiteSpace(pluginRoot) && Directory.Exists(pluginRoot),
            ["uplugin_exists"] = !string.IsNullOrWhiteSpace(pluginRoot) && File.Exists(Path.Combine(pluginRoot, "PythonScriptPlugin.uplugin")),
            ["python_initialize_entrypoint"] = BuildSourceNeedleCheck(pluginSource, "bool FPythonScriptPlugin::InitializePython()"),
            ["python_configure_and_initialize_entrypoint"] = BuildSourceNeedleCheck(pluginSource, "void FPythonScriptPlugin::ConfigureAndInitializePython()"),
            ["python_initialized_delegate_supported"] = BuildSourceNeedleCheck(publicPluginHeader, "OnPythonInitialized()"),
            ["python_register_on_initialized_supported"] = BuildSourceNeedleCheck(publicPluginHeader, "RegisterOnPythonInitialized"),
            ["runtime_force_enable_entrypoint_public"] = BuildSourceNeedleCheck(publicPluginHeader, "ForceEnablePythonAtRuntime"),
            ["runtime_force_enable_requires_initialized_check"] = BuildSourceNeedleCheck(publicPluginHeader, "Use IsPythonInitialized to verify that it actually initialized"),
            ["runtime_force_enable_requests_initialize"] = BuildSourceNeedleCheck(pluginSource, "ConfigureAndInitializePython();"),
            ["runtime_force_enable_runs_startup_scripts_after_tick"] = BuildSourceNeedleCheck(pluginSource, "RunStartupScripts();"),
            ["runtime_force_enable_log"] = BuildSourceNeedleCheck(pluginSource, "Python enabled via IPythonScriptPlugin::ForceEnablePythonAtRuntime"),
            ["output_log_enable_python_menu_registered"] = BuildSourceNeedleCheck(pluginSource, "OutputLog.ConsoleInputBox.CmdExecMenu"),
            ["output_log_enable_python_menu_calls_force_enable"] = BuildSourceNeedleCheck(pluginSource, "FExecuteAction::CreateLambda([This] { This->ForceEnablePythonAtRuntime(); })"),
            ["execute_python_script_forces_python_at_runtime"] = BuildSourceNeedleCheck(editorPythonExecuterSource, "IPythonScriptPlugin::Get()->ForceEnablePythonAtRuntime()"),
            ["command_executor_registered"] = BuildSourceNeedleCheck(pluginSource, "IConsoleCommandExecutor::ModularFeatureName()"),
            ["python_command_executor_present"] = BuildSourceNeedleCheck(pluginSource, "FPythonCommandExecutor"),
            ["python_repl_executor_present"] = BuildSourceNeedleCheck(pluginSource, "FPythonREPLCommandExecutor"),
            ["console_executor_registered_after_initialize"] = BuildSourceNeedleCheck(pluginSource, "RegisterModularFeature(IConsoleCommandExecutor::ModularFeatureName(), &CmdExec)"),
            ["repl_executor_registered_after_initialize"] = BuildSourceNeedleCheck(pluginSource, "RegisterModularFeature(IConsoleCommandExecutor::ModularFeatureName(), &CmdREPLExec)"),
            ["execute_python_menu_registered"] = BuildSourceNeedleCheck(pluginSource, "Execute Python Script"),
            ["startup_scripts_supported"] = BuildSourceNeedleCheck(pluginSource, "StartupScripts"),
            ["init_unreal_supported"] = BuildSourceNeedleCheck(pluginSource, "init_unreal.py"),
            ["commandlet_runs_startup_scripts"] = BuildSourceNeedleCheck(commandletSource, "RunStartupScripts()"),
            ["commandlet_script_argument_supported"] = BuildSourceNeedleCheck(commandletSource, "-Script"),
            ["remote_execution_created_after_initialize"] = BuildSourceNeedleCheck(pluginSource, "RemoteExecution = MakeUnique<FPythonScriptRemoteExecution>(this)"),
            ["remote_execution_tick_requires_plugin_tick"] = BuildSourceNeedleCheck(pluginSource, "RemoteExecution->Tick(InDeltaTime)"),
            ["remote_execution_config_gate"] = BuildSourceNeedleCheck(remoteSource, "bRemoteExecution"),
            ["remote_execution_enabled_setting_gate"] = BuildSourceNeedleCheck(remoteSource, "GetDefault<UPythonScriptPluginSettings>()->bRemoteExecution"),
            ["remote_execution_bind_setting"] = BuildSourceNeedleCheck(settingsHeader, "RemoteExecutionMulticastBindAddress"),
            ["remote_execution_default_loopback"] = BuildSourceNeedleCheck(settingsSource, "127.0.0.1"),
            ["remote_execution_default_group_endpoint"] = BuildSourceNeedleCheck(settingsSource, "239.0.0.1:6766"),
            ["remote_execution_broadcast_socket_name"] = BuildSourceNeedleCheck(remoteSource, "PythonRemoteExecutionBroadcastSocket"),
            ["remote_execution_bound_to_configured_port"] = BuildSourceNeedleCheck(remoteSource, "BoundToPort(MulticastGroupEndpoint.Port)"),
            ["remote_execution_joined_to_configured_group"] = BuildSourceNeedleCheck(remoteSource, "JoinedToGroup(MulticastGroupEndpoint.Address, MulticastBindAddress)"),
            ["remote_execution_broadcast_failure_log"] = BuildSourceNeedleCheck(remoteSource, "Failed to open remote execution broadcast channel"),
            ["python_library_before_init_warning"] = BuildSourceNeedleCheck(librarySource, "Attempt to execute python command before PythonScriptPlugin is initialized"),
            ["python_plugin_before_init_warning"] = BuildSourceNeedleCheck(pluginSource, "Attempt to execute python command before PythonScriptPlugin is initialized"),
            ["execute_python_script_deferred_until_python_initialized"] = BuildSourceNeedleCheck(editorPythonExecuterSource, "RegisterOnPythonInitialized"),
            ["execute_python_script_not_replaceable_by_exec_cmds"] = BuildSourceNeedleCheck(editorPythonExecuterHeader, "This could not be replaced with \"ExecCmds=\""),
            ["engine_queues_exec_cmds_from_command_line"] = BuildSourceNeedleCheck(unrealEngineSource, "ParseExecCmdsFromCommandLine(TEXT(\"ExecCmds\"))"),
            ["exec_cmds_queue_deferred_commands"] = BuildSourceNeedleCheck(parseExecCommandsSource, "GEngine->DeferredCommands.Add(Command)"),
            ["python_plugin_source_tree_autoconsole_command"] = BuildSourceTreeNeedleCheck(pluginRoot, "FAutoConsoleCommand"),
            ["python_plugin_source_tree_autoconsole_command_absence"] = BuildSourceTreeNeedleAbsenceCheck(pluginRoot, "FAutoConsoleCommand"),
            ["cmdlink_source_file"] = BuildFilePresenceCheck(cmdLinkSource),
            ["cmdlink_enable_cvar"] = BuildSourceNeedleCheck(cmdLinkSource, "console.CmdLink.enable"),
            ["cmdlink_key_cvar"] = BuildSourceNeedleCheck(cmdLinkSource, "console.CmdLink.key"),
            ["cmdlink_default_pipe_name"] = BuildSourceNeedleCheck(cmdLinkSource, "UnrealEngine-CLI"),
            ["cmdlink_argc_protocol"] = BuildSourceNeedleCheck(cmdLinkSource, "int32: ArgC"),
            ["cmdlink_arglen_protocol"] = BuildSourceNeedleCheck(cmdLinkSource, "int32: ArgLen"),
            ["cmdlink_uses_console_command_executors"] = BuildSourceNeedleCheck(cmdLinkSource, "GetModularFeatureImplementations<IConsoleCommandExecutor>"),
            ["cmdlink_unrecognized_response"] = BuildSourceNeedleCheck(cmdLinkSource, "Command failed or unrecognized"),
            ["unreal_console_executor_source_file"] = BuildFilePresenceCheck(consoleCommandExecutorSource),
            ["unreal_console_executor_exec_internal"] = BuildSourceNeedleCheck(consoleCommandExecutorSource, "ExecInternal(Buffer.GetData())"),
            ["unreal_console_executor_geditor_exec"] = BuildSourceNeedleCheck(consoleCommandExecutorSource, "GEditor->Exec(World, Input, *GLog)"),
            ["unreal_console_executor_gengine_exec"] = BuildSourceNeedleCheck(consoleCommandExecutorSource, "GEngine->Exec(World, Input, *GLog)"),
            ["remote_execution_runtime_assessment"] = new JsonObject
            {
                ["status"] = "remote_execution_requires_initialized_python_plugin_bremoteexecution_and_bound_multicast_socket",
                ["expected_runtime_mode"] = "live_loaded_editor_python_bridge",
                ["reason"] = "Reference UE PythonScriptPlugin source creates and ticks Python remote execution only after Python initialization, gates it on bRemoteExecution, and opens a multicast broadcast socket on the configured endpoint."
            },
            ["command_line_python_runtime_assessment"] = new JsonObject
            {
                ["status"] = "exec_cmds_not_a_safe_python_bridge_activation_surface",
                ["preferred_runtime_mode"] = "live_loaded_editor_python_bridge",
                ["reason"] = "Reference UE PythonScriptPlugin source says ExecutePythonScript waits for editor/Python readiness and cannot be replaced by ExecCmds; ExecCmds only queues deferred console commands from the command line."
            },
            ["runtime_force_enable_assessment"] = new JsonObject
            {
                ["status"] = "force_enable_can_request_python_but_must_be_verified_by_initialization_log",
                ["preferred_runtime_mode"] = "live_loaded_editor_python_bridge",
                ["reason"] = "Reference UE source supports a live-editor force-enable path, but the API contract says callers must verify IsPythonInitialized before treating it as an initialized bridge-capable runtime."
            },
            ["runtime_force_enable_reachability_assessment"] = BuildReferenceUnrealPythonForceEnableReachability(
                pluginSource,
                publicPluginHeader,
                librarySource,
                commandletSource,
                editorPythonExecuterSource,
                pluginRoot),
            ["cmdlink_runtime_assessment"] = new JsonObject
            {
                ["status"] = "cmdlink_is_unreal_console_executor_not_python_initialization_proof",
                ["preferred_runtime_mode"] = "live_loaded_editor_python_bridge_after_python_initialization",
                ["reason"] = "Reference UE CmdLink source forwards pipe input to registered console command executors. Reference Python source registers the Python command executor only after initialization, while PY console commands are deferred when Python is not initialized. A CmdLink response therefore proves a Cmd/UE command surface, not a package-load verifier."
            },
            ["asset_registry_console_source"] = BuildReferenceUnrealAssetRegistryConsoleCommandDiagnostics(config),
            ["manual_py_console_command_source_backed"] = BuildSourceNeedleCheck(pluginSource, "TEXT(\"py \\\"%s\\\"\")"),
            ["exec_runtime_py_console_command_supported"] = BuildSourceNeedleCheck(pluginSource, "FParse::Command(&Cmd, TEXT(\"PY\"))"),
            ["exec_runtime_py_console_command_deferred_until_initialized"] = BuildSourceNeedleCheck(pluginSource, "DeferredCommands.Add(Cmd)"),
            ["manual_py_console_command_assessment"] = new JsonObject
            {
                ["status"] = "source_backed_but_not_an_initializer",
                ["preferred_runtime_mode"] = "loaded_editor_python_console_or_menu_after_interpreter_initialization",
                ["reason"] = "Reference UE source backs the py file command used by the manual bridge, but the runtime Exec path only runs it after IsPythonInitialized or defers it until initialization. It does not by itself prove that UEFN initialized Python."
            },
            ["evidence_source"] = "local_ue_reference_source"
        };
    }

    private static JsonObject BuildReferenceUnrealAssetRegistryConsoleCommandDiagnostics(JsonObject config)
    {
        var engineRoot = ((string?)config["engineRoot"] ?? "").Trim();
        var consoleCommandsSource = Path.Combine(
            engineRoot,
            "Source",
            "Runtime",
            "AssetRegistry",
            "Private",
            "AssetRegistryConsoleCommands.h");
        var assetRegistrySource = Path.Combine(
            engineRoot,
            "Source",
            "Runtime",
            "AssetRegistry",
            "Private",
            "AssetRegistry.cpp");

        var sourceExists = !string.IsNullOrWhiteSpace(consoleCommandsSource) && File.Exists(consoleCommandsSource);
        var getByName = BuildSourceNeedleCheck(consoleCommandsSource, "AssetRegistry.GetByName");
        var getAssetsByPackageName = BuildSourceNeedleCheck(consoleCommandsSource, "GetAssetsByPackageName");
        var printAssetData = BuildSourceNeedleCheck(consoleCommandsSource, "PrintAssetData()");
        var scanPath = BuildSourceNeedleCheck(consoleCommandsSource, "AssetRegistry.ScanPath");
        var dumpState = BuildSourceNeedleCheck(consoleCommandsSource, "AssetRegistry.DumpState");
        var getDependencies = BuildSourceNeedleCheck(consoleCommandsSource, "AssetRegistry.GetDependencies");
        var scanPathsSynchronous = BuildSourceNeedleCheck(assetRegistrySource, "ScanPathsSynchronous");
        var loadCalculatedDependencies = BuildSourceNeedleCheck(assetRegistrySource, "LoadCalculatedDependencies");
        var sourceBacked = sourceExists
            && (bool?)getByName["present"] == true
            && (bool?)getAssetsByPackageName["present"] == true
            && (bool?)printAssetData["present"] == true;

        return new JsonObject
        {
            ["status"] = sourceBacked
                ? "source_backed_native_live_asset_registry_console_query"
                : sourceExists ? "source_present_but_expected_needles_missing" : "source_missing",
            ["runtime_mode"] = "CmdLink named pipe -> Unreal console executor -> AssetRegistry.GetByName",
            ["is_python_runtime"] = false,
            ["is_publish_validation"] = false,
            ["is_full_uobject_load"] = false,
            ["proves"] = "live UEFN editor Asset Registry FAssetData visibility for mounted project package names when the command response contains FAssetData and AssetClassPath",
            ["limitation"] = "AssetRegistry.GetByName returns registry metadata, not a loaded UObject pointer, memory calculation, moderation, or publish result.",
            ["asset_registry_console_commands_source"] = BuildFilePresenceCheck(consoleCommandsSource),
            ["asset_registry_cpp_source"] = BuildFilePresenceCheck(assetRegistrySource),
            ["get_by_name_console_command"] = getByName,
            ["get_assets_by_package_name"] = getAssetsByPackageName,
            ["print_asset_data_response"] = printAssetData,
            ["scan_path_console_command"] = scanPath,
            ["dump_state_console_command"] = dumpState,
            ["get_dependencies_console_command"] = getDependencies,
            ["scan_paths_synchronous"] = scanPathsSynchronous,
            ["load_calculated_dependencies"] = loadCalculatedDependencies
        };
    }

    private static JsonObject BuildReferenceUnrealPythonForceEnableReachability(
        string pluginSource,
        string publicPluginHeader,
        string librarySource,
        string commandletSource,
        string editorPythonExecuterSource,
        string pluginRoot)
    {
        return new JsonObject
        {
            ["status"] = "force_enable_entrypoints_exist_but_no_live_uefn_cmdlink_bootstrap_surface_proven",
            ["cmdlink_can_call_force_enable_without_python"] = false,
            ["py_console_command_initializes_python"] = false,
            ["safe_completion_rule"] = "Treat UEFN Python activation as passed only after the live editor proves interpreter initialization and then verifies package load through the bridge, remote execution node, or equivalent package-load API result.",
            ["reason"] = "UE source exposes ForceEnablePythonAtRuntime through editor launch/menu/library/commandlet paths, but the local source tree does not expose a standalone console command that CmdLink can invoke to force-enable Python. The PY Exec path queues commands until Python initializes; it is not an initializer.",
            ["source_evidence"] = new JsonObject
            {
                ["force_enable_public_api"] = BuildSourceNeedleCheck(publicPluginHeader, "ForceEnablePythonAtRuntime"),
                ["force_enable_can_reconfigure_after_engine_init"] = BuildSourceNeedleCheck(pluginSource, "ConfigureAndInitializePython();"),
                ["py_exec_command_supported"] = BuildSourceNeedleCheck(pluginSource, "FParse::Command(&Cmd, TEXT(\"PY\"))"),
                ["py_exec_defers_when_not_initialized"] = BuildSourceNeedleCheck(pluginSource, "DeferredCommands.Add(Cmd)"),
                ["no_autoconsole_command_in_python_plugin_source"] = BuildSourceTreeNeedleAbsenceCheck(pluginRoot, "FAutoConsoleCommand")
            },
            ["entrypoints"] = new JsonArray
            {
                new JsonObject
                {
                    ["entrypoint"] = "EditorPythonExecuter -ExecutePythonScript",
                    ["source_evidence"] = BuildSourceNeedleCheck(editorPythonExecuterSource, "IPythonScriptPlugin::Get()->ForceEnablePythonAtRuntime()"),
                    ["reachable_from_live_uefn_cmdlink_without_python"] = false,
                    ["runtime_mode"] = "editor launch or editor utility execution path",
                    ["limitation"] = "This can request Python during the editor script execution flow, but it is not a live CmdLink command surface for an already-running UEFN instance."
                },
                new JsonObject
                {
                    ["entrypoint"] = "Output Log Enable Python menu action",
                    ["source_evidence"] = BuildSourceNeedleCheck(pluginSource, "FExecuteAction::CreateLambda([This] { This->ForceEnablePythonAtRuntime(); })"),
                    ["reachable_from_live_uefn_cmdlink_without_python"] = false,
                    ["runtime_mode"] = "interactive editor UI menu",
                    ["limitation"] = "This is an in-editor menu action, not a pipe command exposed through CmdLink."
                },
                new JsonObject
                {
                    ["entrypoint"] = "PythonScriptCommandlet",
                    ["source_evidence"] = BuildSourceNeedleCheck(commandletSource, "IPythonScriptPlugin::Get()->ForceEnablePythonAtRuntime()"),
                    ["reachable_from_live_uefn_cmdlink_without_python"] = false,
                    ["runtime_mode"] = "commandlet process",
                    ["limitation"] = "This is a separate commandlet/runtime mode and does not prove live UEFN project package-load verification."
                },
                new JsonObject
                {
                    ["entrypoint"] = "UPythonScriptLibrary::ForceEnablePythonAtRuntime",
                    ["source_evidence"] = BuildSourceNeedleCheck(librarySource, "UPythonScriptLibrary::ForceEnablePythonAtRuntime"),
                    ["reachable_from_live_uefn_cmdlink_without_python"] = false,
                    ["runtime_mode"] = "Blueprint/UObject library call inside an editor process",
                    ["limitation"] = "The function exists, but this project has not proven a live UEFN CmdLink-accessible UObject call surface that can invoke it before Python is initialized."
                },
                new JsonObject
                {
                    ["entrypoint"] = "PY console command",
                    ["source_evidence"] = BuildSourceNeedleCheck(pluginSource, "FParse::Command(&Cmd, TEXT(\"PY\"))"),
                    ["reachable_from_live_uefn_cmdlink_without_python"] = true,
                    ["runtime_mode"] = "Unreal Exec command routed by CmdLink",
                    ["limitation"] = "This command is accepted by the Unreal Exec path, but source shows it only executes when IsPythonInitialized is true and otherwise adds the command to DeferredCommands."
                }
            }
        };
    }

    private static JsonArray BuildUefnOpenSourceBridgeRuntimeComparison()
    {
        return new JsonArray
        {
            new JsonObject
            {
                ["project"] = "undergroundrap/UEFN-TOOLBELT",
                ["url"] = "https://github.com/undergroundrap/UEFN-TOOLBELT",
                ["observed_runtime_mode"] = "uefn_content_python_init_unreal_dashboard_http_mcp_bridge",
                ["mechanism"] = "UEFN Content/Python package with init_unreal.py startup support, dashboard/console launch commands, and live-editor Python tools including HTTP/MCP-style bridge behavior.",
                ["requires"] = "UEFN Python interpreter initialization, the project Content/Python tree, and a usable in-editor startup, console, dashboard, or package import activation surface.",
                ["uefn_applicability"] = "Confirms the project should keep Content/Python, init_unreal.py, package import, and HTTP bridge activation paths. It is not a headless bypass when local UEFN does not run init_unreal.py or expose a Python console/dashboard command path.",
                ["project_impact"] = "Keep the generated init_unreal.py and packageBridgePythonConsoleCommand, and classify settings-only Python as a non-pass until one of those live UEFN activation paths actually runs."
            },
            new JsonObject
            {
                ["project"] = "quangdang46/uefn-verse-mcp",
                ["url"] = "https://github.com/quangdang46/uefn-verse-mcp",
                ["observed_runtime_mode"] = "uefn_content_python_package_http_bridge",
                ["mechanism"] = "UEFN Content/Python package is imported from an in-editor Python console, starts a localhost HTTP listener, queues Unreal API work onto Slate post-tick callbacks, anchors paths from __file__ because UEFN project_content_dir can resolve to FortniteGame, drains one command per tick by default, and rejects saturated HTTP queues with backpressure.",
                ["requires"] = "Loaded UEFN editor, usable in-editor Python interpreter or Python console import surface, project Content/Python files on sys.path or inserted manually, and normal editor tick callbacks.",
                ["uefn_applicability"] = "Directly applicable as a verification-only bridge shape, but it still does not bypass the need for UEFN to initialize Python and execute the package import.",
                ["project_impact"] = "Keep the codex_uefn_verify package entrypoint, package_bridge_python_console_command, __file__ path anchoring, Slate post-tick dispatch preference, bounded queue depth, and HTTP 503 saturation behavior while keeping fail-closed interpreter and HTTP listener checks."
            },
            new JsonObject
            {
                ["project"] = "runreal/unreal-mcp",
                ["url"] = "https://github.com/runreal/unreal-mcp",
                ["observed_runtime_mode"] = "unreal_builtin_python_remote_execution",
                ["mechanism"] = "MCP server uses the unreal-remote-execution client to discover an Unreal Editor Python node, open a command connection, and run Python through Epic's remote execution protocol.",
                ["requires"] = "Python Editor Script Plugin enabled, Enable Remote Execution enabled, initialized Python interpreter, and the Python remote-execution multicast/socket surface.",
                ["uefn_applicability"] = "Not a bypass for UEFN. It is applicable only after UEFN has already initialized Python and exposes the same remote-execution socket.",
                ["project_impact"] = "Keep the verify-uefn remote runtime as optional and pass-only; never infer remote-readiness from UdpMessaging alone."
            },
            new JsonObject
            {
                ["project"] = "nils-soderman/unreal-remote-execution",
                ["url"] = "https://github.com/nils-soderman/unreal-remote-execution",
                ["observed_runtime_mode"] = "unreal_builtin_python_remote_execution_protocol_client",
                ["mechanism"] = "TypeScript implementation of Epic's Python remote execution protocol using multicast discovery and a TCP command channel.",
                ["requires"] = "A live Unreal Editor node broadcasting Python remote execution, normally on 239.0.0.1:6766 with a loopback command endpoint.",
                ["uefn_applicability"] = "Useful as protocol confirmation, but it still depends on UEFN publishing an initialized Python remote node.",
                ["project_impact"] = "The CLI's socket/process diagnostics must fail closed when no UEFN-owned Python remote-execution socket is observed."
            },
            new JsonObject
            {
                ["project"] = "appleweed/UnrealMCPBridge",
                ["url"] = "https://github.com/appleweed/UnrealMCPBridge",
                ["observed_runtime_mode"] = "custom_unreal_editor_cxx_plugin_socket_bridge",
                ["mechanism"] = "Editor module adds a toolbar button, starts a 127.0.0.1 TCP socket server, and calls IPythonScriptPlugin::ExecPythonCommandEx inside the editor process.",
                ["requires"] = "Installable Editor C++ plugin, PythonScriptPlugin dependency, toolbar/menu activation, and normal Unreal Editor module loading.",
                ["uefn_applicability"] = "Not directly applicable to a .uefnproject verification bridge because UEFN projects cannot be treated as normal C++ editor-plugin hosts for this workflow.",
                ["project_impact"] = "Do not pivot this project to a custom UEFN C++ plugin bridge. Use UE-side exports plus a small verification-only UEFN Python bridge when UEFN exposes an initialized Python surface."
            }
        };
    }

}
