using System.Diagnostics;
using System.Text;
using System.Text.Json.Nodes;

namespace CodexUefnTools.Cli;

internal static partial class Program
{
    private static int RunUefnRemoteExistingPythonVerification(
        JsonObject config,
        string verifierScriptPath,
        string reportPath,
        IReadOnlyList<string> projectMounts,
        int timeoutSeconds)
    {
        var uefnProject = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var uefnPython = ResolveUefnPythonExe(config);
        var remoteExecutionPath = ResolveUefnRemoteExecutionPath(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var bridgeScriptPath = Path.Combine(StateRoot(), "scripts", $"VerifyUefnRemoteExisting-{id}.py");
        var bridgeLogPath = Path.Combine(StateRoot(), "logs", $"VerifyUefnRemoteExisting-{id}.json");
        var markers = projectMounts
            .Concat([Path.GetFileNameWithoutExtension(uefnProject), uefnProject])
            .Where(x => !string.IsNullOrWhiteSpace(x))
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();

        File.WriteAllText(
            bridgeScriptPath,
            BuildUefnRemoteExistingVerificationBridgePython(
                remoteExecutionPath,
                verifierScriptPath,
                reportPath,
                bridgeLogPath,
                markers,
                timeoutSeconds),
            Encoding.UTF8);

        Console.WriteLine($"UEFN remote bridge log: {bridgeLogPath}");
        var processTimeout = timeoutSeconds > 0 ? timeoutSeconds + 30 : 0;
        return RunProcess(uefnPython, [bridgeScriptPath], WorkspaceRoot(), processTimeout);
    }

    private static void WriteTextIfChanged(string path, string text)
    {
        if (File.Exists(path) && string.Equals(File.ReadAllText(path, Encoding.UTF8), text, StringComparison.Ordinal))
        {
            return;
        }
        File.WriteAllText(path, text, Encoding.UTF8);
    }

    private static void WriteUefnBridgeFailureReport(
        string reportPath,
        string code,
        string message,
        JsonObject? bridge = null,
        string runtime = "uefn_remote_not_proven")
    {
        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = runtime,
            ["status"] = "failed",
            ["asset_checks"] = new JsonArray(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = new JsonArray
            {
                new JsonObject
                {
                    ["severity"] = "error",
                    ["code"] = code,
                    ["message"] = message
                }
            },
            ["bridge"] = bridge ?? new JsonObject()
        };
        SaveJson(reportPath, report);
    }

    private static JsonArray GetRunningProcessIdsByExecutableName(string executable)
    {
        var processName = Path.GetFileNameWithoutExtension(executable);
        var processIds = new JsonArray();
        if (string.IsNullOrWhiteSpace(processName))
        {
            return processIds;
        }

        try
        {
            foreach (var process in Process.GetProcessesByName(processName))
            {
                using (process)
                {
                    processIds.Add(process.Id);
                }
            }
        }
        catch
        {
            // Best effort process preflight; verification reports carry the actual runtime result.
        }

        return processIds;
    }

    private static string ResolveUefnPythonExe(JsonObject config)
    {
        var root = ResolveUefnInstallRoot(config);
        var python = Path.Combine(root, "Engine", "Binaries", "ThirdParty", "Python3", "Win64", "python.exe");
        if (File.Exists(python))
        {
            return python;
        }

        var engineRoot = (string?)config["engineRoot"];
        if (!string.IsNullOrWhiteSpace(engineRoot))
        {
            var fallback = Path.Combine(engineRoot, "Binaries", "ThirdParty", "Python3", "Win64", "python.exe");
            if (File.Exists(fallback))
            {
                return fallback;
            }
        }

        return "python";
    }

    private static string ResolveUefnRemoteExecutionPath(JsonObject config)
    {
        var root = ResolveUefnInstallRoot(config);
        var path = Path.Combine(root, "Engine", "Plugins", "Experimental", "PythonScriptPlugin", "Content", "Python", "remote_execution.py");
        if (File.Exists(path))
        {
            return path;
        }

        throw new InvalidOperationException($"UEFN Python remote_execution.py not found: {path}");
    }

    private static string ResolveUefnInstallRoot(JsonObject config)
    {
        var executable = ResolveUefnEditorExe(config);
        var dir = new DirectoryInfo(Path.GetDirectoryName(executable) ?? ".");
        while (dir is not null)
        {
            if (Directory.Exists(Path.Combine(dir.FullName, "Engine"))
                && Directory.Exists(Path.Combine(dir.FullName, "FortniteGame")))
            {
                return dir.FullName;
            }
            dir = dir.Parent;
        }

        throw new InvalidOperationException($"Unable to resolve UEFN install root from executable: {executable}");
    }

    private static List<string> BuildUefnProjectMounts(JsonObject config)
    {
        var projectPath = (string?)config["uefnProject"];
        var mounts = new List<string>();

        void AddMount(string? value)
        {
            if (string.IsNullOrWhiteSpace(value))
            {
                return;
            }

            var normalized = value.Trim().Trim('/');
            if (string.IsNullOrWhiteSpace(normalized))
            {
                return;
            }

            if (!mounts.Contains(normalized, StringComparer.OrdinalIgnoreCase))
            {
                mounts.Add(normalized);
            }
        }

        if (!string.IsNullOrWhiteSpace(projectPath))
        {
            AddMount(Path.GetFileNameWithoutExtension(projectPath));
        }

        if (!string.IsNullOrWhiteSpace(projectPath) && File.Exists(projectPath))
        {
            var project = JsonNode.Parse(File.ReadAllText(projectPath))?.AsObject();
            AddMount((string?)project?["title"]);
            AddMount((string?)project?["name"]);
            foreach (var plugin in ((project?["plugins"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                if (plugin["bIsRoot"]?.GetValue<bool>() == true)
                {
                    AddMount((string?)plugin["name"]);
                }
            }
        }

        return mounts;
    }
}
