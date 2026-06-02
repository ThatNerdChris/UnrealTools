using System.Diagnostics;
using System.Globalization;
using System.Text.Json.Nodes;

namespace CodexUefnTools.Cli;

internal static partial class Program
{
    private const string Ue5BridgeProjectConfigKey = "ue5BridgeProject";
    private const string Ue5BridgeProjectRootConfigKey = "ue5BridgeProjectRoot";

    private static readonly HashSet<string> Ue5BridgeFrontDoorCommands = new(StringComparer.OrdinalIgnoreCase)
    {
        "capability",
        "validate",
        "observe",
        "import",
        "author-static-mesh",
        "author-vehicle-skeletal-mesh",
        "author-vehicle-showcase-blueprint",
        "author-production-material",
        "author-skeleton-edit",
        "author-bone-edit",
        "author-material",
        "author-material-function",
        "author-material-instance",
        "author-widget",
        "author-niagara",
        "author-niagara-system",
        "author-control-rig",
        "repair-static-mesh",
        "repair-texture",
        "repair-audio",
        "plan",
        "export",
        "ue5-editor-inspect"
    };

    private sealed record Ue5BridgeReadiness(bool Ready, string Status, string Message, JsonObject Report);

    private static int Ue5SetProject(Dictionary<string, List<string>> options)
    {
        var supplied = Get(options, "project") ?? Get(options, "project-dir") ?? Get(options, "uproject") ?? Get(options, "sandbox");
        if (!TryResolveExistingUnrealProject(supplied, allowUefnProject: false, out var project, out var issue))
        {
            return Fail(issue);
        }

        var config = LoadConfig();
        PersistUe5BridgeProject(config, project);
        var report = new JsonObject
        {
            ["status"] = "configured",
            ["ue5BridgeProject"] = project,
            ["ue5BridgeProjectRoot"] = Path.GetDirectoryName(project)
        };
        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"UE5 bridge project set: {project}");
        }
        return 0;
    }

    private static int Ue5CommandBridge(Dictionary<string, List<string>> options)
    {
        var command = (Get(options, "command") ?? GetMany(options, "_").FirstOrDefault() ?? "").Trim();
        var backendArgs = GetMany(options, "arg").ToArray();
        var backendOptions = ParseOptions(backendArgs);
        return Ue5BridgeFrontDoor(command, options, backendOptions, "explicit_ue5_command_bridge");
    }

    private static bool IsUe5BridgeFrontDoorCommand(string command)
        => Ue5BridgeFrontDoorCommands.Contains(command);

    private static bool TryFailUe5BridgeLocalRefusal(
        string command,
        Dictionary<string, List<string>> options,
        out string message)
    {
        message = "";
        if (command.Equals("author-material", StringComparison.OrdinalIgnoreCase))
        {
            return TryFailOnUnsupportedOptions(
                options,
                "author-material",
                [
                    "path",
                    "asset",
                    "base-color",
                    "roughness",
                    "metallic",
                    "emissive-color",
                    "emissive-strength",
                    "opacity",
                    "opacity-mask",
                    "blend-mode",
                    "shading-model",
                    "used-with-skeletal-mesh",
                    "used-with-niagara-sprites",
                    "used-with-niagara-mesh-particles",
                    "niagara-sprites",
                    "niagara-mesh-particles",
                    "niagara-meshes",
                    "skeletal-mesh",
                    "skeletal-meshes",
                    "base-color-texture",
                    "base-color-function",
                    "material-function",
                    "normal-texture",
                    "orm-texture",
                    "packed-orm-texture",
                    "world-position-offset",
                    "graph",
                    "graph-file",
                    "graph-json",
                    "replace-existing",
                    "runtime",
                    "timeout-seconds",
                    "conflict",
                    "json",
                    "project",
                    "project-dir",
                    "uproject",
                    "no-launch"
                ],
                out message);
        }

        if (command.Equals("author-material-function", StringComparison.OrdinalIgnoreCase))
        {
            return TryFailOnUnsupportedOptions(
                options,
                "author-material-function",
                [
                    "path",
                    "asset",
                    "kind",
                    "function-kind",
                    "tint",
                    "scale",
                    "base-color",
                    "roughness",
                    "metallic",
                    "alpha",
                    "replace-existing",
                    "runtime",
                    "timeout-seconds",
                    "conflict",
                    "json",
                    "project",
                    "project-dir",
                    "uproject",
                    "no-launch"
                ],
                out message);
        }

        if (command.Equals("author-material-instance", StringComparison.OrdinalIgnoreCase))
        {
            return TryFailOnUnsupportedOptions(
                options,
                "author-material-instance",
                [
                    "path",
                    "asset",
                    "parent",
                    "base-color",
                    "roughness",
                    "metallic",
                    "emissive-color",
                    "opacity",
                    "opacity-mask",
                    "orm-texture",
                    "packed-orm-texture",
                    "world-position-offset",
                    "scalar",
                    "vector",
                    "texture",
                    "replace-existing",
                    "runtime",
                    "timeout-seconds",
                    "conflict",
                    "json",
                    "project",
                    "project-dir",
                    "uproject",
                    "no-launch"
                ],
                out message);
        }

        return false;
    }

    private static int Ue5BridgeFrontDoor(
        string command,
        Dictionary<string, List<string>> bridgeOptions,
        Dictionary<string, List<string>> backendOptions,
        string origin)
    {
        if (string.IsNullOrWhiteSpace(command))
        {
            return Fail("--command is required for ue5-command-bridge.");
        }
        if (string.Equals(command, "ue5-command-bridge", StringComparison.OrdinalIgnoreCase)
            || string.Equals(command, "ue5-set-project", StringComparison.OrdinalIgnoreCase)
            || string.Equals(command, "init", StringComparison.OrdinalIgnoreCase))
        {
            return Fail($"ue5-command-bridge cannot dispatch '{command}'.");
        }
        if (!IsUe5BridgeFrontDoorCommand(command))
        {
            return Fail($"UE5 bridge front door does not support routing '{command}'.");
        }

        var config = LoadConfig();
        var suppliedProject = Get(bridgeOptions, "project") ?? Get(bridgeOptions, "project-dir") ?? Get(bridgeOptions, "uproject");
        if (string.IsNullOrWhiteSpace(suppliedProject))
        {
            suppliedProject = (string?)config[Ue5BridgeProjectConfigKey] ?? (string?)config["sandboxProject"];
        }

        if (string.IsNullOrWhiteSpace(suppliedProject))
        {
            var missingReport = HandleMissingUe5BridgeProject(config, bridgeOptions);
            if (Has(bridgeOptions, "json"))
            {
                Console.WriteLine(missingReport.ToJsonString(JsonOptions));
            }
            return Fail("UE5 project directory is not configured. Run ue5-set-project --project <existing project directory>.");
        }

        if (!TryResolveExistingUnrealProject(suppliedProject, allowUefnProject: false, out var project, out var issue))
        {
            return Fail(issue);
        }

        PersistUe5BridgeProject(config, project);
        var timeoutSeconds = ParseIntOption(Get(bridgeOptions, "timeout-seconds") ?? "300", "--timeout-seconds");
        var readiness = EnsureUe5BridgeReady(config, project, bridgeOptions, timeoutSeconds);
        if (!readiness.Ready)
        {
            if (Has(bridgeOptions, "json"))
            {
                Console.WriteLine(readiness.Report.ToJsonString(JsonOptions));
            }
            return Fail(readiness.Message);
        }

        Console.WriteLine($"UE5 command bridge: dispatching {command}");
        var effectiveBackendOptions = RemoveUe5BridgeOnlyOptions(backendOptions);
        var startedUtc = DateTimeOffset.UtcNow;
        var backendExit = 1;
        string? backendException = null;
        try
        {
            backendExit = DispatchCommand(command.ToLowerInvariant(), effectiveBackendOptions, modelFacing: false);
        }
        catch (Exception ex)
        {
            backendException = $"{ex.GetType().Name}: {ex.Message}";
        }
        var completedUtc = DateTimeOffset.UtcNow;
        var dispatchReportPath = WriteUe5BridgeDispatchReport(
            origin,
            command,
            project,
            bridgeOptions,
            effectiveBackendOptions,
            readiness,
            backendExit,
            backendException,
            startedUtc,
            completedUtc);
        Console.WriteLine(dispatchReportPath);
        if (backendException is not null)
        {
            throw new InvalidOperationException(backendException);
        }
        return backendExit;
    }

    private static Dictionary<string, List<string>> RemoveUe5BridgeOnlyOptions(Dictionary<string, List<string>> options)
    {
        var clone = options.ToDictionary(
            pair => pair.Key,
            pair => pair.Value.ToList(),
            StringComparer.OrdinalIgnoreCase);
        clone.Remove("project");
        clone.Remove("project-dir");
        clone.Remove("uproject");
        clone.Remove("no-launch");
        return clone;
    }

    private static JsonObject HandleMissingUe5BridgeProject(JsonObject config, Dictionary<string, List<string>> options)
    {
        var report = new JsonObject
        {
            ["status"] = "project_required",
            ["message"] = "UE5 project directory is not configured. Run ue5-set-project --project <existing project directory>.",
            ["launchedUnrealForProjectSelection"] = false
        };
        if (Has(options, "no-launch"))
        {
            report["launchSkipped"] = true;
            return report;
        }

        var editorExe = ResolveUnrealEditorExe(config);
        if (!File.Exists(editorExe))
        {
            report["launchSkipped"] = true;
            report["launchIssue"] = $"UnrealEditor.exe not found: {editorExe}";
            return report;
        }

        try
        {
            report["launch"] = StartVisibleUe5EditorProjectBrowser(editorExe);
            report["launchedUnrealForProjectSelection"] = true;
        }
        catch (Exception ex) when (ex is InvalidOperationException or System.ComponentModel.Win32Exception)
        {
            report["launchSkipped"] = true;
            report["launchIssue"] = $"{ex.GetType().Name}: {ex.Message}";
        }
        return report;
    }

    private static Ue5BridgeReadiness EnsureUe5BridgeReady(
        JsonObject config,
        string project,
        Dictionary<string, List<string>> options,
        int timeoutSeconds)
    {
        var editorExe = ResolveUnrealEditorExe(config);
        if (!File.Exists(editorExe))
        {
            var editorMissingReport = BuildUe5BridgeHostReport("failed", "editor_missing", $"UnrealEditor.exe not found: {editorExe}", project);
            return new Ue5BridgeReadiness(false, "editor_missing", $"UnrealEditor.exe not found: {editorExe}", editorMissingReport);
        }

        EnsureUe5EditorInspectionBridge(project);
        var status = ReadUe5BridgeStatus(project);
        var runningEditors = FindRunningUe5EditorProcesses(editorExe, project);
        var statusAssessment = AssessUe5BridgeStatus(status, project, runningEditors);
        if (statusAssessment.Ready)
        {
            return statusAssessment;
        }

        if (Has(options, "no-launch"))
        {
            return statusAssessment;
        }

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"Ue5BridgeReady-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"Ue5BridgeReady-{id}.json");
        var bridgeConfig = EnsureUe5EditorInspectionBridge(project);
        var request = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_bridge_ready_probe",
            ["id"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["project"] = Path.GetFullPath(project),
            ["reportPath"] = reportPath,
            ["bridge"] = bridgeConfig.DeepClone()
        };
        SaveJson(requestPath, request);

        var pendingRequestPath = WriteUe5EditorInspectionPendingRequest(project, requestPath);
        var launchBootstrap = WriteUe5VisibleEditorBootstrap(id, bridgeConfig, requestPath, reportPath);
        var hostDispatch = new JsonObject
        {
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["pendingRequestPath"] = pendingRequestPath,
            ["visibleEditorBootstrap"] = launchBootstrap,
            ["previousStatus"] = status?.DeepClone(),
            ["runningEditorProcessesBeforeLaunch"] = BuildUe5EditorProcessReport(runningEditors)
        };
        hostDispatch["visibleEditorLaunch"] = StartVisibleUe5Editor(editorExe, project, launchBootstrap);

        var report = WaitForJsonReport(reportPath, timeoutSeconds);
        if (report is null)
        {
            var timeoutReport = BuildUe5BridgeHostReport(
                "held",
                "bridge_not_ready",
                $"UE5 editor launched but did not report bridge readiness within {timeoutSeconds} seconds.",
                project);
            timeoutReport["hostDispatch"] = hostDispatch.DeepClone();
            SaveJson(reportPath, timeoutReport);
            return new Ue5BridgeReadiness(false, "bridge_not_ready", "UE5 editor is loading or bridge-not-ready.", timeoutReport);
        }

        report["hostDispatch"] = hostDispatch.DeepClone();
        SaveJson(reportPath, report);
        var passed = string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase)
                     && string.Equals((string?)report["mode"], "ue5_bridge_ready_probe", StringComparison.OrdinalIgnoreCase);
        if (!passed)
        {
            return new Ue5BridgeReadiness(false, "bridge_not_ready", "UE5 editor is loading or bridge-not-ready.", report);
        }

        return new Ue5BridgeReadiness(true, "ready", "UE5 editor bridge is ready.", report);
    }

    private static Ue5BridgeReadiness AssessUe5BridgeStatus(JsonObject? status, string project, IReadOnlyList<Ue5EditorProcessProbe> runningEditors)
    {
        if (status is null)
        {
            var report = BuildUe5BridgeHostReport("held", "editor_closed", "UE5 editor is not open for the configured project.", project);
            report["runningEditorProcesses"] = BuildUe5EditorProcessReport(runningEditors);
            return new Ue5BridgeReadiness(false, "editor_closed", "UE5 editor is not bridge-ready for the configured project.", report);
        }

        if (!Ue5BridgeStatusMatchesProject(status, project))
        {
            var report = BuildUe5BridgeHostReport("held", "wrong_project", "UE5 editor is not on the configured project.", project);
            report["bridgeStatus"] = status.DeepClone();
            report["runningEditorProcesses"] = BuildUe5EditorProcessReport(runningEditors);
            return new Ue5BridgeReadiness(false, "wrong_project", "UE5 editor is not on the configured project.", report);
        }

        var state = ((string?)status["status"] ?? "").Trim();
        if (!string.Equals(state, "ready", StringComparison.OrdinalIgnoreCase))
        {
            var report = BuildUe5BridgeHostReport("held", "bridge_not_ready", "UE5 editor is loading or bridge-not-ready.", project);
            report["bridgeStatus"] = status.DeepClone();
            report["runningEditorProcesses"] = BuildUe5EditorProcessReport(runningEditors);
            return new Ue5BridgeReadiness(false, "bridge_not_ready", "UE5 editor is loading or bridge-not-ready.", report);
        }

        if (runningEditors.Count == 0)
        {
            var report = BuildUe5BridgeHostReport("held", "editor_closed", "UE5 editor is not open for the configured project.", project);
            report["bridgeStatus"] = status.DeepClone();
            report["runningEditorProcesses"] = BuildUe5EditorProcessReport(runningEditors);
            return new Ue5BridgeReadiness(false, "editor_closed", "UE5 editor is not bridge-ready for the configured project.", report);
        }

        var readyReport = BuildUe5BridgeHostReport("ready", "ready", "UE5 editor bridge is ready.", project);
        readyReport["bridgeStatus"] = status.DeepClone();
        readyReport["runningEditorProcesses"] = BuildUe5EditorProcessReport(runningEditors);
        return new Ue5BridgeReadiness(true, "ready", "UE5 editor bridge is ready.", readyReport);
    }

    private static JsonObject BuildUe5BridgeHostReport(string status, string code, string message, string project)
        => new()
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_command_bridge",
            ["status"] = status,
            ["code"] = code,
            ["message"] = message,
            ["project"] = Path.GetFullPath(project)
        };

    private static string WriteUe5BridgeDispatchReport(
        string origin,
        string command,
        string project,
        Dictionary<string, List<string>> bridgeOptions,
        Dictionary<string, List<string>> backendOptions,
        Ue5BridgeReadiness readiness,
        int backendExit,
        string? backendException,
        DateTimeOffset startedUtc,
        DateTimeOffset completedUtc)
    {
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"Ue5BridgeDispatch-{id}.json");
        var status = backendExit == 0 && backendException is null ? "passed" : "failed";
        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_bridge_front_door_dispatch",
            ["status"] = status,
            ["origin"] = origin,
            ["command"] = command,
            ["project"] = Path.GetFullPath(project),
            ["startedUtc"] = startedUtc.ToString("O"),
            ["completedUtc"] = completedUtc.ToString("O"),
            ["modelFacingCommandLine"] = BuildUe5BridgeCommandLine(command, bridgeOptions),
            ["backendCommandLine"] = BuildUe5BridgeCommandLine(command, backendOptions),
            ["backendDispatchExitCode"] = backendExit,
            ["backendDispatchAttempted"] = true,
            ["readinessStatus"] = readiness.Status,
            ["readinessMessage"] = readiness.Message,
            ["provesLoadedProjectIdentity"] = Ue5ReadinessProvesProjectIdentity(readiness.Report, project),
            ["provesEventBasedReadiness"] = Ue5ReadinessProvesEventBasedReadiness(readiness.Report),
            ["provesBackendDispatch"] = true,
            ["bridgePolicy"] = new JsonObject
            {
                ["frontDoor"] = "mandatory_model_facing_ue5_bridge",
                ["directModelFacingBypassAllowed"] = false,
                ["backendBehaviorChange"] = "session_guard_before_dispatch"
            },
            ["backendRuntimePolicy"] = BuildUe5BridgeBackendRuntimePolicy(command, backendOptions),
            ["readinessReport"] = readiness.Report.DeepClone()
        };
        if (backendException is not null)
        {
            report["backendException"] = backendException;
        }
        SaveJson(reportPath, report);
        return reportPath;
    }

    private static JsonObject BuildUe5BridgeBackendRuntimePolicy(string command, Dictionary<string, List<string>> options)
    {
        var runtime = Get(options, "runtime") ?? "";
        var runtimeKind = "deterministic_commandlet";
        var commandletOnly = true;
        var reason = "The backend command remains a deterministic commandlet path, but it is dispatched only after the central UE5 project/session bridge guard passes.";
        if (command.Equals("ue5-editor-inspect", StringComparison.OrdinalIgnoreCase)
            || command.Equals("author-production-material", StringComparison.OrdinalIgnoreCase)
            || command.Equals("author-skeleton-edit", StringComparison.OrdinalIgnoreCase)
            || command.Equals("author-bone-edit", StringComparison.OrdinalIgnoreCase)
            || (command.Equals("author-material-function", StringComparison.OrdinalIgnoreCase) && !UseCommandletAuthoringRuntime(options))
            || (command.Equals("validate", StringComparison.OrdinalIgnoreCase) && UseLiveEditorRuntimeOption(options))
            || (command.Equals("observe", StringComparison.OrdinalIgnoreCase) && UseLiveEditorRuntimeOption(options))
            || (command.Equals("author-material", StringComparison.OrdinalIgnoreCase) && !UseCommandletAuthoringRuntime(options))
            || (command.Equals("author-material-instance", StringComparison.OrdinalIgnoreCase) && !UseCommandletAuthoringRuntime(options))
            || ((command.Equals("author-niagara", StringComparison.OrdinalIgnoreCase) || command.Equals("author-niagara-system", StringComparison.OrdinalIgnoreCase))
                && UseLiveEditorRuntimeOption(options)))
        {
            runtimeKind = "live_editor";
            commandletOnly = false;
            reason = "The backend command uses live editor runtime after the central UE5 project/session bridge guard passes.";
        }
        else if (command.Equals("export", StringComparison.OrdinalIgnoreCase))
        {
            runtimeKind = "ue_side_migration_commandlet";
            reason = "The backend command performs deterministic UE-side migration after the central UE5 project/session bridge guard passes; UEFN remains only the export target.";
        }
        else if (command.Equals("author-material-function", StringComparison.OrdinalIgnoreCase) && UseCommandletAuthoringRuntime(options))
        {
            runtimeKind = "unsupported_commandlet_runtime_fail_closed";
            reason = "The requested commandlet material-function backend remains behind the central UE5 project/session bridge guard and is expected to fail closed if unsupported.";
        }

        return new JsonObject
        {
            ["runtimeKind"] = runtimeKind,
            ["requestedRuntime"] = runtime,
            ["commandletOnlyDeterministicPath"] = commandletOnly,
            ["silentBridgeBypass"] = false,
            ["classificationReason"] = reason
        };
    }

    private static bool Ue5ReadinessProvesProjectIdentity(JsonObject report, string project)
    {
        if (Ue5BridgeStatusMatchesProject(report, project))
        {
            return true;
        }
        if (report["bridgeStatus"] is JsonObject bridgeStatus && Ue5BridgeStatusMatchesProject(bridgeStatus, project))
        {
            return true;
        }
        if (report["bridgeReadyEvent"] is JsonObject bridgeReadyEvent && Ue5BridgeStatusMatchesProject(bridgeReadyEvent, project))
        {
            return true;
        }
        return false;
    }

    private static bool Ue5ReadinessProvesEventBasedReadiness(JsonObject report)
    {
        if (string.Equals((string?)report["mode"], "ue5_bridge_ready_probe", StringComparison.OrdinalIgnoreCase)
            && string.Equals((string?)report["status"], "passed", StringComparison.OrdinalIgnoreCase)
            && report["bridgeReadyEvent"] is JsonObject)
        {
            return true;
        }

        if (report["bridgeStatus"] is JsonObject bridgeStatus
            && string.Equals((string?)bridgeStatus["status"], "ready", StringComparison.OrdinalIgnoreCase)
            && !string.IsNullOrWhiteSpace((string?)bridgeStatus["source"]))
        {
            return true;
        }
        return false;
    }

    private static string BuildUe5BridgeCommandLine(string command, Dictionary<string, List<string>> options)
    {
        var args = new List<string> { "codex-uefn", command };
        foreach (var (key, values) in options)
        {
            if (key.Equals("_", StringComparison.Ordinal))
            {
                args.AddRange(values.Select(QuoteCommandLineArg));
                continue;
            }
            foreach (var value in values)
            {
                args.Add($"--{key}");
                if (!value.Equals("true", StringComparison.OrdinalIgnoreCase))
                {
                    args.Add(QuoteCommandLineArg(value));
                }
            }
        }
        return string.Join(" ", args);
    }

    private static string QuoteCommandLineArg(string value)
    {
        if (value.Length == 0)
        {
            return "\"\"";
        }
        if (!value.Any(char.IsWhiteSpace) && !value.Contains('"', StringComparison.Ordinal))
        {
            return value;
        }
        return "\"" + value.Replace("\"", "\\\"", StringComparison.Ordinal) + "\"";
    }

    private static bool Ue5BridgeStatusMatchesProject(JsonObject status, string project)
    {
        var expectedProject = Path.GetFullPath(project);
        var expectedRoot = Path.GetDirectoryName(expectedProject) ?? "";
        var statusProject = (string?)status["projectFile"] ?? "";
        var statusDir = (string?)status["projectDir"] ?? "";
        var statusProjectFull = ResolveUe5BridgeStatusPath(statusProject, expectedRoot);
        if (!string.IsNullOrWhiteSpace(statusProjectFull)
            && string.Equals(NormalizeHostPathKey(statusProjectFull), NormalizeHostPathKey(expectedProject), StringComparison.Ordinal))
        {
            return true;
        }
        var statusDirFull = ResolveUe5BridgeStatusPath(statusDir, expectedRoot);
        return !string.IsNullOrWhiteSpace(statusDirFull)
               && string.Equals(
                   NormalizeHostPathKey(statusDirFull.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar)),
                   NormalizeHostPathKey(expectedRoot.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar)),
                   StringComparison.Ordinal);
    }

    private static string ResolveUe5BridgeStatusPath(string path, string projectRoot)
    {
        if (string.IsNullOrWhiteSpace(path))
        {
            return "";
        }

        var hostPath = path.Replace('/', Path.DirectorySeparatorChar);
        try
        {
            return Path.IsPathRooted(hostPath)
                ? Path.GetFullPath(hostPath)
                : Path.GetFullPath(hostPath, projectRoot);
        }
        catch (Exception ex) when (ex is ArgumentException or NotSupportedException or PathTooLongException)
        {
            return hostPath;
        }
    }

    private static JsonObject? ReadUe5BridgeStatus(string project)
    {
        var path = GetUe5EditorInspectionBridgeStatusPath(project);
        return TryLoadJsonObject(path);
    }

    private static void PersistUe5BridgeProject(JsonObject config, string project)
    {
        var fullProject = Path.GetFullPath(project);
        var projectRoot = Path.GetDirectoryName(fullProject) ?? "";
        var changed =
            !string.Equals((string?)config[Ue5BridgeProjectConfigKey], fullProject, StringComparison.OrdinalIgnoreCase)
            || !string.Equals((string?)config["sandboxProject"], fullProject, StringComparison.OrdinalIgnoreCase);
        config[Ue5BridgeProjectConfigKey] = fullProject;
        config[Ue5BridgeProjectRootConfigKey] = projectRoot;
        config["sandboxProject"] = fullProject;
        config["sandboxRoot"] = projectRoot;
        if (changed)
        {
            SaveJson(ConfigPath(), config);
        }
    }

    private static bool TryResolveExistingUnrealProject(
        string? supplied,
        bool allowUefnProject,
        out string project,
        out string issue)
    {
        project = "";
        issue = "";
        if (string.IsNullOrWhiteSpace(supplied))
        {
            issue = "UE5 project directory is required. Find the existing project and run ue5-set-project --project <dir>.";
            return false;
        }

        var full = Path.GetFullPath(supplied);
        if (File.Exists(full))
        {
            var extension = Path.GetExtension(full);
            if (extension.Equals(".uproject", StringComparison.OrdinalIgnoreCase)
                || (allowUefnProject && extension.Equals(".uefnproject", StringComparison.OrdinalIgnoreCase)))
            {
                project = full;
                return true;
            }
            issue = $"Project file is not an existing Unreal project: {full}";
            return false;
        }

        if (!Directory.Exists(full))
        {
            issue = $"No existing Unreal project was found there. Find the actual existing project directory: {full}";
            return false;
        }

        var patterns = allowUefnProject ? new[] { "*.uproject", "*.uefnproject" } : ["*.uproject"];
        var projects = patterns
            .SelectMany(pattern => Directory.EnumerateFiles(full, pattern, SearchOption.TopDirectoryOnly))
            .OrderBy(path => path, StringComparer.OrdinalIgnoreCase)
            .ToArray();
        if (projects.Length == 0)
        {
            issue = $"No existing .uproject was found there. Find the actual existing project directory: {full}";
            return false;
        }
        if (projects.Length > 1)
        {
            issue = $"Multiple Unreal projects were found there. Pass the exact .uproject: {full}";
            return false;
        }

        project = Path.GetFullPath(projects[0]);
        return true;
    }

    private static JsonObject StartVisibleUe5EditorProjectBrowser(string editorExe)
    {
        var psi = new ProcessStartInfo(editorExe)
        {
            WorkingDirectory = Path.GetDirectoryName(editorExe) ?? WorkspaceRoot(),
            UseShellExecute = false
        };
        psi.ArgumentList.Add("-messaging");
        psi.ArgumentList.Add("-NoSplash");
        psi.ArgumentList.Add("-AutoDeclinePackageRecovery");
        var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start visible Unreal Editor: {editorExe}");
        using (process)
        {
            return new JsonObject
            {
                ["status"] = "started",
                ["processId"] = process.Id,
                ["executable"] = editorExe,
                ["arguments"] = string.Join(" ", psi.ArgumentList)
            };
        }
    }

    private static string? ResolveDestinationContentPath(JsonObject config, Dictionary<string, List<string>> options)
    {
        var explicitContentPath = Get(options, "destination-content-path") ?? Get(options, "target-content-path") ?? Get(options, "content-path");
        if (!string.IsNullOrWhiteSpace(explicitContentPath))
        {
            var full = Path.GetFullPath(explicitContentPath);
            if (!Directory.Exists(full))
            {
                throw new InvalidOperationException($"Destination Content directory not found: {full}");
            }
            return full;
        }

        var destinationProject = Get(options, "destination-project") ?? Get(options, "target-project");
        if (!string.IsNullOrWhiteSpace(destinationProject))
        {
            if (!TryResolveExistingUnrealProject(destinationProject, allowUefnProject: true, out var project, out var issue))
            {
                throw new InvalidOperationException(issue);
            }
            var content = Path.Combine(Path.GetDirectoryName(project) ?? "", "Content");
            if (!Directory.Exists(content))
            {
                throw new InvalidOperationException($"Destination project Content directory not found: {content}");
            }
            return content;
        }

        return (string?)config["uefnContentPath"];
    }
}
