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
    private static int CommandletTimeoutSeconds(Dictionary<string, List<string>> options)
        => ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");

    private static int RunUnrealCommandlet(JsonObject config, string mode, string? requestPath, string outPath, int timeoutSeconds)
    {
        var editor = (string?)config["unrealEditorCmd"] ?? throw new InvalidOperationException("config.unrealEditorCmd is missing");
        var project = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        EnsureUe5EditorInspectionBridge(project);
        var args = new List<string>
        {
            project,
            "-run=CodexAssetAutomation",
            $"-Mode={mode}",
            $"-Out={outPath}",
            "-unattended",
            "-nop4",
            "-NoSplash"
        };
        if (!mode.Equals("ImportAssets", StringComparison.OrdinalIgnoreCase))
        {
            args.Add("-NoSound");
        }
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("Validate", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("PlanExport", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("AuthorAssets", StringComparison.OrdinalIgnoreCase)
            || mode.Equals("RepairAssets", StringComparison.OrdinalIgnoreCase))
        {
            args.Add("-AllowCommandletRendering");
        }
        if (requestPath is not null)
        {
            args.Add($"-Request={requestPath}");
        }
        var extraPlugins = CommandletExtraPluginsForRequest(mode, requestPath);
        if (extraPlugins.Count > 0)
        {
            args.Add($"-EnablePlugins={string.Join(",", extraPlugins)}");
        }
        return RunProcess(
            editor,
            args,
            Path.GetDirectoryName(project)!,
            timeoutSeconds,
            new Dictionary<string, string>
            {
                ["CODEX_UE5_COMMANDLET"] = "1",
                ["CODEX_UE5_COMMANDLET_MODE"] = mode
            });
    }

    private static IReadOnlyList<string> CommandletExtraPluginsForRequest(string mode, string? requestPath)
    {
        if (!mode.Equals("ImportAssets", StringComparison.OrdinalIgnoreCase)
            || string.IsNullOrWhiteSpace(requestPath)
            || !File.Exists(requestPath))
        {
            return [];
        }

        JsonObject? request;
        try
        {
            request = JsonNode.Parse(File.ReadAllText(requestPath)) as JsonObject;
        }
        catch (JsonException)
        {
            return [];
        }
        catch (IOException)
        {
            return [];
        }

        var plugins = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var import in ((request?["imports"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var sourceFile = (string?)import["source_file"];
            var extension = Path.GetExtension(sourceFile ?? "");
            if (UsdFamilyImportExtensions.Contains(extension))
            {
                plugins.Add("USDImporter");
                plugins.Add("InterchangeOpenUSD");
            }
            if (extension.Equals(".abc", StringComparison.OrdinalIgnoreCase))
            {
                plugins.Add("AlembicImporter");
                plugins.Add("GeometryCache");
            }
        }

        return plugins.ToList();
    }

    private static int RunUnrealEditorPython(JsonObject config, string scriptPath, bool isUefn, int timeoutSeconds, bool enableAudioPlayback = false)
    {
        var project = isUefn
            ? (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing")
            : (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var executable = isUefn ? ResolveUefnEditorExe(config) : ResolveUnrealEditorExe(config);
        if (!isUefn && !TryClearUe5EditorInspectionPendingRequest(project, out var pendingClearError))
        {
            Console.Error.WriteLine(pendingClearError);
            return 1;
        }

        var args = new List<string>
        {
            project,
            $"-ExecutePythonScript={scriptPath}",
            "-unattended",
            "-NoSplash"
        };
        if (!enableAudioPlayback)
        {
            args.Add("-NoSound");
        }
        if (!isUefn)
        {
            args.Add("-nop4");
            args.Add("-NoLiveCoding");
        }
        return RunProcess(executable, args, Path.GetDirectoryName(project)!, timeoutSeconds);
    }

    private static string ResolveUnrealEditorExe(JsonObject config)
    {
        var explicitPath = (string?)config["unrealEditorExe"];
        if (!string.IsNullOrWhiteSpace(explicitPath) && File.Exists(explicitPath))
        {
            return explicitPath;
        }

        var commandletPath = (string?)config["unrealEditorCmd"] ?? throw new InvalidOperationException("config.unrealEditorCmd is missing");
        var sibling = ResolveSiblingExecutable(commandletPath, "UnrealEditor.exe");
        return File.Exists(sibling) ? sibling : commandletPath;
    }

    private static string ResolveUefnEditorExe(JsonObject config)
    {
        var explicitPath = (string?)config["unrealEditorFortniteExe"];
        if (!string.IsNullOrWhiteSpace(explicitPath) && File.Exists(explicitPath))
        {
            return explicitPath;
        }

        var defaultPath = ResolveDefaultUefnEditorExe();
        if (File.Exists(defaultPath))
        {
            return defaultPath;
        }

        throw new InvalidOperationException($"UnrealEditorFortnite executable not found: {defaultPath}");
    }

    private static string ResolveSiblingExecutable(string executablePath, string siblingName)
    {
        var directory = Path.GetDirectoryName(executablePath);
        return string.IsNullOrWhiteSpace(directory) ? siblingName : Path.Combine(directory, siblingName);
    }

    private static string ResolveDefaultUefnEditorExe()
        => @"C:\Program Files\Epic Games\Fortnite\FortniteGame\Binaries\Win64\UnrealEditorFortnite-Win64-Shipping.exe";

    private static string BuildLiveEditorAuthoringPython(string requestPath, string reportPath)
    {
        return PythonScriptTemplates.Render("live_editor_authoring.py").Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static string BuildLiveEditorObservationPython(string requestPath, string reportPath)
    {
        return PythonScriptTemplates.Render("live_editor_observation.py").Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static string BuildLiveEditorValidationPython(string requestPath, string reportPath)
    {
        return PythonScriptTemplates.Render("live_editor_validation.py").Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static string BuildUefnRemoteExistingVerificationBridgePython(
        string remoteExecutionPath,
        string verifierScriptPath,
        string reportPath,
        string bridgeLogPath,
        IReadOnlyList<string> projectMarkers,
        int timeoutSeconds)
    {
        return PythonScriptTemplates.Render("uefn_remote_existing_verification_bridge.py").Replace("__REMOTE_EXECUTION_PATH__", JsonSerializer.Serialize(remoteExecutionPath))
            .Replace("__VERIFY_SCRIPT__", JsonSerializer.Serialize(verifierScriptPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath))
            .Replace("__BRIDGE_LOG_PATH__", JsonSerializer.Serialize(bridgeLogPath))
            .Replace("__PROJECT_MARKERS__", JsonSerializer.Serialize(projectMarkers))
            .Replace("__TIMEOUT_SECONDS__", timeoutSeconds.ToString(CultureInfo.InvariantCulture));
    }

    private static string BuildUefnRemoteVerificationBridgePython(
        string uefnExe,
        string uefnProject,
        string remoteExecutionPath,
        string verifierScriptPath,
        string reportPath,
        string uefnProcessLogPath,
        IReadOnlyList<string> projectMarkers,
        int timeoutSeconds)
    {
        return PythonScriptTemplates.Render("uefn_remote_verification_bridge.py").Replace("__UEFN_EXE__", JsonSerializer.Serialize(uefnExe))
            .Replace("__UEFN_PROJECT__", JsonSerializer.Serialize(uefnProject))
            .Replace("__REMOTE_EXECUTION_PATH__", JsonSerializer.Serialize(remoteExecutionPath))
            .Replace("__VERIFY_SCRIPT__", JsonSerializer.Serialize(verifierScriptPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath))
            .Replace("__UEFN_PROCESS_LOG_PATH__", JsonSerializer.Serialize(uefnProcessLogPath))
            .Replace("__PROJECT_MARKERS__", JsonSerializer.Serialize(projectMarkers))
            .Replace("__TIMEOUT_SECONDS__", timeoutSeconds.ToString(CultureInfo.InvariantCulture));
    }

    private static string BuildUefnVerificationPython(string requestPath, string reportPath)
    {
        return PythonScriptTemplates.Render("uefn_verification.py").Replace("__REQUEST_PATH__", JsonSerializer.Serialize(requestPath))
            .Replace("__REPORT_PATH__", JsonSerializer.Serialize(reportPath));
    }

    private static int RunProcess(
        string executable,
        IReadOnlyList<string> args,
        string workingDirectory,
        int timeoutSeconds = 0,
        IReadOnlyDictionary<string, string>? environment = null)
    {
        var logPath = Path.Combine(StateRoot(), "logs", $"{Path.GetFileNameWithoutExtension(executable)}-{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}.log");
        var psi = new ProcessStartInfo(executable)
        {
            WorkingDirectory = workingDirectory,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true
        };
        foreach (var arg in args)
        {
            psi.ArgumentList.Add(arg);
        }
        if (environment is not null)
        {
            foreach (var (key, value) in environment)
            {
                psi.Environment[key] = value;
            }
        }

        using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {executable}");
        var output = new StringBuilder();
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        if (timeoutSeconds > 0)
        {
            if (!process.WaitForExit(TimeSpan.FromSeconds(timeoutSeconds)))
            {
                try
                {
                    process.Kill(entireProcessTree: true);
                }
                catch
                {
                    // Best effort cleanup after an editor timeout.
                }
                output.AppendLine($"Process timed out after {timeoutSeconds} seconds.");
                File.WriteAllText(logPath, output.ToString());
                Console.WriteLine($"Log: {logPath}");
                return 124;
            }
            process.WaitForExit();
        }
        else
        {
            process.WaitForExit();
        }
        File.WriteAllText(logPath, output.ToString());
        Console.WriteLine($"Log: {logPath}");
        return process.ExitCode;
    }

    private static bool IsUnder(string path, string root)
        => CodexPathRules.IsUnder(path, root);

    private static string NormalizeHostPathKey(string path)
        => CodexPathRules.NormalizeHostPathKey(path);

    private static string HashPacketForApproval(JsonObject packet)
    {
        var clone = packet.DeepClone().AsObject();
        clone.Remove("approval");
        clone.Remove("export");
        clone.Remove("packetHash");
        return Sha256Text(clone.ToJsonString(new JsonSerializerOptions { WriteIndented = false }));
    }

    private static string Sha256File(string path)
    {
        using var stream = File.OpenRead(path);
        return Convert.ToHexString(SHA256.HashData(stream)).ToLowerInvariant();
    }

    private static string Sha256Text(string text)
    {
        return Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(text))).ToLowerInvariant();
    }
}
