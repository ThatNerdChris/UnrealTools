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
            var gateErrors = ValidateQuarantineMetadataForImport(metadata, file, hash);
            if (gateErrors.Count > 0)
            {
                return WriteQuarantineImportPreflightFailure(file, hash, metadataPath, metadata, gateErrors, destinationPath, importKind, skeletonAsset, Has(options, "replace-existing"));
            }

            var storedFile = (string?)metadata["storedFile"];
            var sourceFile = !string.IsNullOrWhiteSpace(storedFile) && File.Exists(storedFile) ? storedFile : file;
            var importSettings = new JsonObject
            {
                ["destination_path"] = destinationPath,
                ["requested_import_kind"] = importKind,
                ["skeleton_asset"] = skeletonAsset,
                ["replace_existing"] = Has(options, "replace-existing")
            };
            AddOptionalBoolImportSetting(importSettings, options, "fbx-combine-meshes", "fbx_combine_meshes");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-generate-lightmap-uvs", "fbx_generate_lightmap_uvs");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-auto-generate-collision", "fbx_auto_generate_collision");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-one-convex-hull-per-ucx", "fbx_one_convex_hull_per_ucx");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-import-materials", "fbx_import_materials");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-import-textures", "fbx_import_textures");
            AddOptionalBoolImportSetting(importSettings, options, "fbx-create-physics-asset", "fbx_create_physics_asset");

            imports.Add(new JsonObject
            {
                ["source_file"] = Path.GetFullPath(sourceFile),
                ["original_file"] = file,
                ["quarantine_id"] = hash,
                ["destination_path"] = destinationPath,
                ["import_kind"] = importKind,
                ["skeleton_asset"] = skeletonAsset,
                ["replace_existing"] = Has(options, "replace-existing"),
                ["import_settings"] = importSettings,
                ["quarantine_metadata"] = metadata.DeepClone()
            });
        }

        var request = BaseRequest(options);
        request["imports"] = imports;
        var run = RunCommandletModeWithReport("ImportAssets", options, request);
        if (run.ExitCode == 0 && run.Report is not null)
        {
            RecordImportProvenanceFromReport(run.ReportPath, run.Report);
        }
        return run.ExitCode;
    }

    private static void AddOptionalBoolImportSetting(JsonObject importSettings, Dictionary<string, List<string>> options, string optionName, string fieldName)
    {
        if (Get(options, optionName) is string value)
        {
            importSettings[fieldName] = ParseBoolOption(value, $"--{optionName}");
        }
    }

    private static string ProvenanceRoot()
    {
        var root = Path.Combine(StateRoot(), "provenance");
        Directory.CreateDirectory(root);
        return root;
    }

    private static string ProvenanceRecordPathForPackage(string packageName)
    {
        return Path.Combine(ProvenanceRoot(), $"{Sha256Text(NormalizePackageKey(packageName))}.json");
    }

    private static string NormalizePackageKey(string? packageName)
    {
        return (packageName ?? "").Trim().ToLowerInvariant();
    }

    private static void RecordImportProvenanceFromReport(string reportPath, JsonObject report)
    {
        foreach (var group in ((report["imports"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            if (!string.Equals((string?)group["status"], "imported", StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var sourceFile = (string?)group["source_file"] ?? "";
            var originalFile = (string?)group["original_file"] ?? sourceFile;
            var quarantineId = (string?)group["quarantine_id"];
            var importMethod = (string?)group["import_method"];
            var sourceExists = File.Exists(sourceFile);
            var sourceSha256 = sourceExists ? Sha256File(sourceFile) : null;
            var quarantineMetadata = group["quarantine_metadata"]?.DeepClone();
            var importSettings = group["import_settings"]?.DeepClone();

            foreach (var importedAsset in ((group["imported_assets"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                var packageName = (string?)importedAsset["package"];
                if (string.IsNullOrWhiteSpace(packageName))
                {
                    continue;
                }

                var recordPath = ProvenanceRecordPathForPackage(packageName);
                var record = new JsonObject
                {
                    ["schemaVersion"] = "1.0.0",
                    ["recordType"] = "imported_asset_provenance",
                    ["recordedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
                    ["recordedBy"] = "CodexUefnTools.Cli",
                    ["package"] = packageName,
                    ["packageKey"] = NormalizePackageKey(packageName),
                    ["objectPath"] = (string?)importedAsset["object_path"],
                    ["assetClass"] = (string?)importedAsset["asset_class"],
                    ["domain"] = (string?)importedAsset["domain"],
                    ["uePackageFile"] = (string?)importedAsset["package_file"],
                    ["importReportPath"] = Path.GetFullPath(reportPath),
                    ["sourceFile"] = sourceFile,
                    ["sourceFileExists"] = sourceExists,
                    ["sourceFileSha256"] = sourceSha256,
                    ["originalFile"] = originalFile,
                    ["quarantineId"] = quarantineId,
                    ["importMethod"] = importMethod,
                    ["importGroupStatus"] = "imported",
                    ["exportEligible"] = false,
                    ["exportEligibilityReason"] = "validation, dependency closure, approval packet, host evidence, and rollback metadata are required before UEFN export",
                    ["provenanceRecordPath"] = recordPath
                };
                if (quarantineMetadata is not null)
                {
                    record["quarantineMetadata"] = quarantineMetadata.DeepClone();
                }
                if (importSettings is not null)
                {
                    record["importSettings"] = importSettings.DeepClone();
                }

                SaveJson(recordPath, record);
            }
        }
    }

    private static void ApplyImportedAssetProvenanceToPlan(JsonObject plan)
    {
        var gateIssues = new JsonArray();
        var attachedRecords = new JsonArray();
        var checkedPackageCount = 0;
        var importedPackageCount = 0;
        var missingImportedPackageCount = 0;
        var blockingIssueCount = 0;
        var warningIssueCount = 0;

        foreach (var file in ((plan["package_files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var packageName = (string?)file["package"];
            if (string.IsNullOrWhiteSpace(packageName))
            {
                continue;
            }

            var provenance = LoadImportedAssetProvenanceForPackage(packageName);
            var requiresExternalProvenance = (bool?)file["requires_external_provenance"] == true || provenance is not null;
            file["requires_external_provenance"] = requiresExternalProvenance;
            if (!requiresExternalProvenance)
            {
                continue;
            }

            ++checkedPackageCount;
            if (provenance is null)
            {
                ++missingImportedPackageCount;
                ++blockingIssueCount;
                AddProvenanceGateIssue(
                    gateIssues,
                    "error",
                    "provenance.record_missing",
                    $"Imported or externally sourced package lacks a host provenance record: {packageName}",
                    packageName,
                    null);
                continue;
            }

            ++importedPackageCount;
            var recordPath = (string?)provenance["provenanceRecordPath"] ?? ProvenanceRecordPathForPackage(packageName);
            file["provenance_record_path"] = recordPath;
            file["import_provenance"] = provenance.DeepClone();
            attachedRecords.Add(new JsonObject
            {
                ["package"] = packageName,
                ["provenanceRecordPath"] = recordPath,
                ["quarantineId"] = (string?)provenance["quarantineId"],
                ["sourceFile"] = (string?)provenance["sourceFile"],
                ["sourceFileSha256"] = (string?)provenance["sourceFileSha256"]
            });

            ValidateImportedAssetProvenance(provenance, file, gateIssues, ref blockingIssueCount, ref warningIssueCount);
        }

        var status = blockingIssueCount == 0 ? "passed" : "failed";
        plan["imported_asset_provenance"] = attachedRecords;
        plan["provenance_gate"] = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["status"] = status,
            ["checked_package_count"] = checkedPackageCount,
            ["imported_package_count"] = importedPackageCount,
            ["missing_imported_package_count"] = missingImportedPackageCount,
            ["blocking_issue_count"] = blockingIssueCount,
            ["warning_issue_count"] = warningIssueCount,
            ["issue_count"] = gateIssues.Count,
            ["policy"] = "Imported/external packages with UE AssetImportData or host import provenance require quarantine schema 1.1.0, known source, known license, matching source hash, import settings, dependency inspection, non-blocked risk status, and a stable provenance record before approval.",
            ["issues"] = gateIssues
        };

        if (blockingIssueCount > 0)
        {
            plan["ready"] = false;
            plan["status"] = "blocked";
        }
    }

    private static JsonObject? LoadImportedAssetProvenanceForPackage(string packageName)
    {
        var path = ProvenanceRecordPathForPackage(packageName);
        if (!File.Exists(path))
        {
            return null;
        }

        var record = JsonNode.Parse(File.ReadAllText(path))?.AsObject();
        if (record is not null && record["provenanceRecordPath"] is null)
        {
            record["provenanceRecordPath"] = path;
        }
        return record;
    }

    private static void ValidateImportedAssetProvenance(
        JsonObject provenance,
        JsonObject packageFile,
        JsonArray gateIssues,
        ref int blockingIssueCount,
        ref int warningIssueCount)
    {
        var packageName = (string?)packageFile["package"] ?? (string?)provenance["package"] ?? "";
        var recordPath = (string?)provenance["provenanceRecordPath"] ?? ProvenanceRecordPathForPackage(packageName);
        var quarantineMetadata = provenance["quarantineMetadata"] as JsonObject;
        var importSettings = provenance["importSettings"] as JsonObject;

        if (!string.Equals((string?)provenance["recordType"], "imported_asset_provenance", StringComparison.Ordinal))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.record_type_invalid", $"Provenance record has an invalid recordType for {packageName}", packageName, recordPath);
        }
        if (!string.Equals(NormalizePackageKey((string?)provenance["package"]), NormalizePackageKey(packageName), StringComparison.Ordinal))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.package_mismatch", $"Provenance record package does not match planned package {packageName}", packageName, recordPath);
        }
        if (string.IsNullOrWhiteSpace((string?)provenance["quarantineId"]))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.quarantine_id_missing", $"Provenance record is missing quarantineId for {packageName}", packageName, recordPath);
        }
        if (quarantineMetadata is null)
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.quarantine_metadata_missing", $"Provenance record is missing quarantine metadata for {packageName}", packageName, recordPath);
        }
        else
        {
            var schemaVersion = (string?)quarantineMetadata["schemaVersion"];
            if (!VersionAtLeast(schemaVersion, "1.1.0"))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.quarantine_schema_stale", $"Quarantine metadata for {packageName} must be schemaVersion 1.1.0 or newer", packageName, recordPath);
            }
            if ((bool?)quarantineMetadata["sourceKnown"] != true)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_missing", $"Quarantine provenance/source is missing for {packageName}", packageName, recordPath);
            }
            if ((bool?)quarantineMetadata["licenseKnown"] != true)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.license_missing", $"Quarantine license is missing or unknown for {packageName}", packageName, recordPath);
            }
            if ((bool?)quarantineMetadata["importEligible"] != true)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.import_eligible_false", $"Quarantine metadata does not mark the source import-eligible for {packageName}", packageName, recordPath);
            }

            var riskSeverity = (string?)quarantineMetadata["riskSeverity"];
            if (string.Equals(riskSeverity, "blocked", StringComparison.OrdinalIgnoreCase) || string.IsNullOrWhiteSpace(riskSeverity))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.risk_blocked", $"Suspicious-content risk status blocks export for {packageName}: {riskSeverity ?? "missing"}", packageName, recordPath);
            }
            else if (!string.Equals(riskSeverity, "passed", StringComparison.OrdinalIgnoreCase))
            {
                AddWarningProvenanceGateIssue(gateIssues, ref warningIssueCount, "provenance.risk_warning", $"Suspicious-content risk status requires review for {packageName}: {riskSeverity}", packageName, recordPath);
            }

            if (quarantineMetadata["dependencyInformation"] is not JsonObject dependencyInformation)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.dependency_information_missing", $"Quarantine dependency information is missing for {packageName}", packageName, recordPath);
            }
            else if (((int?)dependencyInformation["blockingIssueCount"] ?? 0) > 0)
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.dependency_blocked", $"Quarantine dependency inspection has blocking issues for {packageName}", packageName, recordPath);
            }

            var expectedHash = (string?)quarantineMetadata["sha256"] ?? (string?)quarantineMetadata["quarantineId"];
            var recordSourceHash = (string?)provenance["sourceFileSha256"];
            if (!string.IsNullOrWhiteSpace(expectedHash)
                && !string.IsNullOrWhiteSpace(recordSourceHash)
                && !string.Equals(expectedHash, recordSourceHash, StringComparison.OrdinalIgnoreCase))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_hash_mismatch", $"Imported source hash in provenance does not match quarantine metadata for {packageName}", packageName, recordPath);
            }
        }

        if (importSettings is null)
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.import_settings_missing", $"Import settings are missing for {packageName}", packageName, recordPath);
        }

        var sourceFile = (string?)provenance["sourceFile"] ?? "";
        if (string.IsNullOrWhiteSpace(sourceFile) || !File.Exists(sourceFile))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_file_missing", $"Imported source file is missing for {packageName}: {sourceFile}", packageName, recordPath);
        }
        else
        {
            var expectedSourceHash = (string?)provenance["sourceFileSha256"];
            var actualSourceHash = Sha256File(sourceFile);
            if (!string.Equals(expectedSourceHash, actualSourceHash, StringComparison.OrdinalIgnoreCase))
            {
                AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.source_file_changed", $"Imported source file hash changed since provenance was recorded for {packageName}", packageName, recordPath);
            }
        }

        if (string.IsNullOrWhiteSpace(recordPath) || !File.Exists(recordPath))
        {
            AddBlockingProvenanceGateIssue(gateIssues, ref blockingIssueCount, "provenance.record_file_missing", $"Provenance record file is missing for {packageName}: {recordPath}", packageName, recordPath);
        }
    }

    private static void AddBlockingProvenanceGateIssue(JsonArray issues, ref int blockingIssueCount, string code, string message, string packageName, string? recordPath)
    {
        ++blockingIssueCount;
        AddProvenanceGateIssue(issues, "error", code, message, packageName, recordPath);
    }

    private static void AddWarningProvenanceGateIssue(JsonArray issues, ref int warningIssueCount, string code, string message, string packageName, string? recordPath)
    {
        ++warningIssueCount;
        AddProvenanceGateIssue(issues, "warning", code, message, packageName, recordPath);
    }

    private static void AddProvenanceGateIssue(JsonArray issues, string severity, string code, string message, string packageName, string? recordPath)
    {
        issues.Add(new JsonObject
        {
            ["severity"] = severity,
            ["code"] = code,
            ["message"] = message,
            ["package"] = packageName,
            ["provenanceRecordPath"] = recordPath
        });
    }

    private static bool VersionAtLeast(string? version, string minimum)
    {
        if (!Version.TryParse(version, out var actual) || !Version.TryParse(minimum, out var required))
        {
            return false;
        }
        return actual.CompareTo(required) >= 0;
    }

}
