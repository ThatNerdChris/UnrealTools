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
    private static int CrashStatus(Dictionary<string, List<string>> options)
    {
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var config = TryLoadConfig();
        var crashRoots = ResolveUnrealCrashDumpRoots(config).ToList();
        var configRoots = ResolveUnrealCrashReportClientConfigRoots(config).ToList();
        var crashDirectories = EnumerateUnrealCrashDumpDirectories(crashRoots).ToList();
        var latestCrash = crashDirectories.OrderByDescending(x => x.LastWriteUtc).FirstOrDefault();
        var latestUefnCrash = crashDirectories
            .Where(IsUefnCrash)
            .OrderByDescending(x => x.LastWriteUtc)
            .FirstOrDefault();
        var latestAudit = ReadLatestSmokeCrashAudit();
        var latestAuditGeneratedUtc = TryParseDateTimeOffset((string?)latestAudit?["generated_at_utc"]);
        var latestAuditStatus = (string?)latestAudit?["status"];
        var latestAuditNewOrChangedCount = (latestAudit?["new_or_changed_crash_dump_directories"] as JsonArray)?.Count;
        var latestCrashAfterLatestAudit = latestCrash is not null
            && latestAuditGeneratedUtc.HasValue
            && latestCrash.LastWriteUtc > latestAuditGeneratedUtc.Value.UtcDateTime;
        var runningUnrealEditorProcesses = BuildRunningProcessDiagnosticsByProcessName("UnrealEditor");
        var runningUnrealEditorCmdProcesses = BuildRunningProcessDiagnosticsByProcessName("UnrealEditor-Cmd");
        var runningUefnProcesses = BuildRunningProcessDiagnosticsByProcessName("UnrealEditorFortnite-Win64-Shipping");
        var currentSession = BuildCurrentCrashSessionSummary(runningUefnProcesses, crashDirectories, generatedAtUtc);

        string status;
        string interpretation;
        if (latestCrashAfterLatestAudit)
        {
            status = "failed";
            interpretation = "A real Unreal crash dump directory is newer than the latest smoke crash audit. Treat this as a new crash until a fresh audited run proves otherwise.";
        }
        else if (latestCrash is null)
        {
            status = "passed";
            interpretation = "No real Unreal crash dump directories were found under the configured crash roots.";
        }
        else if (latestAudit is null)
        {
            status = "unknown";
            interpretation = "Historical real crash dump directories exist, but no smoke crash audit report was found. Unknown does not count as pass.";
        }
        else if (!string.Equals(latestAuditStatus, "passed", StringComparison.OrdinalIgnoreCase) || latestAuditNewOrChangedCount is null or > 0)
        {
            status = "attention";
            interpretation = "Historical real crash dump directories exist and the latest smoke crash audit is not a clean pass.";
        }
        else
        {
            status = "attention";
            interpretation = "Historical real crash dump directories exist. The latest smoke crash audit found no new or changed dumps in its regression window, but this is not a clean no-crash state.";
        }

        var reportPath = Path.Combine(StateRoot(), "reports", $"CrashStatus-{id}.json");
        var report = new JsonObject
        {
            ["schema_version"] = "1.1.0",
            ["report_type"] = "crash_status",
            ["status"] = status,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["interpretation"] = interpretation,
            ["config_loaded"] = config is not null,
            ["policy"] = "Real crash dumps require a Saved/Crashes directory entry with CrashContext.runtime-xml, UEMinidump.dmp, or a crash log. Config-only CrashReportClient UECC directories are diagnostic and do not by themselves prove a crash.",
            ["crash_dump_roots"] = BuildPathRows(crashRoots),
            ["crash_dump_count"] = crashDirectories.Count,
            ["historical_crash_dump_backlog"] = crashDirectories.Count > 0,
            ["latest_real_crash"] = latestCrash is null ? null : BuildCrashDirectoryRow(latestCrash),
            ["latest_real_crash_runtime_evidence"] = latestCrash is null ? null : BuildCrashRuntimeEvidence(latestCrash),
            ["latest_real_uefn_crash"] = latestUefnCrash is null ? null : BuildCrashDirectoryRow(latestUefnCrash),
            ["latest_real_uefn_crash_runtime_evidence"] = latestUefnCrash is null ? null : BuildCrashRuntimeEvidence(latestUefnCrash),
            ["latest_smoke_crash_audit"] = BuildLatestSmokeCrashAuditSummary(latestAudit),
            ["clean_regression_window_since_latest_smoke_audit"] = latestCrash is not null
                && latestAudit is not null
                && string.Equals(latestAuditStatus, "passed", StringComparison.OrdinalIgnoreCase)
                && latestAuditNewOrChangedCount == 0
                && !latestCrashAfterLatestAudit,
            ["latest_real_crash_after_latest_smoke_audit"] = latestCrashAfterLatestAudit,
            ["current_crash_loop_assessment"] = currentSession["crash_loop_assessment"]?.DeepClone(),
            ["current_crash_question_summary"] = BuildCurrentCrashQuestionSummary(currentSession, latestUefnCrash),
            ["current_session"] = currentSession,
            ["running_processes"] = new JsonObject
            {
                ["unreal_editor"] = runningUnrealEditorProcesses,
                ["unreal_editor_cmd"] = runningUnrealEditorCmdProcesses,
                ["uefn_editor"] = runningUefnProcesses
            },
            ["crash_dump_directories"] = new JsonArray(crashDirectories
                .OrderByDescending(x => x.LastWriteUtc)
                .Select(x => BuildCrashDirectoryRow(x))
                .ToArray()),
            ["crash_report_client_config_roots"] = BuildPathRows(configRoots),
            ["crash_report_client_config_directories"] = new JsonArray(EnumerateCrashReportClientConfigDirectories(configRoots)
                .OrderByDescending(x => (string?)x["last_write_utc"])
                .Take(50)
                .ToArray())
        };

        SaveJson(reportPath, report);
        Console.WriteLine($"Crash status: {status}");
        Console.WriteLine($"Interpretation: {interpretation}");
        var currentSessionSummary = (string?)currentSession["summary"];
        if (!string.IsNullOrWhiteSpace(currentSessionSummary))
        {
            Console.WriteLine($"Current session: {currentSessionSummary}");
        }
        if (currentSession["crash_loop_assessment"] is JsonObject crashLoopAssessment)
        {
            var crashLoopStatus = (string?)crashLoopAssessment["status"];
            var crashLoopSummary = (string?)crashLoopAssessment["summary"];
            if (!string.IsNullOrWhiteSpace(crashLoopStatus) && !string.IsNullOrWhiteSpace(crashLoopSummary))
            {
                Console.WriteLine($"Crash-loop assessment: {crashLoopStatus}: {crashLoopSummary}");
            }
        }
        if (latestCrash is not null)
        {
            Console.WriteLine($"Latest real crash: {latestCrash.FullName} ({latestCrash.LastWriteUtc:O})");
            if (!string.IsNullOrWhiteSpace(latestCrash.ErrorMessage))
            {
                Console.WriteLine($"Latest error: {latestCrash.ErrorMessage.Split('\n')[0].Trim()}");
            }
        }
        if (latestUefnCrash is not null)
        {
            var evidence = BuildCrashRuntimeEvidence(latestUefnCrash);
            Console.WriteLine($"Latest UEFN crash classification: {(string?)evidence["classification"]}");
            Console.WriteLine($"Latest UEFN crash evidence: {(string?)evidence["summary"]}");
        }
        Console.WriteLine($"Report: {reportPath}");
        return status.Equals("passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int ArchiveCrashes(Dictionary<string, List<string>> options)
    {
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var dryRun = Has(options, "dry-run");
        var includeDiagnostics = Has(options, "include-diagnostics");
        var config = TryLoadConfig();
        var crashRoots = ResolveUnrealCrashDumpRoots(config).ToList();
        var configRoots = ResolveUnrealCrashReportClientConfigRoots(config).ToList();
        var crashDirectories = EnumerateUnrealCrashDumpDirectories(crashRoots)
            .OrderByDescending(x => x.LastWriteUtc)
            .ToList();
        var diagnosticDirectories = includeDiagnostics
            ? EnumerateCrashReportClientConfigDirectories(configRoots)
                .Where(row => (bool?)row["diagnostic_only"] == true)
                .OrderByDescending(row => (string?)row["last_write_utc"])
                .ToList()
            : [];
        var archiveRoot = Path.Combine(StateRoot(), "crash-archive", id);
        var manifestPath = Path.Combine(archiveRoot, "manifest.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"CrashArchive-{id}.json");
        var failures = new JsonArray();
        var items = new JsonArray();

        foreach (var crash in crashDirectories)
        {
            items.Add(BuildCrashArchiveItem(
                role: "real_crash_dump",
                root: crash.Root,
                sourcePath: crash.FullName,
                name: crash.Name,
                metadata: BuildCrashDirectoryRow(crash),
                archiveRoot: archiveRoot,
                dryRun: dryRun,
                failures: failures));
        }

        foreach (var diagnostic in diagnosticDirectories)
        {
            var sourcePath = (string?)diagnostic["full_name"] ?? "";
            var root = (string?)diagnostic["root"] ?? "";
            var name = (string?)diagnostic["name"] ?? Path.GetFileName(sourcePath);
            items.Add(BuildCrashArchiveItem(
                role: "crash_report_client_config_diagnostic",
                root: root,
                sourcePath: sourcePath,
                name: name,
                metadata: diagnostic.DeepClone(),
                archiveRoot: archiveRoot,
                dryRun: dryRun,
                failures: failures));
        }

        var movedCount = items.OfType<JsonObject>().Count(item => string.Equals((string?)item["status"], "moved", StringComparison.OrdinalIgnoreCase));
        var plannedCount = items.OfType<JsonObject>().Count(item => string.Equals((string?)item["status"], "planned", StringComparison.OrdinalIgnoreCase));
        var selectedCount = items.Count;
        var status = failures.Count > 0 ? "failed" : dryRun ? "dry_run" : "passed";
        var interpretation = status switch
        {
            "failed" => "One or more crash directories could not be archived safely. No failed item was deleted.",
            "dry_run" => "Crash archive dry-run completed; no directories were moved.",
            _ when selectedCount == 0 => "No active real crash dump directories were found to archive.",
            _ => "Selected crash directories were moved out of active crash roots into the archive manifest without deletion."
        };

        var report = new JsonObject
        {
            ["schema_version"] = "1.0.0",
            ["report_type"] = "crash_archive",
            ["status"] = status,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["archive_id"] = id,
            ["dry_run"] = dryRun,
            ["include_diagnostics"] = includeDiagnostics,
            ["interpretation"] = interpretation,
            ["config_loaded"] = config is not null,
            ["archive_root"] = archiveRoot,
            ["manifest_path"] = dryRun ? null : manifestPath,
            ["report_path"] = reportPath,
            ["policy"] = "Archive by moving directories, never deleting them. Sources must be direct children of known crash roots, and destinations must stay under .codexuefn/crash-archive/<id>.",
            ["crash_dump_roots"] = BuildPathRows(crashRoots),
            ["crash_report_client_config_roots"] = BuildPathRows(configRoots),
            ["selected_real_crash_dump_count"] = crashDirectories.Count,
            ["selected_diagnostic_config_count"] = diagnosticDirectories.Count,
            ["selected_total_count"] = selectedCount,
            ["planned_count"] = plannedCount,
            ["moved_count"] = movedCount,
            ["failure_count"] = failures.Count,
            ["failures"] = failures,
            ["archive_items"] = items
        };

        SaveJson(reportPath, report);
        if (!dryRun)
        {
            SaveJson(manifestPath, report);
        }

        Console.WriteLine($"Crash archive: {status}");
        Console.WriteLine($"Interpretation: {interpretation}");
        Console.WriteLine($"Selected real crash dumps: {crashDirectories.Count}");
        if (includeDiagnostics)
        {
            Console.WriteLine($"Selected diagnostic config directories: {diagnosticDirectories.Count}");
        }
        Console.WriteLine(dryRun ? $"Report: {reportPath}" : $"Manifest: {manifestPath}");
        Console.WriteLine($"Report: {reportPath}");
        return status.Equals("failed", StringComparison.OrdinalIgnoreCase) ? 1 : 0;
    }

    private static int RestoreArchivedCrashes(Dictionary<string, List<string>> options)
    {
        var manifestArgument = Get(options, "manifest");
        if (string.IsNullOrWhiteSpace(manifestArgument))
        {
            throw new InvalidOperationException("restore-crashes requires --manifest <manifest-path-or-archive-id>.");
        }

        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var dryRun = Has(options, "dry-run");
        var manifestPath = ResolveCrashArchiveManifestPath(manifestArgument);
        var manifest = TryLoadJsonObject(manifestPath)
            ?? throw new InvalidOperationException($"Could not read crash archive manifest: {manifestPath}");
        var archiveRoot = Path.GetFullPath((string?)manifest["archive_root"] ?? Path.GetDirectoryName(manifestPath) ?? StateRoot());
        var originalItems = manifest["archive_items"] as JsonArray ?? [];
        var restoreItems = new JsonArray();
        var failures = new JsonArray();

        foreach (var item in originalItems.OfType<JsonObject>())
        {
            if (!string.Equals((string?)item["status"], "moved", StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }
            restoreItems.Add(BuildCrashRestoreItem(item, archiveRoot, dryRun, failures));
        }

        var restoredCount = restoreItems.OfType<JsonObject>().Count(item => string.Equals((string?)item["status"], "restored", StringComparison.OrdinalIgnoreCase));
        var plannedCount = restoreItems.OfType<JsonObject>().Count(item => string.Equals((string?)item["status"], "planned", StringComparison.OrdinalIgnoreCase));
        var status = failures.Count > 0 ? "failed" : dryRun ? "dry_run" : "passed";
        var reportPath = Path.Combine(StateRoot(), "reports", $"CrashArchiveRestore-{id}.json");
        var report = new JsonObject
        {
            ["schema_version"] = "1.0.0",
            ["report_type"] = "crash_archive_restore",
            ["status"] = status,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["restore_id"] = id,
            ["dry_run"] = dryRun,
            ["manifest_path"] = manifestPath,
            ["archive_id"] = (string?)manifest["archive_id"],
            ["archive_root"] = archiveRoot,
            ["report_path"] = reportPath,
            ["policy"] = "Restore by moving archived directories back only when the destination remains inside the recorded archive root, the source path is a direct child of the recorded crash root, and the source does not already exist.",
            ["selected_restore_count"] = restoreItems.Count,
            ["planned_count"] = plannedCount,
            ["restored_count"] = restoredCount,
            ["failure_count"] = failures.Count,
            ["failures"] = failures,
            ["restore_items"] = restoreItems
        };

        SaveJson(reportPath, report);
        Console.WriteLine($"Crash archive restore: {status}");
        Console.WriteLine($"Selected restore items: {restoreItems.Count}");
        Console.WriteLine($"Report: {reportPath}");
        return status.Equals("failed", StringComparison.OrdinalIgnoreCase) ? 1 : 0;
    }

    private static JsonObject BuildCrashArchiveItem(
        string role,
        string root,
        string sourcePath,
        string name,
        JsonNode? metadata,
        string archiveRoot,
        bool dryRun,
        JsonArray failures)
    {
        var sourceFullPath = Path.GetFullPath(sourcePath);
        var rootFullPath = Path.GetFullPath(root);
        var archiveFullRoot = Path.GetFullPath(archiveRoot);
        var destinationFullPath = Path.Combine(
            archiveFullRoot,
            role.Equals("real_crash_dump", StringComparison.OrdinalIgnoreCase) ? "crash-dumps" : "crash-report-client-config",
            BuildCrashArchiveRootToken(rootFullPath),
            name);
        destinationFullPath = Path.GetFullPath(destinationFullPath);

        var safety = BuildCrashArchiveSafety(sourceFullPath, rootFullPath, destinationFullPath, archiveFullRoot);
        var item = new JsonObject
        {
            ["role"] = role,
            ["root"] = rootFullPath,
            ["name"] = name,
            ["source_path"] = sourceFullPath,
            ["destination_path"] = destinationFullPath,
            ["metadata"] = metadata?.DeepClone(),
            ["safety"] = safety
        };

        if (!Directory.Exists(sourceFullPath))
        {
            AddCrashArchiveFailure(failures, item, "source_missing", "Source directory does not exist.");
            item["status"] = "failed";
            return item;
        }

        item["snapshot_before_move"] = BuildDirectoryArchiveSnapshot(sourceFullPath);

        if ((bool?)safety["safe"] != true)
        {
            AddCrashArchiveFailure(failures, item, "safety_check_failed", "Source or destination path failed containment checks.");
            item["status"] = "failed";
            return item;
        }

        if (Directory.Exists(destinationFullPath))
        {
            AddCrashArchiveFailure(failures, item, "destination_exists", "Archive destination already exists.");
            item["status"] = "failed";
            return item;
        }

        if (dryRun)
        {
            item["status"] = "planned";
            return item;
        }

        try
        {
            Directory.CreateDirectory(Path.GetDirectoryName(destinationFullPath)!);
            Directory.Move(sourceFullPath, destinationFullPath);
            item["status"] = "moved";
            item["moved_at_utc"] = DateTimeOffset.UtcNow.ToString("O");
        }
        catch (Exception ex)
        {
            AddCrashArchiveFailure(failures, item, "move_failed", ex.Message);
            item["status"] = "failed";
        }

        return item;
    }

    private static JsonObject BuildCrashRestoreItem(JsonObject archivedItem, string archiveRoot, bool dryRun, JsonArray failures)
    {
        var sourcePath = Path.GetFullPath((string?)archivedItem["source_path"] ?? "");
        var destinationPath = Path.GetFullPath((string?)archivedItem["destination_path"] ?? "");
        var root = Path.GetFullPath((string?)archivedItem["root"] ?? Path.GetDirectoryName(sourcePath) ?? "");
        var archiveFullRoot = Path.GetFullPath(archiveRoot);
        var safety = BuildCrashArchiveSafety(sourcePath, root, destinationPath, archiveFullRoot);
        var item = new JsonObject
        {
            ["role"] = (string?)archivedItem["role"],
            ["root"] = root,
            ["name"] = (string?)archivedItem["name"],
            ["source_path"] = sourcePath,
            ["destination_path"] = destinationPath,
            ["safety"] = safety
        };

        if ((bool?)safety["safe"] != true)
        {
            AddCrashArchiveFailure(failures, item, "safety_check_failed", "Restore path failed containment checks.");
            item["status"] = "failed";
            return item;
        }

        if (!Directory.Exists(destinationPath))
        {
            AddCrashArchiveFailure(failures, item, "archive_destination_missing", "Archived directory does not exist.");
            item["status"] = "failed";
            return item;
        }

        if (Directory.Exists(sourcePath))
        {
            AddCrashArchiveFailure(failures, item, "source_already_exists", "Original source path already exists; restore refuses to overwrite.");
            item["status"] = "failed";
            return item;
        }

        if (dryRun)
        {
            item["status"] = "planned";
            return item;
        }

        try
        {
            Directory.CreateDirectory(root);
            Directory.Move(destinationPath, sourcePath);
            item["status"] = "restored";
            item["restored_at_utc"] = DateTimeOffset.UtcNow.ToString("O");
        }
        catch (Exception ex)
        {
            AddCrashArchiveFailure(failures, item, "restore_move_failed", ex.Message);
            item["status"] = "failed";
        }

        return item;
    }

    private static JsonObject BuildCrashArchiveSafety(string sourcePath, string root, string destinationPath, string archiveRoot)
    {
        var sourceParent = Path.GetDirectoryName(TrimDirectorySeparator(sourcePath)) ?? "";
        var destinationParent = Path.GetDirectoryName(TrimDirectorySeparator(destinationPath)) ?? "";
        var sourceIsDirectChildOfRoot = PathsEqual(sourceParent, root);
        var destinationInsideArchive = IsPathInsideDirectory(destinationPath, archiveRoot);
        var destinationParentInsideArchive = IsPathInsideDirectory(destinationParent, archiveRoot);
        return new JsonObject
        {
            ["source_is_direct_child_of_root"] = sourceIsDirectChildOfRoot,
            ["destination_inside_archive_root"] = destinationInsideArchive,
            ["destination_parent_inside_archive_root"] = destinationParentInsideArchive,
            ["safe"] = sourceIsDirectChildOfRoot && destinationInsideArchive && destinationParentInsideArchive
        };
    }

    private static JsonObject BuildDirectoryArchiveSnapshot(string directory)
    {
        var files = new JsonArray();
        var issues = new JsonArray();
        var fileCount = 0;
        long totalBytes = 0;
        List<string> filePaths;
        try
        {
            filePaths = Directory.EnumerateFiles(directory, "*", SearchOption.AllDirectories)
                .OrderBy(path => Path.GetRelativePath(directory, path), StringComparer.OrdinalIgnoreCase)
                .ToList();
        }
        catch (Exception ex)
        {
            filePaths = [];
            issues.Add(new JsonObject
            {
                ["code"] = "enumerate_files_failed",
                ["message"] = ex.Message
            });
        }

        foreach (var filePath in filePaths)
        {
            fileCount++;
            var file = new FileInfo(filePath);
            totalBytes += file.Exists ? file.Length : 0;
            var sha256 = TrySha256FileShared(filePath, out var hashError);
            var row = new JsonObject
            {
                ["relative_path"] = Path.GetRelativePath(directory, filePath).Replace('\\', '/'),
                ["length"] = file.Exists ? file.Length : null,
                ["last_write_utc"] = file.Exists ? file.LastWriteTimeUtc.ToString("O") : null,
                ["sha256"] = sha256
            };
            if (!string.IsNullOrWhiteSpace(hashError))
            {
                row["sha256_error"] = hashError;
                issues.Add(new JsonObject
                {
                    ["code"] = "file_hash_failed",
                    ["path"] = filePath,
                    ["message"] = hashError
                });
            }
            files.Add(row);
        }

        int directoryCount;
        try
        {
            directoryCount = Directory.EnumerateDirectories(directory, "*", SearchOption.AllDirectories).Count();
        }
        catch (Exception ex)
        {
            directoryCount = -1;
            issues.Add(new JsonObject
            {
                ["code"] = "enumerate_directories_failed",
                ["message"] = ex.Message
            });
        }

        return new JsonObject
        {
            ["path"] = directory,
            ["last_write_utc"] = Directory.Exists(directory) ? Directory.GetLastWriteTimeUtc(directory).ToString("O") : null,
            ["file_count"] = fileCount,
            ["directory_count"] = directoryCount,
            ["total_bytes"] = totalBytes,
            ["issue_count"] = issues.Count,
            ["issues"] = issues,
            ["files"] = files
        };
    }

    private static string ResolveCrashArchiveManifestPath(string manifestArgument)
    {
        var fullArgument = Path.GetFullPath(manifestArgument);
        if (File.Exists(fullArgument))
        {
            return fullArgument;
        }
        if (Directory.Exists(fullArgument))
        {
            var directoryManifest = Path.Combine(fullArgument, "manifest.json");
            if (File.Exists(directoryManifest))
            {
                return directoryManifest;
            }
        }

        var archiveIdManifest = Path.Combine(StateRoot(), "crash-archive", manifestArgument, "manifest.json");
        if (File.Exists(archiveIdManifest))
        {
            return Path.GetFullPath(archiveIdManifest);
        }

        throw new InvalidOperationException($"Crash archive manifest was not found: {manifestArgument}");
    }

    private static void AddCrashArchiveFailure(JsonArray failures, JsonObject item, string code, string message)
    {
        failures.Add(new JsonObject
        {
            ["code"] = code,
            ["message"] = message,
            ["role"] = (string?)item["role"],
            ["source_path"] = (string?)item["source_path"],
            ["destination_path"] = (string?)item["destination_path"]
        });
    }

    private static string BuildCrashArchiveRootToken(string root)
    {
        var fullRoot = Path.GetFullPath(root);
        var sanitized = Regex.Replace(fullRoot, @"[^A-Za-z0-9._-]+", "_").Trim('_');
        if (sanitized.Length > 80)
        {
            sanitized = sanitized[^80..];
        }
        return $"{Sha256Text(fullRoot.ToLowerInvariant())[..12]}_{sanitized}";
    }

    private static bool IsPathInsideDirectory(string path, string directory)
    {
        var normalizedPath = TrimDirectorySeparator(Path.GetFullPath(path));
        var normalizedDirectory = TrimDirectorySeparator(Path.GetFullPath(directory));
        return normalizedPath.StartsWith(normalizedDirectory + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase);
    }

    private static string TrimDirectorySeparator(string path)
        => path.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);

    private static string? TrySha256FileShared(string path, out string? error)
    {
        try
        {
            using var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            error = null;
            return Convert.ToHexString(SHA256.HashData(stream)).ToLowerInvariant();
        }
        catch (Exception ex)
        {
            error = ex.Message;
            return null;
        }
    }

    private static JsonObject BuildCurrentCrashQuestionSummary(JsonObject currentSession, UnrealCrashDirectory? latestUefnCrash)
    {
        var assessment = currentSession["crash_loop_assessment"] as JsonObject;
        var assessmentStatus = (string?)assessment?["status"];
        var currentSessionCrashLoopDetected = (bool?)assessment?["current_session_crash_loop_detected"];
        var historicalRepeatedUefnCrashesDetected = (bool?)assessment?["historical_repeated_uefn_crashes_detected"] == true;
        var latestCrashAfterProcessStart = (bool?)assessment?["latest_real_uefn_crash_after_latest_running_process_start"] == true;
        var summary = assessmentStatus switch
        {
            "not_currently_crash_looping" => "Historical UEFN crash dumps exist, but the running UEFN editor is responding and no UEFN crash dump is newer than its process start.",
            "current_session_crash_detected" => "A UEFN crash dump is newer than the latest running UEFN process start; treat the current session as crashed until rechecked.",
            "running_not_all_responding" => "A UEFN process is present but not all processes report responding; this is a current liveness problem even without a newer crash dump.",
            "not_running_current_loop_unknown" => "UEFN is not currently running, so active crash-loop status cannot be inferred from process liveness.",
            _ => "Current UEFN crash-loop status is unknown; inspect current_session and crash_loop_assessment."
        };

        return new JsonObject
        {
            ["currently_crash_looping"] = currentSessionCrashLoopDetected,
            ["current_crash_loop_status"] = assessmentStatus,
            ["historical_repeated_uefn_crashes_detected"] = historicalRepeatedUefnCrashesDetected,
            ["latest_real_uefn_crash_after_latest_running_process_start"] = latestCrashAfterProcessStart,
            ["latest_real_uefn_crash_utc"] = latestUefnCrash?.LastWriteUtc.ToString("O"),
            ["latest_real_uefn_crash_path"] = latestUefnCrash?.FullName,
            ["latest_real_uefn_crash_error"] = latestUefnCrash?.ErrorMessage,
            ["answer"] = summary
        };
    }

    private static JsonObject BuildCurrentCrashSessionSummary(
        JsonArray runningUefnProcesses,
        IReadOnlyList<UnrealCrashDirectory> crashDirectories,
        DateTimeOffset generatedAtUtc)
    {
        var uefnCrashDirectories = crashDirectories
            .Where(x => string.Equals(x.ExecutableName, "UnrealEditorFortnite-Win64-Shipping", StringComparison.OrdinalIgnoreCase))
            .OrderByDescending(x => x.LastWriteUtc)
            .ToList();
        var latestUefnCrash = uefnCrashDirectories
            .FirstOrDefault();
        var latestRunningUefnStartUtc = TryGetLatestProcessStartUtc(runningUefnProcesses);
        var respondingCount = CountRespondingProcesses(runningUefnProcesses);
        var latestUefnCrashAfterRunningStart = latestUefnCrash is not null
            && latestRunningUefnStartUtc.HasValue
            && latestUefnCrash.LastWriteUtc > latestRunningUefnStartUtc.Value.UtcDateTime;
        var recentWindowStartUtc = generatedAtUtc.UtcDateTime.AddHours(-CrashStatusRecentWindowHours);
        var recentUefnCrashes = uefnCrashDirectories
            .Where(x => x.LastWriteUtc >= recentWindowStartUtc)
            .ToList();

        string status;
        string summary;
        string crashLoopStatus;
        string crashLoopSummary;
        JsonNode? currentSessionCrashLoopDetected;
        if (runningUefnProcesses.Count == 0)
        {
            status = "no_running_uefn_editor";
            summary = "No UEFN editor process is currently running; crash-loop status cannot be inferred from process liveness.";
            crashLoopStatus = "not_running_current_loop_unknown";
            crashLoopSummary = "UEFN is not currently running. Historical crash dumps may exist, but there is no live editor process to classify as actively crash-looping.";
            currentSessionCrashLoopDetected = null;
        }
        else if (latestUefnCrashAfterRunningStart)
        {
            status = "current_session_crash_suspected";
            summary = "A UEFN crash dump is newer than the latest running UEFN process start; treat the current session as suspect.";
            crashLoopStatus = "current_session_crash_detected";
            crashLoopSummary = "A UEFN crash dump is newer than the latest running UEFN process start, so the current editor session has produced a real crash dump.";
            currentSessionCrashLoopDetected = JsonValue.Create(true);
        }
        else if (respondingCount == runningUefnProcesses.Count)
        {
            status = "running_uefn_responding_no_newer_crash";
            summary = "UEFN is currently running and responding, and no UEFN crash dump is newer than the running process start.";
            crashLoopStatus = "not_currently_crash_looping";
            crashLoopSummary = "UEFN is running and responding, and no UEFN crash dump is newer than the running process start.";
            currentSessionCrashLoopDetected = JsonValue.Create(false);
        }
        else
        {
            status = "running_uefn_not_all_responding";
            summary = "At least one UEFN process is running but not responding; inspect the editor before continuing automated verification.";
            crashLoopStatus = "running_not_all_responding";
            crashLoopSummary = "UEFN has a live process but not every process reports responding. This is a current-session liveness problem, but no newer crash dump proves an active crash loop.";
            currentSessionCrashLoopDetected = JsonValue.Create(false);
        }

        var crashLoopAssessment = new JsonObject
        {
            ["status"] = crashLoopStatus,
            ["summary"] = crashLoopSummary,
            ["current_session_crash_loop_detected"] = currentSessionCrashLoopDetected,
            ["historical_repeated_uefn_crashes_detected"] = uefnCrashDirectories.Count > 1,
            ["historical_real_uefn_crash_count"] = uefnCrashDirectories.Count,
            ["recent_window_hours"] = CrashStatusRecentWindowHours,
            ["recent_real_uefn_crash_count"] = recentUefnCrashes.Count,
            ["recent_window_start_utc"] = recentWindowStartUtc.ToString("O"),
            ["latest_running_uefn_process_start_utc"] = latestRunningUefnStartUtc?.ToString("O"),
            ["latest_real_uefn_crash_utc"] = latestUefnCrash?.LastWriteUtc.ToString("O"),
            ["latest_real_uefn_crash_after_latest_running_process_start"] = latestUefnCrashAfterRunningStart,
            ["recent_real_uefn_crashes"] = new JsonArray(recentUefnCrashes
                .Take(8)
                .Select(BuildCrashDirectoryRow)
                .ToArray())
        };

        return new JsonObject
        {
            ["status"] = status,
            ["summary"] = summary,
            ["crash_loop_assessment"] = crashLoopAssessment,
            ["running_uefn_process_count"] = runningUefnProcesses.Count,
            ["responding_uefn_process_count"] = respondingCount,
            ["latest_running_uefn_process_start_utc"] = latestRunningUefnStartUtc?.ToString("O"),
            ["latest_real_uefn_crash_utc"] = latestUefnCrash?.LastWriteUtc.ToString("O"),
            ["latest_real_uefn_crash_name"] = latestUefnCrash?.Name,
            ["latest_real_uefn_crash_after_latest_running_process_start"] = latestUefnCrashAfterRunningStart,
            ["historical_uefn_crash_backlog"] = latestUefnCrash is not null
        };
    }

    private static DateTimeOffset? TryGetLatestProcessStartUtc(JsonArray processes)
    {
        DateTimeOffset? latest = null;
        foreach (var process in processes.OfType<JsonObject>())
        {
            var parsed = TryParseDateTimeOffset((string?)process["start_time_utc"]);
            if (parsed.HasValue && (!latest.HasValue || parsed.Value > latest.Value))
            {
                latest = parsed.Value;
            }
        }

        return latest;
    }

    private static int CountRespondingProcesses(JsonArray processes)
    {
        var count = 0;
        foreach (var process in processes.OfType<JsonObject>())
        {
            if ((bool?)process["responding"] == true)
            {
                count++;
            }
        }

        return count;
    }

    private sealed record UnrealCrashDirectory(
        string Root,
        string Name,
        string FullName,
        DateTime LastWriteUtc,
        bool HasCrashContext,
        bool HasMinidump,
        int LogFileCount,
        string? CrashType,
        string? ErrorMessage,
        string? GameName,
        string? ExecutableName,
        string? EngineMode);

    private static JsonObject? TryLoadConfig()
    {
        var path = ConfigPath();
        if (!File.Exists(path))
        {
            return null;
        }

        try
        {
            return RuntimeJsonDocuments.LoadConfig(path);
        }
        catch
        {
            return null;
        }
    }

    private static IEnumerable<string> ResolveUnrealCrashDumpRoots(JsonObject? config)
    {
        var roots = new List<string>();
        var localAppData = GetCrashStatusLocalAppDataRoot();
        if (!string.IsNullOrWhiteSpace(localAppData))
        {
            roots.Add(Path.Combine(localAppData, "CrashReportClient", "Saved", "Crashes"));
            roots.Add(Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Crashes"));
        }

        AddProjectSavedRoot(roots, (string?)config?["sandboxRoot"], "Crashes");
        AddProjectSavedRoot(roots, (string?)config?["uefnRoot"], "Crashes");

        return roots
            .Where(path => !string.IsNullOrWhiteSpace(path))
            .Select(Path.GetFullPath)
            .Distinct(StringComparer.OrdinalIgnoreCase);
    }

    private static string? GetCrashStatusLocalAppDataRoot()
    {
        var overrideRoot = Environment.GetEnvironmentVariable("CODEX_CRASH_STATUS_LOCALAPPDATA_ROOT");
        if (!string.IsNullOrWhiteSpace(overrideRoot))
        {
            return overrideRoot;
        }

        return Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
    }

    private static IEnumerable<string> ResolveUnrealCrashReportClientConfigRoots(JsonObject? config)
    {
        var roots = new List<string>();
        AddProjectSavedRoot(roots, (string?)config?["sandboxRoot"], Path.Combine("Config", "CrashReportClient"));
        AddProjectSavedRoot(roots, (string?)config?["uefnRoot"], Path.Combine("Config", "CrashReportClient"));
        return roots
            .Where(path => !string.IsNullOrWhiteSpace(path))
            .Select(Path.GetFullPath)
            .Distinct(StringComparer.OrdinalIgnoreCase);
    }

    private static void AddProjectSavedRoot(List<string> roots, string? projectRoot, string savedRelativePath)
    {
        if (string.IsNullOrWhiteSpace(projectRoot))
        {
            return;
        }
        roots.Add(Path.Combine(projectRoot, "Saved", savedRelativePath));
    }

    private static IEnumerable<UnrealCrashDirectory> EnumerateUnrealCrashDumpDirectories(IEnumerable<string> roots)
    {
        foreach (var root in roots.Where(Directory.Exists))
        {
            IEnumerable<string> directories;
            try
            {
                directories = Directory.EnumerateDirectories(root);
            }
            catch
            {
                continue;
            }

            foreach (var directory in directories)
            {
                var crashContextPath = Path.Combine(directory, "CrashContext.runtime-xml");
                var minidumpPath = Path.Combine(directory, "UEMinidump.dmp");
                var logFileCount = CountCrashLogFiles(directory);
                var hasCrashContext = File.Exists(crashContextPath);
                var hasMinidump = File.Exists(minidumpPath);
                if (!hasCrashContext && !hasMinidump && logFileCount == 0)
                {
                    continue;
                }

                var context = hasCrashContext ? ReadCrashContext(crashContextPath) : new JsonObject();
                yield return new UnrealCrashDirectory(
                    root,
                    Path.GetFileName(directory),
                    directory,
                    Directory.GetLastWriteTimeUtc(directory),
                    hasCrashContext,
                    hasMinidump,
                    logFileCount,
                    (string?)context["crash_type"],
                    (string?)context["error_message"],
                    (string?)context["game_name"],
                    (string?)context["executable_name"],
                    (string?)context["engine_mode"]);
            }
        }
    }

    private static int CountCrashLogFiles(string directory)
    {
        try
        {
            return Directory.EnumerateFiles(directory)
                .Count(file => string.Equals(Path.GetExtension(file), ".log", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(Path.GetExtension(file), ".txt", StringComparison.OrdinalIgnoreCase));
        }
        catch
        {
            return 0;
        }
    }

    private static JsonObject ReadCrashContext(string path)
    {
        var result = new JsonObject();
        try
        {
            var doc = XDocument.Load(path);
            result["crash_type"] = FirstCrashContextValue(doc, "CrashType");
            result["error_message"] = FirstCrashContextValue(doc, "ErrorMessage");
            result["game_name"] = FirstCrashContextValue(doc, "GameName");
            result["executable_name"] = FirstCrashContextValue(doc, "ExecutableName");
            result["engine_mode"] = FirstCrashContextValue(doc, "EngineMode");
            result["engine_version"] = FirstCrashContextValue(doc, "EngineVersion");
            result["build_version"] = FirstCrashContextValue(doc, "BuildVersion");
            result["command_line"] = FirstCrashContextValue(doc, "CommandLine");
            result["process_id"] = FirstCrashContextValue(doc, "ProcessId");
            result["seconds_since_start"] = FirstCrashContextValue(doc, "SecondsSinceStart");
        }
        catch (Exception ex)
        {
            result["parse_error"] = ex.Message;
        }
        return result;
    }

    private static string? FirstCrashContextValue(XDocument doc, string elementName)
    {
        return doc.Descendants(elementName)
            .Select(element => element.Value.Trim())
            .FirstOrDefault(value => !string.IsNullOrWhiteSpace(value));
    }

    private static JsonObject BuildCrashDirectoryRow(UnrealCrashDirectory crash)
    {
        return new JsonObject
        {
            ["root"] = crash.Root,
            ["name"] = crash.Name,
            ["full_name"] = crash.FullName,
            ["last_write_utc"] = crash.LastWriteUtc.ToString("O"),
            ["has_crash_context"] = crash.HasCrashContext,
            ["has_minidump"] = crash.HasMinidump,
            ["log_file_count"] = crash.LogFileCount,
            ["crash_type"] = crash.CrashType,
            ["error_message"] = crash.ErrorMessage,
            ["game_name"] = crash.GameName,
            ["executable_name"] = crash.ExecutableName,
            ["engine_mode"] = crash.EngineMode
        };
    }

    private static bool IsUefnCrash(UnrealCrashDirectory crash)
        => string.Equals(crash.ExecutableName, "UnrealEditorFortnite-Win64-Shipping", StringComparison.OrdinalIgnoreCase)
            || crash.FullName.Contains("UnrealEditorFortnite", StringComparison.OrdinalIgnoreCase);

    private static JsonObject BuildCrashRuntimeEvidence(UnrealCrashDirectory crash)
    {
        var contextPath = Path.Combine(crash.FullName, "CrashContext.runtime-xml");
        var context = File.Exists(contextPath) ? ReadCrashContext(contextPath) : new JsonObject();
        var commandLine = (string?)context["command_line"];
        var logPaths = EnumerateCrashLogPaths(crash.FullName).Take(CrashRuntimeEvidenceMaxLogs).ToList();
        var matches = new JsonArray();
        var evidence = new JsonObject
        {
            ["crash_directory"] = crash.FullName,
            ["crash_context_path"] = File.Exists(contextPath) ? contextPath : null,
            ["crash_context_read"] = File.Exists(contextPath),
            ["crash_log_paths"] = new JsonArray(logPaths.Select(path => (JsonNode)path).ToArray()),
            ["executable_name"] = crash.ExecutableName,
            ["engine_mode"] = crash.EngineMode,
            ["engine_version"] = (string?)context["engine_version"],
            ["build_version"] = (string?)context["build_version"],
            ["process_id"] = (string?)context["process_id"],
            ["seconds_since_start"] = (string?)context["seconds_since_start"],
            ["command_line"] = commandLine,
            ["command_line_available_in_crash_context"] = !string.IsNullOrWhiteSpace(commandLine),
            ["error_message"] = crash.ErrorMessage,
            ["access_violation"] = ContainsNormalized(crash.ErrorMessage, "exception_access_violation"),
            ["python_script_plugin_mounted_log"] = false,
            ["python_enabled_log"] = false,
            ["python_enabled_via_user_settings_log"] = false,
            ["python_lifecycle_dynamic_config_logged"] = false,
            ["python_interpreter_initialized_log"] = false,
            ["startup_script_logged"] = false,
            ["codex_bridge_logged"] = false,
            ["http_bridge_logged"] = false,
            ["python_remote_execution_logged"] = false,
            ["execute_python_script_marker_logged"] = false,
            ["execute_python_script_marker_in_command_line"] = CommandLineContainsSwitch(commandLine, "-ExecutePythonScript"),
            ["python_commandlet_marker_in_command_line"] = ContainsNormalized(commandLine, "pythonscriptcommandlet")
                || ContainsNormalized(commandLine, "-run=pythonscript"),
            ["matches"] = matches
        };

        foreach (var logPath in logPaths)
        {
            ScanCrashLogEvidence(logPath, evidence, matches);
        }

        evidence["classification"] = ClassifyCrashRuntimeEvidence(crash, evidence);
        evidence["direct_script_cause_proven_by_this_crash_folder"] =
            (bool?)evidence["execute_python_script_marker_in_command_line"] == true
            || (bool?)evidence["execute_python_script_marker_logged"] == true;
        evidence["bridge_activation_proven_by_this_crash_folder"] =
            (bool?)evidence["codex_bridge_logged"] == true
            || (bool?)evidence["http_bridge_logged"] == true
            || (bool?)evidence["startup_script_logged"] == true;
        evidence["summary"] = BuildCrashRuntimeEvidenceSummary(crash, evidence);
        return evidence;
    }

    private static IEnumerable<string> EnumerateCrashLogPaths(string crashDirectory)
    {
        if (string.IsNullOrWhiteSpace(crashDirectory) || !Directory.Exists(crashDirectory))
        {
            yield break;
        }

        IEnumerable<string> files;
        try
        {
            files = Directory.EnumerateFiles(crashDirectory)
                .Where(file => string.Equals(Path.GetExtension(file), ".log", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(Path.GetExtension(file), ".txt", StringComparison.OrdinalIgnoreCase))
                .OrderByDescending(File.GetLastWriteTimeUtc)
                .ToList();
        }
        catch
        {
            yield break;
        }

        foreach (var file in files)
        {
            yield return file;
        }
    }

    private static void ScanCrashLogEvidence(string logPath, JsonObject evidence, JsonArray matches)
    {
        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            var lineNumber = 0;
            string? line;
            while ((line = reader.ReadLine()) is not null)
            {
                lineNumber++;
                var text = NormalizeEvidenceText(line);
                var isUnrealConsoleCommandEcho = text.Contains("cmd:", StringComparison.Ordinal);
                if (text.Contains("mounting engine plugin pythonscriptplugin", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_script_plugin_mounted_log");
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && text.Contains("python enabled", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_enabled_log");
                    if (text.Contains("pythonscriptpluginusersettings", StringComparison.Ordinal)
                        || text.Contains("user settings", StringComparison.Ordinal))
                    {
                        SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_enabled_via_user_settings_log");
                    }
                }
                if (text.Contains("engine.python.ispythonlifecycledynamic:1", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_lifecycle_dynamic_config_logged");
                }
                if (text.Contains("logpython:", StringComparison.Ordinal)
                    && (text.Contains("using python", StringComparison.Ordinal)
                        || text.Contains("python interpreter", StringComparison.Ordinal)
                        || text.Contains("initialized", StringComparison.Ordinal)))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_interpreter_initialized_log");
                }
                if (!isUnrealConsoleCommandEcho
                    && (text.Contains("running start-up script", StringComparison.Ordinal)
                        || text.Contains("python start-up scripts", StringComparison.Ordinal)
                        || text.Contains("startupscripts", StringComparison.Ordinal)
                        || text.Contains("init_unreal.py entered", StringComparison.Ordinal)
                        || text.Contains("codex_uefn_verify_startup.py entered", StringComparison.Ordinal)))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "startup_script_logged");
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
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "codex_bridge_logged");
                }
                if (!isUnrealConsoleCommandEcho
                    && (text.Contains("codex_uefn_verify_http_bridge", StringComparison.Ordinal)
                        || text.Contains("codex uefn http", StringComparison.Ordinal)
                        || text.Contains("http bridge", StringComparison.Ordinal)))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "http_bridge_logged");
                }
                if (text.Contains("logpythonremoteexecution", StringComparison.Ordinal)
                    || text.Contains("pythonremote", StringComparison.Ordinal)
                    || text.Contains("python remote execution", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "python_remote_execution_logged");
                }
                if (text.Contains("-executepythonscript", StringComparison.Ordinal)
                    || text.Contains("executepythonscript", StringComparison.Ordinal)
                    || text.Contains("execute python script", StringComparison.Ordinal))
                {
                    SetCrashEvidenceFlag(evidence, matches, logPath, lineNumber, line, "execute_python_script_marker_logged");
                }
            }
        }
        catch (Exception ex)
        {
            AddCrashEvidenceMatch(matches, logPath, 0, "read_error", ex.Message);
        }
    }

    private static void SetCrashEvidenceFlag(JsonObject evidence, JsonArray matches, string path, int lineNumber, string line, string label)
    {
        evidence[label] = true;
        AddCrashEvidenceMatch(matches, path, lineNumber, label, line);
    }

    private static void AddCrashEvidenceMatch(JsonArray matches, string path, int lineNumber, string label, string line)
    {
        if (matches.Count >= CrashRuntimeEvidenceMaxMatches)
        {
            return;
        }
        matches.Add(new JsonObject
        {
            ["path"] = path,
            ["line_number"] = lineNumber,
            ["label"] = label,
            ["text"] = Truncate(line.Trim(), 700)
        });
    }

    private static string ClassifyCrashRuntimeEvidence(UnrealCrashDirectory crash, JsonObject evidence)
    {
        var uefn = IsUefnCrash(crash);
        var directScript = (bool?)evidence["execute_python_script_marker_in_command_line"] == true
            || (bool?)evidence["execute_python_script_marker_logged"] == true;
        var pythonCommandlet = (bool?)evidence["python_commandlet_marker_in_command_line"] == true;
        var bridge = (bool?)evidence["codex_bridge_logged"] == true
            || (bool?)evidence["http_bridge_logged"] == true
            || (bool?)evidence["startup_script_logged"] == true;
        var pythonEnabled = (bool?)evidence["python_enabled_log"] == true;
        var pythonInitialized = (bool?)evidence["python_interpreter_initialized_log"] == true;

        if (uefn && directScript)
        {
            return "uefn_direct_execute_python_script_crash_evidence";
        }
        if (uefn && pythonCommandlet)
        {
            return "uefn_python_commandlet_crash_evidence";
        }
        if (uefn && bridge)
        {
            return "uefn_bridge_or_startup_script_marker_present_in_crash_log";
        }
        if (uefn && pythonEnabled && !pythonInitialized)
        {
            return "uefn_python_enabled_without_interpreter_initialization_evidence";
        }
        if (uefn)
        {
            return "uefn_crash_without_bridge_activation_evidence";
        }
        if (directScript)
        {
            return "unreal_direct_execute_python_script_crash_evidence";
        }
        return "unreal_crash_evidence";
    }

    private static string BuildCrashRuntimeEvidenceSummary(UnrealCrashDirectory crash, JsonObject evidence)
    {
        var uefn = IsUefnCrash(crash);
        var directScript = (bool?)evidence["direct_script_cause_proven_by_this_crash_folder"] == true;
        var bridge = (bool?)evidence["bridge_activation_proven_by_this_crash_folder"] == true;
        var pythonEnabled = (bool?)evidence["python_enabled_log"] == true;
        var pythonInitialized = (bool?)evidence["python_interpreter_initialized_log"] == true;
        var accessViolation = (bool?)evidence["access_violation"] == true;

        if (uefn && directScript)
        {
            return "This UEFN crash folder contains direct ExecutePythonScript evidence, so it is unsafe as a production verification runtime.";
        }
        if (uefn && pythonEnabled && !pythonInitialized && !bridge)
        {
            return accessViolation
                ? "This UEFN crash folder proves an access violation and settings-level Python enablement, but it does not prove Python interpreter initialization, Codex bridge startup, or HTTP bridge activation."
                : "This UEFN crash folder proves settings-level Python enablement, but it does not prove Python interpreter initialization, Codex bridge startup, or HTTP bridge activation.";
        }
        if (uefn && !bridge)
        {
            return "This UEFN crash folder does not contain Codex bridge, startup-script, or HTTP bridge activation evidence.";
        }
        return "Crash folder evidence was captured; inspect classification and matches for runtime markers.";
    }

    private static bool ContainsNormalized(string? value, string needle)
        => !string.IsNullOrWhiteSpace(value)
            && NormalizeEvidenceText(value).Contains(NormalizeEvidenceText(needle), StringComparison.Ordinal);

    private static IReadOnlyDictionary<string, DateTime> SnapshotUnrealCrashDumpDirectories(JsonObject? config)
    {
        var snapshot = new Dictionary<string, DateTime>(StringComparer.OrdinalIgnoreCase);
        foreach (var crash in EnumerateUnrealCrashDumpDirectories(ResolveUnrealCrashDumpRoots(config)))
        {
            snapshot[crash.FullName] = crash.LastWriteUtc;
        }
        return snapshot;
    }

    private static JsonObject BuildUnrealCrashDumpDelta(JsonObject? config, IReadOnlyDictionary<string, DateTime> baseline)
    {
        var current = EnumerateUnrealCrashDumpDirectories(ResolveUnrealCrashDumpRoots(config))
            .OrderByDescending(x => x.LastWriteUtc)
            .ToList();
        var changed = current
            .Where(crash => !baseline.TryGetValue(crash.FullName, out var previousWriteUtc)
                || crash.LastWriteUtc > previousWriteUtc)
            .Select(BuildCrashDirectoryRow)
            .ToArray();

        return new JsonObject
        {
            ["baseline_crash_dump_count"] = baseline.Count,
            ["current_crash_dump_count"] = current.Count,
            ["new_or_changed_crash_dump_count"] = changed.Length,
            ["new_or_changed_crash_dump_directories"] = new JsonArray(changed),
            ["latest_crash_dump"] = current.Count == 0 ? null : BuildCrashDirectoryRow(current[0])
        };
    }

    private static JsonArray BuildPathRows(IEnumerable<string> paths)
    {
        return new JsonArray(paths.Select(path => new JsonObject
        {
            ["path"] = path,
            ["exists"] = Directory.Exists(path)
        }).ToArray());
    }

    private static IEnumerable<JsonObject> EnumerateCrashReportClientConfigDirectories(IEnumerable<string> roots)
    {
        foreach (var root in roots.Where(Directory.Exists))
        {
            IEnumerable<string> directories;
            try
            {
                directories = Directory.EnumerateDirectories(root, "UECC-*");
            }
            catch
            {
                continue;
            }

            foreach (var directory in directories)
            {
                var crashContextPath = Path.Combine(directory, "CrashContext.runtime-xml");
                var minidumpPath = Path.Combine(directory, "UEMinidump.dmp");
                var logFileCount = CountCrashLogFiles(directory);
                yield return new JsonObject
                {
                    ["root"] = root,
                    ["name"] = Path.GetFileName(directory),
                    ["full_name"] = directory,
                    ["last_write_utc"] = Directory.GetLastWriteTimeUtc(directory).ToString("O"),
                    ["has_crash_context"] = File.Exists(crashContextPath),
                    ["has_minidump"] = File.Exists(minidumpPath),
                    ["log_file_count"] = logFileCount,
                    ["diagnostic_only"] = !File.Exists(crashContextPath) && !File.Exists(minidumpPath) && logFileCount == 0
                };
            }
        }
    }

    private static JsonObject? ReadLatestSmokeCrashAudit()
    {
        var reportsDir = Path.Combine(StateRoot(), "reports");
        if (!Directory.Exists(reportsDir))
        {
            return null;
        }

        var path = Directory.EnumerateFiles(reportsDir, "RealSmokeCrashAudit-*.json")
            .OrderByDescending(File.GetLastWriteTimeUtc)
            .FirstOrDefault();
        if (path is null)
        {
            return null;
        }

        try
        {
            var audit = JsonNode.Parse(File.ReadAllText(path))?.AsObject();
            if (audit is not null)
            {
                audit["report_path"] = path;
            }
            return audit;
        }
        catch
        {
            return new JsonObject
            {
                ["report_path"] = path,
                ["status"] = "unreadable"
            };
        }
    }

    private static JsonObject? BuildLatestSmokeCrashAuditSummary(JsonObject? audit)
    {
        if (audit is null)
        {
            return null;
        }

        var newOrChanged = audit["new_or_changed_crash_dump_directories"] as JsonArray;
        return new JsonObject
        {
            ["report_path"] = (string?)audit["report_path"],
            ["status"] = (string?)audit["status"],
            ["run_id"] = (string?)audit["run_id"],
            ["generated_at_utc"] = (string?)audit["generated_at_utc"],
            ["context"] = (string?)audit["context"],
            ["baseline_crash_dump_count"] = (int?)audit["baseline_crash_dump_count"],
            ["current_crash_dump_count"] = (int?)audit["current_crash_dump_count"],
            ["new_or_changed_crash_dump_count"] = newOrChanged?.Count
        };
    }

    private static DateTimeOffset? TryParseDateTimeOffset(string? value)
    {
        return DateTimeOffset.TryParse(value, CultureInfo.InvariantCulture, DateTimeStyles.AssumeUniversal, out var parsed)
            ? parsed.ToUniversalTime()
            : null;
    }

    private static JsonArray BuildRunningProcessDiagnosticsByProcessName(string processName)
    {
        var processes = new JsonArray();
        try
        {
            foreach (var process in Process.GetProcessesByName(processName))
            {
                using (process)
                {
                    var item = new JsonObject
                    {
                        ["process_id"] = process.Id,
                        ["process_name"] = process.ProcessName
                    };
                    try
                    {
                        item["start_time_utc"] = process.StartTime.ToUniversalTime().ToString("O");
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
                    processes.Add(item);
                }
            }
        }
        catch
        {
            // Best effort host diagnostics; crash-status still reports filesystem evidence.
        }
        return processes;
    }

}
