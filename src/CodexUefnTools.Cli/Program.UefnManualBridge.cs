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
    private static JsonObject BuildUefnManualBridgeActivation(JsonObject hostRuntimeDiagnostics)
    {
        var runningProcessCount = (int?)hostRuntimeDiagnostics["running_uefn_process_count"] ?? 0;
        var restartRequired = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var restartReason = ((string?)hostRuntimeDiagnostics["restart_reason"] ?? "").Trim();
        var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var logEvidence = hostRuntimeDiagnostics["editor_log_evidence"] as JsonObject;
        var logExists = (bool?)logEvidence?["exists"] == true;
        var pythonEnabled = (bool?)logEvidence?["python_enabled"] == true;
        var pythonInterpreterInitialized = (bool?)logEvidence?["python_interpreter_initialized"] == true;
        var pythonBlocked = (bool?)logEvidence?["python_disabled_or_blocked"] == true;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var pythonLifecycleDynamic = (bool?)logEvidence?["python_lifecycle_dynamic_config_logged"] == true;
        var pythonLifecycleStatic = (bool?)logEvidence?["python_lifecycle_static_config_logged"] == true;
        var pythonLifecycleEffectiveLogState = (string?)logEvidence?["python_lifecycle_effective_log_state"] ?? "not_logged";
        var pythonLifecycleStaticOverriddenByDynamic = (bool?)logEvidence?["python_lifecycle_static_overridden_by_later_dynamic_log"] == true;
        var localProjectPythonSetting = hostRuntimeDiagnostics["local_project_python_user_setting"] as JsonObject;
        var localProjectPythonEnabled = (bool?)localProjectPythonSetting?["enabled"];
        var localProjectPythonStatus = (string?)localProjectPythonSetting?["status"] ?? "";
        var pythonActivationProbe = hostRuntimeDiagnostics["python_activation_probe"] as JsonObject
            ?? new JsonObject { ["status"] = "not_evaluated" };
        var pythonActivationProbeObserved = UefnPythonActivationProbeObservedInCurrentSession(hostRuntimeDiagnostics);
        var canRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var canActivate = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);

        string status;
        string reason;
        if (canRun)
        {
            status = "available_current_session";
            reason = pythonActivationProbeObserved
                ? "The minimal UEFN Python activation probe wrote a current-session status file. The manual bridge can run in this editor session, although package-load verification still requires starting the HTTP/manual bridge and verifying assets."
                : restartRequired
                ? "Live UEFN log shows Python initialized/enabled and the target project loaded. The manual bridge command can run in this editor session even though startup/remote bridge config requires an editor restart."
                : "Live UEFN log shows Python initialized/enabled and the target project loaded. The manual bridge command can run in this editor session.";
        }
        else if (runningProcessCount <= 0)
        {
            status = "not_available_no_running_editor";
            reason = "No running UEFN editor process was found; open the configured UEFN project before using the manual bridge.";
        }
        else if (!logExists)
        {
            status = "not_proven_log_missing";
            reason = "UEFN is running, but the live editor log was unavailable, so the tool cannot prove the manual bridge can run in the current session.";
        }
        else if (!pythonEnabled || pythonBlocked)
        {
            status = "not_available_python_not_enabled";
            reason = "UEFN is running, but the live editor log does not prove Python is enabled for this session.";
        }
        else if (!targetProjectLogged)
        {
            status = "not_proven_project_context";
            reason = "UEFN is running with Python enabled, but the live editor log does not prove the configured target project is loaded.";
        }
        else if (localProjectPythonReloadRequired)
        {
            status = "not_available_local_project_python_reload_required";
            reason = string.IsNullOrWhiteSpace(restartReason)
                ? "The local Valkyrie per-project Python permission was enabled after the current UEFN process started. Reopen the configured UEFN project before expecting interpreter initialization, startup scripts, Python remote execution, or the manual verification bridge."
                : restartReason;
        }
        else if (!pythonInterpreterInitialized)
        {
            if (localProjectPythonEnabled == false)
            {
                status = "not_available_local_project_python_disabled";
                reason = "UEFN is running with stock Python settings enabled and the configured project loaded, but the local Valkyrie per-project Python toggle is disabled for this project id. The manual bridge is not expected to run until that local toggle is enabled and the project is reopened.";
            }
            else
            {
                status = "not_proven_python_interpreter_not_initialized";
                reason = pythonLifecycleStaticOverriddenByDynamic
                    ? "UEFN is running with the configured project loaded, and the log shows Engine.Python.IsPythonLifeCycleDynamic was set to 0 before UEFN later reset it to 1. Python is still only settings-level because the live editor log does not prove interpreter initialization."
                    : pythonLifecycleDynamic
                    ? "UEFN is running with Engine.Python.IsPythonLifeCycleDynamic:1, Python enabled, and the configured project loaded, but the live editor log does not prove the Python interpreter initialized. A dynamic/settings-only Python enable line is not enough to prove a manual bridge activation surface in this session."
                    : pythonLifecycleStatic || string.Equals(pythonLifecycleEffectiveLogState, "static", StringComparison.OrdinalIgnoreCase)
                    ? "UEFN is running with Engine.Python.IsPythonLifeCycleDynamic:0, Python enabled, and the configured project loaded, but the live editor log does not prove the Python interpreter initialized. A settings-only Python enable line is not enough to prove a manual bridge activation surface in this session."
                    : "UEFN is running with Python enabled and the configured project loaded, but the live editor log does not prove the Python interpreter initialized. A settings-only Python enable line is not enough to prove a manual bridge activation surface in this session.";
            }
        }
        else
        {
            status = "not_proven_current_session";
            reason = "UEFN is running, but the live evidence is not strong enough to prove the manual bridge can run in the current session.";
        }

        return new JsonObject
        {
            ["status"] = status,
            ["can_run_in_current_editor"] = canRun,
            ["can_activate_in_current_editor"] = canActivate,
            ["requires_editor_restart_for_manual_console"] = canRun || canActivate ? false : restartRequired,
            ["manual_console_restart_requirement"] = canRun || canActivate ? "not_required" : "unknown",
            ["startup_or_remote_requires_restart"] = restartRequired,
            ["startup_or_remote_restart_reason"] = restartReason,
            ["running_uefn_process_count"] = runningProcessCount,
            ["log_exists"] = logExists,
            ["python_enabled"] = pythonEnabled,
            ["python_interpreter_initialized"] = pythonInterpreterInitialized,
            ["python_activation_probe_status"] = (string?)pythonActivationProbe["status"] ?? "",
            ["python_activation_probe_observed_current_session"] = pythonActivationProbeObserved,
            ["python_activation_probe"] = pythonActivationProbe.DeepClone(),
            ["python_lifecycle_dynamic_config_logged"] = pythonLifecycleDynamic,
            ["python_lifecycle_static_config_logged"] = pythonLifecycleStatic,
            ["python_lifecycle_effective_log_state"] = pythonLifecycleEffectiveLogState,
            ["python_lifecycle_static_overridden_by_later_dynamic_log"] = pythonLifecycleStaticOverriddenByDynamic,
            ["local_project_python_enabled"] = localProjectPythonEnabled,
            ["local_project_python_status"] = localProjectPythonStatus,
            ["python_disabled_or_blocked"] = pythonBlocked,
            ["target_project_logged"] = targetProjectLogged,
            ["reason"] = reason,
            ["log_summary"] = (string?)logEvidence?["summary"] ?? ""
        };
    }

    private static DateTime? LatestRunningProcessStartUtc(JsonArray runningProcesses)
    {
        DateTime? latest = null;
        foreach (var process in runningProcesses.OfType<JsonObject>())
        {
            var value = (string?)process["start_time_utc"];
            if (string.IsNullOrWhiteSpace(value)
                || !DateTimeOffset.TryParse(value, CultureInfo.InvariantCulture, DateTimeStyles.AssumeUniversal, out var parsed))
            {
                continue;
            }
            var utc = parsed.UtcDateTime;
            if (!latest.HasValue || utc > latest.Value)
            {
                latest = utc;
            }
        }
        return latest;
    }

    private static string ResolveUefnEditorLogPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        return string.IsNullOrWhiteSpace(localAppData)
            ? ""
            : Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Logs", "UnrealEditorFortnite.log");
    }

    private static JsonObject BuildUefnEditorLogEvidence(JsonObject config, DateTime? sessionStartUtc)
    {
        var logPath = ResolveUefnEditorLogPath();
        var result = new JsonObject
        {
            ["log_path"] = logPath,
            ["exists"] = !string.IsNullOrWhiteSpace(logPath) && File.Exists(logPath),
            ["session_start_utc"] = sessionStartUtc?.ToString("O"),
            ["session_filter"] = sessionStartUtc.HasValue
                ? "lines at or after latest running UEFN process start minus 60 seconds"
                : "all available log lines",
            ["line_count_scanned"] = 0,
            ["line_count_in_scope"] = 0,
            ["python_script_plugin_mounted"] = false,
            ["python_enabled"] = false,
            ["python_enabled_via_user_settings_log"] = false,
            ["python_enabled_via_enable_command_line_log"] = false,
            ["python_enabled_via_force_command_line_log"] = false,
            ["python_interpreter_initialized"] = false,
            ["python_lifecycle_dynamic_config_logged"] = false,
            ["python_lifecycle_static_config_logged"] = false,
            ["python_lifecycle_last_logged_value"] = "",
            ["python_lifecycle_last_logged_line_number"] = null,
            ["python_lifecycle_effective_log_state"] = "not_logged",
            ["python_lifecycle_static_overridden_by_later_dynamic_log"] = false,
            ["python_lifecycle_log_sequence"] = new JsonArray(),
            ["python_disabled_or_blocked"] = false,
            ["udp_messaging_logged"] = false,
            ["udp_messaging_bridge_initialized"] = false,
            ["udp_messaging_socket_bound"] = false,
            ["unreal_message_bus_ready"] = false,
            ["verse_message_server_logged"] = false,
            ["verse_message_server_ports"] = new JsonArray(),
            ["target_project_logged"] = false,
            ["python_startup_scripts_runner_logged"] = false,
            ["startup_script_logged"] = false,
            ["init_unreal_logged"] = false,
            ["codex_bridge_logged"] = false,
            ["python_remote_execution_logged"] = false,
            ["python_remote_execution_error_logged"] = false,
            ["python_remote_execution_broadcast_failed"] = false,
            ["python_plugin_initialization_warning_logged"] = false,
            ["python_startup_script_error_logged"] = false,
            ["manual_python_command_observed"] = false,
            ["matches"] = new JsonArray()
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            result["summary"] = "UEFN editor log was not found; runtime evidence is unavailable.";
            return result;
        }

        var info = new FileInfo(logPath);
        result["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
        var expectedProject = NormalizeEvidenceText((string?)config["uefnProject"] ?? "");
        var expectedProjectName = NormalizeEvidenceText(Path.GetFileNameWithoutExtension((string?)config["uefnProject"] ?? ""));
        var expectedContentPath = NormalizeEvidenceText((string?)config["uefnContentPath"] ?? "");
        var cutoffUtc = sessionStartUtc?.AddSeconds(-60);
        var matches = (JsonArray)result["matches"]!;
        var verseMessageServerPorts = (JsonArray)result["verse_message_server_ports"]!;
        var verseMessageServerPortSet = new HashSet<int>();
        var scanned = 0;
        var inScope = 0;
        var lifecycleLogSequence = (JsonArray)result["python_lifecycle_log_sequence"]!;
        var sawStaticLifecycleLog = false;
        var staticLifecycleOverriddenByLaterDynamicLog = false;
        var lastLifecycleValue = "";
        var lastLifecycleLineNumber = 0;

        void SetFlag(string name)
        {
            result[name] = true;
        }

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 40)
            {
                return;
            }
            matches.Add(new JsonObject
            {
                ["label"] = label,
                ["line_number"] = lineNumber,
                ["text"] = Truncate(line.Trim(), 700)
            });
        }

        void RecordLifecycleLogValue(string value, string label, int lineNumber, string line)
        {
            if (string.Equals(value, "0", StringComparison.Ordinal))
            {
                sawStaticLifecycleLog = true;
            }
            if (string.Equals(value, "1", StringComparison.Ordinal) && sawStaticLifecycleLog)
            {
                staticLifecycleOverriddenByLaterDynamicLog = true;
            }
            lastLifecycleValue = value;
            lastLifecycleLineNumber = lineNumber;
            if (lifecycleLogSequence.Count < 16)
            {
                lifecycleLogSequence.Add(new JsonObject
                {
                    ["value"] = value,
                    ["label"] = label,
                    ["line_number"] = lineNumber,
                    ["text"] = Truncate(line.Trim(), 700)
                });
            }
        }

        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            string? line;
            while ((line = reader.ReadLine()) is not null)
            {
                scanned++;
                var timestampUtc = TryParseUnrealLogTimestampUtc(line);
                if (cutoffUtc.HasValue && timestampUtc.HasValue && timestampUtc.Value < cutoffUtc.Value)
                {
                    continue;
                }

                inScope++;
                var text = NormalizeEvidenceText(line);
                var isUnrealConsoleCommandEcho = text.Contains("cmd:", StringComparison.Ordinal);
                if (text.Contains("mounting engine plugin pythonscriptplugin", StringComparison.Ordinal))
                {
                    SetFlag("python_script_plugin_mounted");
                    AddMatch("python_script_plugin_mounted", scanned, line);
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && text.Contains("python enabled", StringComparison.Ordinal))
                {
                    SetFlag("python_enabled");
                    AddMatch("python_enabled", scanned, line);
                    if (text.Contains("pythonscriptpluginusersettings", StringComparison.Ordinal)
                        || text.Contains("user settings", StringComparison.Ordinal))
                    {
                        SetFlag("python_enabled_via_user_settings_log");
                        AddMatch("python_enabled_via_user_settings_log", scanned, line);
                    }
                    if (text.Contains("-enablepython", StringComparison.Ordinal)
                        || text.Contains("enablepython", StringComparison.Ordinal))
                    {
                        SetFlag("python_enabled_via_enable_command_line_log");
                        AddMatch("python_enabled_via_enable_command_line_log", scanned, line);
                    }
                    if (text.Contains("-forceenablepython", StringComparison.Ordinal)
                        || text.Contains("forceenablepython", StringComparison.Ordinal))
                    {
                        SetFlag("python_enabled_via_force_command_line_log");
                        AddMatch("python_enabled_via_force_command_line_log", scanned, line);
                    }
                }
                if (text.Contains("engine.python.ispythonlifecycledynamic:1", StringComparison.Ordinal))
                {
                    SetFlag("python_lifecycle_dynamic_config_logged");
                    AddMatch("python_lifecycle_dynamic_config_logged", scanned, line);
                    RecordLifecycleLogValue("1", "python_lifecycle_dynamic_config_logged", scanned, line);
                }
                if (text.Contains("engine.python.ispythonlifecycledynamic:0", StringComparison.Ordinal))
                {
                    SetFlag("python_lifecycle_static_config_logged");
                    AddMatch("python_lifecycle_static_config_logged", scanned, line);
                    RecordLifecycleLogValue("0", "python_lifecycle_static_config_logged", scanned, line);
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && text.Contains("using python", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    AddMatch("python_interpreter_initialized", scanned, line);
                }
                if (text.Contains("python is disabled", StringComparison.Ordinal)
                    || text.Contains("python support disabled", StringComparison.Ordinal)
                    || text.Contains("python disabled", StringComparison.Ordinal))
                {
                    SetFlag("python_disabled_or_blocked");
                    AddMatch("python_disabled_or_blocked", scanned, line);
                }
                if (text.Contains("logudpmessaging:", StringComparison.Ordinal))
                {
                    SetFlag("udp_messaging_logged");
                    if (text.Contains("initializing bridge", StringComparison.Ordinal)
                        || text.Contains("initializing udp messaging", StringComparison.Ordinal)
                        || text.Contains("udp messaging bridge", StringComparison.Ordinal))
                    {
                        SetFlag("udp_messaging_bridge_initialized");
                        SetFlag("unreal_message_bus_ready");
                        AddMatch("udp_messaging_bridge_initialized", scanned, line);
                    }
                    if ((text.Contains("socket", StringComparison.Ordinal) && text.Contains("bound", StringComparison.Ordinal))
                        || text.Contains("bound to", StringComparison.Ordinal)
                        || text.Contains("using interface", StringComparison.Ordinal))
                    {
                        SetFlag("udp_messaging_socket_bound");
                        SetFlag("unreal_message_bus_ready");
                        AddMatch("udp_messaging_socket_bound", scanned, line);
                    }
                }
                if (text.Contains("logversemessageserver:", StringComparison.Ordinal))
                {
                    SetFlag("verse_message_server_logged");
                    AddMatch("verse_message_server_logged", scanned, line);
                    var match = Regex.Match(line, @"Port:\s*(?<port>\d+)", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
                    if (!match.Success)
                    {
                        match = Regex.Match(line, @"127\.0\.0\.1:(?<port>\d+)", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
                    }
                    if (match.Success
                        && int.TryParse(match.Groups["port"].Value, NumberStyles.Integer, CultureInfo.InvariantCulture, out var port)
                        && port > 0
                        && verseMessageServerPortSet.Add(port))
                    {
                        verseMessageServerPorts.Add(port);
                    }
                }
                if ((!string.IsNullOrWhiteSpace(expectedProject) && text.Contains(expectedProject, StringComparison.Ordinal))
                    || (!string.IsNullOrWhiteSpace(expectedProjectName) && text.Contains(expectedProjectName, StringComparison.Ordinal))
                    || (!string.IsNullOrWhiteSpace(expectedContentPath) && text.Contains(expectedContentPath, StringComparison.Ordinal)))
                {
                    SetFlag("target_project_logged");
                    AddMatch("target_project_logged", scanned, line);
                }
                if (!isUnrealConsoleCommandEcho
                    && (text.Contains("running start-up script", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_startup.py entered", StringComparison.Ordinal)
                        || text.Contains("[codexuefntools] codex_uefn_verify_startup.py entered", StringComparison.Ordinal)))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("startup_script_logged");
                    AddMatch("startup_script_logged", scanned, line);
                }
                if (text.Contains("running python start-up scripts", StringComparison.Ordinal)
                    || text.Contains("python start-up scripts", StringComparison.Ordinal))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("python_startup_scripts_runner_logged");
                    AddMatch("python_startup_scripts_runner_logged", scanned, line);
                }
                if (!isUnrealConsoleCommandEcho
                    && (text.Contains("init_unreal.py entered", StringComparison.Ordinal)
                        || (text.Contains("running start-up script", StringComparison.Ordinal)
                            && text.Contains("init_unreal.py", StringComparison.Ordinal))))
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("init_unreal_logged");
                    AddMatch("init_unreal_logged", scanned, line);
                }
                var codexRuntimeMarker = !isUnrealConsoleCommandEcho
                    && (text.Contains("[codexuefntools", StringComparison.Ordinal)
                        || text.Contains("codexuefntools verification bridge", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_bridge.bootstrap", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify package start entered", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_manual.py entered", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_startup.py entered", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_python_probe.py entered", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_http_bridge", StringComparison.Ordinal)
                            && (text.Contains("started", StringComparison.Ordinal)
                                || text.Contains("listening", StringComparison.Ordinal)
                                || text.Contains("status", StringComparison.Ordinal)));
                if (codexRuntimeMarker)
                {
                    SetFlag("python_interpreter_initialized");
                    SetFlag("codex_bridge_logged");
                    AddMatch("codex_bridge_logged", scanned, line);
                }
                var remoteExecutionLine = text.Contains("logpythonremoteexecution", StringComparison.Ordinal)
                    || text.Contains("pythonremote", StringComparison.Ordinal)
                    || text.Contains("remote execution", StringComparison.Ordinal);
                if (remoteExecutionLine)
                {
                    SetFlag("python_remote_execution_logged");
                    AddMatch("python_remote_execution_logged", scanned, line);
                }
                if (remoteExecutionLine
                    && (text.Contains("error:", StringComparison.Ordinal)
                        || text.Contains(" error ", StringComparison.Ordinal)
                        || text.Contains("failed", StringComparison.Ordinal)
                        || text.Contains("will be disabled", StringComparison.Ordinal)))
                {
                    SetFlag("python_remote_execution_error_logged");
                    AddMatch("python_remote_execution_error_logged", scanned, line);
                }
                if (text.Contains("failed to open remote execution broadcast channel", StringComparison.Ordinal)
                    || text.Contains("failed to parse multicast group endpoint", StringComparison.Ordinal)
                    || text.Contains("failed to parse multicast bind address", StringComparison.Ordinal))
                {
                    SetFlag("python_remote_execution_error_logged");
                    SetFlag("python_remote_execution_broadcast_failed");
                    AddMatch("python_remote_execution_broadcast_failed", scanned, line);
                }
                if (text.Contains("attempt to execute python command before pythonscriptplugin is initialized", StringComparison.Ordinal))
                {
                    SetFlag("python_plugin_initialization_warning_logged");
                    AddMatch("python_plugin_initialization_warning_logged", scanned, line);
                }
                if ((text.Contains("error:", StringComparison.Ordinal)
                        || text.Contains("warning:", StringComparison.Ordinal)
                        || text.Contains("failed", StringComparison.Ordinal))
                    && (text.Contains("startup script", StringComparison.Ordinal)
                        || text.Contains("init_unreal.py", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_startup", StringComparison.Ordinal)
                        || text.Contains("codex_uefn", StringComparison.Ordinal)))
                {
                    SetFlag("python_startup_script_error_logged");
                    AddMatch("python_startup_script_error_logged", scanned, line);
                }
                if (text.Contains("executing python", StringComparison.Ordinal)
                    || text.Contains("logpython: display: py ", StringComparison.Ordinal)
                    || text.Contains(" py \"", StringComparison.Ordinal))
                {
                    SetFlag("manual_python_command_observed");
                    AddMatch("manual_python_command_observed", scanned, line);
                }
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }

        result["line_count_scanned"] = scanned;
        result["line_count_in_scope"] = inScope;
        result["python_lifecycle_last_logged_value"] = lastLifecycleValue;
        result["python_lifecycle_last_logged_line_number"] = lastLifecycleLineNumber > 0 ? lastLifecycleLineNumber : null;
        result["python_lifecycle_effective_log_state"] = lastLifecycleValue switch
        {
            "0" => "static",
            "1" => "dynamic",
            _ => "not_logged"
        };
        result["python_lifecycle_static_overridden_by_later_dynamic_log"] = staticLifecycleOverriddenByLaterDynamicLog;
        result["summary"] = BuildUefnEditorLogEvidenceSummary(result);
        return result;
    }

    private static string BuildUefnEditorLogEvidenceSummary(JsonObject evidence)
    {
        var exists = (bool?)evidence["exists"] == true;
        if (!exists)
        {
            return "UEFN editor log is missing.";
        }
        var pythonEnabled = (bool?)evidence["python_enabled"] == true;
        var pythonInterpreterInitialized = (bool?)evidence["python_interpreter_initialized"] == true;
        var pythonLifecycleDynamic = (bool?)evidence["python_lifecycle_dynamic_config_logged"] == true;
        var pythonLifecycleStatic = (bool?)evidence["python_lifecycle_static_config_logged"] == true;
        var pythonLifecycleLast = (string?)evidence["python_lifecycle_effective_log_state"] ?? "not_logged";
        var pythonLifecycleStaticOverriddenByDynamic = (bool?)evidence["python_lifecycle_static_overridden_by_later_dynamic_log"] == true;
        var startupLogged = (bool?)evidence["startup_script_logged"] == true
            || (bool?)evidence["init_unreal_logged"] == true
            || (bool?)evidence["codex_bridge_logged"] == true;
        var startupRunnerLogged = (bool?)evidence["python_startup_scripts_runner_logged"] == true;
        var remoteLogged = (bool?)evidence["python_remote_execution_logged"] == true;
        var remoteErrorLogged = (bool?)evidence["python_remote_execution_error_logged"] == true;
        var broadcastFailed = (bool?)evidence["python_remote_execution_broadcast_failed"] == true;
        var pythonInitWarning = (bool?)evidence["python_plugin_initialization_warning_logged"] == true;
        var messageBusReady = (bool?)evidence["unreal_message_bus_ready"] == true;
        var verseMessageServerLogged = (bool?)evidence["verse_message_server_logged"] == true;
        if (broadcastFailed)
        {
            return "UEFN log shows Python remote execution attempted to initialize, but its broadcast channel failed; remote execution is not a usable activation surface in this session.";
        }
        if (pythonInitWarning)
        {
            return "UEFN log shows a Python command was attempted before PythonScriptPlugin initialization; this is not a usable bridge activation.";
        }
        if (remoteLogged && remoteErrorLogged)
        {
            return "UEFN log shows Python remote-execution logging with errors; remote execution is not proven usable for this session.";
        }
        if (pythonEnabled && !pythonInterpreterInitialized && !startupLogged && !remoteLogged)
        {
            if (pythonLifecycleStaticOverriddenByDynamic)
            {
                return "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic was set to 0 and then later reset to 1, plus the Python setting enabled, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.";
            }
            if (pythonLifecycleDynamic)
            {
                return messageBusReady
                    ? verseMessageServerLogged
                        ? "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:1, the Python setting enabled, UdpMessaging active, and the Verse message server active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                        : "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:1, the Python setting enabled, and UdpMessaging active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                    : "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:1 and the Python setting enabled for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.";
            }
            if (pythonLifecycleStatic || string.Equals(pythonLifecycleLast, "static", StringComparison.OrdinalIgnoreCase))
            {
                return messageBusReady
                    ? verseMessageServerLogged
                        ? "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:0, the Python setting enabled, UdpMessaging active, and the Verse message server active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                        : "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:0, the Python setting enabled, and UdpMessaging active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                    : "UEFN log shows Engine.Python.IsPythonLifeCycleDynamic:0 and the Python setting enabled for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.";
            }
            return messageBusReady
                ? verseMessageServerLogged
                    ? "UEFN log shows the Python setting enabled, UdpMessaging active, and the Verse message server active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                    : "UEFN log shows the Python setting enabled and UdpMessaging active for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry."
                : "UEFN log shows the Python setting enabled for this session, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.";
        }
        if (pythonInterpreterInitialized && !startupLogged && !startupRunnerLogged && !remoteLogged)
        {
            return "UEFN log shows the Python interpreter initialized, but no Python startup runner, Codex bridge marker, or Python remote-execution log entry.";
        }
        if (pythonEnabled && !startupLogged && !remoteLogged)
        {
            return messageBusReady
                ? "UEFN log shows Python enabled and UdpMessaging active for this session, but no Codex startup/init bridge marker and no Python remote-execution log entry."
                : "UEFN log shows Python enabled for this session, but no Codex startup/init bridge marker and no Python remote-execution log entry.";
        }
        if (pythonEnabled && startupLogged)
        {
            return "UEFN log shows Python enabled and at least one Codex startup/init bridge marker.";
        }
        if (pythonEnabled && remoteLogged)
        {
            return "UEFN log shows Python enabled and Python remote-execution logging.";
        }
        return "UEFN log evidence did not prove that Python startup scripts or remote execution ran.";
    }

    private static string NormalizeEvidenceText(string value)
        => value.Replace('\\', '/').ToLowerInvariant();

    private static string Truncate(string value, int maxLength)
        => value.Length <= maxLength ? value : value[..Math.Max(0, maxLength)] + "...";

    private static DateTime? TryParseUnrealLogTimestampUtc(string line)
    {
        var start = line.IndexOf('[', StringComparison.Ordinal);
        var end = start >= 0 ? line.IndexOf(']', start + 1) : -1;
        if (start < 0 || end <= start)
        {
            return null;
        }
        var stamp = line.Substring(start + 1, end - start - 1);
        var colon = stamp.LastIndexOf(':');
        if (colon > 0)
        {
            stamp = stamp[..colon];
        }
        return DateTime.TryParseExact(
            stamp,
            "yyyy.MM.dd-HH.mm.ss",
            CultureInfo.InvariantCulture,
            DateTimeStyles.AssumeUniversal | DateTimeStyles.AdjustToUniversal,
            out var parsed)
            ? parsed
            : null;
    }

    private static JsonArray BuildRunningProcessDiagnosticsByExecutableName(string executable, DateTime? remoteConfigLastWriteUtc, DateTime? startupReloadCutoffUtc = null)
    {
        var processName = Path.GetFileNameWithoutExtension(executable);
        var processes = new JsonArray();
        if (string.IsNullOrWhiteSpace(processName))
        {
            return processes;
        }

        try
        {
            foreach (var process in Process.GetProcessesByName(processName))
            {
                using (process)
                {
                    var item = new JsonObject
                    {
                        ["process_id"] = process.Id,
                        ["process_name"] = process.ProcessName,
                        ["expected_executable_name"] = Path.GetFileName(executable)
                    };

                    try
                    {
                        var startTimeUtc = process.StartTime.ToUniversalTime();
                        item["start_time_utc"] = startTimeUtc.ToString("O");
                        if (remoteConfigLastWriteUtc.HasValue)
                        {
                            item["started_before_remote_execution_config"] = startTimeUtc < remoteConfigLastWriteUtc.Value;
                        }
                        if (startupReloadCutoffUtc.HasValue)
                        {
                            item["started_before_latest_uefn_python_bridge_config"] = startTimeUtc < startupReloadCutoffUtc.Value;
                        }
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["start_time_unavailable"] = ex.GetType().Name;
                    }

                    try
                    {
                        item["responding"] = process.Responding;
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["responding_unavailable"] = ex.GetType().Name;
                    }

                    try
                    {
                        item["main_window_title"] = process.MainWindowTitle;
                    }
                    catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                    {
                        item["main_window_title_unavailable"] = ex.GetType().Name;
                    }

                    var commandLineProbe = TryReadWindowsProcessCommandLine(process.Id);
                    item["command_line_available"] = !string.IsNullOrWhiteSpace(commandLineProbe.CommandLine);
                    if (!string.IsNullOrWhiteSpace(commandLineProbe.CommandLine))
                    {
                        var hasMessaging = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-messaging");
                        var hasEnablePython = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-EnablePython");
                        var hasForceEnablePython = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-ForceEnablePython");
                        var hasDisablePython = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-DisablePython");
                        var hasExecutePythonScript = CommandLineContainsSwitch(commandLineProbe.CommandLine, "-ExecutePythonScript");
                        item["command_line"] = commandLineProbe.CommandLine;
                        item["messaging_arg_present"] = hasMessaging;
                        item["enable_python_arg_present"] = hasEnablePython;
                        item["force_enable_python_arg_present"] = hasForceEnablePython;
                        item["disable_python_arg_present"] = hasDisablePython;
                        item["execute_python_script_arg_present"] = hasExecutePythonScript;
                        item["remote_execution_message_bus_prerequisite"] = new JsonObject
                        {
                            ["status"] = hasMessaging ? "message_bus_arg_present" : "message_bus_arg_missing",
                            ["required_argument"] = "-messaging",
                            ["reason"] = hasMessaging
                                ? "The running editor was launched with the Unreal message bus argument used by Epic Python remote execution discovery."
                                : "The running editor command line does not include -messaging, so Python remote execution discovery may find zero nodes even when Python is enabled."
                        };
                    }
                    else
                    {
                        item["messaging_arg_present"] = null;
                        item["enable_python_arg_present"] = null;
                        item["force_enable_python_arg_present"] = null;
                        item["disable_python_arg_present"] = null;
                        item["execute_python_script_arg_present"] = null;
                        item["command_line_unavailable_reason"] = commandLineProbe.Error ?? "empty";
                        item["remote_execution_message_bus_prerequisite"] = new JsonObject
                        {
                            ["status"] = "unknown_command_line_unavailable",
                            ["required_argument"] = "-messaging",
                            ["reason"] = "The process command line could not be read, so the tool cannot prove whether Unreal message bus discovery was enabled for this editor session."
                        };
                    }

                    processes.Add(item);
                }
            }
        }
        catch
        {
            // Best effort diagnostics. Verification still reports its own bridge result.
        }

        return processes;
    }

    private static ProcessCommandLineProbe TryReadWindowsProcessCommandLine(int processId)
    {
        if (!OperatingSystem.IsWindows())
        {
            return new ProcessCommandLineProbe(null, "not_windows");
        }

        try
        {
            var script = $"$p = Get-CimInstance Win32_Process -Filter \"ProcessId = {processId}\"; if ($null -ne $p) {{ $p.CommandLine }}";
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
                return new ProcessCommandLineProbe(null, "start_failed");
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
                return new ProcessCommandLineProbe(null, "timeout");
            }

            var output = process.StandardOutput.ReadToEnd().Trim();
            var error = process.StandardError.ReadToEnd().Trim();
            if (process.ExitCode != 0)
            {
                return new ProcessCommandLineProbe(null, string.IsNullOrWhiteSpace(error) ? $"exit_{process.ExitCode}" : error);
            }

            return string.IsNullOrWhiteSpace(output)
                ? new ProcessCommandLineProbe(null, "empty")
                : new ProcessCommandLineProbe(output, null);
        }
        catch (Exception ex)
        {
            return new ProcessCommandLineProbe(null, $"{ex.GetType().Name}: {ex.Message}");
        }
    }

    private static bool CommandLineContainsSwitch(string? commandLine, string switchName)
    {
        if (string.IsNullOrWhiteSpace(commandLine) || string.IsNullOrWhiteSpace(switchName))
        {
            return false;
        }

        var index = 0;
        while ((index = commandLine.IndexOf(switchName, index, StringComparison.OrdinalIgnoreCase)) >= 0)
        {
            var before = index == 0
                || char.IsWhiteSpace(commandLine[index - 1])
                || commandLine[index - 1] is '"' or '\'';
            var afterIndex = index + switchName.Length;
            var after = afterIndex >= commandLine.Length
                || char.IsWhiteSpace(commandLine[afterIndex])
                || commandLine[afterIndex] is '=' or ':' or '"' or '\'';
            if (before && after)
            {
                return true;
            }
            index += switchName.Length;
        }

        return false;
    }

    private static JsonArray BuildUefnPythonSyntaxChecks(JsonObject config, IReadOnlyList<(string Label, string ScriptPath)> scripts)
    {
        var checks = new JsonArray();
        foreach (var script in scripts)
        {
            checks.Add(RunUefnPythonSyntaxCheck(config, script.ScriptPath, script.Label));
        }
        return checks;
    }

    private static JsonObject RunUefnPythonSyntaxCheck(JsonObject config, string scriptPath, string label)
    {
        string pythonExe;
        try
        {
            pythonExe = ResolveUefnPythonExe(config);
        }
        catch (Exception ex)
        {
            return new JsonObject
            {
                ["label"] = label,
                ["status"] = "failed",
                ["passed"] = false,
                ["script_path"] = scriptPath,
                ["script_exists"] = File.Exists(scriptPath),
                ["error"] = ex.Message
            };
        }

        var logPath = Path.Combine(StateRoot(), "logs", $"UefnPythonSyntaxCheck-{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}.log");
        var output = new StringBuilder();
        var timedOut = false;
        var exitCode = -1;
        var scriptExists = File.Exists(scriptPath);
        if (!scriptExists)
        {
            return new JsonObject
            {
                ["label"] = label,
                ["status"] = "failed",
                ["passed"] = false,
                ["python_executable"] = pythonExe,
                ["script_path"] = scriptPath,
                ["script_exists"] = false,
                ["log_path"] = logPath
            };
        }

        try
        {
            var psi = new ProcessStartInfo(pythonExe)
            {
                WorkingDirectory = WorkspaceRoot(),
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true
            };
            psi.ArgumentList.Add("-B");
            psi.ArgumentList.Add("-c");
            psi.ArgumentList.Add("import pathlib, sys; compile(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8-sig'), sys.argv[1], 'exec')");
            psi.ArgumentList.Add(scriptPath);

            using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {pythonExe}");
            process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
            process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
            process.BeginOutputReadLine();
            process.BeginErrorReadLine();
            if (!process.WaitForExit(TimeSpan.FromSeconds(30)))
            {
                timedOut = true;
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup after a syntax-check timeout.
                }
            }
            else
            {
                process.WaitForExit();
                exitCode = process.ExitCode;
            }
        }
        catch (Exception ex)
        {
            output.AppendLine(ex.ToString());
        }

        Directory.CreateDirectory(Path.GetDirectoryName(logPath) ?? StateRoot());
        File.WriteAllText(logPath, output.ToString(), Encoding.UTF8);
        var passed = !timedOut && exitCode == 0;
        var check = new JsonObject
        {
            ["label"] = label,
            ["status"] = passed ? "passed" : "failed",
            ["passed"] = passed,
            ["python_executable"] = pythonExe,
            ["script_path"] = scriptPath,
            ["script_exists"] = scriptExists,
            ["exit_code"] = exitCode,
            ["timed_out"] = timedOut,
            ["log_path"] = logPath
        };
        var text = output.ToString().Trim();
        if (!string.IsNullOrWhiteSpace(text))
        {
            check["output_tail"] = LastChars(text, 4000);
        }
        return check;
    }

    private static bool PythonSyntaxChecksPassed(JsonArray checks)
        => checks.OfType<JsonObject>().All(PythonSyntaxCheckPassed);

    private static bool PythonSyntaxCheckPassed(JsonObject check)
        => (bool?)check["passed"] == true
           && string.Equals((string?)check["status"], "passed", StringComparison.OrdinalIgnoreCase);

    private static string LastChars(string value, int maxChars)
    {
        if (string.IsNullOrEmpty(value) || value.Length <= maxChars)
        {
            return value;
        }
        return value[^maxChars..];
    }

    private static void UpsertIniSection(string path, string section, IReadOnlyList<(string Key, string Value)> values)
    {
        var lines = File.Exists(path)
            ? File.ReadAllLines(path, Encoding.UTF8).ToList()
            : [];
        var valueLines = values.Select(value => $"{value.Key}={value.Value}").ToList();
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        if (sectionIndex < 0)
        {
            if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
            {
                lines.Add("");
            }
            lines.Add(section);
            lines.AddRange(valueLines);
            WriteAllLinesIfChanged(path, lines);
            return;
        }

        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        var changed = false;
        var insertionIndex = sectionIndex + 1;
        foreach (var value in values)
        {
            var expectedLine = $"{value.Key}={value.Value}";
            var matchingIndexes = Enumerable.Range(sectionIndex + 1, endIndex - sectionIndex - 1)
                .Where(index => string.Equals(GetIniKey(lines[index]), value.Key, StringComparison.OrdinalIgnoreCase))
                .ToList();
            if (matchingIndexes.Count == 0)
            {
                lines.Insert(insertionIndex, expectedLine);
                insertionIndex++;
                endIndex++;
                changed = true;
                continue;
            }

            var firstIndex = matchingIndexes[0];
            if (!string.Equals(lines[firstIndex].Trim(), expectedLine, StringComparison.OrdinalIgnoreCase))
            {
                lines[firstIndex] = expectedLine;
                changed = true;
            }

            for (var i = matchingIndexes.Count - 1; i >= 1; i--)
            {
                lines.RemoveAt(matchingIndexes[i]);
                endIndex--;
                changed = true;
            }
        }

        if (changed)
        {
            WriteAllLinesIfChanged(path, lines);
        }
    }

    private static void UpsertIniArrayValue(string path, string section, string key, string value)
    {
        var lines = File.Exists(path)
            ? File.ReadAllLines(path, Encoding.UTF8).ToList()
            : [];
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        if (sectionIndex < 0)
        {
            if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
            {
                lines.Add("");
            }
            lines.Add(section);
            lines.Add($"{key}={value}");
            WriteAllLinesIfChanged(path, lines);
            return;
        }

        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        var lineToAdd = $"{key}={value}";
        var matchingIndexes = Enumerable.Range(sectionIndex + 1, endIndex - sectionIndex - 1)
            .Where(index => string.Equals(lines[index].Trim(), lineToAdd, StringComparison.OrdinalIgnoreCase))
            .ToList();
        for (var i = matchingIndexes.Count - 1; i >= 1; i--)
        {
            lines.RemoveAt(matchingIndexes[i]);
            endIndex--;
        }
        if (matchingIndexes.Count == 0)
        {
            lines.Insert(sectionIndex + 1, lineToAdd);
        }
        if (matchingIndexes.Count != 1)
        {
            WriteAllLinesIfChanged(path, lines);
        }
    }

    private static void RemoveIniArrayValue(string path, string section, string key, string value)
    {
        if (!File.Exists(path))
        {
            return;
        }

        var lines = File.ReadAllLines(path, Encoding.UTF8).ToList();
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        if (sectionIndex < 0)
        {
            return;
        }

        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        var lineToRemove = $"{key}={value}";
        var removed = false;
        for (var index = endIndex - 1; index > sectionIndex; index--)
        {
            if (string.Equals(lines[index].Trim(), lineToRemove, StringComparison.OrdinalIgnoreCase))
            {
                lines.RemoveAt(index);
                removed = true;
            }
        }

        if (removed)
        {
            WriteAllLinesIfChanged(path, lines);
        }
    }

    private static void WriteAllLinesIfChanged(string path, IReadOnlyList<string> lines)
    {
        var text = string.Join(Environment.NewLine, lines) + Environment.NewLine;
        if (File.Exists(path) && string.Equals(File.ReadAllText(path, Encoding.UTF8), text, StringComparison.Ordinal))
        {
            return;
        }
        File.WriteAllText(path, text, Encoding.UTF8);
    }

    private static string ToUnrealConfigPath(string path)
        => Path.GetFullPath(path).Replace('\\', '/');

    private static string BuildUefnManualBridgeStartCommand(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = string.IsNullOrWhiteSpace(contentPath)
            ? "<UEFN Content>/Python"
            : ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
        var escapedPythonDir = pythonDir.Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"import os, sys; os.environ[\"CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE\"] = \"manual_console\"; sys.path.insert(0, r\"{escapedPythonDir}\"); import codex_uefn_verify_bridge; codex_uefn_verify_bridge.bootstrap(\"manual_console\")";
    }

    private static string BuildUefnManualBridgeScriptPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_manual.py");
    }

    private static string BuildUefnManualBridgePythonConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnManualBridgeScriptPath(config);
        if (string.IsNullOrWhiteSpace(scriptPath))
        {
            return BuildUefnManualBridgeStartCommand(config);
        }

        var escapedScriptPath = ToUnrealConfigPath(scriptPath).Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"exec(open(r\"{escapedScriptPath}\", \"r\", encoding=\"utf-8\").read())";
    }

    private static string BuildUefnManualBridgeUnrealConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnManualBridgeScriptPath(config);
        var unrealScriptPath = string.IsNullOrWhiteSpace(scriptPath)
            ? "<UEFN Content>/Python/codex_uefn_verify_manual.py"
            : ToUnrealConfigPath(scriptPath);
        return $"py \"{unrealScriptPath.Replace("\"", "\\\"", StringComparison.Ordinal)}\"";
    }

    private static string BuildUefnPythonActivationProbeScriptPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_python_probe.py");
    }

    private static string BuildUefnPythonActivationProbeStatusPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_python_probe_status.json");
    }

    private static string BuildUefnPythonActivationProbePythonConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        if (string.IsNullOrWhiteSpace(scriptPath))
        {
            return "";
        }

        var escapedScriptPath = ToUnrealConfigPath(scriptPath).Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"exec(open(r\"{escapedScriptPath}\", \"r\", encoding=\"utf-8\").read())";
    }

    private static string BuildUefnPythonActivationProbeUnrealConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnPythonActivationProbeScriptPath(config);
        var unrealScriptPath = string.IsNullOrWhiteSpace(scriptPath)
            ? "<UEFN Content>/Python/codex_uefn_python_probe.py"
            : ToUnrealConfigPath(scriptPath);
        return $"py \"{unrealScriptPath.Replace("\"", "\\\"", StringComparison.Ordinal)}\"";
    }

    private static string BuildUefnBridgePackageInitPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify", "__init__.py");
    }

    private static string BuildUefnPackageBridgePythonConsoleCommand(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = string.IsNullOrWhiteSpace(contentPath)
            ? "<UEFN Content>/Python"
            : ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
        var escapedPythonDir = pythonDir.Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"import sys; p=r\"{escapedPythonDir}\"; sys.path.insert(0,p) if p not in sys.path else None; import codex_uefn_verify as cv; cv.register()";
    }

    private static string BuildUefnHttpBridgeScriptPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge.py");
    }

    private static string BuildUefnHttpBridgeStatusPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        return string.IsNullOrWhiteSpace(contentPath)
            ? ""
            : Path.Combine(contentPath, "Python", "codex_uefn_verify_http_bridge_status.json");
    }

    private static string BuildUefnHttpBridgeStartCommand(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = string.IsNullOrWhiteSpace(contentPath)
            ? "<UEFN Content>/Python"
            : ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
        var escapedPythonDir = pythonDir.Replace("\"", "\\\"", StringComparison.Ordinal);
        return $"import sys; p=r\"{escapedPythonDir}\"; sys.path.insert(0,p) if p not in sys.path else None; import codex_uefn_verify_http_bridge as b; b.start(); b.status()";
    }

    private static string BuildUefnHttpBridgePythonConsoleCommand(JsonObject config)
        => BuildUefnHttpBridgeStartCommand(config);

    private static string BuildUefnHttpBridgeUnrealConsoleCommand(JsonObject config)
    {
        var scriptPath = BuildUefnHttpBridgeScriptPath(config);
        var unrealScriptPath = string.IsNullOrWhiteSpace(scriptPath)
            ? "<UEFN Content>/Python/codex_uefn_verify_http_bridge.py"
            : ToUnrealConfigPath(scriptPath);
        return $"py \"{unrealScriptPath.Replace("\"", "\\\"", StringComparison.Ordinal)}\"";
    }

    private static JsonObject BuildUefnBridgeOperatorActivationGuidance(JsonObject config)
    {
        var pythonDir = (string?)config["uefnContentPath"] is { Length: > 0 } contentPath
            ? ToUnrealConfigPath(Path.Combine(contentPath, "Python"))
            : "<UEFN Content>/Python";

        return new JsonObject
        {
            ["purpose"] = "Prevent false UEFN bridge activation attempts by separating Python-console commands from UE/Cmd console commands.",
            ["required_runtime_mode"] = "live_loaded_uefn_editor_python_bridge",
            ["python_console_input_mode_required"] = true,
            ["python_console_input_mode"] = "Output Log or console executor must be switched to Python mode before running *PythonConsoleCommand values.",
            ["cmd_console_input_mode"] = "Use only *UnrealConsoleCommand values in the default Cmd/UE console mode; prior Cmd-mode UI paste attempts are not evidence that Python-mode commands failed.",
            ["tools_enable_python_is_sufficient"] = false,
            ["visible_output_log_is_sufficient"] = false,
            ["settings_level_python_is_sufficient"] = false,
            ["probe_is_full_package_load_verification"] = false,
            ["python_activation_probe_python_console_command"] = BuildUefnPythonActivationProbePythonConsoleCommand(config),
            ["python_activation_probe_unreal_console_command"] = BuildUefnPythonActivationProbeUnrealConsoleCommand(config),
            ["python_activation_probe_status_path"] = BuildUefnPythonActivationProbeStatusPath(config),
            ["success_requires"] = new JsonArray
            {
                "Python interpreter initialization evidence in the live UEFN log",
                "a running Codex HTTP bridge listener or Codex bridge status file",
                "a completed matching pending bridge report",
                "or a UEFN-owned Python remote-execution node/socket"
            },
            ["preferred_activation_sequence"] = new JsonArray
            {
                "Open the configured UEFN project normally.",
                "Open Output Log or another in-editor Python command surface.",
                "Run pythonActivationProbePythonConsoleCommand first when the command surface is uncertain; a current-session probe status proves Python input reached the editor before the full bridge is attempted.",
                "If an executor dropdown is present, select Python before pasting httpBridgePythonConsoleCommand or packageBridgePythonConsoleCommand.",
                "If the surface is the default Cmd/UE console, paste httpBridgeUnrealConsoleCommand or manualBridgeUnrealConsoleCommand instead.",
                "Rerun uefn-readiness, then verify-uefn --runtime http-bridge or pending-status."
            },
            ["content_python_path"] = pythonDir,
            ["notes"] = new JsonArray
            {
                "Working open-source UEFN bridge projects use a live in-editor Python/package/import surface; they do not bypass interpreter initialization.",
                "A checked Tools > Enable Python menu item is treated as settings-level evidence only until one of the success signals appears.",
                "Do not repeat fresh UEFN launch, commandlet, editor-script, or ExecCmds probes as production verification paths without explicit diagnostic opt-in."
            }
        };
    }

    private static bool IsIniSectionHeader(string line)
    {
        var trimmed = line.Trim();
        return trimmed.StartsWith("[", StringComparison.Ordinal) && trimmed.EndsWith("]", StringComparison.Ordinal);
    }

    private static string GetIniKey(string line)
    {
        var trimmed = line.Trim();
        if (trimmed.StartsWith("#", StringComparison.Ordinal) || trimmed.StartsWith(";", StringComparison.Ordinal))
        {
            return "";
        }
        var equalsIndex = trimmed.IndexOf('=');
        return equalsIndex <= 0 ? "" : trimmed[..equalsIndex].Trim();
    }

}
