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
    private static int Discover()
    {
        var result = new JsonObject
        {
            ["workspace"] = WorkspaceRoot(),
            ["unrealEditorCmd"] = new JsonArray(FindFiles(
                [@"C:\Program Files\Epic Games", @"C:\Program Files\Unreal Engine", @"C:\Program Files (x86)\Epic Games"],
                "UnrealEditor-Cmd.exe").Select(x => JsonValue.Create(x)).ToArray()),
            ["unrealProjects"] = new JsonArray(FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Unreal Projects")], "*.uproject").Select(x => JsonValue.Create(x)).ToArray()),
            ["uefnProjects"] = new JsonArray(FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Fortnite Projects")], "*.uefnproject").Select(x => JsonValue.Create(x)).ToArray()),
            ["epicManifests"] = ReadEpicManifests()
        };
        Console.WriteLine(result.ToJsonString(JsonOptions));
        return 0;
    }

    private static IEnumerable<string> FindFiles(IEnumerable<string> roots, string pattern)
    {
        foreach (var root in roots.Where(Directory.Exists))
        {
            IEnumerable<string> files;
            try
            {
                files = Directory.EnumerateFiles(root, pattern, SearchOption.AllDirectories);
            }
            catch
            {
                continue;
            }

            foreach (var file in files)
            {
                yield return Path.GetFullPath(file);
            }
        }
    }

    private static JsonArray ReadEpicManifests()
    {
        var array = new JsonArray();
        var manifestRoot = @"C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests";
        if (!Directory.Exists(manifestRoot))
        {
            return array;
        }

        foreach (var file in Directory.EnumerateFiles(manifestRoot, "*.item"))
        {
            try
            {
                var json = JsonNode.Parse(File.ReadAllText(file))!.AsObject();
                array.Add(new JsonObject
                {
                    ["displayName"] = (string?)json["DisplayName"],
                    ["appName"] = (string?)json["AppName"],
                    ["installLocation"] = (string?)json["InstallLocation"],
                    ["appVersionString"] = (string?)json["AppVersionString"],
                    ["manifest"] = file
                });
            }
            catch
            {
                // Ignore malformed launcher metadata.
            }
        }
        return array;
    }

    private static int Init(Dictionary<string, List<string>> options)
    {
        var sandbox = Path.GetFullPath(Get(options, "sandbox") ?? FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Unreal Projects")], "*.uproject").FirstOrDefault() ?? "");
        var uefn = Path.GetFullPath(Get(options, "uefn") ?? FindFiles([Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "Fortnite Projects")], "*.uefnproject").FirstOrDefault() ?? "");
        var editorCmd = Path.GetFullPath(Get(options, "editor-cmd") ?? Get(options, "ue-cmd") ?? FindFiles([@"C:\Program Files\Epic Games"], "UnrealEditor-Cmd.exe").FirstOrDefault() ?? "");

        if (!File.Exists(sandbox) || !sandbox.EndsWith(".uproject", StringComparison.OrdinalIgnoreCase))
        {
            return Fail($"Sandbox .uproject not found: {sandbox}");
        }
        if (!File.Exists(uefn) || !uefn.EndsWith(".uefnproject", StringComparison.OrdinalIgnoreCase))
        {
            return Fail($"UEFN .uefnproject not found: {uefn}");
        }
        if (!File.Exists(editorCmd))
        {
            return Fail($"UnrealEditor-Cmd.exe not found: {editorCmd}");
        }

        var uefnRoot = Path.GetDirectoryName(uefn)!;
        var uefnContent = Path.Combine(uefnRoot, "Content");
        if (!Directory.Exists(uefnContent))
        {
            return Fail($"UEFN Content folder not found: {uefnContent}");
        }

        var config = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["workspace"] = WorkspaceRoot(),
            ["sandboxProject"] = sandbox,
            ["sandboxRoot"] = Path.GetDirectoryName(sandbox),
            ["unrealEditorCmd"] = editorCmd,
            ["unrealEditorExe"] = ResolveSiblingExecutable(editorCmd, "UnrealEditor.exe"),
            ["engineRoot"] = Directory.GetParent(Directory.GetParent(Directory.GetParent(editorCmd)!.FullName)!.FullName)!.FullName,
            ["uefnProject"] = uefn,
            ["uefnRoot"] = uefnRoot,
            ["uefnContentPath"] = uefnContent,
            ["unrealEditorFortniteExe"] = ResolveDefaultUefnEditorExe(),
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O")
        };
        SaveJson(ConfigPath(), config);
        Console.WriteLine($"Wrote {ConfigPath()}");
        return 0;
    }

}
