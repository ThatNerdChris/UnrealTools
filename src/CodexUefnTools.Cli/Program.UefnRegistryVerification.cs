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
    private static int RunUefnAssetRegistryCacheVerification(JsonObject config, JsonObject request, string requestPath, string reportPath)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var diagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var projectPath = (string?)config["uefnProject"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var cacheFiles = ResolveUefnAssetRegistryCacheFiles();
        var selectedCache = cacheFiles.FirstOrDefault();
        var cacheExists = selectedCache is not null && selectedCache.Exists;
        var cacheBytes = cacheExists ? File.ReadAllBytes(selectedCache!.FullName) : [];
        DateTimeOffset? cacheLastWriteUtc = cacheExists
            ? new DateTimeOffset(selectedCache!.LastWriteTimeUtc, TimeSpan.Zero)
            : null;
        var latestProcessStartUtc = LatestRunningUefnProcessStartUtc(diagnostics);
        var cacheGeneratedForCurrentSession = cacheLastWriteUtc.HasValue
            && latestProcessStartUtc.HasValue
            && cacheLastWriteUtc.Value >= latestProcessStartUtc.Value.AddSeconds(-5);
        var registryLogEvidence = BuildUefnAssetRegistryCacheLogEvidence(latestProcessStartUtc?.UtcDateTime);
        var projectSessionLogEvidence = BuildUefnProjectSessionLogEvidence(config, latestProcessStartUtc?.UtcDateTime);
        var logEvidence = diagnostics["editor_log_evidence"] as JsonObject;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var projectMountLogged = (bool?)projectSessionLogEvidence["project_mount_logged"] == true;
        var projectOpenSuccessLogged = (bool?)projectSessionLogEvidence["project_open_success_logged"] == true;
        var runningProcessCount = (int?)diagnostics["running_uefn_process_count"] ?? 0;
        var requestPacketPaths = request["packet_paths"] as JsonArray;
        var requestPacketCount = requestPacketPaths?.Count ?? 0;
        var checks = new JsonArray();
        var issues = new JsonArray();

        void AddIssue(string code, string message, JsonObject? details = null)
        {
            var issue = new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            };
            if (details is not null)
            {
                issue["details"] = details;
            }
            issues.Add(issue);
        }

        void AddRegistryFailureIssue(JsonObject check, string targetKind)
        {
            var package = (string?)check["package"] ?? "";
            var assetClass = (string?)check["asset_class"] ?? "";
            var status = (string?)check["asset_registry_status"] ?? "";
            var code = status switch
            {
                "asset_class_missing_fail_closed" => "uefn.asset_registry_asset_class_missing",
                "unknown_asset_class_fail_closed" => "uefn.asset_registry_asset_class_unknown",
                "package_path_not_indexed" => "uefn.asset_registry_package_missing",
                "class_metadata_not_indexed_near_package" => "uefn.asset_registry_class_metadata_missing",
                _ => "uefn.asset_registry_package_not_proven"
            };
            var message = status switch
            {
                "asset_class_missing_fail_closed" =>
                    $"UEFN Asset Registry cache verification cannot prove the {targetKind} because no asset class metadata was available: {package}",
                "unknown_asset_class_fail_closed" =>
                    $"UEFN Asset Registry cache verification cannot prove the {targetKind} because asset class '{assetClass}' has no known safe class mapping: {package}",
                "package_path_not_indexed" =>
                    $"UEFN's current-session Asset Registry cache does not contain the expected project package path for the {targetKind}: {package}",
                "class_metadata_not_indexed_near_package" =>
                    $"UEFN's current-session Asset Registry cache contains the package path but not the expected class metadata near that package entry: {package}",
                _ =>
                    $"UEFN's current-session Asset Registry cache did not prove the {targetKind}: {package}"
            };

            AddIssue(
                code,
                message,
                new JsonObject
                {
                    ["package"] = package,
                    ["asset_class"] = assetClass,
                    ["asset_registry_status"] = status,
                    ["scope"] = "asset_registry_index_visibility_not_full_package_load"
                });
        }

        if (runningProcessCount == 0)
        {
            AddIssue(
                "uefn.asset_registry_requires_running_editor",
                "UEFN Asset Registry cache verification requires the configured UEFN project to be open so cache output can be tied to a live editor session.");
        }
        if (!targetProjectLogged)
        {
            AddIssue(
                "uefn.asset_registry_project_identity_unverified",
                "The live UEFN log did not prove that the configured target project is loaded.");
        }
        if (!projectMountLogged)
        {
            AddIssue(
                "uefn.asset_registry_project_mount_not_logged",
                "The current UEFN log did not show the configured project Content directory mounted into the loaded UEFN session.");
        }
        if (!projectOpenSuccessLogged)
        {
            AddIssue(
                "uefn.asset_registry_project_open_not_logged",
                "The current UEFN log did not show a successful open of the configured .uefnproject.");
        }
        if (!cacheExists)
        {
            AddIssue(
                "uefn.asset_registry_cache_missing",
                "UEFN has not written a CachedAssetRegistry_*.bin file for this install.");
        }
        else if (!cacheGeneratedForCurrentSession)
        {
            AddIssue(
                "uefn.asset_registry_cache_stale_or_unverified",
                "The newest UEFN CachedAssetRegistry_*.bin file does not have a last-write timestamp tied to the current running UEFN session.");
        }
        if ((bool?)registryLogEvidence["asset_registry_cache_written"] != true)
        {
            AddIssue(
                "uefn.asset_registry_cache_write_not_logged",
                "The current UEFN log did not show an Asset Registry cache write for the running editor session.");
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is { Count: > 0 })
        {
            foreach (var packageFile in packageFiles.OfType<JsonObject>())
            {
                var check = BuildUefnAssetRegistryCacheCheck(packageFile, cacheBytes, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddRegistryFailureIssue(check, "migrated package");
                }
            }
        }
        else
        {
            foreach (var asset in ((request["assets"] as JsonArray) ?? []).OfType<JsonValue>())
            {
                var packageFile = new JsonObject
                {
                    ["package"] = asset.GetValue<string>(),
                    ["asset_class"] = ""
                };
                var check = BuildUefnAssetRegistryCacheCheck(packageFile, cacheBytes, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddRegistryFailureIssue(check, "requested asset");
                }
            }
        }

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = "uefn_generated_asset_registry_cache",
            ["request_path"] = requestPath,
            ["packet_path"] = (string?)request["packet_path"],
            ["packet_paths"] = requestPacketPaths is null ? new JsonArray() : CloneJsonArray(requestPacketPaths),
            ["packet_count"] = requestPacketCount,
            ["packet_selection"] = request["packet_selection"]?.DeepClone(),
            ["uefn_project"] = projectPath,
            ["status"] = issues.Count == 0 ? "passed" : "failed",
            ["unknown_is_pass"] = false,
            ["project_context"] = new JsonObject
            {
                ["identity_verified"] = targetProjectLogged,
                ["project_mount_logged"] = projectMountLogged,
                ["project_open_success_logged"] = projectOpenSuccessLogged,
                ["verse_asset_reflection_logged"] = (bool?)projectSessionLogEvidence["verse_asset_reflection_logged"] == true,
                ["verse_assets_generated_types_logged"] = (bool?)projectSessionLogEvidence["verse_assets_generated_types_logged"] == true,
                ["native_fort_validator_load_registered"] = (bool?)projectSessionLogEvidence["native_fort_validator_load_registered"] == true,
                ["running_uefn_process_count"] = runningProcessCount,
                ["latest_running_process_start_utc"] = latestProcessStartUtc?.ToString("O") ?? "",
                ["asset_registry_cache_generated_for_current_session"] = cacheGeneratedForCurrentSession
            },
            ["bridge"] = new JsonObject
            {
                ["mode"] = "uefn_generated_asset_registry_cache",
                ["selection"] = (string?)request["verification_bridge"]?["selection"] ?? "",
                ["host_runtime_diagnostics"] = diagnostics.DeepClone()
            },
            ["uefn_asset_registry_cache"] = new JsonObject
            {
                ["status"] = issues.Count == 0 ? "passed" : "failed",
                ["scope"] = "UEFN-generated current-session Asset Registry cache visibility, with current-session project mount/open evidence. It proves UEFN opened the configured project, mounted the Content root, wrote a current Asset Registry cache, and scanned/indexed package paths for the configured project. Class evidence comes from nearby cache metadata when available, or from the hash-backed target UEFN Content .uasset only after the cache proves the package path. Verse reflection/type-generation and native validator registration are recorded as supporting session evidence. This is not full Python load_asset behavior or UEFN publish validation.",
                ["project_name"] = projectName,
                ["selected_cache_path"] = selectedCache?.FullName ?? "",
                ["selected_cache_exists"] = cacheExists,
                ["selected_cache_size_bytes"] = selectedCache?.Length ?? 0,
                ["selected_cache_last_write_utc"] = cacheLastWriteUtc?.ToString("O") ?? "",
                ["cache_generated_for_current_session"] = cacheGeneratedForCurrentSession,
                ["candidate_cache_files"] = new JsonArray(cacheFiles.Select(file => new JsonObject
                {
                    ["path"] = file.FullName,
                    ["last_write_utc"] = file.LastWriteTimeUtc.ToString("O"),
                    ["size_bytes"] = file.Length
                }).ToArray()),
                ["editor_log_evidence"] = registryLogEvidence,
                ["project_session_log_evidence"] = projectSessionLogEvidence,
                ["packet_count"] = requestPacketCount,
                ["checked_package_count"] = checks.Count,
                ["passed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] == true),
                ["failed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] != true)
            },
            ["asset_registry_cache_checks"] = checks,
            ["reflection_checks"] = new JsonArray(),
            ["asset_checks"] = new JsonArray(),
            ["package_asset_checks"] = checks.DeepClone(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = issues
        };
        SaveJson(reportPath, report);
        return issues.Count == 0 ? 0 : 1;
    }

    private static int RunUefnCmdLinkAssetRegistryVerification(JsonObject config, JsonObject request, string requestPath, string reportPath)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var diagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var projectPath = (string?)config["uefnProject"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var latestProcessStartUtc = LatestRunningUefnProcessStartUtc(diagnostics);
        var projectSessionLogEvidence = BuildUefnProjectSessionLogEvidence(config, latestProcessStartUtc?.UtcDateTime);
        var logEvidence = diagnostics["editor_log_evidence"] as JsonObject;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var projectMountLogged = (bool?)projectSessionLogEvidence["project_mount_logged"] == true;
        var projectOpenSuccessLogged = (bool?)projectSessionLogEvidence["project_open_success_logged"] == true;
        var runningProcessCount = (int?)diagnostics["running_uefn_process_count"] ?? 0;
        var requestPacketPaths = request["packet_paths"] as JsonArray;
        var requestPacketCount = requestPacketPaths?.Count ?? 0;
        var cmdLinkProbe = BuildUefnCmdLinkActivationProbeDiagnostics(
            config,
            diagnostics,
            attemptPythonActivationProbe: false);
        diagnostics["cmdlink_activation_probe"] = cmdLinkProbe.DeepClone();
        var cmdExecutorProven = (bool?)cmdLinkProbe["cmd_executor_proven"] == true;
        var checks = new JsonArray();
        var issues = new JsonArray();

        void AddIssue(string code, string message, JsonObject? details = null)
        {
            var issue = new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            };
            if (details is not null)
            {
                issue["details"] = details;
            }
            issues.Add(issue);
        }

        void AddRegistryFailureIssue(JsonObject check, string targetKind)
        {
            var package = (string?)check["package"] ?? "";
            var mountedPackage = (string?)check["matched_mounted_package"] ?? "";
            var status = (string?)check["live_asset_registry_status"] ?? "";
            var code = status switch
            {
                "cmdlink_query_failed" => "uefn.cmdlink_asset_registry_query_failed",
                "asset_registry_command_unrecognized" => "uefn.cmdlink_asset_registry_command_unrecognized",
                "asset_not_found_in_live_asset_registry" => "uefn.cmdlink_asset_registry_package_missing",
                "live_asset_class_missing_fail_closed" => "uefn.cmdlink_asset_registry_asset_class_missing",
                "live_asset_class_mismatch" => "uefn.cmdlink_asset_registry_asset_class_mismatch",
                _ => "uefn.cmdlink_asset_registry_not_proven"
            };
            var message = status switch
            {
                "cmdlink_query_failed" =>
                    $"UEFN CmdLink Asset Registry verification could not query the live editor for the {targetKind}: {package}",
                "asset_registry_command_unrecognized" =>
                    $"The live UEFN CmdLink console surface did not recognize AssetRegistry.GetByName while verifying the {targetKind}: {package}",
                "asset_not_found_in_live_asset_registry" =>
                    $"The live UEFN Asset Registry did not return FAssetData for the mounted project package while verifying the {targetKind}: {mountedPackage}",
                "live_asset_class_missing_fail_closed" =>
                    $"The live UEFN Asset Registry returned package metadata but no class identity for the {targetKind}: {mountedPackage}",
                "live_asset_class_mismatch" =>
                    $"The live UEFN Asset Registry returned an unexpected class identity for the {targetKind}: {mountedPackage}",
                _ =>
                    $"The live UEFN Asset Registry did not prove the {targetKind}: {package}"
            };

            AddIssue(
                code,
                message,
                new JsonObject
                {
                    ["package"] = package,
                    ["mounted_package"] = mountedPackage,
                    ["live_asset_registry_status"] = status,
                    ["scope"] = "live_uefn_asset_registry_fassetdata_not_uobject_load_or_publish"
                });
        }

        if (runningProcessCount == 0)
        {
            AddIssue(
                "uefn.cmdlink_asset_registry_requires_running_editor",
                "UEFN CmdLink Asset Registry verification requires the configured UEFN project to be open in a live editor session.");
        }
        if (!targetProjectLogged)
        {
            AddIssue(
                "uefn.cmdlink_asset_registry_project_identity_unverified",
                "The live UEFN log did not prove that the configured target project is loaded.");
        }
        if (!projectMountLogged)
        {
            AddIssue(
                "uefn.cmdlink_asset_registry_project_mount_not_logged",
                "The current UEFN log did not show the configured project Content directory mounted into the loaded UEFN session.");
        }
        if (!projectOpenSuccessLogged)
        {
            AddIssue(
                "uefn.cmdlink_asset_registry_project_open_not_logged",
                "The current UEFN log did not show a successful open of the configured .uefnproject.");
        }
        if (!cmdExecutorProven)
        {
            AddIssue(
                "uefn.cmdlink_asset_registry_cmd_executor_not_proven",
                "The CmdLink probe did not prove a live Unreal console command executor before package queries.",
                cmdLinkProbe.DeepClone().AsObject());
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is { Count: > 0 })
        {
            foreach (var packageFile in packageFiles.OfType<JsonObject>())
            {
                var check = BuildUefnCmdLinkAssetRegistryCheck(packageFile, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddRegistryFailureIssue(check, "migrated package");
                }
            }
        }
        else
        {
            foreach (var asset in ((request["assets"] as JsonArray) ?? []).OfType<JsonValue>())
            {
                var packageFile = new JsonObject
                {
                    ["package"] = asset.GetValue<string>(),
                    ["asset_class"] = ""
                };
                var check = BuildUefnCmdLinkAssetRegistryCheck(packageFile, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddRegistryFailureIssue(check, "requested asset");
                }
            }
        }

        var passedCheckCount = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] == true);
        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = "uefn_live_cmdlink_asset_registry",
            ["request_path"] = requestPath,
            ["packet_path"] = (string?)request["packet_path"],
            ["packet_paths"] = requestPacketPaths is null ? new JsonArray() : CloneJsonArray(requestPacketPaths),
            ["packet_count"] = requestPacketCount,
            ["packet_selection"] = request["packet_selection"]?.DeepClone(),
            ["uefn_project"] = projectPath,
            ["status"] = issues.Count == 0 ? "passed" : "failed",
            ["unknown_is_pass"] = false,
            ["project_context"] = new JsonObject
            {
                ["identity_verified"] = targetProjectLogged,
                ["project_mount_logged"] = projectMountLogged,
                ["project_open_success_logged"] = projectOpenSuccessLogged,
                ["running_uefn_process_count"] = runningProcessCount,
                ["latest_running_process_start_utc"] = latestProcessStartUtc?.ToString("O") ?? "",
                ["cmdlink_cmd_executor_proven"] = cmdExecutorProven,
                ["cmdlink_status"] = (string?)cmdLinkProbe["status"] ?? "",
                ["cmdlink_classification"] = (string?)cmdLinkProbe["classification"] ?? ""
            },
            ["bridge"] = new JsonObject
            {
                ["mode"] = "uefn_live_cmdlink_asset_registry",
                ["selection"] = (string?)request["verification_bridge"]?["selection"] ?? "",
                ["host_runtime_diagnostics"] = diagnostics.DeepClone()
            },
            ["uefn_cmdlink_asset_registry"] = new JsonObject
            {
                ["status"] = issues.Count == 0 ? "passed" : "failed",
                ["scope"] = "Live UEFN native Asset Registry query through CmdLink. This proves the open UEFN editor has FAssetData and class identity for mounted project package names. It is not Python execution, UObject load_asset, memory calculation, moderation, or publish validation.",
                ["project_name"] = projectName,
                ["source_diagnostics"] = BuildReferenceUnrealAssetRegistryConsoleCommandDiagnostics(config),
                ["cmdlink_probe"] = cmdLinkProbe.DeepClone(),
                ["editor_log_evidence"] = diagnostics["editor_log_evidence"]?.DeepClone(),
                ["project_session_log_evidence"] = projectSessionLogEvidence,
                ["packet_count"] = requestPacketCount,
                ["checked_package_count"] = checks.Count,
                ["passed_package_count"] = passedCheckCount,
                ["failed_package_count"] = checks.Count - passedCheckCount,
                ["python_required"] = false,
                ["publish_validation_required"] = false,
                ["full_uobject_load_performed"] = false
            },
            ["cmdlink_asset_registry_checks"] = checks,
            ["asset_registry_cache_checks"] = new JsonArray(),
            ["reflection_checks"] = new JsonArray(),
            ["asset_checks"] = new JsonArray(),
            ["package_asset_checks"] = checks.DeepClone(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = issues
        };
        SaveJson(reportPath, report);
        return issues.Count == 0 ? 0 : 1;
    }

    private static List<FileInfo> ResolveUefnAssetRegistryCacheFiles()
    {
        var intermediate = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "UnrealEditorFortnite",
            "Intermediate");
        if (!Directory.Exists(intermediate))
        {
            return [];
        }

        return Directory.EnumerateFiles(intermediate, "CachedAssetRegistry_*.bin")
            .Select(path => new FileInfo(path))
            .Where(file => file.Exists)
            .OrderByDescending(file => file.LastWriteTimeUtc)
            .ThenBy(file => file.FullName, StringComparer.OrdinalIgnoreCase)
            .ToList();
    }

    private static JsonObject BuildUefnAssetRegistryCacheLogEvidence(DateTime? sessionStartUtc)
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
            ["asset_registry_cache_written"] = false,
            ["asset_registry_gather_logged"] = false,
            ["asset_registry_on_files_loaded_logged"] = false,
            ["uncontrolled_asset_discovery_logged"] = false,
            ["matches"] = new JsonArray()
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            return result;
        }

        var matches = (JsonArray)result["matches"]!;
        var cutoffUtc = sessionStartUtc?.AddSeconds(-60);
        var scanned = 0;
        var inScope = 0;

        void SetFlag(string name)
        {
            result[name] = true;
        }

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 30)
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
                if (text.Contains("logassetregistry:", StringComparison.Ordinal)
                    && text.Contains("asset registry cache written", StringComparison.Ordinal))
                {
                    SetFlag("asset_registry_cache_written");
                    AddMatch("asset_registry_cache_written", scanned, line);
                }
                if (text.Contains("assetregistrygather", StringComparison.Ordinal))
                {
                    SetFlag("asset_registry_gather_logged");
                    AddMatch("asset_registry_gather_logged", scanned, line);
                }
                if (text.Contains("starting onfilesloaded.broadcast", StringComparison.Ordinal))
                {
                    SetFlag("asset_registry_on_files_loaded_logged");
                    AddMatch("asset_registry_on_files_loaded_logged", scanned, line);
                }
                if (text.Contains("uncontrolled asset discovery", StringComparison.Ordinal))
                {
                    SetFlag("uncontrolled_asset_discovery_logged");
                    AddMatch("uncontrolled_asset_discovery_logged", scanned, line);
                }
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }

        result["line_count_scanned"] = scanned;
        result["line_count_in_scope"] = inScope;
        return result;
    }

    private static JsonObject BuildUefnProjectSessionLogEvidence(JsonObject config, DateTime? sessionStartUtc)
    {
        var logPath = ResolveUefnEditorLogPath();
        var projectPath = (string?)config["uefnProject"] ?? "";
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var normalizedProjectPath = NormalizeEvidenceText(projectPath);
        var normalizedContentPath = NormalizeEvidenceText(contentPath);
        var normalizedProjectName = NormalizeEvidenceText(projectName);
        var normalizedProjectMount = string.IsNullOrWhiteSpace(normalizedProjectName)
            ? ""
            : $"mounted to '/{normalizedProjectName}/'";
        var nativeValidatorNames = new JsonArray();
        var nativeValidatorNameSet = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var result = new JsonObject
        {
            ["log_path"] = logPath,
            ["exists"] = !string.IsNullOrWhiteSpace(logPath) && File.Exists(logPath),
            ["purpose"] = "current-session UEFN project-open, project-mount, Verse reflection/type-generation, and native-validator registration evidence without claiming full package load",
            ["session_start_utc"] = sessionStartUtc?.ToString("O"),
            ["session_filter"] = sessionStartUtc.HasValue
                ? "lines at or after latest running UEFN process start minus 60 seconds"
                : "all available log lines",
            ["project_name"] = projectName,
            ["project_mount_logged"] = false,
            ["project_open_success_logged"] = false,
            ["verse_asset_reflection_logged"] = false,
            ["verse_assets_type_generation_logged"] = false,
            ["verse_assets_generated_types_logged"] = false,
            ["valkyrie_validation_prepare_logged"] = false,
            ["valkyrie_validation_cancelled_no_entitlements_logged"] = false,
            ["native_validator_registration_logged"] = false,
            ["native_fort_validator_load_registered"] = false,
            ["native_fort_validator_static_meshes_registered"] = false,
            ["native_fort_validator_skeletal_meshes_registered"] = false,
            ["native_fort_validator_niagara_registered"] = false,
            ["native_fort_validator_sounds_registered"] = false,
            ["native_fort_validator_widget_blueprints_registered"] = false,
            ["native_validator_registration_count"] = 0,
            ["native_validator_names"] = nativeValidatorNames,
            ["line_count_scanned"] = 0,
            ["line_count_in_scope"] = 0,
            ["matches"] = new JsonArray()
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            return result;
        }

        var matches = (JsonArray)result["matches"]!;
        var cutoffUtc = sessionStartUtc?.AddSeconds(-60);
        var scanned = 0;
        var inScope = 0;
        var nativeValidatorNeedles = new (string Field, string Name)[]
        {
            ("native_fort_validator_load_registered", "FortValidator_Load"),
            ("native_fort_validator_static_meshes_registered", "FortValidator_StaticMeshes"),
            ("native_fort_validator_skeletal_meshes_registered", "FortValidator_SkeletalMeshes"),
            ("native_fort_validator_niagara_registered", "FortValidator_Niagara"),
            ("native_fort_validator_sounds_registered", "FortValidator_Sounds"),
            ("native_fort_validator_widget_blueprints_registered", "FortValidator_WidgetBlueprints")
        };

        void SetFlag(string name)
        {
            result[name] = true;
        }

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 60)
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

        bool MentionsConfiguredProject(string text)
            => (!string.IsNullOrWhiteSpace(normalizedProjectPath) && text.Contains(normalizedProjectPath, StringComparison.Ordinal))
               || (!string.IsNullOrWhiteSpace(normalizedContentPath) && text.Contains(normalizedContentPath, StringComparison.Ordinal))
               || (!string.IsNullOrWhiteSpace(normalizedProjectName) && text.Contains(normalizedProjectName, StringComparison.Ordinal));

        void AddNativeValidator(string name)
        {
            if (nativeValidatorNameSet.Add(name))
            {
                nativeValidatorNames.Add(name);
                result["native_validator_registration_count"] = nativeValidatorNameSet.Count;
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
                if (text.Contains("mount point added", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectMount)
                    && text.Contains(normalizedProjectMount, StringComparison.Ordinal))
                {
                    SetFlag("project_mount_logged");
                    AddMatch("project_mount_logged", scanned, line);
                }
                if (text.Contains("successfully opened project", StringComparison.Ordinal)
                    && MentionsConfiguredProject(text))
                {
                    SetFlag("project_open_success_logged");
                    AddMatch("project_open_success_logged", scanned, line);
                }
                if (text.Contains("asset reflection is loading", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectName)
                    && text.Contains($"package: {normalizedProjectName}", StringComparison.Ordinal))
                {
                    SetFlag("verse_asset_reflection_logged");
                    AddMatch("verse_asset_reflection_logged", scanned, line);
                }
                if (text.Contains("generating ue types for verse package", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectName)
                    && text.Contains($"{normalizedProjectName}/assets", StringComparison.Ordinal))
                {
                    SetFlag("verse_assets_type_generation_logged");
                    AddMatch("verse_assets_type_generation_logged", scanned, line);
                }
                if (text.Contains("setgeneratedtypes(", StringComparison.Ordinal)
                    && !string.IsNullOrWhiteSpace(normalizedProjectName)
                    && text.Contains($"{normalizedProjectName}/assets", StringComparison.Ordinal))
                {
                    SetFlag("verse_assets_generated_types_logged");
                    AddMatch("verse_assets_generated_types_logged", scanned, line);
                }
                if (text.Contains("fvalidationrequest::prepare()", StringComparison.Ordinal))
                {
                    SetFlag("valkyrie_validation_prepare_logged");
                    AddMatch("valkyrie_validation_prepare_logged", scanned, line);
                }
                if (text.Contains("no entitlements to validate", StringComparison.Ordinal))
                {
                    SetFlag("valkyrie_validation_cancelled_no_entitlements_logged");
                    AddMatch("valkyrie_validation_cancelled_no_entitlements_logged", scanned, line);
                }
                if (text.Contains("adding native validator", StringComparison.Ordinal))
                {
                    SetFlag("native_validator_registration_logged");
                    foreach (var (field, name) in nativeValidatorNeedles)
                    {
                        if (text.Contains(name.ToLowerInvariant(), StringComparison.Ordinal))
                        {
                            SetFlag(field);
                            AddNativeValidator(name);
                            AddMatch(field, scanned, line);
                        }
                    }
                }
            }
        }
        catch (Exception ex)
        {
            result["read_error"] = ex.Message;
        }

        result["line_count_scanned"] = scanned;
        result["line_count_in_scope"] = inScope;
        result["project_open_mount_evidence_passed"] =
            (bool?)result["project_mount_logged"] == true
            && (bool?)result["project_open_success_logged"] == true;
        result["supporting_session_evidence_present"] =
            (bool?)result["verse_asset_reflection_logged"] == true
            || (bool?)result["verse_assets_generated_types_logged"] == true
            || (bool?)result["native_fort_validator_load_registered"] == true;
        result["scope"] = "Project open/mount evidence is required by the Asset Registry verifier. Verse reflection/type-generation and native validator registration are supporting UEFN session signals only; they are not package-load or publish proof.";
        return result;
    }

    private static JsonObject BuildUefnCmdLinkAssetRegistryCheck(JsonObject packageFile, string projectName)
    {
        var package = (string?)packageFile["package"] ?? "";
        var assetClass = ((string?)packageFile["asset_class"] ?? "").Trim();
        var assetName = PackageLeaf(package);
        var candidates = BuildUefnCmdLinkAssetRegistryPackageCandidates(package, projectName, packageFile);
        var expectedClassNeedles = UefnAssetRegistryClassNeedles(assetClass);
        var probes = new JsonArray();
        JsonObject? bestEvidence = null;
        JsonObject? bestProbe = null;
        var bestPackage = "";

        foreach (var candidate in candidates.Take(8))
        {
            var logStartOffset = TryGetFileLength(ResolveUefnEditorLogPath());
            var probe = ProbeUefnCmdLinkCommand(
                $"AssetRegistry.GetByName {candidate}",
                TimeSpan.FromMilliseconds(1800));
            probe["role"] = "asset_registry_get_by_name";
            probe["mounted_package_candidate"] = candidate;
            probes.Add(probe);
            if (CmdLinkCommandConnected(probe))
            {
                Thread.Sleep(150);
            }

            var evidence = BuildUefnCmdLinkAssetRegistryResponseEvidence(
                probe,
                candidate,
                assetClass,
                expectedClassNeedles);
            var logEvidence = BuildUefnCmdLinkAssetRegistryLogEvidence(
                candidate,
                expectedClassNeedles,
                logStartOffset);
            evidence["log_evidence"] = logEvidence.DeepClone();
            if ((bool?)evidence["passed"] != true
                && (bool?)evidence["fassetdata_returned"] == true
                && (bool?)logEvidence["expected_class_matched"] == true)
            {
                evidence["status"] = "live_asset_registry_package_and_class";
                evidence["passed"] = true;
                evidence["response_asset_class_path"] = (string?)logEvidence["response_asset_class_path"] ?? "";
                evidence["response_asset_class_name"] = (string?)logEvidence["response_asset_class_name"] ?? "";
                evidence["matched_class_needle"] = (string?)logEvidence["matched_class_needle"] ?? "";
                evidence["class_metadata_source"] = "live_uefn_log_asset_registry_echo_after_cmdlink";
            }
            if (bestEvidence is null || UefnCmdLinkAssetRegistryEvidenceRank(evidence) > UefnCmdLinkAssetRegistryEvidenceRank(bestEvidence))
            {
                bestEvidence = evidence;
                bestProbe = probe;
                bestPackage = candidate;
            }
            if ((bool?)evidence["passed"] == true)
            {
                break;
            }
        }

        bestEvidence ??= new JsonObject
        {
            ["status"] = "no_package_candidates",
            ["passed"] = false,
            ["response_asset_class_path"] = "",
            ["response_asset_class_name"] = ""
        };
        var status = (string?)bestEvidence["status"] ?? "not_proven";
        var passed = (bool?)bestEvidence["passed"] == true;
        var liveAssetClassPath = (string?)bestEvidence["response_asset_class_path"] ?? "";
        var liveAssetClassName = (string?)bestEvidence["response_asset_class_name"] ?? "";
        var effectiveAssetClass = string.IsNullOrWhiteSpace(assetClass) ? liveAssetClassName : assetClass;

        return new JsonObject
        {
            ["checked_by"] = "uefn_live_cmdlink_asset_registry",
            ["package"] = package,
            ["asset_name"] = assetName,
            ["asset_class"] = assetClass,
            ["asset_class_source"] = (string?)packageFile["asset_class_source"] ?? "",
            ["live_asset_class_path"] = liveAssetClassPath,
            ["live_asset_class_name"] = liveAssetClassName,
            ["effective_asset_class"] = effectiveAssetClass,
            ["live_asset_registry_status"] = status,
            ["package_path_candidates"] = new JsonArray(candidates.Select(value => JsonValue.Create(value)).ToArray()),
            ["matched_mounted_package"] = bestPackage,
            ["expected_class_needles"] = new JsonArray(expectedClassNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["probe_count"] = probes.Count,
            ["probes"] = probes,
            ["best_probe"] = bestProbe?.DeepClone(),
            ["response_evidence"] = bestEvidence.DeepClone(),
            ["package_path_indexed"] = (bool?)bestEvidence["package_name_matched"] == true,
            ["fassetdata_returned"] = (bool?)bestEvidence["fassetdata_returned"] == true,
            ["class_metadata_returned"] = !string.IsNullOrWhiteSpace(liveAssetClassPath) || !string.IsNullOrWhiteSpace(liveAssetClassName),
            ["asset_class_mapping_known"] = expectedClassNeedles.Count > 0 || !string.IsNullOrWhiteSpace(liveAssetClassName),
            ["class_metadata_source"] = passed
                ? (string?)bestEvidence["class_metadata_source"] ?? "live_uefn_asset_registry_fassetdata"
                : "",
            ["is_full_package_load_verification"] = false,
            ["full_uobject_load_performed"] = false,
            ["python_required"] = false,
            ["publish_validation_required"] = false,
            ["scope"] = "live_uefn_asset_registry_fassetdata_not_uobject_load_or_publish",
            ["passed"] = passed
        };
    }

    private static List<string> BuildUefnCmdLinkAssetRegistryPackageCandidates(string package, string projectName, JsonObject packageFile)
    {
        var candidates = new List<string>();
        void AddCandidate(string? value)
        {
            var candidate = NormalizePackageNameForAssetRegistryQuery(value);
            if (string.IsNullOrWhiteSpace(candidate))
            {
                return;
            }
            if (!candidates.Contains(candidate, StringComparer.OrdinalIgnoreCase))
            {
                candidates.Add(candidate);
            }
        }

        AddCandidate(NormalizePackageForUefnProjectMount(package, projectName));
        AddCandidate(package);
        AddCandidate((string?)packageFile["asset_object_path"]);
        AddCandidate((string?)packageFile["object_path"]);
        foreach (var candidate in BuildUefnAssetRegistryPackagePathCandidates(package, projectName, packageFile))
        {
            AddCandidate(candidate);
        }

        return candidates
            .Where(candidate => !string.IsNullOrWhiteSpace(candidate))
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .OrderByDescending(candidate => candidate.StartsWith($"/{projectName}/", StringComparison.OrdinalIgnoreCase))
            .ThenBy(candidate => candidate.Contains('.', StringComparison.Ordinal) ? 1 : 0)
            .ThenByDescending(candidate => candidate.Length)
            .ToList();
    }

    private static string NormalizePackageNameForAssetRegistryQuery(string? value)
    {
        var candidate = (value ?? "").Replace('\\', '/').Trim().Trim('"');
        if (string.IsNullOrWhiteSpace(candidate))
        {
            return "";
        }

        var lastSlash = candidate.LastIndexOf('/');
        var dot = candidate.IndexOf(".", Math.Max(0, lastSlash), StringComparison.Ordinal);
        if (dot > 0)
        {
            candidate = candidate[..dot];
        }
        return candidate.TrimEnd('/');
    }

    private static JsonObject BuildUefnCmdLinkAssetRegistryResponseEvidence(
        JsonObject probe,
        string mountedPackage,
        string expectedAssetClass,
        IReadOnlyList<string> expectedClassNeedles)
    {
        var response = (string?)probe["response_text"] ?? (string?)probe["response_preview"] ?? "";
        var normalizedResponse = NormalizeEvidenceText(response);
        var assetName = PackageLeaf(mountedPackage);
        var connected = CmdLinkCommandConnected(probe);
        var commandUnrecognized = CmdLinkResponseContains(probe, "Command failed or unrecognized");
        var queryHeaderMatched = normalizedResponse.Contains(
            NormalizeEvidenceText($"GetAssetsByPackageName for {mountedPackage}:"),
            StringComparison.Ordinal);
        var fassetdataReturned = normalizedResponse.Contains(
            NormalizeEvidenceText($"FAssetData for {mountedPackage}."),
            StringComparison.Ordinal);
        var packageNameMatched = normalizedResponse.Contains(
            NormalizeEvidenceText($"PackageName: {mountedPackage}"),
            StringComparison.Ordinal);
        var packagePathMatched = normalizedResponse.Contains(
            NormalizeEvidenceText($"PackagePath: {PackageDirectory(mountedPackage)}"),
            StringComparison.Ordinal);
        var assetNameMatched = string.IsNullOrWhiteSpace(assetName)
            || normalizedResponse.Contains(
                NormalizeEvidenceText($"AssetName: {assetName}"),
                StringComparison.Ordinal);
        var responseAssetClassPath = ExtractFirstRegexGroup(response, @"AssetClassPath:\s*(?<value>\S+)", "value");
        var responseAssetClassName = AssetClassNameFromPath(responseAssetClassPath);
        var matchedClassNeedle = expectedClassNeedles
            .FirstOrDefault(needle => normalizedResponse.Contains(NormalizeEvidenceText(needle), StringComparison.Ordinal))
            ?? "";
        var expectedClassMatched = expectedClassNeedles.Count == 0
            ? !string.IsNullOrWhiteSpace(responseAssetClassPath)
            : !string.IsNullOrWhiteSpace(matchedClassNeedle);

        var status = !connected
            ? "cmdlink_query_failed"
            : commandUnrecognized
                ? "asset_registry_command_unrecognized"
                : !(queryHeaderMatched && (fassetdataReturned || packageNameMatched))
                    ? "asset_not_found_in_live_asset_registry"
                    : string.IsNullOrWhiteSpace(responseAssetClassPath) && string.IsNullOrWhiteSpace(responseAssetClassName)
                        ? "live_asset_class_missing_fail_closed"
                        : !expectedClassMatched
                            ? "live_asset_class_mismatch"
                            : "live_asset_registry_package_and_class";

        return new JsonObject
        {
            ["status"] = status,
            ["passed"] = string.Equals(status, "live_asset_registry_package_and_class", StringComparison.Ordinal),
            ["mounted_package"] = mountedPackage,
            ["connected"] = connected,
            ["command_unrecognized"] = commandUnrecognized,
            ["query_header_matched"] = queryHeaderMatched,
            ["fassetdata_returned"] = fassetdataReturned,
            ["package_name_matched"] = packageNameMatched,
            ["package_path_matched"] = packagePathMatched,
            ["asset_name_matched"] = assetNameMatched,
            ["response_asset_class_path"] = responseAssetClassPath,
            ["response_asset_class_name"] = responseAssetClassName,
            ["expected_asset_class"] = expectedAssetClass,
            ["expected_class_needles"] = new JsonArray(expectedClassNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["matched_class_needle"] = matchedClassNeedle,
            ["expected_class_matched"] = expectedClassMatched,
            ["response_preview"] = (string?)probe["response_preview"] ?? "",
            ["scope"] = "native AssetRegistry metadata returned by live UEFN through CmdLink"
        };
    }

    private static JsonObject BuildUefnCmdLinkAssetRegistryLogEvidence(
        string mountedPackage,
        IReadOnlyList<string> expectedClassNeedles,
        long startOffset)
    {
        var logPath = ResolveUefnEditorLogPath();
        var matches = new JsonArray();
        var result = new JsonObject
        {
            ["log_path"] = logPath,
            ["exists"] = !string.IsNullOrWhiteSpace(logPath) && File.Exists(logPath),
            ["start_offset"] = startOffset,
            ["line_count_scanned"] = 0,
            ["command_echo_matched"] = false,
            ["fassetdata_returned"] = false,
            ["package_name_matched"] = false,
            ["asset_name_matched"] = false,
            ["response_asset_class_path"] = "",
            ["response_asset_class_name"] = "",
            ["matched_class_needle"] = "",
            ["expected_class_matched"] = false,
            ["matches"] = matches
        };
        if (string.IsNullOrWhiteSpace(logPath) || !File.Exists(logPath))
        {
            result["status"] = "log_missing";
            return result;
        }

        var normalizedPackage = NormalizeEvidenceText(mountedPackage);
        var assetName = PackageLeaf(mountedPackage);
        var normalizedAssetName = NormalizeEvidenceText(assetName);

        void AddMatch(string label, int lineNumber, string line)
        {
            if (matches.Count >= 16)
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

        try
        {
            using var stream = new FileStream(logPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete);
            if (startOffset > 0 && startOffset < stream.Length)
            {
                stream.Seek(startOffset, SeekOrigin.Begin);
            }
            using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true);
            string? line;
            var scanned = 0;
            while ((line = reader.ReadLine()) is not null)
            {
                scanned++;
                var text = NormalizeEvidenceText(line);
                if (scanned > 1
                    && text.Contains("cmd: assetregistry.getbyname", StringComparison.Ordinal)
                    && !text.Contains(normalizedPackage, StringComparison.Ordinal)
                    && ((bool?)result["command_echo_matched"] == true || (bool?)result["fassetdata_returned"] == true))
                {
                    break;
                }
                if (text.Contains("cmd: assetregistry.getbyname", StringComparison.Ordinal)
                    && text.Contains(normalizedPackage, StringComparison.Ordinal))
                {
                    result["command_echo_matched"] = true;
                    AddMatch("command_echo_matched", scanned, line);
                }
                if (text.Contains("fassetdata for", StringComparison.Ordinal)
                    && text.Contains(normalizedPackage, StringComparison.Ordinal))
                {
                    result["fassetdata_returned"] = true;
                    AddMatch("fassetdata_returned", scanned, line);
                }
                if (text.Contains("packagename:", StringComparison.Ordinal)
                    && text.Contains(normalizedPackage, StringComparison.Ordinal))
                {
                    result["package_name_matched"] = true;
                    AddMatch("package_name_matched", scanned, line);
                }
                if (!string.IsNullOrWhiteSpace(normalizedAssetName)
                    && text.Contains("assetname:", StringComparison.Ordinal)
                    && text.Contains(normalizedAssetName, StringComparison.Ordinal))
                {
                    result["asset_name_matched"] = true;
                    AddMatch("asset_name_matched", scanned, line);
                }
                if (text.Contains("assetclasspath:", StringComparison.Ordinal))
                {
                    var classPath = ExtractFirstRegexGroup(line, @"AssetClassPath:\s*(?<value>\S+)", "value");
                    if (!string.IsNullOrWhiteSpace(classPath))
                    {
                        result["response_asset_class_path"] = classPath;
                        result["response_asset_class_name"] = AssetClassNameFromPath(classPath);
                        AddMatch("asset_class_path", scanned, line);
                    }
                }
            }
            result["line_count_scanned"] = scanned;
        }
        catch (Exception ex)
        {
            result["status"] = "read_failed";
            result["read_error"] = ex.Message;
            return result;
        }

        var responseAssetClassPath = (string?)result["response_asset_class_path"] ?? "";
        var responseText = string.Join("\n", matches.OfType<JsonObject>().Select(match => (string?)match["text"] ?? ""));
        var matchedClassNeedle = expectedClassNeedles
            .FirstOrDefault(needle => NormalizeEvidenceText(responseText).Contains(NormalizeEvidenceText(needle), StringComparison.Ordinal)
                                      || NormalizeEvidenceText(responseAssetClassPath).Contains(NormalizeEvidenceText(needle), StringComparison.Ordinal))
            ?? "";
        var expectedClassMatched = expectedClassNeedles.Count == 0
            ? !string.IsNullOrWhiteSpace(responseAssetClassPath)
            : !string.IsNullOrWhiteSpace(matchedClassNeedle);
        result["matched_class_needle"] = matchedClassNeedle;
        result["expected_class_matched"] = expectedClassMatched;
        result["status"] = (bool?)result["fassetdata_returned"] == true
            && (bool?)result["package_name_matched"] == true
            && expectedClassMatched
                ? "live_log_confirmed_asset_registry_class"
                : (bool?)result["fassetdata_returned"] == true
                    ? "live_log_fassetdata_without_class_match"
                    : "live_log_no_matching_asset_registry_output";
        return result;
    }

    private static int UefnCmdLinkAssetRegistryEvidenceRank(JsonObject evidence)
    {
        var status = (string?)evidence["status"] ?? "";
        return status switch
        {
            "live_asset_registry_package_and_class" => 6,
            "live_asset_class_mismatch" => 5,
            "live_asset_class_missing_fail_closed" => 4,
            "asset_not_found_in_live_asset_registry" => 3,
            "asset_registry_command_unrecognized" => 2,
            "cmdlink_query_failed" => 1,
            _ => 0
        };
    }

    private static string PackageDirectory(string package)
    {
        var normalized = package.Replace('\\', '/').Trim();
        var slash = normalized.LastIndexOf('/');
        return slash > 0 ? normalized[..slash] : normalized;
    }

    private static string ExtractFirstRegexGroup(string text, string pattern, string groupName)
    {
        if (string.IsNullOrWhiteSpace(text))
        {
            return "";
        }
        var match = Regex.Match(text, pattern, RegexOptions.CultureInvariant);
        return match.Success ? match.Groups[groupName].Value.Trim() : "";
    }

    private static string AssetClassNameFromPath(string classPath)
    {
        var value = (classPath ?? "").Trim();
        if (string.IsNullOrWhiteSpace(value))
        {
            return "";
        }
        var dot = value.LastIndexOf('.');
        if (dot >= 0 && dot + 1 < value.Length)
        {
            return value[(dot + 1)..];
        }
        var slash = value.LastIndexOf('/');
        return slash >= 0 && slash + 1 < value.Length ? value[(slash + 1)..] : value;
    }

    private static long TryGetFileLength(string path)
    {
        try
        {
            return !string.IsNullOrWhiteSpace(path) && File.Exists(path)
                ? new FileInfo(path).Length
                : 0;
        }
        catch
        {
            return 0;
        }
    }

    private static JsonObject BuildUefnAssetRegistryCacheCheck(JsonObject packageFile, byte[] cacheBytes, string projectName)
    {
        var package = (string?)packageFile["package"] ?? "";
        var assetClass = (string?)packageFile["asset_class"] ?? "";
        var assetName = PackageLeaf(package);
        var packagePathCandidates = BuildUefnAssetRegistryPackagePathCandidates(package, projectName, packageFile);
        var classNeedles = UefnAssetRegistryClassNeedles(assetClass);
        const int classSearchWindowBytes = 16384;
        var match = FindUefnAssetRegistryCacheMatch(cacheBytes, packagePathCandidates, classNeedles, classSearchWindowBytes);
        var targetPackageClassEvidence = BuildUefnTargetPackageFileClassEvidence(packageFile, classNeedles);
        var targetPackageClassMatched = match.PackagePathMatched
            && !match.ClassNearPackageMatched
            && (bool?)targetPackageClassEvidence["passed"] == true;

        var status = string.IsNullOrWhiteSpace(assetClass)
            ? "asset_class_missing_fail_closed"
            : classNeedles.Count == 0
                ? "unknown_asset_class_fail_closed"
                : !match.PackagePathMatched
                    ? "package_path_not_indexed"
                    : match.ClassNearPackageMatched
                        ? "indexed_package_path_and_class_metadata"
                    : targetPackageClassMatched
                        ? "indexed_package_path_and_target_file_class_metadata"
                    : !match.ClassNearPackageMatched
                        ? "class_metadata_not_indexed_near_package"
                    : "indexed_package_path_and_class_metadata";
        var passed = string.Equals(status, "indexed_package_path_and_class_metadata", StringComparison.Ordinal)
            || string.Equals(status, "indexed_package_path_and_target_file_class_metadata", StringComparison.Ordinal);

        return new JsonObject
        {
            ["checked_by"] = "uefn_generated_asset_registry_cache",
            ["package"] = package,
            ["asset_name"] = assetName,
            ["asset_class"] = assetClass,
            ["asset_class_source"] = (string?)packageFile["asset_class_source"] ?? "",
            ["asset_registry_status"] = status,
            ["package_path_candidates"] = new JsonArray(packagePathCandidates.Select(value => JsonValue.Create(value)).ToArray()),
            ["expected_class_needles"] = new JsonArray(classNeedles.Select(value => JsonValue.Create(value)).ToArray()),
            ["package_path_indexed"] = match.PackagePathMatched,
            ["matched_package_candidate"] = match.MatchedPackageCandidate,
            ["matched_package_offset"] = match.MatchedPackageIndex,
            ["package_path_occurrence_count"] = match.PackagePathOccurrenceCount,
            ["class_metadata_indexed_near_package"] = match.ClassNearPackageMatched,
            ["matched_class_needle"] = match.MatchedClassNeedle,
            ["matched_class_offset"] = match.MatchedClassIndex,
            ["matched_class_distance_bytes"] = match.MatchedClassDistanceBytes,
            ["class_metadata_source"] = match.ClassNearPackageMatched
                ? "uefn_asset_registry_cache_near_package"
                : targetPackageClassMatched
                    ? "hash_backed_uefn_content_package_file"
                    : "",
            ["target_package_class_evidence"] = targetPackageClassEvidence,
            ["class_search_window_bytes"] = classSearchWindowBytes,
            ["asset_class_available"] = !string.IsNullOrWhiteSpace(assetClass),
            ["asset_class_mapping_known"] = classNeedles.Count > 0,
            ["full_package_load_verification_required"] = true,
            ["scope"] = "asset_registry_index_visibility_not_full_package_load",
            ["passed"] = passed
        };
    }

}
