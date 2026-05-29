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
    private static JsonObject BuildUefnLiveSessionDiagnostics(JsonObject config, string uefnExe)
    {
        var runningProcesses = BuildRunningProcessDiagnosticsByExecutableName(uefnExe, null, null);
        var latestRunningProcessStartUtc = LatestRunningProcessStartUtc(runningProcesses);
        var editorLogEvidence = BuildUefnEditorLogEvidence(config, latestRunningProcessStartUtc);
        var pythonRemoteExecutionSocket = BuildUefnPythonRemoteExecutionSocketDiagnostics(runningProcesses);
        var verseMessageServer = BuildUefnVerseMessageServerDiagnostics(runningProcesses, editorLogEvidence);
        var liveEndpointSurface = BuildUefnLiveAutomationEndpointSurfaceDiagnostics(
            runningProcesses,
            pythonRemoteExecutionSocket,
            verseMessageServer);
        var runningProcessesWithMessaging = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["messaging_arg_present"] == true);
        var editorLogMessageBusReady = (bool?)editorLogEvidence["unreal_message_bus_ready"] == true;
        var hasRunningEditor = runningProcesses.Count > 0;
        var messageBusReady = hasRunningEditor && (runningProcessesWithMessaging > 0 || editorLogMessageBusReady);
        var messageBusStatus = runningProcesses.Count == 0
            ? "no_running_editor"
            : runningProcessesWithMessaging > 0 || editorLogMessageBusReady
                ? "present"
                : "not_proven";

        return new JsonObject
        {
            ["scope"] = "live UEFN session diagnostics for platform-aligned visibility and optional existing-editor remote discovery only",
            ["retired_bridge_state_not_used"] = true,
            ["uefn_executable"] = uefnExe,
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["editor_log_evidence"] = editorLogEvidence,
            ["running_uefn_processes"] = runningProcesses,
            ["running_uefn_process_count"] = runningProcesses.Count,
            ["latest_running_process_start_utc"] = latestRunningProcessStartUtc?.ToString("O") ?? "",
            ["remote_execution_message_bus_status"] = messageBusStatus,
            ["remote_execution_message_bus_ready"] = messageBusReady,
            ["remote_execution_message_bus_ready_source"] = runningProcessesWithMessaging > 0
                ? "command_line_argument"
                : hasRunningEditor && editorLogMessageBusReady ? "editor_log_udpmessaging" : "none",
            ["python_remote_execution_socket"] = pythonRemoteExecutionSocket,
            ["python_remote_execution_socket_status"] = (string?)pythonRemoteExecutionSocket["status"] ?? "",
            ["python_remote_execution_socket_bound_by_uefn"] = (bool?)pythonRemoteExecutionSocket["bound_by_configured_uefn_process"] == true,
            ["verse_message_server"] = verseMessageServer,
            ["live_uefn_endpoint_surface"] = liveEndpointSurface
        };
    }

    private static JsonObject BuildUefnVerificationHostRuntimeDiagnostics(JsonObject config, string uefnExe)
    {
        var remoteConfigPath = ResolveUefnPythonRemoteExecutionConfigPath(config);
        var userRemoteConfigPath = ResolveUefnPythonUserConfigPath();
        var legacyUserRemoteConfigPath = ResolveUefnPythonLegacyUserConfigPath();
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var startupBridgePath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_bridge.py");
        var startupScriptPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_startup.py");
        var startupInitPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "init_unreal.py");
        var startupStatusPath = string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_bridge_status.json");
        var pythonActivationProbeScriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var pythonActivationProbeStatusPath = BuildUefnPythonActivationProbeStatusPath(config);

        var remoteConfigLastWriteUtc = File.Exists(remoteConfigPath)
            ? File.GetLastWriteTimeUtc(remoteConfigPath)
            : (DateTime?)null;
        var startupBridgeLastWriteUtc = File.Exists(startupBridgePath)
            ? File.GetLastWriteTimeUtc(startupBridgePath)
            : (DateTime?)null;
        var startupScriptLastWriteUtc = File.Exists(startupScriptPath)
            ? File.GetLastWriteTimeUtc(startupScriptPath)
            : (DateTime?)null;
        var startupInitLastWriteUtc = File.Exists(startupInitPath)
            ? File.GetLastWriteTimeUtc(startupInitPath)
            : (DateTime?)null;
        var userRemoteConfigLastWriteUtc = File.Exists(userRemoteConfigPath)
            ? File.GetLastWriteTimeUtc(userRemoteConfigPath)
            : (DateTime?)null;
        var legacyUserRemoteConfigLastWriteUtc = File.Exists(legacyUserRemoteConfigPath)
            ? File.GetLastWriteTimeUtc(legacyUserRemoteConfigPath)
            : (DateTime?)null;
        var bridgeConfigStamp = BuildUefnBridgeConfigStampStatus(config);
        var effectiveRemoteConfigUtc = MaxEffectiveTrackedFileLastWriteUtc(
            bridgeConfigStamp,
            "is_remote_config",
            ignoreTransientUserRemoteConfigWhenDurableConfigsMatch: true);
        var effectiveStartupReloadCutoffUtc = MaxEffectiveTrackedFileLastWriteUtc(
            bridgeConfigStamp,
            "requires_startup_reload",
            ignoreTransientUserRemoteConfigWhenDurableConfigsMatch: true);
        var transientUserRemoteConfigIgnoredForRestartCutoff = bridgeConfigStamp["files"] is JsonArray stampFiles
            && stampFiles.OfType<JsonObject>().Any(file =>
                string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                && (bool?)file["ignored_for_restart_cutoff"] == true);
        var fallbackRemoteConfigLastWriteUtc = new[] { remoteConfigLastWriteUtc, userRemoteConfigLastWriteUtc, legacyUserRemoteConfigLastWriteUtc }
            .Where(value => value.HasValue)
            .Select(value => value!.Value)
            .DefaultIfEmpty()
            .Max();
        if (!effectiveRemoteConfigUtc.HasValue && fallbackRemoteConfigLastWriteUtc != default)
        {
            effectiveRemoteConfigUtc = fallbackRemoteConfigLastWriteUtc;
        }
        var fallbackStartupReloadCutoffUtc = new[] { remoteConfigLastWriteUtc, userRemoteConfigLastWriteUtc, legacyUserRemoteConfigLastWriteUtc, startupBridgeLastWriteUtc, startupScriptLastWriteUtc, startupInitLastWriteUtc }
            .Where(value => value.HasValue)
            .Select(value => value!.Value)
            .DefaultIfEmpty()
            .Max();
        if (!effectiveStartupReloadCutoffUtc.HasValue && fallbackStartupReloadCutoffUtc != default)
        {
            effectiveStartupReloadCutoffUtc = fallbackStartupReloadCutoffUtc;
        }
        var runningProcesses = BuildRunningProcessDiagnosticsByExecutableName(uefnExe, effectiveRemoteConfigUtc, effectiveStartupReloadCutoffUtc);
        var pythonRemoteExecutionSocket = BuildUefnPythonRemoteExecutionSocketDiagnostics(runningProcesses);
        var pythonRemoteExecutionSocketBound = (bool?)pythonRemoteExecutionSocket["bound_by_configured_uefn_process"] == true;
        var localProjectPythonSetting = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var localEditorPythonMode = BuildUefnLocalEditorPythonModeDiagnostics();
        var pythonLifecycleDynamicConfig = BuildUefnPythonLifecycleDynamicConfigDiagnostics(config);
        var localProjectPythonSettingStamp = bridgeConfigStamp["local_project_python_user_setting"] as JsonObject
            ?? BuildUefnLocalProjectPythonUserSettingStampStatus(config, null);
        var localProjectPythonSettingPath = (string?)localProjectPythonSetting["settings_path"] ?? "";
        var localProjectPythonSettingRawLastWriteUtc = !string.IsNullOrWhiteSpace(localProjectPythonSettingPath) && File.Exists(localProjectPythonSettingPath)
            ? File.GetLastWriteTimeUtc(localProjectPythonSettingPath)
            : (DateTime?)null;
        var localProjectPythonSettingStampEffectiveLastWrite = TryParseDateTimeOffset((string?)localProjectPythonSettingStamp["effective_last_write_utc"]);
        var localProjectPythonSettingEffectiveLastWriteUtc = localProjectPythonSettingStampEffectiveLastWrite?.UtcDateTime
            ?? localProjectPythonSettingRawLastWriteUtc;
        var localProjectPythonSettingEffectiveLastWriteSource = localProjectPythonSettingStampEffectiveLastWrite.HasValue
            ? (string?)localProjectPythonSettingStamp["effective_last_write_source"] ?? "stamp_effective_mtime"
            : localProjectPythonSettingRawLastWriteUtc.HasValue
                ? "current_file_mtime"
                : "missing_file";
        var bridgeConfigReloadRequired = runningProcesses
            .OfType<JsonObject>()
            .Any(process => (bool?)process["started_before_latest_uefn_python_bridge_config"] == true);
        var runningProcessesStartedBeforeLocalProjectPythonSetting = 0;
        if (localProjectPythonSettingEffectiveLastWriteUtc.HasValue)
        {
            foreach (var process in runningProcesses.OfType<JsonObject>())
            {
                var startedBeforeLocalSetting = false;
                var processStart = TryParseDateTimeOffset((string?)process["start_time_utc"]);
                if (processStart.HasValue)
                {
                    startedBeforeLocalSetting = processStart.Value.UtcDateTime < localProjectPythonSettingEffectiveLastWriteUtc.Value;
                    if (startedBeforeLocalSetting)
                    {
                        runningProcessesStartedBeforeLocalProjectPythonSetting++;
                    }
                }

                process["started_before_local_project_python_user_setting"] = startedBeforeLocalSetting;
                process["local_project_python_user_setting_effective_last_write_utc"] = localProjectPythonSettingEffectiveLastWriteUtc.Value.ToString("O");
                process["local_project_python_user_setting_effective_last_write_source"] = localProjectPythonSettingEffectiveLastWriteSource;
            }
        }
        var runningProcessesWithMessaging = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["messaging_arg_present"] == true);
        var runningProcessesWithEnablePythonArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["enable_python_arg_present"] == true);
        var runningProcessesWithForceEnablePythonArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["force_enable_python_arg_present"] == true);
        var runningProcessesWithDisablePythonArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["disable_python_arg_present"] == true);
        var runningProcessesWithExecutePythonScriptArg = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["execute_python_script_arg_present"] == true);
        var runningProcessesWithoutMessaging = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["command_line_available"] == true
                && (bool?)process["messaging_arg_present"] == false);
        var runningProcessesWithUnavailableCommandLine = runningProcesses
            .OfType<JsonObject>()
            .Count(process => (bool?)process["command_line_available"] != true);
        var latestRunningProcessStartUtc = LatestRunningProcessStartUtc(runningProcesses);
        var editorLogEvidence = BuildUefnEditorLogEvidence(config, latestRunningProcessStartUtc);
        var verseMessageServer = BuildUefnVerseMessageServerDiagnostics(runningProcesses, editorLogEvidence);
        var liveEndpointSurface = BuildUefnLiveAutomationEndpointSurfaceDiagnostics(
            runningProcesses,
            pythonRemoteExecutionSocket,
            verseMessageServer);
        var localProjectPythonSettingReloadRequired =
            (bool?)localProjectPythonSetting["enabled"] == true
            && runningProcessesStartedBeforeLocalProjectPythonSetting > 0
            && (bool?)editorLogEvidence["python_interpreter_initialized"] != true;
        var restartRequired = bridgeConfigReloadRequired || localProjectPythonSettingReloadRequired;
        var editorLogMessageBusReady = (bool?)editorLogEvidence["unreal_message_bus_ready"] == true;
        var hasRunningEditor = runningProcesses.Count > 0;
        var messageBusReady = hasRunningEditor && (runningProcessesWithMessaging > 0 || editorLogMessageBusReady);
        var messageBusStatus = runningProcesses.Count == 0
            ? "no_running_editor"
            : runningProcessesWithMessaging > 0
                ? "present"
                : editorLogMessageBusReady
                    ? "present"
                : runningProcessesWithUnavailableCommandLine == runningProcesses.Count
                    ? "unknown_command_line_unavailable"
                    : "missing_messaging_argument";
        var messageBusIssue = messageBusStatus == "missing_messaging_argument"
            ? "Running UEFN editor process command line does not include -messaging and the live editor log did not prove UdpMessaging is active. Epic's Python remote_execution.py depends on Unreal message bus discovery, so this session may not advertise a remote Python node; use the manual bridge in the current editor, or restart UEFN with -messaging for remote discovery diagnostics."
            : "";
        var messageBusReadySource = runningProcessesWithMessaging > 0
            ? "command_line_argument"
            : hasRunningEditor && editorLogMessageBusReady ? "editor_log_udpmessaging" : "none";

        var diagnostics = new JsonObject
        {
            ["uefn_executable"] = uefnExe,
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["project_python_enabled"] = ReadUefnProjectPythonEnabled(config),
            ["local_project_python_user_setting"] = localProjectPythonSetting,
            ["local_project_python_user_setting_stamp"] = localProjectPythonSettingStamp.DeepClone(),
            ["local_editor_python_mode"] = localEditorPythonMode,
            ["python_lifecycle_dynamic_config"] = pythonLifecycleDynamicConfig,
            ["remote_execution_config_path"] = remoteConfigPath,
            ["remote_execution_config_exists"] = File.Exists(remoteConfigPath),
            ["user_remote_execution_config_path"] = userRemoteConfigPath,
            ["user_remote_execution_config_exists"] = File.Exists(userRemoteConfigPath),
            ["legacy_user_remote_execution_config_path"] = legacyUserRemoteConfigPath,
            ["legacy_user_remote_execution_config_exists"] = File.Exists(legacyUserRemoteConfigPath),
            ["startup_bridge_path"] = startupBridgePath,
            ["startup_bridge_exists"] = File.Exists(startupBridgePath),
            ["startup_script_path"] = startupScriptPath,
            ["startup_script_exists"] = File.Exists(startupScriptPath),
            ["startup_init_path"] = startupInitPath,
            ["startup_init_exists"] = File.Exists(startupInitPath),
            ["startup_status_path"] = startupStatusPath,
            ["startup_status_exists"] = File.Exists(startupStatusPath),
            ["python_activation_probe_script_path"] = pythonActivationProbeScriptPath,
            ["python_activation_probe_script_exists"] = !string.IsNullOrWhiteSpace(pythonActivationProbeScriptPath) && File.Exists(pythonActivationProbeScriptPath),
            ["python_activation_probe_status_path"] = pythonActivationProbeStatusPath,
            ["python_activation_probe_status_exists"] = !string.IsNullOrWhiteSpace(pythonActivationProbeStatusPath) && File.Exists(pythonActivationProbeStatusPath),
            ["bridge_config_stamp"] = bridgeConfigStamp,
            ["editor_log_evidence"] = editorLogEvidence,
            ["verse_message_server"] = verseMessageServer,
            ["live_uefn_endpoint_surface"] = liveEndpointSurface,
            ["running_uefn_processes"] = runningProcesses,
            ["running_uefn_process_count"] = runningProcesses.Count,
            ["running_uefn_processes_with_messaging_count"] = runningProcessesWithMessaging,
            ["running_uefn_processes_with_enable_python_arg_count"] = runningProcessesWithEnablePythonArg,
            ["running_uefn_processes_with_force_enable_python_arg_count"] = runningProcessesWithForceEnablePythonArg,
            ["running_uefn_processes_with_disable_python_arg_count"] = runningProcessesWithDisablePythonArg,
            ["running_uefn_processes_with_execute_python_script_arg_count"] = runningProcessesWithExecutePythonScriptArg,
            ["running_uefn_processes_without_messaging_count"] = runningProcessesWithoutMessaging,
            ["running_uefn_process_command_line_unavailable_count"] = runningProcessesWithUnavailableCommandLine,
            ["remote_execution_message_bus_status"] = messageBusStatus,
            ["remote_execution_message_bus_ready"] = messageBusReady,
            ["remote_execution_message_bus_ready_source"] = messageBusReadySource,
            ["remote_execution_message_bus_issue"] = messageBusIssue,
            ["python_remote_execution_expected_multicast_group_endpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
            ["python_remote_execution_expected_multicast_bind_address"] = UefnPythonRemoteExecutionMulticastBindAddress,
            ["python_remote_execution_expected_multicast_port"] = UefnPythonRemoteExecutionMulticastPort,
            ["python_remote_execution_socket"] = pythonRemoteExecutionSocket,
            ["python_remote_execution_socket_status"] = (string?)pythonRemoteExecutionSocket["status"] ?? "",
            ["python_remote_execution_socket_bound_by_uefn"] = pythonRemoteExecutionSocketBound,
            ["python_remote_execution_socket_issue"] = (string?)pythonRemoteExecutionSocket["issue"] ?? "",
            ["bridge_config_reload_required"] = bridgeConfigReloadRequired,
            ["local_project_python_user_setting_last_write_utc"] = localProjectPythonSettingRawLastWriteUtc?.ToString("O"),
            ["local_project_python_user_setting_effective_last_write_utc"] = localProjectPythonSettingEffectiveLastWriteUtc?.ToString("O"),
            ["local_project_python_user_setting_effective_last_write_source"] = localProjectPythonSettingEffectiveLastWriteSource,
            ["local_project_python_user_setting_stamp_effective_last_write_utc"] = localProjectPythonSettingStampEffectiveLastWrite?.UtcDateTime.ToString("O"),
            ["local_project_python_user_setting_stamp_effective_last_write_source"] = (string?)localProjectPythonSettingStamp["effective_last_write_source"],
            ["local_project_python_user_setting_restart_cutoff_policy"] = "stamp_matching_normalized_entry_when_content_matches",
            ["local_project_python_user_setting_content_matches_stamp"] = (bool?)localProjectPythonSettingStamp["content_matches_stamp"] == true,
            ["local_project_python_user_setting_rewrite_ignored_for_restart_cutoff"] = (bool?)localProjectPythonSettingStamp["rewrite_ignored_for_restart_cutoff"] == true,
            ["local_project_python_user_setting_reload_required"] = localProjectPythonSettingReloadRequired,
            ["running_uefn_processes_started_before_local_project_python_user_setting_count"] = runningProcessesStartedBeforeLocalProjectPythonSetting,
            ["restart_required_for_running_processes"] = restartRequired,
            ["transient_user_remote_config_ignored_for_restart_cutoff"] = transientUserRemoteConfigIgnoredForRestartCutoff,
            ["startup_reload_cutoff_source"] = string.Equals((string?)bridgeConfigStamp["status"], "matched", StringComparison.OrdinalIgnoreCase)
                || ((int?)bridgeConfigStamp["stamp_matched_content_count"] ?? 0) > 0
                    ? "content_stamp_effective_mtime"
                    : "current_file_mtime",
            ["restart_reason"] = bridgeConfigReloadRequired
                ? "At least one running UEFN process started before the latest Python bridge, startup script, init script, or remote-execution config was written, so that editor cannot be expected to run that startup bridge or advertise the new remote node until it is restarted."
                : localProjectPythonSettingReloadRequired
                    ? "At least one running UEFN process started before the local Valkyrie per-project Python user setting was enabled for this project id. Restart or reopen the configured UEFN project before expecting that local Python permission to initialize an interpreter, startup scripts, or Python remote execution."
                    : ""
        };

        if (remoteConfigLastWriteUtc.HasValue)
        {
            diagnostics["remote_execution_config_last_write_utc"] = remoteConfigLastWriteUtc.Value.ToString("O");
        }
        diagnostics["packaged_uefn_automation_surface"] = BuildUefnPackagedAutomationSurfaceDiagnostics(config, diagnostics);
        if (userRemoteConfigLastWriteUtc.HasValue)
        {
            diagnostics["user_remote_execution_config_last_write_utc"] = userRemoteConfigLastWriteUtc.Value.ToString("O");
        }
        if (legacyUserRemoteConfigLastWriteUtc.HasValue)
        {
            diagnostics["legacy_user_remote_execution_config_last_write_utc"] = legacyUserRemoteConfigLastWriteUtc.Value.ToString("O");
        }
        if (effectiveStartupReloadCutoffUtc.HasValue)
        {
            diagnostics["startup_reload_cutoff_utc"] = effectiveStartupReloadCutoffUtc.Value.ToString("O");
        }
        if (startupBridgeLastWriteUtc.HasValue)
        {
            diagnostics["startup_bridge_last_write_utc"] = startupBridgeLastWriteUtc.Value.ToString("O");
        }
        if (startupScriptLastWriteUtc.HasValue)
        {
            diagnostics["startup_script_last_write_utc"] = startupScriptLastWriteUtc.Value.ToString("O");
        }
        if (startupInitLastWriteUtc.HasValue)
        {
            diagnostics["startup_init_last_write_utc"] = startupInitLastWriteUtc.Value.ToString("O");
        }
        if (File.Exists(startupStatusPath))
        {
            diagnostics["startup_status_last_write_utc"] = File.GetLastWriteTimeUtc(startupStatusPath).ToString("O");
        }
        if (!string.IsNullOrWhiteSpace(pythonActivationProbeScriptPath) && File.Exists(pythonActivationProbeScriptPath))
        {
            diagnostics["python_activation_probe_script_last_write_utc"] = File.GetLastWriteTimeUtc(pythonActivationProbeScriptPath).ToString("O");
        }
        if (!string.IsNullOrWhiteSpace(pythonActivationProbeStatusPath) && File.Exists(pythonActivationProbeStatusPath))
        {
            diagnostics["python_activation_probe_status_last_write_utc"] = File.GetLastWriteTimeUtc(pythonActivationProbeStatusPath).ToString("O");
        }
        diagnostics["python_activation_probe"] = BuildUefnPythonActivationProbeEvidence(config, diagnostics);

        return diagnostics;
    }

    private static JsonObject BuildUefnPythonRemoteExecutionSocketDiagnostics(JsonArray runningProcesses)
    {
        var processIds = runningProcesses
            .OfType<JsonObject>()
            .Select(process => (int?)process["process_id"])
            .Where(processId => processId.HasValue)
            .Select(processId => processId!.Value)
            .Distinct()
            .OrderBy(processId => processId)
            .ToArray();
        var result = new JsonObject
        {
            ["purpose"] = "prove that UEFN's Python remote-execution multicast socket is actually bound by a running UEFN process",
            ["configured_multicast_group_endpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
            ["configured_bind_address"] = UefnPythonRemoteExecutionMulticastBindAddress,
            ["configured_port"] = UefnPythonRemoteExecutionMulticastPort,
            ["running_process_ids"] = new JsonArray(processIds.Select(processId => JsonValue.Create(processId)).ToArray()),
            ["all_uefn_udp_endpoints"] = new JsonArray(),
            ["matching_endpoint_count"] = 0,
            ["bound_by_configured_uefn_process"] = false
        };

        if (processIds.Length == 0)
        {
            result["status"] = "no_running_editor";
            result["issue"] = "No running UEFN editor process is available to bind the Python remote-execution multicast socket.";
            return result;
        }

        if (!OperatingSystem.IsWindows())
        {
            result["status"] = "not_checked_non_windows";
            result["issue"] = "Owning-process UDP endpoint diagnostics are currently implemented for Windows hosts only.";
            return result;
        }

        var endpointProbe = BuildWindowsUdpEndpointDiagnosticsForProcessIds(processIds);
        result["endpoint_probe"] = endpointProbe.DeepClone();
        if (!string.Equals((string?)endpointProbe["status"], "checked", StringComparison.OrdinalIgnoreCase))
        {
            result["status"] = "unknown";
            result["issue"] = (string?)endpointProbe["error"] ?? "Unable to inspect UEFN UDP endpoints.";
            return result;
        }

        var endpoints = endpointProbe["endpoints"] as JsonArray ?? new JsonArray();
        result["all_uefn_udp_endpoints"] = CloneJsonArray(endpoints);
        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var processId = (int?)process["process_id"];
            if (!processId.HasValue)
            {
                continue;
            }
            var processEndpoints = new JsonArray(endpoints
                .OfType<JsonObject>()
                .Where(endpoint => (int?)endpoint["owning_process"] == processId.Value)
                .Select(endpoint => endpoint.DeepClone())
                .ToArray());
            var processPythonRemoteSocketBound = processEndpoints
                .OfType<JsonObject>()
                .Any(endpoint => (int?)endpoint["local_port"] == UefnPythonRemoteExecutionMulticastPort);
            process["udp_endpoints"] = processEndpoints;
            process["python_remote_execution_socket_bound"] = processPythonRemoteSocketBound;
        }

        var matchingEndpoints = new JsonArray(endpoints
            .OfType<JsonObject>()
            .Where(endpoint => (int?)endpoint["local_port"] == UefnPythonRemoteExecutionMulticastPort)
            .Select(endpoint => endpoint.DeepClone())
            .ToArray());
        var bound = matchingEndpoints.Count > 0;
        result["matching_endpoints"] = matchingEndpoints;
        result["matching_endpoint_count"] = matchingEndpoints.Count;
        result["bound_by_configured_uefn_process"] = bound;
        result["status"] = bound ? "bound_by_uefn" : "not_bound_by_uefn";
        result["issue"] = bound
            ? ""
            : $"A running UEFN process is present, but none of its UDP sockets are bound to the configured Python remote-execution multicast port {UefnPythonRemoteExecutionMulticastPort}. UdpMessaging on port 6666 is only Unreal's message bus; it does not prove Python remote execution is active.";
        return result;
    }

    private static JsonObject BuildWindowsUdpEndpointDiagnosticsForProcessIds(IReadOnlyList<int> processIds)
    {
        var result = new JsonObject
        {
            ["status"] = "not_checked",
            ["endpoints"] = new JsonArray()
        };
        if (processIds.Count == 0)
        {
            result["status"] = "checked";
            return result;
        }

        try
        {
            var processIdList = string.Join(",", processIds.Select(processId => processId.ToString(CultureInfo.InvariantCulture)));
            var script = string.Join(" ",
                $"$ids = @({processIdList});",
                "$rows = @(Get-NetUDPEndpoint -ErrorAction Stop |",
                "Where-Object { $ids -contains [int]$_.OwningProcess } |",
                "Sort-Object OwningProcess,LocalPort,LocalAddress |",
                "ForEach-Object { [pscustomobject]@{ local_address = [string]$_.LocalAddress; local_port = [int]$_.LocalPort; owning_process = [int]$_.OwningProcess } });",
                "ConvertTo-Json -InputObject $rows -Depth 4 -Compress");
            var psi = new ProcessStartInfo("powershell.exe")
            {
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };
            psi.ArgumentList.Add("-NoProfile");
            psi.ArgumentList.Add("-NonInteractive");
            psi.ArgumentList.Add("-ExecutionPolicy");
            psi.ArgumentList.Add("Bypass");
            psi.ArgumentList.Add("-Command");
            psi.ArgumentList.Add(script);

            using var process = Process.Start(psi);
            if (process is null)
            {
                result["status"] = "failed";
                result["error"] = "start_failed";
                return result;
            }

            if (!process.WaitForExit(TimeSpan.FromSeconds(5)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup for diagnostics only.
                }
                result["status"] = "failed";
                result["error"] = "timeout";
                return result;
            }

            var output = process.StandardOutput.ReadToEnd().Trim();
            var error = process.StandardError.ReadToEnd().Trim();
            if (process.ExitCode != 0)
            {
                result["status"] = "failed";
                result["error"] = string.IsNullOrWhiteSpace(error) ? $"exit_{process.ExitCode}" : error;
                return result;
            }

            var endpoints = new JsonArray();
            if (!string.IsNullOrWhiteSpace(output))
            {
                var parsed = JsonNode.Parse(output);
                if (parsed is JsonArray parsedArray)
                {
                    foreach (var endpoint in parsedArray)
                    {
                        endpoints.Add(endpoint?.DeepClone());
                    }
                }
                else if (parsed is JsonObject parsedObject)
                {
                    endpoints.Add(parsedObject.DeepClone());
                }
            }
            result["status"] = "checked";
            result["endpoints"] = endpoints;
            return result;
        }
        catch (Exception ex)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static JsonObject BuildUefnVerseMessageServerDiagnostics(JsonArray runningProcesses, JsonObject editorLogEvidence)
    {
        var processIds = runningProcesses
            .OfType<JsonObject>()
            .Select(process => (int?)process["process_id"])
            .Where(processId => processId.HasValue)
            .Select(processId => processId!.Value)
            .Distinct()
            .OrderBy(processId => processId)
            .ToArray();
        var loggedPorts = (editorLogEvidence["verse_message_server_ports"] as JsonArray ?? new JsonArray())
            .OfType<JsonValue>()
            .Select(value => value.TryGetValue<int>(out var port) ? port : 0)
            .Where(port => port > 0)
            .Distinct()
            .OrderBy(port => port)
            .ToArray();
        var result = new JsonObject
        {
            ["purpose"] = "identify UEFN's Verse live-edit message server and keep it separate from Python package-load verification",
            ["classification"] = "uefn_verse_live_edit_message_server",
            ["python_activation_surface"] = false,
            ["package_load_verification_runtime"] = false,
            ["proves_live_uefn_session"] = false,
            ["proves_package_load_ingestion"] = false,
            ["running_process_ids"] = new JsonArray(processIds.Select(processId => JsonValue.Create(processId)).ToArray()),
            ["logged"] = (bool?)editorLogEvidence["verse_message_server_logged"] == true,
            ["logged_ports"] = new JsonArray(loggedPorts.Select(port => JsonValue.Create(port)).ToArray()),
            ["endpoint_probe"] = new JsonObject(),
            ["probes"] = new JsonArray(),
            ["matching_endpoint_count"] = 0
        };

        if (processIds.Length == 0)
        {
            result["status"] = "no_running_editor";
            result["issue"] = "No running UEFN editor process is available to own a Verse message server endpoint.";
            return result;
        }

        if (loggedPorts.Length == 0)
        {
            result["status"] = "not_logged";
            result["issue"] = "The current UEFN log did not report a Verse message server endpoint for this session.";
            return result;
        }

        JsonArray endpoints;
        if (OperatingSystem.IsWindows())
        {
            var endpointProbe = BuildWindowsTcpEndpointDiagnosticsForProcessIds(processIds);
            result["endpoint_probe"] = endpointProbe.DeepClone();
            endpoints = endpointProbe["endpoints"] as JsonArray ?? new JsonArray();
            if (!string.Equals((string?)endpointProbe["status"], "checked", StringComparison.OrdinalIgnoreCase))
            {
                result["status"] = "unknown_endpoint_owner";
                result["issue"] = (string?)endpointProbe["error"] ?? "Unable to inspect UEFN TCP endpoints.";
                return result;
            }
        }
        else
        {
            endpoints = new JsonArray();
            result["endpoint_probe"] = new JsonObject
            {
                ["status"] = "not_checked_non_windows",
                ["reason"] = "Owning-process TCP endpoint diagnostics are currently implemented for Windows hosts only."
            };
        }

        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var processId = (int?)process["process_id"];
            if (!processId.HasValue)
            {
                continue;
            }

            var processEndpoints = new JsonArray(endpoints
                .OfType<JsonObject>()
                .Where(endpoint => (int?)endpoint["owning_process"] == processId.Value)
                .Select(endpoint => endpoint.DeepClone())
                .ToArray());
            var boundPorts = processEndpoints
                .OfType<JsonObject>()
                .Where(endpoint => loggedPorts.Contains((int?)endpoint["local_port"] ?? 0))
                .Select(endpoint => (int?)endpoint["local_port"] ?? 0)
                .Where(port => port > 0)
                .Distinct()
                .OrderBy(port => port)
                .ToArray();
            process["tcp_endpoints"] = processEndpoints;
            process["verse_message_server_ports_bound"] = new JsonArray(boundPorts.Select(port => JsonValue.Create(port)).ToArray());
        }

        var matchingEndpoints = new JsonArray(endpoints
            .OfType<JsonObject>()
            .Where(endpoint => loggedPorts.Contains((int?)endpoint["local_port"] ?? 0))
            .Select(endpoint => endpoint.DeepClone())
            .ToArray());
        result["matching_endpoints"] = matchingEndpoints;
        result["matching_endpoint_count"] = matchingEndpoints.Count;

        var probes = (JsonArray)result["probes"]!;
        foreach (var port in loggedPorts)
        {
            probes.Add(ProbeUefnVerseMessageServerPort(port, TimeSpan.FromMilliseconds(800)));
        }

        var identifiedProbeCount = probes
            .OfType<JsonObject>()
            .Count(probe => (bool?)probe["looks_like_verse_message_server"] == true);
        var ownerVerified = !OperatingSystem.IsWindows() || matchingEndpoints.Count > 0;
        var active = identifiedProbeCount > 0 && ownerVerified;
        result["identified_probe_count"] = identifiedProbeCount;
        result["owner_verified"] = ownerVerified;
        result["proves_live_uefn_session"] = active;
        result["status"] = active
            ? "verse_message_server_active"
            : identifiedProbeCount > 0
                ? "verse_message_server_probe_active_owner_unverified"
                : matchingEndpoints.Count > 0
                    ? "endpoint_bound_but_unidentified"
                    : "not_active";
        result["issue"] = active
            ? "This proves a live UEFN Verse/live-edit channel, not a Python interpreter, Python remote node, HTTP verifier, or package-load check."
            : "UEFN Verse message server activity was not proven from both log and endpoint/probe evidence.";
        return result;
    }

    private static JsonObject BuildWindowsTcpEndpointDiagnosticsForProcessIds(IReadOnlyList<int> processIds)
    {
        var result = new JsonObject
        {
            ["status"] = "not_checked",
            ["endpoints"] = new JsonArray()
        };
        if (processIds.Count == 0)
        {
            result["status"] = "checked";
            return result;
        }

        try
        {
            var processIdList = string.Join(",", processIds.Select(processId => processId.ToString(CultureInfo.InvariantCulture)));
            var script = string.Join(" ",
                $"$ids = @({processIdList});",
                "$rows = @(Get-NetTCPConnection -ErrorAction Stop |",
                "Where-Object { $ids -contains [int]$_.OwningProcess } |",
                "Sort-Object OwningProcess,LocalPort,LocalAddress,RemotePort |",
                "ForEach-Object { [pscustomobject]@{ local_address = [string]$_.LocalAddress; local_port = [int]$_.LocalPort; remote_address = [string]$_.RemoteAddress; remote_port = [int]$_.RemotePort; state = [string]$_.State; owning_process = [int]$_.OwningProcess } });",
                "ConvertTo-Json -InputObject $rows -Depth 4 -Compress");
            var psi = new ProcessStartInfo("powershell.exe")
            {
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };
            psi.ArgumentList.Add("-NoProfile");
            psi.ArgumentList.Add("-NonInteractive");
            psi.ArgumentList.Add("-ExecutionPolicy");
            psi.ArgumentList.Add("Bypass");
            psi.ArgumentList.Add("-Command");
            psi.ArgumentList.Add(script);

            using var process = Process.Start(psi);
            if (process is null)
            {
                result["status"] = "failed";
                result["error"] = "start_failed";
                return result;
            }

            if (!process.WaitForExit(TimeSpan.FromSeconds(5)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup for diagnostics only.
                }
                result["status"] = "failed";
                result["error"] = "timeout";
                return result;
            }

            var output = process.StandardOutput.ReadToEnd().Trim();
            var error = process.StandardError.ReadToEnd().Trim();
            if (process.ExitCode != 0)
            {
                result["status"] = "failed";
                result["error"] = string.IsNullOrWhiteSpace(error) ? $"exit_{process.ExitCode}" : error;
                return result;
            }

            var endpoints = new JsonArray();
            if (!string.IsNullOrWhiteSpace(output))
            {
                var parsed = JsonNode.Parse(output);
                if (parsed is JsonArray parsedArray)
                {
                    foreach (var endpoint in parsedArray)
                    {
                        endpoints.Add(endpoint?.DeepClone());
                    }
                }
                else if (parsed is JsonObject parsedObject)
                {
                    endpoints.Add(parsedObject.DeepClone());
                }
            }
            result["status"] = "checked";
            result["endpoints"] = endpoints;
            return result;
        }
        catch (Exception ex)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static JsonObject ProbeUefnVerseMessageServerPort(int port, TimeSpan timeout)
    {
        var result = new JsonObject
        {
            ["host"] = "127.0.0.1",
            ["port"] = port,
            ["probe"] = "tcp_content_length_json_command_probe",
            ["looks_like_verse_message_server"] = false
        };

        try
        {
            using var client = new TcpClient();
            var timeoutMilliseconds = Math.Max(100, (int)Math.Ceiling(timeout.TotalMilliseconds));
            var connectTask = client.ConnectAsync("127.0.0.1", port);
            if (!connectTask.Wait(timeout))
            {
                result["status"] = "connect_timeout";
                return result;
            }

            client.ReceiveTimeout = timeoutMilliseconds;
            client.SendTimeout = timeoutMilliseconds;
            using var stream = client.GetStream();
            var payload = Encoding.ASCII.GetBytes($"GET / HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nConnection: close\r\n\r\n");
            stream.Write(payload, 0, payload.Length);

            var bytes = new List<byte>();
            var buffer = new byte[512];
            var deadline = DateTime.UtcNow.Add(timeout);
            while (DateTime.UtcNow < deadline && bytes.Count < 512)
            {
                if (!stream.DataAvailable)
                {
                    System.Threading.Thread.Sleep(40);
                    continue;
                }

                var read = stream.Read(buffer, 0, Math.Min(buffer.Length, 512 - bytes.Count));
                if (read <= 0)
                {
                    break;
                }

                bytes.AddRange(buffer.Take(read));
            }

            if (bytes.Count == 0)
            {
                try
                {
                    var read = stream.Read(buffer, 0, buffer.Length);
                    if (read > 0)
                    {
                        bytes.AddRange(buffer.Take(read));
                    }
                    else
                    {
                        result["bytes_read"] = 0;
                        result["response_preview"] = "";
                        result["status"] = "peer_closed_no_banner";
                        return result;
                    }
                }
                catch (IOException ex) when (ex.InnerException is SocketException socketException
                    && socketException.SocketErrorCode == SocketError.ConnectionReset)
                {
                    result["status"] = "connection_reset";
                    result["socket_error"] = socketException.SocketErrorCode.ToString();
                    result["error"] = $"{ex.GetType().Name}: {ex.Message}";
                    return result;
                }
                catch (IOException ex) when (ex.InnerException is SocketException socketException
                    && socketException.SocketErrorCode == SocketError.TimedOut)
                {
                    result["bytes_read"] = 0;
                    result["response_preview"] = "";
                    result["status"] = "read_timeout_no_banner";
                    result["socket_error"] = socketException.SocketErrorCode.ToString();
                    result["error"] = $"{ex.GetType().Name}: {ex.Message}";
                    return result;
                }
            }

            var text = bytes.Count == 0 ? "" : Encoding.UTF8.GetString(bytes.ToArray());
            var looksLikeVerseMessageServer =
                text.Contains("Content-Length:", StringComparison.OrdinalIgnoreCase)
                && text.Contains("\"command\"", StringComparison.OrdinalIgnoreCase)
                && (text.Contains("updateBuildState", StringComparison.OrdinalIgnoreCase)
                    || text.Contains("canPushVerseChanges", StringComparison.OrdinalIgnoreCase));
            result["bytes_read"] = bytes.Count;
            result["response_preview"] = Truncate(text.Replace("\r", "\\r").Replace("\n", "\\n"), 700);
            result["looks_like_verse_message_server"] = looksLikeVerseMessageServer;
            result["observed_commands"] = new JsonArray(
                (text.Contains("updateBuildState", StringComparison.OrdinalIgnoreCase) ? JsonValue.Create("updateBuildState") : null),
                (text.Contains("canPushVerseChanges", StringComparison.OrdinalIgnoreCase) ? JsonValue.Create("canPushVerseChanges") : null));
            result["status"] = looksLikeVerseMessageServer
                ? "identified"
                : bytes.Count > 0
                    ? "responded_unidentified"
                    : "connected_no_banner";
            return result;
        }
        catch (Exception ex) when (ex is SocketException or IOException or InvalidOperationException)
        {
            var socketException = ex as SocketException ?? ex.InnerException as SocketException;
            if (socketException is not null)
            {
                result["socket_error"] = socketException.SocketErrorCode.ToString();
            }
            result["status"] = socketException?.SocketErrorCode == SocketError.ConnectionReset
                ? "connection_reset"
                : "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static JsonObject BuildUefnCmdLinkActivationProbeDiagnostics(
        JsonObject config,
        JsonObject hostRuntimeDiagnostics,
        bool attemptPythonActivationProbe = true)
    {
        var statusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var probeCommand = BuildUefnPythonActivationProbeUnrealConsoleCommand(config);
        var runningProcesses = hostRuntimeDiagnostics["running_uefn_processes"] as JsonArray ?? new JsonArray();
        var runningProcessCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? runningProcesses.Count;
        var beforeStatus = BuildJsonFileSnapshot(statusPath);
        var result = new JsonObject
        {
            ["purpose"] = "probe UEFN CmdLink named-pipe behavior without treating Unreal console command handling as Python package-load verification",
            ["source_backed_runtime"] = "CmdLinkServer named pipe -> Unreal IConsoleCommandExecutor",
            ["default_pipe_name"] = UefnCmdLinkDefaultPipeName,
            ["pipe_path"] = $@"\\.\pipe\{UefnCmdLinkDefaultPipeName}",
            ["running_uefn_process_count"] = runningProcessCount,
            ["attempts_python_activation_probe"] = false,
            ["python_activation_probe_allowed"] = attemptPythonActivationProbe,
            ["is_full_package_load_verification"] = false,
            ["package_load_verification_runtime_proven"] = false,
            ["unknown_command_is_pass"] = false,
            ["cmdlink_is_python_bridge"] = false,
            ["asset_registry_console_source"] = BuildReferenceUnrealAssetRegistryConsoleCommandDiagnostics(config),
            ["python_probe_status_before"] = beforeStatus
        };

        if (!OperatingSystem.IsWindows())
        {
            result["status"] = "not_checked_non_windows";
            result["classification"] = "cmdlink_windows_named_pipe_not_checked";
            result["reason"] = "CmdLink named-pipe diagnostics are implemented only for Windows hosts.";
            return result;
        }

        if (runningProcessCount <= 0)
        {
            result["status"] = "no_running_editor";
            result["classification"] = "no_live_uefn_cmdlink_surface";
            result["reason"] = "No running UEFN editor process is available to own the CmdLink named pipe.";
            return result;
        }

        var probes = new JsonArray();
        var unknownProbe = ProbeUefnCmdLinkCommand(UefnCmdLinkUnknownBaselineCommand, TimeSpan.FromMilliseconds(900));
        unknownProbe["role"] = "unknown_command_baseline";
        probes.Add(unknownProbe);
        var enableCvarProbe = ProbeUefnCmdLinkCommand("console.CmdLink.enable", TimeSpan.FromMilliseconds(900));
        enableCvarProbe["role"] = "cmdlink_enable_cvar_read";
        probes.Add(enableCvarProbe);
        var keyCvarProbe = ProbeUefnCmdLinkCommand("console.CmdLink.key", TimeSpan.FromMilliseconds(900));
        keyCvarProbe["role"] = "cmdlink_key_cvar_read";
        probes.Add(keyCvarProbe);
        var pythonEnabledCvarProbe = ProbeUefnCmdLinkCommand("Engine.Python.IsEnabledByDefault", TimeSpan.FromMilliseconds(900));
        pythonEnabledCvarProbe["role"] = "python_enabled_by_default_cvar_read";
        probes.Add(pythonEnabledCvarProbe);

        JsonObject? pyProbe = null;
        if (attemptPythonActivationProbe && !string.IsNullOrWhiteSpace(probeCommand))
        {
            result["attempts_python_activation_probe"] = true;
            pyProbe = ProbeUefnCmdLinkCommand(probeCommand, TimeSpan.FromMilliseconds(1200));
            pyProbe["role"] = "unreal_console_py_activation_probe";
            probes.Add(pyProbe);
            if (CmdLinkCommandConnected(pyProbe))
            {
                Thread.Sleep(1000);
            }
        }

        var afterStatus = BuildJsonFileSnapshot(statusPath);
        var activationProbeEvidence = BuildUefnPythonActivationProbeEvidence(config, hostRuntimeDiagnostics);
        var anyConnected = probes.OfType<JsonObject>().Any(CmdLinkCommandConnected);
        var unknownFailedAsExpected = CmdLinkCommandConnected(unknownProbe)
            && CmdLinkResponseContains(unknownProbe, "Command failed or unrecognized");
        var cmdExecutorProven = CmdLinkCommandConnected(enableCvarProbe)
            && !CmdLinkResponseContains(enableCvarProbe, "Command failed or unrecognized");
        var pyCommandHandledByUnrealConsole = pyProbe is not null
            && CmdLinkCommandConnected(pyProbe)
            && !CmdLinkResponseContains(pyProbe, "Command failed or unrecognized");
        var probeObservedCurrentSession = string.Equals((string?)activationProbeEvidence["status"], "observed_current_session", StringComparison.OrdinalIgnoreCase)
            && (bool?)activationProbeEvidence["current_session_observed"] == true
            && (bool?)activationProbeEvidence["probe_failed"] != true;
        var beforeLastWrite = (string?)beforeStatus["last_write_utc"] ?? "";
        var afterLastWrite = (string?)afterStatus["last_write_utc"] ?? "";
        var statusChangedAfterProbe = !string.Equals(beforeLastWrite, afterLastWrite, StringComparison.Ordinal)
            || ((long?)beforeStatus["size_bytes"] ?? -1) != ((long?)afterStatus["size_bytes"] ?? -1);

        result["probes"] = probes;
        result["python_probe_command"] = probeCommand;
        result["python_probe_status_after"] = afterStatus;
        result["python_probe_evidence_after"] = activationProbeEvidence;
        result["python_probe_status_changed_after_cmdlink"] = statusChangedAfterProbe;
        result["cmd_executor_proven"] = cmdExecutorProven;
        result["unknown_command_failed_as_expected"] = unknownFailedAsExpected;
        result["python_probe_command_handled_by_unreal_console"] = pyCommandHandledByUnrealConsole;
        result["python_input_reached_uefn"] = probeObservedCurrentSession;
        result["python_input_reached_uefn_current_session"] = probeObservedCurrentSession;
        result["full_bridge_started"] = false;
        result["full_package_load_verification_available"] = false;

        if (probeObservedCurrentSession)
        {
            result["status"] = "python_probe_observed_current_session";
            result["classification"] = "cmdlink_python_probe_observed_but_bridge_not_started";
            result["reason"] = "CmdLink sent the minimal py activation probe and the probe status file was written in the current UEFN session. This proves Python command input reached UEFN, but it is still not package-load verification until the full HTTP/manual bridge runs.";
        }
        else if (cmdExecutorProven && pyCommandHandledByUnrealConsole)
        {
            result["status"] = "connected_python_not_observed";
            result["classification"] = "cmdlink_unreal_console_only_python_deferred_or_uninitialized";
            result["reason"] = "CmdLink proved the Unreal console executor is live and accepted the py command, but the activation probe status file was not written. UE source shows PY commands are deferred when Python is not initialized, so this is not bridge readiness.";
        }
        else if (cmdExecutorProven)
        {
            result["status"] = "connected_cmd_executor_only";
            result["classification"] = "cmdlink_cmd_executor_only_python_surface_not_proven";
            result["reason"] = "CmdLink proved normal Unreal console command execution, but did not prove Python command execution or package-load verification.";
        }
        else if (anyConnected)
        {
            result["status"] = "connected_executor_not_proven";
            result["classification"] = "cmdlink_pipe_connected_but_executor_not_proven";
            result["reason"] = "The CmdLink pipe accepted at least one connection, but the expected console executor probe did not prove a usable command surface.";
        }
        else
        {
            result["status"] = "pipe_unavailable";
            result["classification"] = "cmdlink_pipe_not_connected";
            result["reason"] = "No CmdLink named-pipe command completed against the default UEFN pipe.";
        }

        return result;
    }

    private static JsonObject ProbeUefnCmdLinkCommand(string command, TimeSpan timeout)
        => ProbeUefnCmdLinkCommand(UefnCmdLinkDefaultPipeName, command, timeout);

    private static JsonObject ProbeUefnCmdLinkCommand(string pipeName, string command, TimeSpan timeout)
    {
        var result = new JsonObject
        {
            ["pipe_name"] = pipeName,
            ["command"] = command,
            ["protocol"] = "int32_argc_then_int32_len_null_terminated_ascii_args",
            ["status"] = "not_started"
        };

        try
        {
            var timeoutMilliseconds = Math.Max(100, (int)Math.Ceiling(timeout.TotalMilliseconds));
            using var pipe = new NamedPipeClientStream(".", pipeName, PipeDirection.InOut, PipeOptions.None);
            pipe.Connect(timeoutMilliseconds);
            try
            {
                if (pipe.CanTimeout)
                {
                    pipe.ReadTimeout = timeoutMilliseconds;
                    pipe.WriteTimeout = timeoutMilliseconds;
                }
            }
            catch
            {
                // Some stream implementations reject timeout assignment even
                // when the diagnostic connection itself is valid.
            }

            using var writer = new BinaryWriter(pipe, Encoding.ASCII, leaveOpen: true);
            using var reader = new BinaryReader(pipe, Encoding.ASCII, leaveOpen: true);
            var args = new[] { "CodexCmdLinkProbe.exe", command };
            writer.Write(args.Length);
            foreach (var arg in args)
            {
                var bytes = Encoding.ASCII.GetBytes(arg + '\0');
                writer.Write(bytes.Length);
                writer.Write(bytes);
            }
            writer.Flush();

            var responseLength = reader.ReadInt32();
            result["response_length"] = responseLength;
            if (responseLength < 0 || responseLength > 1024 * 1024)
            {
                result["status"] = "invalid_response_length";
                result["error"] = $"CmdLink returned an invalid response length: {responseLength}.";
                return result;
            }

            var responseBytes = reader.ReadBytes(responseLength);
            var responseText = Encoding.ASCII.GetString(responseBytes).TrimEnd('\0');
            result["bytes_read"] = responseBytes.Length;
            result["response_complete"] = responseBytes.Length == responseLength;
            result["response_text"] = Truncate(responseText, 12000);
            result["response_preview"] = Truncate(responseText.Replace("\r", "\\r").Replace("\n", "\\n"), 1200);
            result["response_contains_unrecognized"] = responseText.Contains("Command failed or unrecognized", StringComparison.OrdinalIgnoreCase);
            result["status"] = responseBytes.Length == responseLength ? "connected" : "short_response";
            return result;
        }
        catch (TimeoutException ex)
        {
            result["status"] = "connect_timeout";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or InvalidOperationException or NotSupportedException)
        {
            result["status"] = "failed";
            result["error"] = $"{ex.GetType().Name}: {ex.Message}";
            return result;
        }
    }

    private static bool CmdLinkCommandConnected(JsonObject probe)
        => string.Equals((string?)probe["status"], "connected", StringComparison.OrdinalIgnoreCase)
            || string.Equals((string?)probe["status"], "short_response", StringComparison.OrdinalIgnoreCase);

    private static bool CmdLinkResponseContains(JsonObject probe, string value)
        => ((string?)probe["response_preview"] ?? "").Contains(value, StringComparison.OrdinalIgnoreCase);

    private static JsonObject BuildUefnPythonActivationProbeEvidence(JsonObject config, JsonObject? hostRuntimeDiagnostics)
    {
        var scriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var statusPath = BuildUefnPythonActivationProbeStatusPath(config);
        var snapshot = BuildJsonFileSnapshot(statusPath);
        var statusJson = snapshot["json"] as JsonObject;
        var lastWrite = TryParseDateTimeOffset((string?)snapshot["last_write_utc"]);
        var runningProcesses = hostRuntimeDiagnostics?["running_uefn_processes"] as JsonArray ?? new JsonArray();
        var runningProcessCount = (int?)hostRuntimeDiagnostics?["running_uefn_process_count"] ?? runningProcesses.Count;
        var latestRunningProcessStart = LatestRunningProcessStartUtc(runningProcesses);
        var currentSessionObserved = runningProcessCount > 0
            && lastWrite.HasValue
            && latestRunningProcessStart.HasValue
            && lastWrite.Value.UtcDateTime >= latestRunningProcessStart.Value.AddSeconds(-2);
        var probeStatus = ((string?)statusJson?["status"] ?? "").Trim();
        var probeEvent = ((string?)statusJson?["event"] ?? "").Trim();
        var probeFailed = string.Equals(probeStatus, "failed", StringComparison.OrdinalIgnoreCase)
            || probeEvent.Contains("exception", StringComparison.OrdinalIgnoreCase);
        var status = (bool?)snapshot["exists"] != true
            ? "missing"
            : (bool?)snapshot["readable"] != true
                ? "unreadable"
                : currentSessionObserved && probeFailed
                    ? "failed_current_session"
                    : currentSessionObserved
                        ? "observed_current_session"
                        : runningProcessCount > 0 && latestRunningProcessStart.HasValue && lastWrite.HasValue
                            ? "stale"
                            : "observed_unknown_session";

        return new JsonObject
        {
            ["status"] = status,
            ["purpose"] = "minimal UEFN Python activation proof that writes a status file before the full verification bridge imports or starts",
            ["script_path"] = scriptPath,
            ["script_exists"] = !string.IsNullOrWhiteSpace(scriptPath) && File.Exists(scriptPath),
            ["status_path"] = statusPath,
            ["status_file"] = snapshot,
            ["probe_status"] = probeStatus,
            ["probe_event"] = probeEvent,
            ["probe_failed"] = probeFailed,
            ["current_session_observed"] = currentSessionObserved,
            ["running_uefn_process_count"] = runningProcessCount,
            ["latest_running_process_start_utc"] = latestRunningProcessStart?.ToString("O"),
            ["status_last_write_utc"] = lastWrite?.ToString("O"),
            ["python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["is_full_package_load_verification"] = false,
            ["full_package_load_verification_available"] = false
        };
    }

    private static bool UefnPythonActivationProbeObservedInCurrentSession(JsonObject hostRuntimeDiagnostics)
    {
        var probeEvidence = hostRuntimeDiagnostics["python_activation_probe"] as JsonObject;
        return string.Equals((string?)probeEvidence?["status"], "observed_current_session", StringComparison.OrdinalIgnoreCase)
            && (bool?)probeEvidence?["current_session_observed"] == true
            && (bool?)probeEvidence?["probe_failed"] != true;
    }

    private static bool UefnManualBridgeCanRunInCurrentEditor(JsonObject hostRuntimeDiagnostics)
    {
        if (((int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0) <= 0)
        {
            return false;
        }

        if (UefnPythonActivationProbeObservedInCurrentSession(hostRuntimeDiagnostics))
        {
            return true;
        }

        if (hostRuntimeDiagnostics["editor_log_evidence"] is not JsonObject logEvidence)
        {
            return false;
        }

        return (bool?)logEvidence["exists"] == true
            && (bool?)logEvidence["python_enabled"] == true
            && (bool?)logEvidence["python_interpreter_initialized"] == true
            && (bool?)logEvidence["python_disabled_or_blocked"] != true
            && (bool?)logEvidence["target_project_logged"] == true;
    }

    private static bool UefnManualBridgeCanBeActivatedInCurrentEditor(JsonObject hostRuntimeDiagnostics)
    {
        // Do not infer an activation surface from settings-level Python. Local
        // UEFN UI probes showed Tools > Enable Python without a proven console,
        // Execute Python Script menu, interpreter init, or bridge marker.
        return false;
    }

}
