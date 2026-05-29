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
    private static int UefnExportAudit(Dictionary<string, List<string>> options)
    {
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestedReportPath = Get(options, "report-path");
        var reportPath = string.IsNullOrWhiteSpace(requestedReportPath)
            ? Path.Combine(StateRoot(), "reports", $"UefnExportAudit-{id}.json")
            : Path.GetFullPath(requestedReportPath);
        Directory.CreateDirectory(Path.GetDirectoryName(reportPath) ?? StateRoot());
        var allowSkippedConflicts = Has(options, "allow-skipped-conflicts");
        var config = TryLoadConfig() ?? new JsonObject();
        var issues = new JsonArray();
        var warnings = new JsonArray();
        var packets = new JsonArray();

        var configPassed = true;
        var packetPassed = true;
        var fileEvidencePassed = true;
        var conflictPassed = true;
        var rollbackPassed = true;

        var packetCount = 0;
        var expectedFileCount = 0;
        var passedFileCount = 0;
        var skippedConflictCount = 0;

        void AddIssue(string category, string code, string message, string? packetId = null, string? path = null)
        {
            if (category.Equals("config", StringComparison.OrdinalIgnoreCase))
            {
                configPassed = false;
            }
            else if (category.Equals("packet", StringComparison.OrdinalIgnoreCase))
            {
                packetPassed = false;
            }
            else if (category.Equals("file", StringComparison.OrdinalIgnoreCase))
            {
                fileEvidencePassed = false;
            }
            else if (category.Equals("conflict", StringComparison.OrdinalIgnoreCase))
            {
                conflictPassed = false;
            }
            else if (category.Equals("rollback", StringComparison.OrdinalIgnoreCase))
            {
                rollbackPassed = false;
            }

            var issue = new JsonObject
            {
                ["severity"] = "error",
                ["category"] = category,
                ["code"] = code,
                ["message"] = message
            };
            if (!string.IsNullOrWhiteSpace(packetId))
            {
                issue["packet_id"] = packetId;
            }
            if (!string.IsNullOrWhiteSpace(path))
            {
                issue["path"] = path;
            }
            issues.Add(issue);
        }

        void AddWarning(string code, string message, string? packetId = null, string? path = null)
        {
            var warning = new JsonObject
            {
                ["severity"] = "warning",
                ["code"] = code,
                ["message"] = message
            };
            if (!string.IsNullOrWhiteSpace(packetId))
            {
                warning["packet_id"] = packetId;
            }
            if (!string.IsNullOrWhiteSpace(path))
            {
                warning["path"] = path;
            }
            warnings.Add(warning);
        }

        bool SafeIsUnder(string path, string root)
        {
            try
            {
                return IsUnder(path, root);
            }
            catch
            {
                return false;
            }
        }

        JsonObject BuildConfigCheck(string idValue, string path, string kind)
        {
            var exists = kind.Equals("directory", StringComparison.OrdinalIgnoreCase)
                ? Directory.Exists(path)
                : File.Exists(path);
            if (!exists)
            {
                AddIssue("config", $"uefn_export.config.{idValue}.missing", $"{idValue} does not exist: {path}", path: path);
            }

            return new JsonObject
            {
                ["id"] = idValue,
                ["path"] = path,
                ["kind"] = kind,
                ["exists"] = exists
            };
        }

        JsonObject Requirement(string idValue, string requirement, bool passed, string resolution, params string[] evidenceSelectors)
            => new()
            {
                ["id"] = idValue,
                ["requirement"] = requirement,
                ["status"] = passed ? "passed" : "attention",
                ["completion_blocking"] = !passed,
                ["resolution"] = resolution,
                ["evidence"] = new JsonArray(evidenceSelectors.Select(selector => JsonValue.Create(selector)).ToArray())
            };

        var configPath = ConfigPath();
        if (!File.Exists(configPath))
        {
            AddIssue("config", "uefn_export.config.missing", $"Tool config is missing: {configPath}", path: configPath);
        }

        var sandboxProject = (string?)config["sandboxProject"] ?? "";
        var uefnProject = (string?)config["uefnProject"] ?? "";
        var uefnContentPath = (string?)config["uefnContentPath"] ?? "";
        var sandboxContentPath = string.IsNullOrWhiteSpace(sandboxProject)
            ? ""
            : Path.Combine(Path.GetDirectoryName(sandboxProject) ?? "", "Content");

        var configChecks = new JsonArray
        {
            BuildConfigCheck("config_json", configPath, "file"),
            BuildConfigCheck("ue5_sandbox_project", sandboxProject, "file"),
            BuildConfigCheck("uefn_project", uefnProject, "file"),
            BuildConfigCheck("uefn_content_path", uefnContentPath, "directory")
        };

        var packetOptions = GetMany(options, "packet")
            .Where(value => !string.IsNullOrWhiteSpace(value))
            .ToList();
        var defaultedToLatest = packetOptions.Count == 0;
        if (defaultedToLatest)
        {
            packetOptions.Add("latest");
        }

        var hashBackedCurrentUefnContentFilesOnly = packetOptions.Any(IsAllExportedCurrentHashBackedUefnContentFilesSelector);
        var currentUefnContentFilesOnly = packetOptions.Any(IsAllExportedCurrentUefnContentFilesSelector)
            || hashBackedCurrentUefnContentFilesOnly;
        var packetSelection = new JsonObject
        {
            ["mode"] = hashBackedCurrentUefnContentFilesOnly
                ? "all_exported_current_hash_backed_uefn_content_files"
                : currentUefnContentFilesOnly
                    ? "all_exported_current_uefn_content_files"
                    : defaultedToLatest
                        ? "latest"
                        : "packet_paths",
            ["defaulted_to_latest"] = defaultedToLatest,
            ["current_uefn_content_files_only"] = currentUefnContentFilesOnly,
            ["hash_backed_current_uefn_content_files_only"] = hashBackedCurrentUefnContentFilesOnly,
            ["skipped_packets"] = new JsonArray()
        };

        List<string> packetPaths = [];
        try
        {
            packetPaths = ResolveVerificationPacketPaths(packetOptions);
            if (currentUefnContentFilesOnly)
            {
                packetPaths = FilterExportAuditPacketsForCurrentUefnEvidence(
                    packetPaths,
                    uefnContentPath,
                    hashBackedCurrentUefnContentFilesOnly,
                    packetSelection);
            }
        }
        catch (Exception ex)
        {
            AddIssue("packet", "uefn_export.packet_resolution_failed", ex.Message);
        }

        if (packetPaths.Count == 0)
        {
            AddIssue("packet", "uefn_export.no_packets", "No exported packets were selected for UEFN staging-integrity audit.");
            fileEvidencePassed = false;
            rollbackPassed = false;
        }

        foreach (var packetPath in packetPaths)
        {
            packetCount++;
            var packetId = Path.GetFileNameWithoutExtension(packetPath);
            var packetEntry = new JsonObject
            {
                ["packet_id"] = packetId,
                ["packet_path"] = packetPath,
                ["packet_exists"] = File.Exists(packetPath)
            };
            packets.Add(packetEntry);

            var packet = TryLoadJsonObject(packetPath);
            if (packet is null)
            {
                AddIssue("packet", "uefn_export.packet_unreadable", "Packet JSON is missing or unreadable.", packetId, packetPath);
                continue;
            }

            var approval = packet["approval"] as JsonObject;
            packetEntry["approved"] = approval is not null;
            if (approval is null)
            {
                AddIssue("packet", "uefn_export.packet_not_approved", "Packet is not approved.", packetId, packetPath);
            }
            else
            {
                var expectedHash = (string?)approval["approvedPacketHash"] ?? "";
                var currentHash = HashPacketForApproval(packet);
                var hashMatches = !string.IsNullOrWhiteSpace(expectedHash)
                    && expectedHash.Equals(currentHash, StringComparison.OrdinalIgnoreCase);
                packetEntry["approval_hash_matches"] = hashMatches;
                if (!hashMatches)
                {
                    AddIssue("packet", "uefn_export.packet_approval_hash_mismatch", "Approved packet hash no longer matches the packet content.", packetId, packetPath);
                }

                var executedUtcForExpiry = TryParseDateTimeOffset((string?)packet["export"]?["executedUtc"]);
                var expiresUtc = TryParseDateTimeOffset((string?)approval["expiresUtc"]);
                if (expiresUtc.HasValue && executedUtcForExpiry.HasValue && expiresUtc.Value < executedUtcForExpiry.Value)
                {
                    AddIssue("packet", "uefn_export.packet_approval_expired_before_export", "Packet approval expired before the recorded export execution time.", packetId, packetPath);
                }
                else if (expiresUtc.HasValue && expiresUtc.Value < generatedAtUtc)
                {
                    AddWarning("uefn_export.packet_approval_now_expired", "Packet approval has expired since export; this does not invalidate already-recorded export evidence.", packetId, packetPath);
                }

                var planOverwriteDecision = packet["plan"]?["overwrite_decision"] as JsonObject;
                var approvalOverwriteDecision = approval["overwriteDecision"] as JsonObject;
                if ((bool?)planOverwriteDecision?["required"] == true && approvalOverwriteDecision is null)
                {
                    AddIssue("conflict", "uefn_export.overwrite_decision_missing", "Packet required an overwrite decision but approval does not record one.", packetId, packetPath);
                }
            }

            var export = packet["export"] as JsonObject;
            packetEntry["export_recorded"] = export is not null;
            if (export is null)
            {
                AddIssue("packet", "uefn_export.packet_not_exported", "Packet does not record a completed export.", packetId, packetPath);
                continue;
            }

            var exportExitCode = JsonLongOrNull(export, "exitCode") ?? JsonLongOrNull(export, "processExitCode");
            packetEntry["export_exit_code"] = exportExitCode;
            if (exportExitCode != 0)
            {
                AddIssue("packet", "uefn_export.export_exit_nonzero", $"Export exit code is {exportExitCode?.ToString(CultureInfo.InvariantCulture) ?? "missing"}.", packetId, packetPath);
            }

            var rollbackManifest = (string?)export["rollbackManifest"] ?? "";
            var rollbackExists = !string.IsNullOrWhiteSpace(rollbackManifest) && File.Exists(rollbackManifest);
            packetEntry["rollback_manifest"] = rollbackManifest;
            packetEntry["rollback_manifest_exists"] = rollbackExists;
            if (!rollbackExists)
            {
                AddIssue("rollback", "uefn_export.rollback_manifest_missing", "Rollback manifest is missing for the export packet.", packetId, rollbackManifest);
            }

            var exportReportPath = (string?)export["reportPath"] ?? "";
            packetEntry["export_report_path"] = exportReportPath;
            packetEntry["export_report_exists"] = !string.IsNullOrWhiteSpace(exportReportPath) && File.Exists(exportReportPath);
            var exportReport = string.IsNullOrWhiteSpace(exportReportPath) ? null : TryLoadJsonObject(exportReportPath);
            if (exportReport is null)
            {
                AddIssue("packet", "uefn_export.export_report_missing_or_unreadable", "Export report is missing or unreadable.", packetId, exportReportPath);
                continue;
            }

            var exportStatus = JsonString(exportReport, "status");
            packetEntry["export_report_status"] = exportStatus;
            if (!exportStatus.Equals("completed", StringComparison.OrdinalIgnoreCase))
            {
                AddIssue("packet", "uefn_export.export_report_not_completed", $"Export report status is '{exportStatus}'.", packetId, exportReportPath);
            }

            var reportSkippedConflictCount = Convert.ToInt32(JsonNumber(exportReport, "skipped_conflict_count"));
            skippedConflictCount += reportSkippedConflictCount;
            packetEntry["skipped_conflict_count"] = reportSkippedConflictCount;
            if (reportSkippedConflictCount > 0 && !allowSkippedConflicts)
            {
                AddIssue("conflict", "uefn_export.skipped_conflicts_present", $"Export skipped {reportSkippedConflictCount} conflict(s). Re-export with approved overwrite or audit with --allow-skipped-conflicts if intentional.", packetId, exportReportPath);
            }

            var expectedFiles = exportReport["expected_files"] as JsonArray;
            if (expectedFiles is null || expectedFiles.Count == 0)
            {
                AddIssue("file", "uefn_export.expected_files_missing", "Export report contains no expected_files evidence.", packetId, exportReportPath);
                packetEntry["expected_file_count"] = 0;
                continue;
            }

            var postExportEvidence = BuildPostExportFileEvidenceByDestination(packet);
            var fileResults = new JsonArray();
            packetEntry["files"] = fileResults;
            packetEntry["expected_file_count"] = expectedFiles.Count;

            foreach (var fileNode in expectedFiles.OfType<JsonObject>())
            {
                expectedFileCount++;
                var package = (string?)fileNode["package"] ?? "";
                var sourceFile = (string?)fileNode["source_file"] ?? "";
                var destinationFile = (string?)fileNode["destination_file"] ?? "";
                var sourceExists = !string.IsNullOrWhiteSpace(sourceFile) && File.Exists(sourceFile);
                var sourceInsideSandboxContent = sourceExists && SafeIsUnder(sourceFile, sandboxContentPath);
                var destinationInsideUefnContent = !string.IsNullOrWhiteSpace(destinationFile) && SafeIsUnder(destinationFile, uefnContentPath);
                var destinationExists = !string.IsNullOrWhiteSpace(destinationFile) && File.Exists(destinationFile);
                var destinationKey = NormalizeHostPathKey(destinationFile);
                postExportEvidence.TryGetValue(destinationKey, out var recordedEvidence);
                var recordedExists = (bool?)fileNode["post_export_exists"] ?? (bool?)recordedEvidence?["exists"];
                var recordedInside = (bool?)fileNode["post_export_inside_uefn_content"] ?? (bool?)recordedEvidence?["inside_uefn_content"];
                var expectedSha256 = ((string?)fileNode["post_export_sha256"] ?? (string?)recordedEvidence?["sha256"] ?? "").Trim();
                var expectedSizeBytes = JsonLongOrNull(fileNode, "post_export_size_bytes") ?? JsonLongOrNull(recordedEvidence, "size_bytes");
                long? currentSizeBytes = null;
                string currentSha256 = "";
                if (destinationExists)
                {
                    var destinationInfo = new FileInfo(destinationFile);
                    currentSizeBytes = destinationInfo.Length;
                    currentSha256 = Sha256File(destinationFile);
                }

                var hashMatches = destinationExists
                    && !string.IsNullOrWhiteSpace(expectedSha256)
                    && currentSha256.Equals(expectedSha256, StringComparison.OrdinalIgnoreCase);
                var sizeMatches = destinationExists
                    && expectedSizeBytes.HasValue
                    && currentSizeBytes == expectedSizeBytes.Value;
                var currentFilePassed = sourceExists
                    && sourceInsideSandboxContent
                    && destinationInsideUefnContent
                    && destinationExists
                    && recordedExists == true
                    && recordedInside == true
                    && hashMatches
                    && sizeMatches;

                if (!sourceExists)
                {
                    AddIssue("file", "uefn_export.source_file_missing", $"Source UE5 package is missing for {package}.", packetId, sourceFile);
                }
                if (sourceExists && !sourceInsideSandboxContent)
                {
                    AddIssue("file", "uefn_export.source_file_outside_ue5_content", $"Source package is outside the configured UE5 Content directory for {package}.", packetId, sourceFile);
                }
                if (!destinationInsideUefnContent)
                {
                    AddIssue("file", "uefn_export.destination_outside_uefn_content", $"Destination package is outside the configured UEFN Content directory for {package}.", packetId, destinationFile);
                }
                if (!destinationExists)
                {
                    AddIssue("file", "uefn_export.destination_file_missing", $"Destination package is missing for {package}.", packetId, destinationFile);
                }
                if (recordedExists != true)
                {
                    AddIssue("file", "uefn_export.post_export_exists_not_recorded", $"Post-export existence evidence is missing or false for {package}.", packetId, exportReportPath);
                }
                if (recordedInside != true)
                {
                    AddIssue("file", "uefn_export.post_export_inside_content_not_recorded", $"Post-export UEFN Content containment evidence is missing or false for {package}.", packetId, exportReportPath);
                }
                if (string.IsNullOrWhiteSpace(expectedSha256))
                {
                    AddIssue("file", "uefn_export.post_export_sha256_missing", $"Post-export SHA-256 evidence is missing for {package}.", packetId, exportReportPath);
                }
                else if (!hashMatches)
                {
                    AddIssue("file", "uefn_export.destination_hash_mismatch", $"Current destination SHA-256 does not match recorded post-export evidence for {package}.", packetId, destinationFile);
                }
                if (!expectedSizeBytes.HasValue)
                {
                    AddIssue("file", "uefn_export.post_export_size_missing", $"Post-export size evidence is missing for {package}.", packetId, exportReportPath);
                }
                else if (!sizeMatches)
                {
                    AddIssue("file", "uefn_export.destination_size_mismatch", $"Current destination size does not match recorded post-export evidence for {package}.", packetId, destinationFile);
                }

                if (currentFilePassed)
                {
                    passedFileCount++;
                }

                fileResults.Add(new JsonObject
                {
                    ["package"] = package,
                    ["source_file"] = sourceFile,
                    ["source_exists"] = sourceExists,
                    ["source_inside_ue5_content"] = sourceInsideSandboxContent,
                    ["destination_file"] = destinationFile,
                    ["destination_exists"] = destinationExists,
                    ["destination_inside_uefn_content"] = destinationInsideUefnContent,
                    ["recorded_post_export_exists"] = recordedExists,
                    ["recorded_post_export_inside_uefn_content"] = recordedInside,
                    ["recorded_post_export_sha256_present"] = !string.IsNullOrWhiteSpace(expectedSha256),
                    ["recorded_post_export_size_bytes_present"] = expectedSizeBytes.HasValue,
                    ["current_sha256"] = string.IsNullOrWhiteSpace(currentSha256) ? null : currentSha256,
                    ["recorded_sha256"] = string.IsNullOrWhiteSpace(expectedSha256) ? null : expectedSha256,
                    ["sha256_matches_recorded"] = hashMatches,
                    ["current_size_bytes"] = currentSizeBytes,
                    ["recorded_size_bytes"] = expectedSizeBytes,
                    ["size_matches_recorded"] = sizeMatches,
                    ["status"] = currentFilePassed ? "passed" : "attention"
                });
            }
        }

        if (expectedFileCount == 0)
        {
            fileEvidencePassed = false;
        }

        var requirements = new JsonArray
        {
            Requirement(
                "configured_real_projects",
                "Configured UE5 project, configured UEFN project, and configured UEFN Content directory exist on disk.",
                configPassed,
                "The audit reads .codexuefn/config.json and checks the real project paths before accepting export evidence.",
                ".codexuefn/config.json"),
            Requirement(
                "approved_packet_and_completed_export",
                "At least one approved packet records a successful ExecuteExport run and a completed export report.",
                packetPassed && packetCount > 0,
                "Approval hash, export exit code, and ExecuteExport report status must all be current and accepted.",
                "latest-report:ExecuteExport;status=completed;mode=execute_export"),
            Requirement(
                "uefn_content_file_hash_evidence",
                "Every expected exported package currently exists under the configured UEFN Content directory and matches recorded post-export SHA-256/size evidence.",
                fileEvidencePassed && expectedFileCount > 0 && passedFileCount == expectedFileCount,
                "This is Tier 1 staging integrity only: deterministic host evidence that files under the configured UEFN Content directory still match the export report. It is not proof of UEFN ingestion.",
                "latest-report:UefnExportAudit;status=passed;mode=uefn_export_audit"),
            Requirement(
                "conflict_handling",
                "Export conflicts are either overwritten by explicit approval or intentionally allowed by audit option; silent skipped conflicts are not production-ready.",
                conflictPassed && (skippedConflictCount == 0 || allowSkippedConflicts),
                "Skipped conflicts are completion-blocking by default because they can leave stale UEFN target files in place.",
                "latest-report:ExecuteExport;status=completed;mode=execute_export"),
            Requirement(
                "rollback_manifest",
                "Every audited export packet has a rollback manifest for target files touched by migration.",
                rollbackPassed,
                "Rollback evidence must exist before host staging integrity is accepted.",
                ".codexuefn/rollback"),
            Requirement(
                "uefn_visibility_separate_gate",
                "UEFN registered/visible proof is a separate verify-uefn gate and is not implied by this host staging-integrity audit.",
                true,
                "Use verify-uefn --runtime reflection, asset-registry, or cmdlink-asset-registry when claiming UEFN-visible package evidence. Python load_asset, memory calculation, moderation, Creator Portal, and publishing remain outside this audit.",
                "docs/uefn-publish-validation-boundary.md")
        };

        var completionReady = requirements
            .OfType<JsonObject>()
            .All(requirement => (bool?)requirement["completion_blocking"] != true);
        var statusCounts = new JsonObject();
        foreach (var requirement in requirements.OfType<JsonObject>())
        {
            IncrementJsonCount(statusCounts, (string?)requirement["status"] ?? "unknown");
        }

        var report = new JsonObject
        {
            ["schema_version"] = "1.0.0",
            ["mode"] = "uefn_export_audit",
            ["status"] = completionReady ? "passed" : "attention",
            ["completion_ready"] = completionReady,
            ["production_ready"] = completionReady,
            ["production_ready_scope"] = "tier_1_host_staging_integrity_only",
            ["proves_uefn_ingestion"] = false,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["report_path"] = reportPath,
            ["scope"] = "Tier 1 UEFN host staging integrity for UE5-created packages exported into the configured real UEFN project's Content directory.",
            ["excluded_scope"] = new JsonArray(
                "UEFN registered/visible proof; use verify-uefn reflection, asset-registry, or cmdlink-asset-registry instead",
                "UEFN Python load_asset or EditorAssetLibrary package loading",
                "UEFN memory calculation",
                "UEFN moderation and Creator Portal publishing",
                "Verse/device authoring and island publishing"),
            ["packet_selectors"] = BuildJsonStringArray(packetOptions),
            ["packet_selection"] = packetSelection,
            ["allow_skipped_conflicts"] = allowSkippedConflicts,
            ["config_checks"] = configChecks,
            ["uefn_project_verification_boundary"] = BuildUefnProjectVerificationBoundary(config),
            ["uefn_publish_validation_boundary"] = BuildUefnPublishValidationBoundary(config),
            ["summary"] = new JsonObject
            {
                ["packet_count"] = packetCount,
                ["expected_file_count"] = expectedFileCount,
                ["passed_file_count"] = passedFileCount,
                ["skipped_conflict_count"] = skippedConflictCount,
                ["issue_count"] = issues.Count,
                ["warning_count"] = warnings.Count,
                ["requirement_count"] = requirements.Count,
                ["status_counts"] = statusCounts
            },
            ["requirements"] = requirements,
            ["packets"] = packets,
            ["issues"] = issues,
            ["warnings"] = warnings
        };

        SaveJson(reportPath, report);

        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"UEFN export audit: {(completionReady ? "passed" : "attention")}");
            Console.WriteLine($"Packets: {packetCount}; files: {passedFileCount}/{expectedFileCount}; issues: {issues.Count}; warnings: {warnings.Count}; skipped conflicts: {skippedConflictCount}");
            foreach (var issueNode in issues.OfType<JsonObject>())
            {
                Console.WriteLine($"- {issueNode["code"]}: {issueNode["message"]}");
            }
        }

        Console.WriteLine($"Report: {reportPath}");
        return completionReady ? 0 : 1;
    }

}
