using System.Diagnostics;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;

namespace CodexUefnTools.Cli;

internal static class Program
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true
    };

    private static int Main(string[] args)
    {
        try
        {
            if (args.Length == 0 || args[0] is "-h" or "--help" or "help")
            {
                PrintHelp();
                return 0;
            }

            var command = args[0].ToLowerInvariant();
            var options = ParseOptions(args.Skip(1).ToArray());
            return command switch
            {
                "discover" => Discover(),
                "init" => Init(options),
                "install-plugin" => InstallPlugin(options),
                "build-plugin" => BuildPlugin(options),
                "capability" => RunCommandletMode("Capability", options),
                "validate" => RunAssetMode("Validate", options),
                "observe" => RunAssetMode("Observe", options),
                "import" => ImportAssetFiles(options),
                "plan" => PlanExport(options),
                "approve" => ApprovePacket(options),
                "export" => ExecuteApprovedExport(options),
                "rollback" => Rollback(options),
                "quarantine" => Quarantine(options),
                _ => Fail($"Unknown command '{args[0]}'. Run 'codex-uefn help'.")
            };
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine(ex.Message);
            return 1;
        }
    }

    private static void PrintHelp()
    {
        Console.WriteLine("""
Codex UEFN Tools

Commands:
  discover
  init --sandbox <project.uproject> --uefn <project.uefnproject>
  install-plugin
  build-plugin
  capability
  validate --asset /Game/Path/Asset [--asset /Game/Other/Asset]
  observe --asset /Game/Path/Asset
  import --file <quarantined-file> --dest /Game/Folder [--kind auto|static-mesh|skeletal-mesh|animation] [--skeleton /Game/Path/Skeleton] [--replace-existing]
  plan --asset /Game/Path/Asset [--conflict skip|overwrite]
  approve --packet <packet-id-or-path> [--allow-waivers]
  export --packet <packet-id-or-path>
  rollback --manifest <rollback-id-or-path>
  quarantine add --file <downloaded-asset> [--source-url <url>] [--license <text>]
""");
    }

    private static Dictionary<string, List<string>> ParseOptions(string[] args)
    {
        var result = new Dictionary<string, List<string>>(StringComparer.OrdinalIgnoreCase);
        for (var i = 0; i < args.Length; i++)
        {
            var token = args[i];
            if (!token.StartsWith("--", StringComparison.Ordinal))
            {
                result.TryAdd("_", []);
                result["_"].Add(token);
                continue;
            }

            var key = token[2..];
            var value = "true";
            var equalsIndex = key.IndexOf('=');
            if (equalsIndex >= 0)
            {
                value = key[(equalsIndex + 1)..];
                key = key[..equalsIndex];
            }
            else if (i + 1 < args.Length && !args[i + 1].StartsWith("--", StringComparison.Ordinal))
            {
                value = args[++i];
            }

            result.TryAdd(key, []);
            result[key].Add(value);
        }
        return result;
    }

    private static string? Get(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) && values.Count > 0 ? values[^1] : null;

    private static bool Has(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) && values.Any(v => v.Equals("true", StringComparison.OrdinalIgnoreCase));

    private static List<string> GetMany(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) ? values : [];

    private static int Fail(string message)
    {
        Console.Error.WriteLine(message);
        return 1;
    }

    private static string WorkspaceRoot()
    {
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        while (dir is not null)
        {
            if (File.Exists(Path.Combine(dir.FullName, "BuildDoc.md")))
            {
                return dir.FullName;
            }
            dir = dir.Parent;
        }
        return Directory.GetCurrentDirectory();
    }

    private static string StateRoot()
    {
        var root = Path.Combine(WorkspaceRoot(), ".codexuefn");
        Directory.CreateDirectory(root);
        Directory.CreateDirectory(Path.Combine(root, "requests"));
        Directory.CreateDirectory(Path.Combine(root, "reports"));
        Directory.CreateDirectory(Path.Combine(root, "packets"));
        Directory.CreateDirectory(Path.Combine(root, "rollback"));
        Directory.CreateDirectory(Path.Combine(root, "logs"));
        Directory.CreateDirectory(Path.Combine(root, "quarantine"));
        return root;
    }

    private static string ConfigPath() => Path.Combine(StateRoot(), "config.json");

    private static JsonObject LoadConfig()
    {
        var path = ConfigPath();
        if (!File.Exists(path))
        {
            throw new InvalidOperationException("Tool config is missing. Run 'dotnet run --project src/CodexUefnTools.Cli -- init --sandbox <uproject> --uefn <uefnproject>'.");
        }
        return JsonNode.Parse(File.ReadAllText(path))!.AsObject();
    }

    private static void SaveJson(string path, JsonNode node)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, node.ToJsonString(JsonOptions));
    }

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
            ["engineRoot"] = Directory.GetParent(Directory.GetParent(Directory.GetParent(editorCmd)!.FullName)!.FullName)!.FullName,
            ["uefnProject"] = uefn,
            ["uefnRoot"] = uefnRoot,
            ["uefnContentPath"] = uefnContent,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O")
        };
        SaveJson(ConfigPath(), config);
        Console.WriteLine($"Wrote {ConfigPath()}");
        return 0;
    }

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

    private static int RunAssetMode(string mode, Dictionary<string, List<string>> options)
    {
        var assets = CollectAssets(options);
        if (assets.Count == 0)
        {
            return Fail("At least one --asset is required.");
        }

        var request = BaseRequest(options);
        request["assets"] = new JsonArray(assets.Select(x => JsonValue.Create(x)).ToArray());
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase))
        {
            var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
            var outputDir = Path.Combine(StateRoot(), "observations", id);
            Directory.CreateDirectory(outputDir);
            request["observation_output_dir"] = outputDir;
        }
        return RunCommandletMode(mode, options, request);
    }

    private static List<string> CollectAssets(Dictionary<string, List<string>> options)
    {
        var assets = new List<string>();
        assets.AddRange(GetMany(options, "asset"));
        foreach (var group in GetMany(options, "assets"))
        {
            assets.AddRange(group.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries));
        }
        return assets.Distinct(StringComparer.OrdinalIgnoreCase).ToList();
    }

    private static JsonObject BaseRequest(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var conflict = Get(options, "conflict") ?? "skip";
        if (conflict is not ("skip" or "overwrite"))
        {
            throw new InvalidOperationException("--conflict must be 'skip' or 'overwrite'.");
        }

        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["destination_content_path"] = (string?)config["uefnContentPath"],
            ["conflict_policy"] = conflict
        };
    }

    private static int RunCommandletMode(string mode, Dictionary<string, List<string>> options, JsonObject? request = null)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"{mode}-{id}.json");
        var outPath = Path.Combine(StateRoot(), "reports", $"{mode}-{id}.json");
        if (request is not null)
        {
            SaveJson(requestPath, request);
        }

        var exit = RunUnrealCommandlet(config, mode, request is null ? null : requestPath, outPath);
        if (File.Exists(outPath))
        {
            Console.WriteLine(outPath);
            if (exit == 0)
            {
                var report = JsonNode.Parse(File.ReadAllText(outPath))?.AsObject();
                if (string.Equals((string?)report?["status"], "failed", StringComparison.OrdinalIgnoreCase))
                {
                    return 1;
                }
            }
        }
        return exit;
    }

    private static int PlanExport(Dictionary<string, List<string>> options)
    {
        var assets = CollectAssets(options);
        if (assets.Count == 0)
        {
            return Fail("At least one --asset is required.");
        }

        var config = LoadConfig();
        var request = BaseRequest(options);
        request["assets"] = new JsonArray(assets.Select(x => JsonValue.Create(x)).ToArray());

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"PlanExport-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"PlanExport-{id}.json");
        SaveJson(requestPath, request);

        var exit = RunUnrealCommandlet(config, "PlanExport", requestPath, reportPath);
        if (exit != 0)
        {
            return exit;
        }

        var plan = JsonNode.Parse(File.ReadAllText(reportPath))!.AsObject();
        var packet = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["packetId"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["request"] = request.DeepClone(),
            ["planReportPath"] = reportPath,
            ["plan"] = plan,
            ["hostEvidence"] = BuildHostEvidence(plan, (string?)config["uefnContentPath"] ?? ""),
            ["approval"] = null
        };
        packet["packetHash"] = HashPacketForApproval(packet);

        var packetPath = Path.Combine(StateRoot(), "packets", $"{id}.json");
        SaveJson(packetPath, packet);
        Console.WriteLine(packetPath);
        return 0;
    }

    private static int ImportAssetFiles(Dictionary<string, List<string>> options)
    {
        var files = GetMany(options, "file").Select(Path.GetFullPath).Distinct(StringComparer.OrdinalIgnoreCase).ToList();
        if (files.Count == 0)
        {
            return Fail("At least one --file is required.");
        }

        var destinationPath = Get(options, "dest") ?? Get(options, "destination");
        if (string.IsNullOrWhiteSpace(destinationPath) || !destinationPath.StartsWith("/Game/", StringComparison.Ordinal))
        {
            return Fail("--dest must be a /Game/... sandbox content path.");
        }

        var importKind = Get(options, "kind") ?? Get(options, "import-kind") ?? Get(options, "type") ?? "auto";
        var skeletonAsset = Get(options, "skeleton") ?? Get(options, "skeleton-asset");
        var imports = new JsonArray();
        foreach (var file in files)
        {
            if (!File.Exists(file))
            {
                return Fail($"Import file not found: {file}");
            }

            var hash = Sha256File(file);
            var metadataPath = Path.Combine(StateRoot(), "quarantine", hash, "metadata.json");
            if (!File.Exists(metadataPath))
            {
                return Fail($"File must be quarantined before import: {file}. Run 'quarantine add --file <path>' first.");
            }

            var metadata = JsonNode.Parse(File.ReadAllText(metadataPath))!.AsObject();
            var storedFile = (string?)metadata["storedFile"];
            var sourceFile = !string.IsNullOrWhiteSpace(storedFile) && File.Exists(storedFile) ? storedFile : file;
            imports.Add(new JsonObject
            {
                ["source_file"] = Path.GetFullPath(sourceFile),
                ["original_file"] = file,
                ["quarantine_id"] = hash,
                ["destination_path"] = destinationPath,
                ["import_kind"] = importKind,
                ["skeleton_asset"] = skeletonAsset,
                ["replace_existing"] = Has(options, "replace-existing")
            });
        }

        var request = BaseRequest(options);
        request["imports"] = imports;
        return RunCommandletMode("ImportAssets", options, request);
    }

    private static JsonObject BuildHostEvidence(JsonObject plan, string uefnContentPath)
    {
        var files = new JsonArray();
        foreach (var node in (plan["package_files"] as JsonArray) ?? [])
        {
            if (node is not JsonObject file)
            {
                continue;
            }
            var source = (string?)file["source_file"] ?? "";
            var dest = (string?)file["destination_file"] ?? "";
            files.Add(new JsonObject
            {
                ["package"] = (string?)file["package"],
                ["sourceFile"] = source,
                ["sourceExists"] = File.Exists(source),
                ["sourceSha256"] = File.Exists(source) ? Sha256File(source) : null,
                ["sourceLastWriteUtc"] = File.Exists(source) ? File.GetLastWriteTimeUtc(source).ToString("O") : null,
                ["destinationFile"] = dest,
                ["destinationInsideUefnContent"] = IsUnder(dest, uefnContentPath),
                ["destinationExists"] = File.Exists(dest),
                ["destinationSha256"] = File.Exists(dest) ? Sha256File(dest) : null,
                ["destinationLastWriteUtc"] = File.Exists(dest) ? File.GetLastWriteTimeUtc(dest).ToString("O") : null
            });
        }
        return new JsonObject
        {
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnContentPath"] = uefnContentPath,
            ["files"] = files
        };
    }

    private static int ApprovePacket(Dictionary<string, List<string>> options)
    {
        var packetPath = ResolvePacketPath(Get(options, "packet"));
        var packet = JsonNode.Parse(File.ReadAllText(packetPath))!.AsObject();
        var expectedHash = (string?)packet["packetHash"];
        var actualHash = HashPacketForApproval(packet);
        if (!string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
        {
            return Fail("Packet content hash does not match. Recreate the export plan before approval.");
        }

        var validation = packet["plan"]?["validation"]?.AsObject();
        var errors = (double?)validation?["error_count"] ?? 0;
        var waivers = (double?)validation?["waiver_required_count"] ?? 0;
        var allowWaivers = Has(options, "allow-waivers");
        if (errors > 0)
        {
            return Fail($"Packet has {errors:0} validation error(s); approval refused.");
        }
        if (waivers > 0 && !allowWaivers)
        {
            return Fail($"Packet has {waivers:0} waiver-required item(s). Re-run approve with --allow-waivers to make that explicit.");
        }

        packet["approval"] = new JsonObject
        {
            ["approvedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["approvedPacketHash"] = expectedHash,
            ["allowWaivers"] = allowWaivers,
            ["expiresUtc"] = DateTimeOffset.UtcNow.AddHours(24).ToString("O"),
            ["approvedBy"] = Environment.UserName
        };
        SaveJson(packetPath, packet);
        Console.WriteLine($"Approved {packetPath}");
        return 0;
    }

    private static int ExecuteApprovedExport(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var packetPath = ResolvePacketPath(Get(options, "packet"));
        var packet = JsonNode.Parse(File.ReadAllText(packetPath))!.AsObject();
        var approval = packet["approval"]?.AsObject();
        if (approval is null)
        {
            return Fail("Packet is not approved. Run approve first.");
        }

        var expectedHash = (string?)approval["approvedPacketHash"];
        var actualHash = HashPacketForApproval(packet);
        if (!string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
        {
            return Fail("Approved packet hash is stale. Recreate and approve the export plan.");
        }
        if (DateTimeOffset.TryParse((string?)approval["expiresUtc"], out var expires) && expires < DateTimeOffset.UtcNow)
        {
            return Fail("Approval expired. Recreate or reapprove the packet.");
        }

        var uefnContentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var currentEvidence = BuildHostEvidence(packet["plan"]!.AsObject(), uefnContentPath);
        var evidenceDiff = CompareEvidence(packet["hostEvidence"]!.AsObject(), currentEvidence);
        if (evidenceDiff.Count > 0)
        {
            Console.Error.WriteLine("Packet is stale:");
            foreach (var diff in evidenceDiff)
            {
                Console.Error.WriteLine($"  {diff}");
            }
            return 1;
        }

        var rollbackManifest = CreateRollbackManifest(packet, uefnContentPath);
        var request = packet["request"]!.DeepClone().AsObject();
        request["approved"] = true;
        request["allow_waivers"] = (bool?)approval["allowWaivers"] ?? false;
        var id = (string?)packet["packetId"] ?? Path.GetFileNameWithoutExtension(packetPath);
        var requestPath = Path.Combine(StateRoot(), "requests", $"ExecuteExport-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"ExecuteExport-{id}.json");
        SaveJson(requestPath, request);

        var exit = RunUnrealCommandlet(config, "ExecuteExport", requestPath, reportPath);
        packet["export"] = new JsonObject
        {
            ["executedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["rollbackManifest"] = rollbackManifest,
            ["exitCode"] = exit
        };
        SaveJson(packetPath, packet);
        Console.WriteLine(reportPath);
        Console.WriteLine($"Rollback manifest: {rollbackManifest}");
        return exit;
    }

    private static List<string> CompareEvidence(JsonObject before, JsonObject now)
    {
        var diffs = new List<string>();
        var beforeFiles = ((before["files"] as JsonArray) ?? []).OfType<JsonObject>().ToDictionary(x => (string?)x["destinationFile"] ?? Guid.NewGuid().ToString(), StringComparer.OrdinalIgnoreCase);
        foreach (var current in ((now["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var dest = (string?)current["destinationFile"] ?? "";
            if (!beforeFiles.TryGetValue(dest, out var original))
            {
                diffs.Add($"New destination entry: {dest}");
                continue;
            }
            foreach (var key in new[] { "sourceSha256", "destinationSha256", "destinationExists" })
            {
                if (!JsonNode.DeepEquals(original[key], current[key]))
                {
                    diffs.Add($"{key} changed for {dest}");
                }
            }
        }
        return diffs;
    }

    private static string CreateRollbackManifest(JsonObject packet, string uefnContentPath)
    {
        var packetId = (string?)packet["packetId"] ?? Guid.NewGuid().ToString("N");
        var root = Path.Combine(StateRoot(), "rollback", packetId);
        var snapshotRoot = Path.Combine(root, "snapshots");
        Directory.CreateDirectory(snapshotRoot);

        var entries = new JsonArray();
        foreach (var file in ((packet["hostEvidence"]?["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var dest = (string?)file["destinationFile"] ?? "";
            if (!IsUnder(dest, uefnContentPath))
            {
                throw new InvalidOperationException($"Refusing rollback snapshot outside UEFN Content: {dest}");
            }
            var existed = File.Exists(dest);
            string? snapshot = null;
            if (existed)
            {
                snapshot = Path.Combine(snapshotRoot, Sha256Text(dest) + Path.GetExtension(dest));
                File.Copy(dest, snapshot, overwrite: true);
            }

            entries.Add(new JsonObject
            {
                ["destinationFile"] = dest,
                ["existedBefore"] = existed,
                ["snapshotFile"] = snapshot,
                ["sha256Before"] = existed ? Sha256File(dest) : null
            });
        }

        var manifest = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["packetId"] = packetId,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnContentPath"] = uefnContentPath,
            ["entries"] = entries
        };
        var path = Path.Combine(root, "rollback.json");
        SaveJson(path, manifest);
        return path;
    }

    private static int Rollback(Dictionary<string, List<string>> options)
    {
        var manifestPath = ResolveRollbackPath(Get(options, "manifest") ?? Get(options, "rollback"));
        var manifest = JsonNode.Parse(File.ReadAllText(manifestPath))!.AsObject();
        var uefnContentPath = (string?)manifest["uefnContentPath"] ?? throw new InvalidOperationException("Rollback manifest missing uefnContentPath.");
        var failures = new JsonArray();
        foreach (var entry in ((manifest["entries"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var dest = (string?)entry["destinationFile"] ?? "";
            if (!IsUnder(dest, uefnContentPath))
            {
                throw new InvalidOperationException($"Refusing rollback outside UEFN Content: {dest}");
            }
            var existedBefore = (bool?)entry["existedBefore"] ?? false;
            var snapshot = (string?)entry["snapshotFile"];
            try
            {
                if (existedBefore)
                {
                    if (snapshot is null || !File.Exists(snapshot))
                    {
                        throw new InvalidOperationException($"Missing rollback snapshot for {dest}");
                    }
                    Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                    File.Copy(snapshot, dest, overwrite: true);
                }
                else if (File.Exists(dest))
                {
                    File.Delete(dest);
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                failures.Add(new JsonObject
                {
                    ["destinationFile"] = dest,
                    ["error"] = ex.Message,
                    ["likelyCause"] = "file_locked_or_permission_denied"
                });
            }
        }
        if (failures.Count > 0)
        {
            manifest["pendingRollbackUtc"] = DateTimeOffset.UtcNow.ToString("O");
            manifest["pendingFailures"] = failures;
            SaveJson(manifestPath, manifest);
            Console.Error.WriteLine($"Rollback is pending for {failures.Count} locked or inaccessible file(s): {manifestPath}");
            return 2;
        }
        Console.WriteLine($"Rolled back {manifestPath}");
        return 0;
    }

    private static int Quarantine(Dictionary<string, List<string>> options)
    {
        var subcommand = GetMany(options, "_").FirstOrDefault()?.ToLowerInvariant();
        if (subcommand != "add")
        {
            return Fail("Usage: quarantine add --file <path> [--source-url <url>] [--license <text>]");
        }
        var file = Get(options, "file");
        if (file is null || !File.Exists(file))
        {
            return Fail($"Downloaded asset file not found: {file}");
        }
        var hash = Sha256File(file);
        var dir = Path.Combine(StateRoot(), "quarantine", hash);
        Directory.CreateDirectory(dir);
        var dest = Path.Combine(dir, Path.GetFileName(file));
        File.Copy(file, dest, overwrite: true);
        var meta = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["quarantineId"] = hash,
            ["originalFile"] = Path.GetFullPath(file),
            ["storedFile"] = dest,
            ["sha256"] = hash,
            ["sizeBytes"] = new FileInfo(file).Length,
            ["sourceUrl"] = Get(options, "source-url"),
            ["license"] = Get(options, "license") ?? "unknown",
            ["addedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["status"] = "quarantined_not_export_eligible"
        };
        SaveJson(Path.Combine(dir, "metadata.json"), meta);
        Console.WriteLine(Path.Combine(dir, "metadata.json"));
        return 0;
    }

    private static string ResolvePacketPath(string? idOrPath)
    {
        if (string.IsNullOrWhiteSpace(idOrPath))
        {
            throw new InvalidOperationException("--packet is required.");
        }
        if (File.Exists(idOrPath))
        {
            return Path.GetFullPath(idOrPath);
        }
        var path = Path.Combine(StateRoot(), "packets", idOrPath.EndsWith(".json", StringComparison.OrdinalIgnoreCase) ? idOrPath : $"{idOrPath}.json");
        if (!File.Exists(path))
        {
            throw new InvalidOperationException($"Packet not found: {idOrPath}");
        }
        return path;
    }

    private static string ResolveRollbackPath(string? idOrPath)
    {
        if (string.IsNullOrWhiteSpace(idOrPath))
        {
            throw new InvalidOperationException("--manifest is required.");
        }
        if (File.Exists(idOrPath))
        {
            return Path.GetFullPath(idOrPath);
        }
        var path = Path.Combine(StateRoot(), "rollback", idOrPath, "rollback.json");
        if (!File.Exists(path))
        {
            throw new InvalidOperationException($"Rollback manifest not found: {idOrPath}");
        }
        return path;
    }

    private static int RunUnrealCommandlet(JsonObject config, string mode, string? requestPath, string outPath)
    {
        var editor = (string?)config["unrealEditorCmd"] ?? throw new InvalidOperationException("config.unrealEditorCmd is missing");
        var project = (string?)config["sandboxProject"] ?? throw new InvalidOperationException("config.sandboxProject is missing");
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
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase))
        {
            args.Add("-AllowCommandletRendering");
        }
        if (requestPath is not null)
        {
            args.Add($"-Request={requestPath}");
        }
        return RunProcess(editor, args, Path.GetDirectoryName(project)!);
    }

    private static int RunProcess(string executable, IReadOnlyList<string> args, string workingDirectory)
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

        using var process = Process.Start(psi) ?? throw new InvalidOperationException($"Failed to start {executable}");
        var output = new StringBuilder();
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) output.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        process.WaitForExit();
        File.WriteAllText(logPath, output.ToString());
        Console.WriteLine($"Log: {logPath}");
        return process.ExitCode;
    }

    private static bool IsUnder(string path, string root)
    {
        if (string.IsNullOrWhiteSpace(path) || string.IsNullOrWhiteSpace(root))
        {
            return false;
        }
        var fullPath = Path.GetFullPath(path).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar) + Path.DirectorySeparatorChar;
        var fullRoot = Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar) + Path.DirectorySeparatorChar;
        return fullPath.StartsWith(fullRoot, StringComparison.OrdinalIgnoreCase);
    }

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
