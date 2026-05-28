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
    private static int InstallPlugin(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var sandboxRoot = (string?)config["sandboxRoot"] ?? throw new InvalidOperationException("config.sandboxRoot is missing");
        var sandboxProject = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var source = Path.Combine(WorkspaceRoot(), "unreal", "CodexAssetAutomation");
        var destination = Path.Combine(sandboxRoot, "Plugins", "CodexAssetAutomation");
        if (!Directory.Exists(source))
        {
            return Fail($"Workspace plugin source not found: {source}");
        }

        CopyDirectory(source, destination, overwrite: true, excludedDirectoryNames: ["Binaries", "Intermediate", ".vs"]);
        EnablePluginInProject(sandboxProject, "CodexAssetAutomation");
        EnablePluginInProject(sandboxProject, "PythonScriptPlugin");
        EnablePluginInProject(sandboxProject, "EditorScriptingUtilities");
        Console.WriteLine($"Installed plugin source to {destination}");
        return 0;
    }

    private static void CopyDirectory(string source, string destination, bool overwrite, HashSet<string> excludedDirectoryNames)
    {
        Directory.CreateDirectory(destination);
        foreach (var directory in Directory.EnumerateDirectories(source, "*", SearchOption.AllDirectories))
        {
            var name = Path.GetFileName(directory);
            if (excludedDirectoryNames.Contains(name))
            {
                continue;
            }
            var relative = Path.GetRelativePath(source, directory);
            if (relative.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar).Any(excludedDirectoryNames.Contains))
            {
                continue;
            }
            Directory.CreateDirectory(Path.Combine(destination, relative));
        }

        foreach (var file in Directory.EnumerateFiles(source, "*", SearchOption.AllDirectories))
        {
            var relative = Path.GetRelativePath(source, file);
            if (relative.Split(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar).Any(excludedDirectoryNames.Contains))
            {
                continue;
            }
            var target = Path.Combine(destination, relative);
            Directory.CreateDirectory(Path.GetDirectoryName(target)!);
            File.Copy(file, target, overwrite);
        }
    }

    private static void EnablePluginInProject(string uprojectPath, string pluginName)
    {
        var root = JsonNode.Parse(File.ReadAllText(uprojectPath))!.AsObject();
        var plugins = root["Plugins"] as JsonArray ?? new JsonArray();
        root["Plugins"] = plugins;

        foreach (var node in plugins.OfType<JsonObject>())
        {
            if (string.Equals((string?)node["Name"], pluginName, StringComparison.OrdinalIgnoreCase))
            {
                node["Enabled"] = true;
                File.WriteAllText(uprojectPath, root.ToJsonString(JsonOptions));
                return;
            }
        }

        plugins.Add(new JsonObject
        {
            ["Name"] = pluginName,
            ["Enabled"] = true,
            ["TargetAllowList"] = new JsonArray("Editor")
        });
        File.WriteAllText(uprojectPath, root.ToJsonString(JsonOptions));
    }

    private static int BuildPlugin(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var sandboxProject = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
        var engineRoot = (string?)config["engineRoot"] ?? throw new InvalidOperationException("config.engineRoot is missing");
        var buildBat = Path.Combine(engineRoot, "Build", "BatchFiles", "Build.bat");
        if (!File.Exists(buildBat))
        {
            return Fail($"Build.bat not found: {buildBat}");
        }

        return RunProcess(buildBat, ["UnrealEditor", "Win64", "Development", $"-Project={sandboxProject}", "-WaitMutex", "-NoHotReload", "-NoLiveCoding", "-NoHotReloadFromIDE"], Path.GetDirectoryName(sandboxProject)!);
    }

}
