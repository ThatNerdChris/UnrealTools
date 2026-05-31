using System.Text.Json;
using System.Text.Json.Nodes;

namespace CodexUefnTools.Tests;

internal static class FakeExternalTool
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true
    };

    public static bool TryRun(string[] args, out int exitCode)
    {
        exitCode = 0;

        if (args.Length >= 2
            && string.Equals(args[0], "-m", StringComparison.Ordinal)
            && string.Equals(args[1], "py_compile", StringComparison.Ordinal))
        {
            return true;
        }

        var processName = Path.GetFileNameWithoutExtension(Environment.ProcessPath ?? "");
        if (string.Equals(processName, "UnrealEditorFortnite-Win64-Shipping", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        if (string.Equals(Environment.GetEnvironmentVariable("CODEX_UE5_COMMANDLET"), "1", StringComparison.Ordinal))
        {
            exitCode = RunFakeUnrealCommandlet(args);
            return true;
        }

        return false;
    }

    private static int RunFakeUnrealCommandlet(string[] args)
    {
        var mode = ReadSwitch(args, "-Mode=") ?? "Unknown";
        var outPath = ReadSwitch(args, "-Out=");
        if (string.IsNullOrWhiteSpace(outPath))
        {
            Console.Error.WriteLine("Fake commandlet missing -Out.");
            return 2;
        }

        var requestPath = ReadSwitch(args, "-Request=");
        var request = !string.IsNullOrWhiteSpace(requestPath) && File.Exists(requestPath)
            ? JsonNode.Parse(File.ReadAllText(requestPath))?.AsObject()
            : null;

        Directory.CreateDirectory(Path.GetDirectoryName(outPath)!);
        var report = mode.ToLowerInvariant() switch
        {
            "capability" => new JsonObject
            {
                ["status"] = "completed",
                ["mode"] = "capability",
                ["capabilities"] = new JsonArray("fixture_commandlet")
            },
            "validate" => BuildValidateReport(request),
            "observe" => BuildObserveReport(request),
            "importassets" => BuildImportAssetsReport(request, outPath),
            "planexport" => BuildPlanExportReport(request, outPath),
            "authorassets" => BuildEditReport("author_assets", request),
            "repairassets" => BuildEditReport("repair_assets", request),
            "executeexport" => BuildExecuteExportReport(request),
            _ => new JsonObject
            {
                ["status"] = "completed",
                ["mode"] = mode
            }
        };

        File.WriteAllText(outPath, report.ToJsonString(JsonOptions));
        Console.WriteLine($"fake-commandlet {mode}");
        return 0;
    }

    private static JsonObject BuildValidateReport(JsonObject? request)
    {
        var assets = ReadAssets(request);
        var assetReports = new JsonArray();
        foreach (var asset in assets)
        {
            assetReports.Add(new JsonObject
            {
                ["asset"] = asset,
                ["status"] = "passed",
                ["ready"] = true,
                ["issues"] = new JsonArray()
            });
        }

        return new JsonObject
        {
            ["status"] = "passed",
            ["mode"] = "validate",
            ["ready"] = true,
            ["error_count"] = 0,
            ["waiver_required_count"] = 0,
            ["unknown_is_pass"] = false,
            ["assets"] = assetReports
        };
    }

    private static JsonObject BuildObserveReport(JsonObject? request)
    {
        return new JsonObject
        {
            ["status"] = "observation_bundle_ready",
            ["mode"] = "observe",
            ["assets"] = new JsonArray(ReadAssets(request).Select(asset => JsonValue.Create(asset)).ToArray())
        };
    }

    private static JsonObject BuildEditReport(string mode, JsonObject? request)
    {
        return new JsonObject
        {
            ["status"] = "completed",
            ["mode"] = mode,
            ["operations"] = request?["operations"]?.DeepClone() ?? new JsonArray()
        };
    }

    private static JsonObject BuildImportAssetsReport(JsonObject? request, string outPath)
    {
        var imports = new JsonArray();
        foreach (var import in (request?["imports"] as JsonArray ?? []).OfType<JsonObject>())
        {
            var originalFile = (string?)import["original_file"] ?? (string?)import["source_file"] ?? "";
            var destination = ((string?)import["destination_path"] ?? "/Game/Imported").TrimEnd('/');
            var stem = SanitizePackagePart(Path.GetFileNameWithoutExtension(originalFile));
            var package = $"{destination}/{stem}";
            var packageFile = CreateFakePackageFile(outPath, $"{stem}.uasset");
            imports.Add(new JsonObject
            {
                ["status"] = "imported",
                ["source_file"] = (string?)import["source_file"],
                ["original_file"] = originalFile,
                ["quarantine_id"] = (string?)import["quarantine_id"],
                ["import_method"] = "fixture_commandlet",
                ["import_settings"] = import["import_settings"]?.DeepClone(),
                ["quarantine_metadata"] = import["quarantine_metadata"]?.DeepClone(),
                ["imported_assets"] = new JsonArray
                {
                    new JsonObject
                    {
                        ["package"] = package,
                        ["object_path"] = $"{package}.{stem}",
                        ["asset_class"] = "Texture2D",
                        ["domain"] = "textures",
                        ["package_file"] = packageFile
                    }
                }
            });
        }

        return new JsonObject
        {
            ["status"] = "completed",
            ["mode"] = "import_assets",
            ["imports"] = imports
        };
    }

    private static JsonObject BuildPlanExportReport(JsonObject? request, string outPath)
    {
        var packageFiles = new JsonArray();
        var destinationRoot = ((string?)request?["destination_content_path"] ?? Path.Combine(WorkspaceFromOutPath(outPath), "UEFNContent")).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
        foreach (var asset in ReadAssets(request))
        {
            var stem = SanitizePackagePart(asset.Split('/', StringSplitOptions.RemoveEmptyEntries).LastOrDefault() ?? "Asset");
            var sourceFile = CreateFakePackageFile(outPath, $"{stem}.uasset");
            packageFiles.Add(new JsonObject
            {
                ["package"] = asset,
                ["object_path"] = $"{asset}.{stem}",
                ["asset_class"] = "StaticMesh",
                ["source_file"] = sourceFile,
                ["destination_file"] = Path.Combine(destinationRoot, $"{stem}.uasset"),
                ["requires_external_provenance"] = asset.Contains("NeedsProvenance", StringComparison.OrdinalIgnoreCase)
            });
        }

        return new JsonObject
        {
            ["status"] = "ready_for_approval",
            ["mode"] = "plan_export",
            ["ready"] = true,
            ["validation"] = new JsonObject
            {
                ["status"] = "passed",
                ["ready"] = true,
                ["error_count"] = 0,
                ["waiver_required_count"] = 0,
                ["unknown_is_pass"] = false
            },
            ["package_files"] = packageFiles
        };
    }

    private static JsonObject BuildExecuteExportReport(JsonObject? request)
    {
        var status = (string?)request?["fixture_execute_export_status"] ?? "completed";
        var expectedFiles = request?["fixture_execute_export_expected_files"]?.DeepClone() as JsonArray ?? new JsonArray();
        var expectedFileCount = (double?)request?["fixture_execute_export_expected_file_count"] ?? expectedFiles.Count;
        var existingAfterExportCount = (double?)request?["fixture_execute_export_existing_after_export_count"] ?? 0;
        var skippedConflictCount = (double?)request?["fixture_execute_export_skipped_conflict_count"] ?? 0;
        var reason = (string?)request?["fixture_execute_export_reason"];
        var report = new JsonObject
        {
            ["status"] = status,
            ["mode"] = "execute_export",
            ["expected_files"] = expectedFiles,
            ["expected_file_count"] = expectedFileCount,
            ["existing_after_export_count"] = existingAfterExportCount,
            ["skipped_conflict_count"] = skippedConflictCount
        };
        if (!string.IsNullOrWhiteSpace(reason))
        {
            report["reason"] = reason;
        }
        return report;
    }

    private static IReadOnlyList<string> ReadAssets(JsonObject? request)
    {
        if (request?["assets"] is not JsonArray array)
        {
            return [];
        }

        return array
            .OfType<JsonValue>()
            .Select(value => value.TryGetValue<string>(out var text) ? text : "")
            .Where(text => !string.IsNullOrWhiteSpace(text))
            .ToList();
    }

    private static string CreateFakePackageFile(string outPath, string name)
    {
        var root = WorkspaceFromOutPath(outPath);
        var directory = Path.Combine(root, ".codexuefn", "fake-packages");
        Directory.CreateDirectory(directory);
        var path = Path.Combine(directory, name);
        File.WriteAllText(path, $"fixture package {name}");
        return path;
    }

    private static string WorkspaceFromOutPath(string outPath)
    {
        var reports = Directory.GetParent(Path.GetDirectoryName(Path.GetFullPath(outPath))!);
        return reports?.Parent?.FullName ?? Directory.GetCurrentDirectory();
    }

    private static string SanitizePackagePart(string value)
    {
        var cleaned = new string(value.Select(ch => char.IsLetterOrDigit(ch) || ch == '_' ? ch : '_').ToArray());
        return string.IsNullOrWhiteSpace(cleaned) ? "Asset" : cleaned;
    }

    private static string? ReadSwitch(string[] args, string prefix)
        => args.FirstOrDefault(arg => arg.StartsWith(prefix, StringComparison.OrdinalIgnoreCase))?[prefix.Length..];
}
