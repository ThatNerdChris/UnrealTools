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
    private static JsonObject BuildUe5ProductionAuditRow(Ue5ProductionAuditRequirement requirement)
    {
        var evidence = new JsonArray();
        var jsonStatusFailures = new JsonArray();

        foreach (var expectedEvidence in requirement.Evidence)
        {
            var entry = BuildBuildDocAuditEvidenceEntry(expectedEvidence.Selector);
            entry["accepted_json_statuses"] = BuildJsonStringArray(expectedEvidence.AcceptedJsonStatuses);

            if ((bool?)entry["exists"] == true && expectedEvidence.AcceptedJsonStatuses.Length > 0)
            {
                var jsonStatus = (string?)entry["json_status"] ?? "";
                var statusAccepted = expectedEvidence.AcceptedJsonStatuses.Any(status =>
                    string.Equals(status, jsonStatus, StringComparison.OrdinalIgnoreCase));
                entry["json_status_accepted"] = statusAccepted;

                if (!statusAccepted)
                {
                    jsonStatusFailures.Add(new JsonObject
                    {
                        ["selector"] = expectedEvidence.Selector,
                        ["path"] = (string?)entry["path"] ?? "",
                        ["json_status"] = jsonStatus,
                        ["accepted_json_statuses"] = BuildJsonStringArray(expectedEvidence.AcceptedJsonStatuses)
                    });
                }
            }

            evidence.Add(entry);
        }

        var missingEvidenceCount = evidence
            .Select(entry => (bool?)entry?["exists"] == true ? 0 : 1)
            .Sum();
        var jsonStatusFailureCount = jsonStatusFailures.Count;
        var completionBlocking = missingEvidenceCount > 0 || jsonStatusFailureCount > 0;

        return new JsonObject
        {
            ["id"] = requirement.Id,
            ["requirement"] = requirement.Requirement,
            ["production_resolution"] = requirement.ProductionResolution,
            ["solved_limitations"] = BuildJsonStringArray(requirement.SolvedLimitations),
            ["status"] = completionBlocking ? "attention" : "passed",
            ["completion_blocking"] = completionBlocking,
            ["missing_evidence_count"] = missingEvidenceCount,
            ["json_status_failure_count"] = jsonStatusFailureCount,
            ["json_status_failures"] = jsonStatusFailures,
            ["evidence"] = evidence
        };
    }

    private static JsonObject BuildBuildDocAuditRow(BuildDocAuditRequirement requirement)
    {
        var evidence = new JsonArray();
        foreach (var evidencePath in requirement.EvidencePaths)
        {
            evidence.Add(BuildBuildDocAuditEvidenceEntry(evidencePath));
        }

        var missingEvidenceCount = evidence
            .Select(entry => (bool?)entry?["exists"] == true ? 0 : 1)
            .Sum();
        var effectiveStatus = missingEvidenceCount > 0 && string.Equals(requirement.Status, "passed", StringComparison.OrdinalIgnoreCase)
            ? "evidence_missing"
            : requirement.Status;
        var completionBlocking = missingEvidenceCount > 0 || !IsBuildDocAuditStatusAccepted(effectiveStatus);

        return new JsonObject
        {
            ["id"] = requirement.Id,
            ["requirement"] = requirement.Requirement,
            ["implemented"] = requirement.Implemented,
            ["tested_with_real_ue_uefn"] = requirement.TestedWithRealUeUefn,
            ["status"] = effectiveStatus,
            ["declared_status"] = requirement.Status,
            ["completion_blocking"] = completionBlocking,
            ["missing_evidence_count"] = missingEvidenceCount,
            ["remaining_limitation"] = requirement.RemainingLimitation,
            ["evidence"] = evidence
        };
    }

    private static bool IsBuildDocAuditStatusAccepted(string status)
        => AuditStatusRules.IsBuildDocAuditStatusAccepted(status);

    private static JsonObject BuildBuildDocAuditEvidenceEntry(string evidencePath)
    {
        var entry = new JsonObject
        {
            ["selector"] = evidencePath
        };

        var resolvedPath = evidencePath.StartsWith("latest-report:", StringComparison.OrdinalIgnoreCase)
            ? ResolveLatestReportSelector(evidencePath["latest-report:".Length..])
            : ResolveBuildDocEvidencePath(evidencePath);
        entry["path"] = resolvedPath ?? "";

        var exists = !string.IsNullOrWhiteSpace(resolvedPath)
            && (File.Exists(resolvedPath) || Directory.Exists(resolvedPath));
        entry["exists"] = exists;

        if (!exists || string.IsNullOrWhiteSpace(resolvedPath))
        {
            return entry;
        }

        if (File.Exists(resolvedPath))
        {
            var info = new FileInfo(resolvedPath);
            entry["kind"] = "file";
            entry["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            entry["size_bytes"] = info.Length;

            if (string.Equals(info.Extension, ".json", StringComparison.OrdinalIgnoreCase))
            {
                var parsed = TryLoadJsonObject(resolvedPath);
                entry["json_readable"] = parsed is not null;
                if (parsed is not null)
                {
                    entry["json_status"] = (string?)parsed["status"] ?? "";
                    entry["json_mode"] = (string?)parsed["mode"] ?? "";
                    entry["issue_count"] = (parsed["issues"] as JsonArray)?.Count ?? 0;
                    entry["warning_count"] = (parsed["warnings"] as JsonArray)?.Count ?? 0;
                }
            }
        }
        else
        {
            var info = new DirectoryInfo(resolvedPath);
            entry["kind"] = "directory";
            entry["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
        }

        return entry;
    }

    private static string ResolveBuildDocEvidencePath(string evidencePath)
    {
        if (Path.IsPathRooted(evidencePath))
        {
            return evidencePath;
        }

        var normalized = evidencePath.Replace('/', Path.DirectorySeparatorChar);
        return Path.GetFullPath(Path.Combine(WorkspaceRoot(), normalized));
    }

    private static string? ResolveLatestReportSelector(string reportSelector)
    {
        var parts = reportSelector.Split(';', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);
        if (parts.Length == 0)
        {
            return null;
        }

        var prefix = parts[0].Trim();
        if (string.IsNullOrWhiteSpace(prefix)
            || prefix.Any(c => c == '*' || c == '?' || c == Path.DirectorySeparatorChar || c == Path.AltDirectorySeparatorChar))
        {
            return null;
        }

        var statusFilters = new List<string>();
        var modeFilters = new List<string>();
        var containsFilters = new List<string>();
        var notContainsFilters = new List<string>();
        var requireFilters = new List<string>();
        var domainFilters = new List<string>();
        var assetClassFilters = new List<string>();
        foreach (var part in parts.Skip(1))
        {
            var equalsIndex = part.IndexOf('=');
            if (equalsIndex <= 0)
            {
                return null;
            }

            var key = part[..equalsIndex].Trim();
            var value = part[(equalsIndex + 1)..].Trim();
            if (string.IsNullOrWhiteSpace(value))
            {
                return null;
            }

            var values = value
                .Split(new[] { '|', ',' }, StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries)
                .Where(v => !string.IsNullOrWhiteSpace(v))
                .ToArray();
            if (values.Length == 0)
            {
                return null;
            }

            if (key.Equals("status", StringComparison.OrdinalIgnoreCase))
            {
                statusFilters.AddRange(values);
            }
            else if (key.Equals("mode", StringComparison.OrdinalIgnoreCase))
            {
                modeFilters.AddRange(values);
            }
            else if (key.Equals("contains", StringComparison.OrdinalIgnoreCase))
            {
                containsFilters.AddRange(values);
            }
            else if (key.Equals("not_contains", StringComparison.OrdinalIgnoreCase)
                     || key.Equals("notContains", StringComparison.OrdinalIgnoreCase))
            {
                notContainsFilters.AddRange(values);
            }
            else if (key.Equals("require", StringComparison.OrdinalIgnoreCase)
                     || key.Equals("requires", StringComparison.OrdinalIgnoreCase))
            {
                requireFilters.AddRange(values);
            }
            else if (key.Equals("domain", StringComparison.OrdinalIgnoreCase)
                     || key.Equals("domains", StringComparison.OrdinalIgnoreCase))
            {
                domainFilters.AddRange(values);
            }
            else if (key.Equals("asset_class", StringComparison.OrdinalIgnoreCase)
                     || key.Equals("assetClass", StringComparison.OrdinalIgnoreCase)
                     || key.Equals("class", StringComparison.OrdinalIgnoreCase))
            {
                assetClassFilters.AddRange(values);
            }
            else
            {
                return null;
            }
        }

        var reportsDir = Path.Combine(StateRoot(), "reports");
        if (!Directory.Exists(reportsDir))
        {
            return null;
        }

        return Directory.EnumerateFiles(reportsDir, $"{prefix}-*.json")
            .OrderByDescending(File.GetLastWriteTimeUtc)
            .Where(path => LatestReportMatches(path, statusFilters, modeFilters, containsFilters, notContainsFilters, requireFilters, domainFilters, assetClassFilters))
            .FirstOrDefault();
    }

    private static bool LatestReportMatches(
        string path,
        IReadOnlyList<string> statusFilters,
        IReadOnlyList<string> modeFilters,
        IReadOnlyList<string> containsFilters,
        IReadOnlyList<string> notContainsFilters,
        IReadOnlyList<string> requireFilters,
        IReadOnlyList<string> domainFilters,
        IReadOnlyList<string> assetClassFilters)
    {
        JsonObject? parsed = null;
        if (statusFilters.Count > 0
            || modeFilters.Count > 0
            || requireFilters.Count > 0
            || domainFilters.Count > 0
            || assetClassFilters.Count > 0)
        {
            parsed = TryLoadJsonObject(path);
            if (parsed is null)
            {
                return false;
            }
        }

        if (statusFilters.Count > 0)
        {
            var status = (string?)parsed?["status"] ?? "";
            if (!statusFilters.Any(filter => filter.Equals(status, StringComparison.OrdinalIgnoreCase)))
            {
                return false;
            }
        }

        if (modeFilters.Count > 0)
        {
            var mode = (string?)parsed?["mode"] ?? "";
            if (!modeFilters.Any(filter => filter.Equals(mode, StringComparison.OrdinalIgnoreCase)))
            {
                return false;
            }
        }

        foreach (var requirement in requireFilters)
        {
            if (parsed is null || !LatestReportSatisfiesRequirement(parsed, requirement))
            {
                return false;
            }
        }

        if (domainFilters.Count > 0
            && (parsed is null || !domainFilters.Any(filter => JsonContainsStringProperty(parsed, "domain", filter))))
        {
            return false;
        }

        if (assetClassFilters.Count > 0
            && (parsed is null || !assetClassFilters.Any(filter => JsonContainsStringProperty(parsed, "asset_class", filter))))
        {
            return false;
        }

        if (containsFilters.Count == 0 && notContainsFilters.Count == 0)
        {
            return true;
        }

        string raw;
        try
        {
            raw = File.ReadAllText(path);
        }
        catch
        {
            return false;
        }

        foreach (var filter in containsFilters)
        {
            if (!raw.Contains(filter, StringComparison.OrdinalIgnoreCase))
            {
                return false;
            }
        }

        foreach (var filter in notContainsFilters)
        {
            if (raw.Contains(filter, StringComparison.OrdinalIgnoreCase))
            {
                return false;
            }
        }

        return true;
    }

    private static bool JsonContainsStringProperty(JsonNode? node, string propertyName, string expectedValue)
    {
        if (node is JsonObject obj)
        {
            if (obj.TryGetPropertyValue(propertyName, out var propertyNode)
                && propertyNode is JsonValue propertyValue
                && propertyValue.TryGetValue<string>(out var actualValue)
                && actualValue is not null
                && actualValue.Equals(expectedValue, StringComparison.OrdinalIgnoreCase))
            {
                return true;
            }

            return obj.Any(pair => JsonContainsStringProperty(pair.Value, propertyName, expectedValue));
        }

        if (node is JsonArray array)
        {
            return array.Any(item => JsonContainsStringProperty(item, propertyName, expectedValue));
        }

        return false;
    }

    private static bool LatestReportSatisfiesRequirement(JsonNode parsed, string requirement)
    {
        if (requirement.Equals("niagara_non_empty_visual", StringComparison.OrdinalIgnoreCase))
        {
            return JsonContainsNiagaraNonEmptyVisual(parsed);
        }
        if (requirement.Equals("niagara_actual_visual", StringComparison.OrdinalIgnoreCase))
        {
            return JsonContainsNiagaraActualVisual(parsed);
        }

        return false;
    }

    private static bool JsonContainsNiagaraNonEmptyVisual(JsonNode? node)
    {
        if (node is JsonObject obj)
        {
            if (IsNiagaraNonEmptyVisualObject(obj))
            {
                return true;
            }

            return obj.Any(pair => JsonContainsNiagaraNonEmptyVisual(pair.Value));
        }

        if (node is JsonArray array)
        {
            return array.Any(JsonContainsNiagaraNonEmptyVisual);
        }

        return false;
    }

    private static bool IsNiagaraNonEmptyVisualObject(JsonObject obj)
    {
        var kind = JsonString(obj, "kind");
        if (!kind.Equals("niagara_system_summary", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }

        var status = JsonString(obj, "status");
        if (!status.Equals("rendered", StringComparison.OrdinalIgnoreCase)
            && !status.Equals("rendered_with_warnings", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }

        var hasEmitter = JsonNumber(obj, "emitter_count") > 0
            || JsonNumber(obj, "enabled_emitter_count") > 0
            || JsonNumber(obj, "stateless_emitter_count") > 0
            || JsonNumber(obj, "stateful_emitter_count") > 0
            || JsonNumber(obj, "inner_niagara_emitter_count") > 0
            || JsonNumber(obj, "inner_stateless_emitter_count") > 0;
        var hasRenderer = JsonNumber(obj, "renderer_count") > 0 || JsonNumber(obj, "inner_renderer_count") > 0;
        var hasMaterial = JsonNumber(obj, "material_count") > 0;
        var hasSpawn = JsonNumber(obj, "spawn_parameter_count") > 0 && JsonNumber(obj, "aggregate_spawn_rate") > 0;
        var hasValidBounds = JsonBool(obj, "fixed_bounds_valid");
        var hasMismatch = JsonBool(obj, "zero_handle_inner_emitter_mismatch");

        return hasEmitter && hasRenderer && hasMaterial && hasSpawn && hasValidBounds && !hasMismatch;
    }

    private static bool JsonContainsNiagaraActualVisual(JsonNode? node)
    {
        if (node is JsonObject obj)
        {
            if (IsNiagaraActualVisualObject(obj))
            {
                return true;
            }

            return obj.Any(pair => JsonContainsNiagaraActualVisual(pair.Value));
        }

        if (node is JsonArray array)
        {
            return array.Any(JsonContainsNiagaraActualVisual);
        }

        return false;
    }

    private static bool IsNiagaraActualVisualObject(JsonObject obj)
    {
        var visualKind = JsonString(obj, "visual_kind");
        if (!visualKind.Equals("niagara_actual_visual", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }

        var status = JsonString(obj, "status");
        var renderer = JsonString(obj, "renderer");
        return status.Equals("checked", StringComparison.OrdinalIgnoreCase)
            && JsonBool(obj, "direct_preview_scene_render")
            && JsonBool(obj, "uses_real_niagara_component")
            && JsonBool(obj, "uses_scene_capture_component")
            && renderer.Contains("USceneCaptureComponent2D", StringComparison.OrdinalIgnoreCase)
            && JsonNumber(obj, "rendered_frame_count") >= 3
            && JsonNumber(obj, "useful_frame_count") >= 3
            && JsonNumber(obj, "motion_pair_count") >= 1
            && Math.Abs(JsonNumber(obj, "frame_rate") - 24.0) <= 0.01
            && JsonNumber(obj, "max_changed_pixel_fraction") > 0.0;
    }

    private static string JsonString(JsonObject obj, string key)
    {
        if (!obj.TryGetPropertyValue(key, out var node) || node is null)
        {
            return "";
        }

        if (node is JsonValue value && value.TryGetValue<string>(out var text))
        {
            return text ?? "";
        }

        return "";
    }

    private static double JsonNumber(JsonObject obj, string key)
    {
        if (!obj.TryGetPropertyValue(key, out var node) || node is null || node is not JsonValue value)
        {
            return 0;
        }

        if (value.TryGetValue<double>(out var doubleValue))
        {
            return doubleValue;
        }

        if (value.TryGetValue<int>(out var intValue))
        {
            return intValue;
        }

        if (value.TryGetValue<long>(out var longValue))
        {
            return longValue;
        }

        if (value.TryGetValue<string>(out var text)
            && double.TryParse(text, NumberStyles.Float, CultureInfo.InvariantCulture, out var parsed))
        {
            return parsed;
        }

        return 0;
    }

    private static long? JsonLongOrNull(JsonObject? obj, string key)
    {
        if (obj is null || !obj.TryGetPropertyValue(key, out var node) || node is null || node is not JsonValue value)
        {
            return null;
        }

        if (value.TryGetValue<long>(out var longValue))
        {
            return longValue;
        }

        if (value.TryGetValue<int>(out var intValue))
        {
            return intValue;
        }

        if (value.TryGetValue<double>(out var doubleValue))
        {
            return Convert.ToInt64(doubleValue);
        }

        if (value.TryGetValue<string>(out var text)
            && long.TryParse(text, NumberStyles.Integer, CultureInfo.InvariantCulture, out var parsed))
        {
            return parsed;
        }

        return null;
    }

    private static bool JsonBool(JsonObject obj, string key)
    {
        if (!obj.TryGetPropertyValue(key, out var node) || node is null || node is not JsonValue value)
        {
            return false;
        }

        if (value.TryGetValue<bool>(out var boolValue))
        {
            return boolValue;
        }

        if (value.TryGetValue<string>(out var text)
            && bool.TryParse(text, out var parsed))
        {
            return parsed;
        }

        return false;
    }

    private static void IncrementJsonCount(JsonObject counts, string key)
    {
        if (counts.TryGetPropertyValue(key, out var existing) && existing is not null)
        {
            counts[key] = existing.GetValue<int>() + 1;
            return;
        }

        counts[key] = 1;
    }

    private static JsonArray BuildJsonStringArray(IEnumerable<string> values)
        => new(values.Select(value => JsonValue.Create(value)).ToArray());

}
