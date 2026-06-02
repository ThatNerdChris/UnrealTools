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
    private static int RunLiveEditorAuthoringWithFreshValidation(Dictionary<string, List<string>> options, JsonObject request, string assetPath)
    {
        var authorExit = RunLiveEditorAuthoring(options, request);
        if (authorExit != 0)
        {
            return authorExit;
        }

        var validationRequest = BaseRequest(options);
        validationRequest["assets"] = new JsonArray(JsonValue.Create(assetPath));
        var validationExit = RunLiveEditorValidation(options, validationRequest);
        if (validationExit != 0)
        {
            Console.Error.WriteLine($"Fresh validation failed for live-editor authored asset: {assetPath}");
        }
        return validationExit;
    }

    private static int RunLiveEditorAuthoringWithCommandletReloadGate(
        Dictionary<string, List<string>> options,
        JsonObject request,
        string assetPath,
        string failureMessage)
    {
        var liveExit = RunLiveEditorAuthoringWithFreshValidation(options, request, assetPath);
        if (liveExit != 0)
        {
            return liveExit;
        }

        var validationRequest = BaseRequest(options);
        validationRequest["assets"] = new JsonArray(JsonValue.Create(assetPath));
        var commandletExit = RunCommandletMode("Validate", options, validationRequest);
        if (commandletExit != 0)
        {
            Console.Error.WriteLine(failureMessage);
        }
        return commandletExit;
    }

    private static int RunLiveEditorAuthoring(Dictionary<string, List<string>> options, JsonObject request)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"LiveEditorAuthor-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"LiveEditorAuthor-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"LiveEditorAuthor-{id}.py");
        request["authoring_runtime"] = "live_unreal_editor_python";
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildLiveEditorAuthoringPython(requestPath, reportPath), Encoding.UTF8);

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var exit = RunUnrealEditorPython(config, scriptPath, isUefn: false, timeoutSeconds);
        if (File.Exists(reportPath))
        {
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            if (!string.Equals((string?)report?["status"], "completed", StringComparison.OrdinalIgnoreCase))
            {
                return 1;
            }
        }
        else if (exit == 0)
        {
            Console.Error.WriteLine($"Live editor authoring did not write a report: {reportPath}");
            return 1;
        }
        return exit;
    }

    private static int RunLiveEditorValidation(Dictionary<string, List<string>> options, JsonObject request)
        => RunLiveEditorValidationReport(options, request).ExitCode;

    private static ToolReportRun RunLiveEditorValidationReport(Dictionary<string, List<string>> options, JsonObject request)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"LiveEditorValidate-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"LiveEditorValidate-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"LiveEditorValidate-{id}.py");
        request["validation_runtime"] = "live_unreal_editor_python";
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildLiveEditorValidationPython(requestPath, reportPath), Encoding.UTF8);

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var exit = RunUnrealEditorPython(config, scriptPath, isUefn: false, timeoutSeconds);
        if (File.Exists(reportPath))
        {
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            var normalizedExit = string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
            return new ToolReportRun(normalizedExit, requestPath, reportPath, scriptPath, report);
        }
        if (exit == 0)
        {
            Console.Error.WriteLine($"Live editor validation did not write a report: {reportPath}");
            return new ToolReportRun(1, requestPath, reportPath, scriptPath, null);
        }
        return new ToolReportRun(exit, requestPath, reportPath, scriptPath, null);
    }

    private static int RunLiveEditorObservation(Dictionary<string, List<string>> options, JsonObject request)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"LiveEditorObserve-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"LiveEditorObserve-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"LiveEditorObserve-{id}.py");
        var enableAudioPlayback = Has(options, "enable-audio-playback");
        request["observation_runtime"] = "live_unreal_editor_python";
        request["validation_runtime"] = "live_unreal_editor_python";
        request["enable_audio_playback"] = enableAudioPlayback;
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildLiveEditorObservationPython(requestPath, reportPath), Encoding.UTF8);

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var exit = RunUnrealEditorPython(config, scriptPath, isUefn: false, timeoutSeconds, enableAudioPlayback: enableAudioPlayback);
        if (File.Exists(reportPath))
        {
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            if (string.Equals((string?)report?["status"], "failed", StringComparison.OrdinalIgnoreCase))
            {
                return 1;
            }
        }
        else if (exit == 0)
        {
            Console.Error.WriteLine($"Live editor observation did not write a report: {reportPath}");
            return 1;
        }
        return exit;
    }

    private static int Ue5EditorInspect(Dictionary<string, List<string>> options)
    {
        var assetPaths = GetMany(options, "asset")
            .Concat(GetMany(options, "path"))
            .Where(value => !string.IsNullOrWhiteSpace(value))
            .Select(value => value.Trim())
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();
        if (assetPaths.Count == 0)
        {
            return Fail("--asset is required and must be a /Game/... asset path.");
        }
        foreach (var assetPath in assetPaths)
        {
            if (!IsGameAssetPath(assetPath))
            {
                return Fail($"Invalid asset path for --asset: {assetPath}. Expected /Game/...");
            }
        }

        var config = LoadConfig();
        var project = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        if (!File.Exists(project))
        {
            return Fail($"UE5 project not found: {project}");
        }

        var editorExe = ResolveUnrealEditorExe(config);
        if (!File.Exists(editorExe))
        {
            return Fail($"UnrealEditor.exe not found: {editorExe}");
        }

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var observationDir = Path.Combine(StateRoot(), "observations", $"Ue5EditorInspect-{id}");
        Directory.CreateDirectory(observationDir);
        var requestPath = Path.Combine(StateRoot(), "requests", $"Ue5EditorInspect-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"Ue5EditorInspect-{id}.json");
        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "300", "--timeout-seconds");

        var bridgeConfig = EnsureUe5EditorInspectionBridge(project);
        var requestAssets = new JsonArray();
        foreach (var assetPath in assetPaths)
        {
            requestAssets.Add(JsonValue.Create(assetPath));
        }

        var request = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_editor_inspect",
            ["id"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["project"] = Path.GetFullPath(project),
            ["assets"] = requestAssets,
            ["reportPath"] = reportPath,
            ["observationDir"] = observationDir,
            ["takeScreenshot"] = !Has(options, "no-screenshot"),
            ["syncContentBrowser"] = !Has(options, "no-sync"),
            ["openAssetEditors"] = !Has(options, "no-open"),
            ["arrangePreviewActors"] = !Has(options, "no-preview-actors"),
            ["bridge"] = bridgeConfig.DeepClone()
        };
        SaveJson(requestPath, request);

        var pendingRequestPath = WriteUe5EditorInspectionPendingRequest(project, requestPath);
        var hostDispatch = new JsonObject
        {
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["pendingRequestPath"] = pendingRequestPath,
            ["configuredBridge"] = bridgeConfig.DeepClone()
        };

        var remoteDispatch = Has(options, "no-remote")
            ? new JsonObject
            {
                ["attempted"] = false,
                ["status"] = "skipped_by_option"
            }
            : TryRunUe5RemoteInspection(config, bridgeConfig, requestPath, id);
        hostDispatch["remoteDispatch"] = remoteDispatch.DeepClone();

        var remoteSent = string.Equals((string?)remoteDispatch["status"], "command_sent", StringComparison.OrdinalIgnoreCase);
        if (!remoteSent)
        {
            var runningEditors = FindRunningUe5EditorProcesses(editorExe, project);
            hostDispatch["runningEditorProcessesBeforeLaunch"] = BuildUe5EditorProcessReport(runningEditors);

            if (runningEditors.Count > 0)
            {
                if (!Has(options, "restart-editor"))
                {
                    var failure = BuildUe5EditorInspectionHostFailure(
                        "running_editor_not_remote_enabled",
                        "A matching Unreal Editor process is already open, but Python remote execution did not accept the inspection request. Re-run with --restart-editor to close that instance gracefully and reopen it with the persistent bridge.",
                        requestPath,
                        reportPath,
                        hostDispatch);
                    SaveJson(reportPath, failure);
                    return Fail($"UE5 editor inspection is queued but the current editor is not controllable. Report: {reportPath}");
                }

                var closeResult = CloseRunningUe5EditorsForInspection(runningEditors, timeoutSeconds: 60);
                hostDispatch["restartEditorCloseResult"] = closeResult.DeepClone();
                if ((int?)closeResult["remainingProcessCount"] > 0)
                {
                    var failure = BuildUe5EditorInspectionHostFailure(
                        "running_editor_close_blocked",
                        "The matching Unreal Editor process did not close after a graceful close request. Resolve any visible save prompt in the editor, then re-run ue5-editor-inspect.",
                        requestPath,
                        reportPath,
                        hostDispatch);
                    SaveJson(reportPath, failure);
                    return Fail($"UE5 editor did not close cleanly; it may be waiting on a visible prompt. Report: {reportPath}");
                }
            }

            if (Has(options, "no-launch"))
            {
                var failure = BuildUe5EditorInspectionHostFailure(
                    "launch_skipped",
                    "Remote execution was unavailable and --no-launch was specified, so the queued inspection request was not delivered to an editor.",
                    requestPath,
                    reportPath,
                    hostDispatch);
                SaveJson(reportPath, failure);
                return Fail($"UE5 editor inspection request was queued but not launched. Report: {reportPath}");
            }

            var launchBootstrap = WriteUe5VisibleEditorBootstrap(id, bridgeConfig, requestPath, reportPath);
            hostDispatch["visibleEditorBootstrap"] = launchBootstrap;
            var launch = StartVisibleUe5Editor(editorExe, project, launchBootstrap);
            hostDispatch["visibleEditorLaunch"] = launch.DeepClone();
        }

        var report = WaitForJsonReport(reportPath, timeoutSeconds);
        if (report is null)
        {
            var failure = BuildUe5EditorInspectionHostFailure(
                "inspection_report_timeout",
                $"The visible UE5 editor did not write the inspection report within {timeoutSeconds} seconds.",
                requestPath,
                reportPath,
                hostDispatch);
            SaveJson(reportPath, failure);
            return Fail($"Timed out waiting for UE5 editor inspection report: {reportPath}");
        }

        report["hostDispatch"] = hostDispatch.DeepClone();
        SaveJson(reportPath, report);

        Console.WriteLine(reportPath);
        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }

        return string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static JsonObject EnsureUe5EditorInspectionBridge(string project)
    {
        var projectRoot = Path.GetDirectoryName(Path.GetFullPath(project)) ?? throw new InvalidOperationException("UE5 project path has no directory.");
        var projectPythonDir = Path.Combine(projectRoot, "Content", "Python");
        Directory.CreateDirectory(projectPythonDir);
        var bridgePath = Path.Combine(projectPythonDir, Ue5EditorInspectionBridgeScriptName);
        File.WriteAllText(bridgePath, BuildUe5EditorInspectionBridgePython(), Utf8NoBom);

        var defaultEngineIniPath = Path.Combine(projectRoot, "Config", "DefaultEngine.ini");
        var backupPath = ConfigureUe5EditorInspectionPythonSettings(defaultEngineIniPath);

        return new JsonObject
        {
            ["scriptName"] = Ue5EditorInspectionBridgeScriptName,
            ["scriptPath"] = bridgePath,
            ["defaultEngineIni"] = defaultEngineIniPath,
            ["defaultEngineIniBackup"] = backupPath,
            ["remoteExecution"] = new JsonObject
            {
                ["enabled"] = true,
                ["multicastGroupEndpoint"] = UefnPythonRemoteExecutionMulticastGroupEndpoint,
                ["multicastBindAddress"] = UefnPythonRemoteExecutionMulticastBindAddress,
                ["multicastTtl"] = 0
            }
        };
    }

    private static string? ConfigureUe5EditorInspectionPythonSettings(string defaultEngineIniPath)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(defaultEngineIniPath)!);
        var original = File.Exists(defaultEngineIniPath) ? File.ReadAllText(defaultEngineIniPath, Encoding.UTF8) : "";
        var lines = original.Length == 0
            ? new List<string>()
            : original.Replace("\r\n", "\n").Replace('\r', '\n').Split('\n').ToList();
        while (lines.Count > 0 && lines[^1].Length == 0)
        {
            lines.RemoveAt(lines.Count - 1);
        }

        const string section = "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]";
        UpsertIniScalar(lines, section, "bRemoteExecution", "True");
        UpsertIniScalar(lines, section, "RemoteExecutionMulticastGroupEndpoint", UefnPythonRemoteExecutionMulticastGroupEndpoint);
        UpsertIniScalar(lines, section, "RemoteExecutionMulticastBindAddress", UefnPythonRemoteExecutionMulticastBindAddress);
        UpsertIniScalar(lines, section, "RemoteExecutionMulticastTtl", "0");
        AddIniArrayValue(lines, section, "StartupScripts", Ue5EditorInspectionBridgeScriptName);

        var updated = string.Join(Environment.NewLine, lines) + Environment.NewLine;
        if (string.Equals(original.Replace("\r\n", "\n").Replace('\r', '\n'), updated.Replace("\r\n", "\n").Replace('\r', '\n'), StringComparison.Ordinal))
        {
            return null;
        }

        string? backupPath = null;
        if (File.Exists(defaultEngineIniPath))
        {
            backupPath = $"{defaultEngineIniPath}.codex-backup-{DateTimeOffset.UtcNow:yyyyMMddHHmmss}.bak";
            File.Copy(defaultEngineIniPath, backupPath, overwrite: false);
        }
        File.WriteAllText(defaultEngineIniPath, updated, Encoding.UTF8);
        return backupPath;
    }

    private static void UpsertIniScalar(List<string> lines, string section, string key, string value)
    {
        var sectionBounds = EnsureIniSection(lines, section);
        for (var i = sectionBounds.End - 1; i > sectionBounds.Start; i--)
        {
            if (IsIniKeyLine(lines[i], key, allowArrayPrefix: false))
            {
                lines.RemoveAt(i);
            }
        }
        sectionBounds = EnsureIniSection(lines, section);
        lines.Insert(sectionBounds.End, $"{key}={value}");
    }

    private static void AddIniArrayValue(List<string> lines, string section, string key, string value)
    {
        var sectionBounds = EnsureIniSection(lines, section);
        var wanted = $"+{key}={value}";
        for (var i = sectionBounds.Start + 1; i < sectionBounds.End; i++)
        {
            if (string.Equals(lines[i].Trim(), wanted, StringComparison.OrdinalIgnoreCase))
            {
                return;
            }
        }
        lines.Insert(sectionBounds.End, wanted);
    }

    private static (int Start, int End) EnsureIniSection(List<string> lines, string section)
    {
        var bounds = FindIniSection(lines, section);
        if (bounds.Start >= 0)
        {
            return bounds;
        }
        if (lines.Count > 0 && lines[^1].Length != 0)
        {
            lines.Add("");
        }
        lines.Add(section);
        return (lines.Count - 1, lines.Count);
    }

    private static (int Start, int End) FindIniSection(List<string> lines, string section)
    {
        var start = -1;
        for (var i = 0; i < lines.Count; i++)
        {
            if (string.Equals(lines[i].Trim(), section, StringComparison.OrdinalIgnoreCase))
            {
                start = i;
                break;
            }
        }
        if (start < 0)
        {
            return (-1, -1);
        }

        var end = lines.Count;
        for (var i = start + 1; i < lines.Count; i++)
        {
            var trimmed = lines[i].Trim();
            if (trimmed.StartsWith("[", StringComparison.Ordinal) && trimmed.EndsWith("]", StringComparison.Ordinal))
            {
                end = i;
                break;
            }
        }
        return (start, end);
    }

    private static bool IsIniKeyLine(string line, string key, bool allowArrayPrefix)
    {
        var trimmed = line.TrimStart();
        if (allowArrayPrefix && trimmed.StartsWith("+", StringComparison.Ordinal))
        {
            trimmed = trimmed[1..];
        }
        return trimmed.StartsWith($"{key}=", StringComparison.OrdinalIgnoreCase);
    }

    private static string WriteUe5EditorInspectionPendingRequest(string project, string requestPath)
    {
        var pendingPath = GetUe5EditorInspectionPendingRequestPath(project);
        var pendingDir = Path.GetDirectoryName(pendingPath) ?? throw new InvalidOperationException("UE5 pending request path has no directory.");
        Directory.CreateDirectory(pendingDir);
        File.WriteAllText(pendingPath, Path.GetFullPath(requestPath), Utf8NoBom);
        return pendingPath;
    }

    private static string GetUe5EditorInspectionPendingRequestPath(string project)
    {
        var projectRoot = Path.GetDirectoryName(Path.GetFullPath(project)) ?? throw new InvalidOperationException("UE5 project path has no directory.");
        return Path.Combine(projectRoot, "Saved", "CodexUe5EditorBridge", "pending_request.txt");
    }

    private static string GetUe5EditorInspectionBridgeStatusPath(string project)
    {
        var projectRoot = Path.GetDirectoryName(Path.GetFullPath(project)) ?? throw new InvalidOperationException("UE5 project path has no directory.");
        return Path.Combine(projectRoot, "Saved", "CodexUe5EditorBridge", "status.json");
    }

    private static bool TryClearUe5EditorInspectionPendingRequest(string project, out string? error)
    {
        error = null;
        var pendingPath = GetUe5EditorInspectionPendingRequestPath(project);
        if (!File.Exists(pendingPath))
        {
            return true;
        }

        try
        {
            File.Delete(pendingPath);
            return true;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            error = $"Failed to clear stale UE5 editor pending request '{pendingPath}': {ex.Message}";
            return false;
        }
    }

    private static string WriteUe5VisibleEditorBootstrap(string id, JsonObject bridgeConfig, string requestPath, string reportPath)
    {
        var bridgePath = (string?)bridgeConfig["scriptPath"]
            ?? throw new InvalidOperationException("UE5 editor bridgeConfig.scriptPath is missing.");
        var bootstrapPath = Path.Combine(StateRoot(), "scripts", $"Ue5VisibleEditorBootstrap-{id}.py");
        var script = PythonScriptTemplates.Render("ue5_visible_editor_bootstrap.py").Replace("__BRIDGE_PATH__", JsonSerializer.Serialize(bridgePath))
            .Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
        File.WriteAllText(bootstrapPath, script, Utf8NoBom);
        return bootstrapPath;
    }

    private static JsonObject TryRunUe5RemoteInspection(JsonObject config, JsonObject bridgeConfig, string requestPath, string id)
    {
        var engineRoot = (string?)config["engineRoot"];
        if (string.IsNullOrWhiteSpace(engineRoot))
        {
            return new JsonObject
            {
                ["attempted"] = false,
                ["status"] = "engine_root_missing"
            };
        }

        var remoteExecutionDir = Path.Combine(engineRoot, "Plugins", "Experimental", "PythonScriptPlugin", "Content", "Python");
        var remoteExecutionPath = Path.Combine(remoteExecutionDir, "remote_execution.py");
        if (!File.Exists(remoteExecutionPath))
        {
            return new JsonObject
            {
                ["attempted"] = false,
                ["status"] = "remote_execution_py_missing",
                ["expectedPath"] = remoteExecutionPath
            };
        }

        var project = (string?)config["sandboxProject"] ?? "";
        var bridgePath = (string?)bridgeConfig["scriptPath"] ?? "";
        var remoteReportPath = Path.Combine(StateRoot(), "reports", $"Ue5EditorRemoteExec-{id}.json");
        var remoteScriptPath = Path.Combine(StateRoot(), "scripts", $"Ue5EditorRemoteExec-{id}.py");
        File.WriteAllText(remoteScriptPath, BuildUe5RemoteInspectionRunnerPython(remoteExecutionDir, project, bridgePath, requestPath, remoteReportPath), Encoding.UTF8);

        var attempts = new JsonArray();
        foreach (var (executable, args) in BuildHostPythonAttempts(remoteScriptPath))
        {
            var attempt = new JsonObject
            {
                ["executable"] = executable,
                ["args"] = string.Join(" ", args)
            };
            attempts.Add(attempt);
            try
            {
                var exit = RunProcess(executable, args, WorkspaceRoot(), timeoutSeconds: 30);
                attempt["exitCode"] = exit;
                if (File.Exists(remoteReportPath))
                {
                    var report = TryLoadJsonObject(remoteReportPath);
                    if (report is not null)
                    {
                        report["attempted"] = true;
                        report["runnerScriptPath"] = remoteScriptPath;
                        report["runnerReportPath"] = remoteReportPath;
                        report["hostPythonAttempts"] = attempts.DeepClone();
                        return report;
                    }
                }
            }
            catch (Exception ex)
            {
                attempt["error"] = $"{ex.GetType().Name}: {ex.Message}";
            }
        }

        return new JsonObject
        {
            ["attempted"] = true,
            ["status"] = "runner_failed",
            ["runnerScriptPath"] = remoteScriptPath,
            ["runnerReportPath"] = remoteReportPath,
            ["hostPythonAttempts"] = attempts
        };
    }

    private static List<(string Executable, IReadOnlyList<string> Args)> BuildHostPythonAttempts(string scriptPath)
        =>
        [
            ("python", new[] { scriptPath }),
            ("py", new[] { "-3", scriptPath })
        ];

    private static string BuildUe5RemoteInspectionRunnerPython(
        string remoteExecutionDir,
        string projectPath,
        string bridgePath,
        string requestPath,
        string reportPath)
    {
        return PythonScriptTemplates.Render("ue5_remote_inspection_runner.py").Replace("__REMOTE_EXECUTION_DIR__", JsonSerializer.Serialize(remoteExecutionDir))
            .Replace("__PROJECT_PATH__", JsonSerializer.Serialize(projectPath))
            .Replace("__BRIDGE_PATH__", JsonSerializer.Serialize(bridgePath))
            .Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static List<Ue5EditorProcessProbe> FindRunningUe5EditorProcesses(string editorExe, string project)
    {
        var processName = Path.GetFileNameWithoutExtension(editorExe);
        var result = new List<Ue5EditorProcessProbe>();
        if (string.IsNullOrWhiteSpace(processName))
        {
            return result;
        }

        foreach (var process in Process.GetProcessesByName(processName))
        {
            using (process)
            {
                string? title = null;
                DateTimeOffset? startedUtc = null;
                try
                {
                    title = process.MainWindowTitle;
                }
                catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                {
                    title = null;
                }
                try
                {
                    startedUtc = new DateTimeOffset(process.StartTime.ToUniversalTime(), TimeSpan.Zero);
                }
                catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
                {
                    startedUtc = null;
                }

                var commandLineProbe = TryReadWindowsProcessCommandLine(process.Id);
                if (!IsUe5EditorCommandLineForProject(commandLineProbe.CommandLine, project))
                {
                    continue;
                }

                result.Add(new Ue5EditorProcessProbe(
                    process.Id,
                    process.ProcessName,
                    title,
                    startedUtc,
                    commandLineProbe.CommandLine,
                    commandLineProbe.Error));
            }
        }
        return result;
    }

    private static bool IsUe5EditorCommandLineForProject(string? commandLine, string project)
    {
        if (string.IsNullOrWhiteSpace(commandLine))
        {
            return false;
        }
        var normalizedCommandLine = commandLine.Replace('/', '\\');
        var fullProject = Path.GetFullPath(project).Replace('/', '\\');
        return normalizedCommandLine.Contains(fullProject, StringComparison.OrdinalIgnoreCase)
               || normalizedCommandLine.Contains(Path.GetFileName(project), StringComparison.OrdinalIgnoreCase);
    }

    private static JsonObject CloseRunningUe5EditorsForInspection(IReadOnlyList<Ue5EditorProcessProbe> processes, int timeoutSeconds)
    {
        var closedRequests = new JsonArray();
        foreach (var probe in processes)
        {
            var item = new JsonObject
            {
                ["processId"] = probe.ProcessId
            };
            try
            {
                using var process = Process.GetProcessById(probe.ProcessId);
                item["closeMainWindowRequested"] = process.CloseMainWindow();
            }
            catch (Exception ex) when (ex is ArgumentException or InvalidOperationException or System.ComponentModel.Win32Exception)
            {
                item["error"] = $"{ex.GetType().Name}: {ex.Message}";
            }
            closedRequests.Add(item);
        }

        var deadline = DateTimeOffset.UtcNow.AddSeconds(timeoutSeconds);
        while (DateTimeOffset.UtcNow < deadline)
        {
            var remaining = processes.Where(probe => !HasProcessExited(probe.ProcessId)).ToList();
            if (remaining.Count == 0)
            {
                return new JsonObject
                {
                    ["status"] = "closed",
                    ["closeRequests"] = closedRequests,
                    ["remainingProcessCount"] = 0
                };
            }
            Thread.Sleep(TimeSpan.FromSeconds(2));
        }

        var remainingProcesses = processes.Where(probe => !HasProcessExited(probe.ProcessId)).ToList();
        return new JsonObject
        {
            ["status"] = remainingProcesses.Count == 0 ? "closed" : "still_running",
            ["closeRequests"] = closedRequests,
            ["remainingProcessCount"] = remainingProcesses.Count,
            ["remainingProcesses"] = BuildUe5EditorProcessReport(remainingProcesses)
        };
    }

    private static bool HasProcessExited(int processId)
    {
        try
        {
            using var process = Process.GetProcessById(processId);
            return process.HasExited;
        }
        catch (ArgumentException)
        {
            return true;
        }
        catch (InvalidOperationException)
        {
            return true;
        }
    }

    private static JsonObject StartVisibleUe5Editor(string editorExe, string project, string? executePythonScript = null)
    {
        var psi = new ProcessStartInfo(editorExe)
        {
            WorkingDirectory = Path.GetDirectoryName(project)!,
            UseShellExecute = false
        };
        psi.ArgumentList.Add(project);
        psi.ArgumentList.Add("-messaging");
        psi.ArgumentList.Add("-nop4");
        psi.ArgumentList.Add("-NoLiveCoding");
        psi.ArgumentList.Add("-NoSplash");
        psi.ArgumentList.Add("-AutoDeclinePackageRecovery");
        if (!string.IsNullOrWhiteSpace(executePythonScript))
        {
            psi.ArgumentList.Add($"-ExecutePythonScript={Path.GetFullPath(executePythonScript).Replace('\\', '/')}");
        }

        var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start visible Unreal Editor: {editorExe}");
        using (process)
        {
            return new JsonObject
            {
                ["status"] = "started",
                ["processId"] = process.Id,
                ["executable"] = editorExe,
                ["project"] = project,
                ["executePythonScript"] = executePythonScript,
                ["arguments"] = string.Join(" ", psi.ArgumentList)
            };
        }
    }

    private static JsonObject? WaitForJsonReport(string reportPath, int timeoutSeconds)
    {
        var report = TryLoadJsonObject(reportPath);
        if (report is not null)
        {
            return report;
        }

        var directory = Path.GetDirectoryName(Path.GetFullPath(reportPath)) ?? WorkspaceRoot();
        Directory.CreateDirectory(directory);
        using var watcher = new FileSystemWatcher(directory, Path.GetFileName(reportPath))
        {
            NotifyFilter = NotifyFilters.FileName | NotifyFilters.LastWrite | NotifyFilters.Size
        };
        watcher.EnableRaisingEvents = true;

        var deadline = DateTimeOffset.UtcNow.AddSeconds(timeoutSeconds);
        while (true)
        {
            report = TryLoadJsonObject(reportPath);
            if (report is not null)
            {
                return report;
            }

            var remaining = deadline - DateTimeOffset.UtcNow;
            if (remaining <= TimeSpan.Zero)
            {
                return null;
            }

            var waitMilliseconds = (int)Math.Min(remaining.TotalMilliseconds, int.MaxValue);
            watcher.WaitForChanged(
                WatcherChangeTypes.Created | WatcherChangeTypes.Changed | WatcherChangeTypes.Renamed,
                Math.Max(waitMilliseconds, 1));
        }
    }

    private static JsonArray BuildUe5EditorProcessReport(IReadOnlyList<Ue5EditorProcessProbe> processes)
    {
        var array = new JsonArray();
        foreach (var process in processes)
        {
            array.Add(new JsonObject
            {
                ["processId"] = process.ProcessId,
                ["processName"] = process.ProcessName,
                ["mainWindowTitle"] = process.MainWindowTitle,
                ["startTimeUtc"] = process.StartTimeUtc?.ToString("O"),
                ["commandLine"] = process.CommandLine,
                ["commandLineError"] = process.CommandLineError,
                ["messagingArgPresent"] = CommandLineContainsSwitch(process.CommandLine, "-messaging"),
                ["executePythonScriptArgPresent"] = CommandLineContainsSwitch(process.CommandLine, "-ExecutePythonScript")
            });
        }
        return array;
    }

    private static JsonObject BuildUe5EditorInspectionHostFailure(
        string code,
        string message,
        string requestPath,
        string reportPath,
        JsonObject hostDispatch,
        string mode = "ue5_editor_inspect")
    {
        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = mode,
            ["status"] = "failed",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["hostDispatch"] = hostDispatch.DeepClone(),
            ["issues"] = new JsonArray(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            })
        };
    }

    private static string BuildUe5EditorInspectionBridgePython()
    {
        return PythonScriptTemplates.Render("ue5_editor_inspection_bridge.py");
    }

}
