using System.Text.Json;
using System.Text.Json.Nodes;

namespace CodexUefnTools.Cli;

internal enum RuntimeJsonDocumentKind
{
    Generic,
    Config,
    Packet,
    Report,
    Manifest,
    QuarantineMetadata
}

internal interface IRuntimeJsonDocument
{
    RuntimeJsonDocumentKind Kind { get; }

    JsonObject ToJsonObject();
}

internal static class RuntimeJsonDocuments
{
    public static JsonObject LoadConfig(string path)
        => ToolConfigDocument.FromJson(LoadObject(path)).ToJsonObject();

    public static JsonObject LoadForPath(string path)
        => FromPath(path, LoadObject(path)).ToJsonObject();

    public static string SerializeForPath(string path, JsonNode node, JsonSerializerOptions options)
        => node is JsonObject json
            ? FromPath(path, json).ToJsonObject().ToJsonString(options)
            : node.ToJsonString(options);

    public static IRuntimeJsonDocument FromPath(string path, JsonObject json)
        => ClassifyPath(path) switch
        {
            RuntimeJsonDocumentKind.Config => ToolConfigDocument.FromJson(json),
            RuntimeJsonDocumentKind.Packet => PacketDocument.FromJson(json),
            RuntimeJsonDocumentKind.Report => ToolReportDocument.FromJson(json),
            RuntimeJsonDocumentKind.Manifest => ManifestDocument.FromJson(json),
            RuntimeJsonDocumentKind.QuarantineMetadata => QuarantineMetadataDocument.FromJson(json),
            _ => GenericJsonDocument.FromJson(json)
        };

    public static RuntimeJsonDocumentKind ClassifyPath(string path)
    {
        var normalized = Path.GetFullPath(path).Replace('\\', '/');
        if (normalized.EndsWith("/.codexuefn/config.json", StringComparison.OrdinalIgnoreCase))
        {
            return RuntimeJsonDocumentKind.Config;
        }

        if (normalized.Contains("/.codexuefn/packets/", StringComparison.OrdinalIgnoreCase)
            && normalized.EndsWith(".json", StringComparison.OrdinalIgnoreCase))
        {
            return RuntimeJsonDocumentKind.Packet;
        }

        if (normalized.Contains("/.codexuefn/reports/", StringComparison.OrdinalIgnoreCase)
            && normalized.EndsWith(".json", StringComparison.OrdinalIgnoreCase))
        {
            return RuntimeJsonDocumentKind.Report;
        }

        if (normalized.Contains("/.codexuefn/quarantine/", StringComparison.OrdinalIgnoreCase)
            && normalized.EndsWith("/metadata.json", StringComparison.OrdinalIgnoreCase))
        {
            return RuntimeJsonDocumentKind.QuarantineMetadata;
        }

        if ((normalized.Contains("/.codexuefn/rollback/", StringComparison.OrdinalIgnoreCase)
                && normalized.EndsWith("/rollback.json", StringComparison.OrdinalIgnoreCase))
            || (normalized.Contains("/.codexuefn/crash-archive/", StringComparison.OrdinalIgnoreCase)
                && normalized.EndsWith("/manifest.json", StringComparison.OrdinalIgnoreCase)))
        {
            return RuntimeJsonDocumentKind.Manifest;
        }

        return RuntimeJsonDocumentKind.Generic;
    }

    private static JsonObject LoadObject(string path)
        => JsonNode.Parse(File.ReadAllText(path))!.AsObject();

    internal static JsonObject Clone(JsonObject json)
        => json.DeepClone().AsObject();

    internal static string? String(JsonObject json, string key)
    {
        if (!json.TryGetPropertyValue(key, out var node) || node is not JsonValue value)
        {
            return null;
        }

        return value.TryGetValue<string>(out var text) ? text : null;
    }

    internal static bool? Bool(JsonObject json, string key)
    {
        if (!json.TryGetPropertyValue(key, out var node) || node is not JsonValue value)
        {
            return null;
        }

        return value.TryGetValue<bool>(out var boolean) ? boolean : null;
    }

    internal static DateTimeOffset? DateTimeOffset(JsonObject json, string key)
    {
        var text = String(json, key);
        return System.DateTimeOffset.TryParse(text, out var value) ? value : null;
    }

    internal static JsonObject? Object(JsonObject json, string key)
        => json.TryGetPropertyValue(key, out var node) ? node as JsonObject : null;

    internal static JsonArray? Array(JsonObject json, string key)
        => json.TryGetPropertyValue(key, out var node) ? node as JsonArray : null;
}

internal sealed record GenericJsonDocument(JsonObject Source) : IRuntimeJsonDocument
{
    public RuntimeJsonDocumentKind Kind => RuntimeJsonDocumentKind.Generic;

    public static GenericJsonDocument FromJson(JsonObject source)
        => new(source);

    public JsonObject ToJsonObject()
        => RuntimeJsonDocuments.Clone(Source);
}

internal sealed record ToolConfigDocument(
    JsonObject Source,
    string? SchemaVersion,
    string? Workspace,
    string? SandboxProject,
    string? SandboxRoot,
    string? UnrealEditorCmd,
    string? UnrealEditorExe,
    string? EngineRoot,
    string? UefnProject,
    string? UefnRoot,
    string? UefnContentPath,
    string? UnrealEditorFortniteExe,
    DateTimeOffset? CreatedUtc) : IRuntimeJsonDocument
{
    public RuntimeJsonDocumentKind Kind => RuntimeJsonDocumentKind.Config;

    public static ToolConfigDocument FromJson(JsonObject source)
        => new(
            source,
            RuntimeJsonDocuments.String(source, "schemaVersion"),
            RuntimeJsonDocuments.String(source, "workspace"),
            RuntimeJsonDocuments.String(source, "sandboxProject"),
            RuntimeJsonDocuments.String(source, "sandboxRoot"),
            RuntimeJsonDocuments.String(source, "unrealEditorCmd"),
            RuntimeJsonDocuments.String(source, "unrealEditorExe"),
            RuntimeJsonDocuments.String(source, "engineRoot"),
            RuntimeJsonDocuments.String(source, "uefnProject"),
            RuntimeJsonDocuments.String(source, "uefnRoot"),
            RuntimeJsonDocuments.String(source, "uefnContentPath"),
            RuntimeJsonDocuments.String(source, "unrealEditorFortniteExe"),
            RuntimeJsonDocuments.DateTimeOffset(source, "createdUtc"));

    public JsonObject ToJsonObject()
        => RuntimeJsonDocuments.Clone(Source);
}

internal sealed record PacketDocument(
    JsonObject Source,
    string? SchemaVersion,
    string? PacketId,
    DateTimeOffset? CreatedUtc,
    JsonObject? Request,
    string? PlanReportPath,
    JsonObject? Plan,
    JsonObject? HostEvidence,
    JsonObject? Approval,
    JsonObject? Export,
    string? PacketHash) : IRuntimeJsonDocument
{
    public RuntimeJsonDocumentKind Kind => RuntimeJsonDocumentKind.Packet;

    public static PacketDocument FromJson(JsonObject source)
        => new(
            source,
            RuntimeJsonDocuments.String(source, "schemaVersion"),
            RuntimeJsonDocuments.String(source, "packetId"),
            RuntimeJsonDocuments.DateTimeOffset(source, "createdUtc"),
            RuntimeJsonDocuments.Object(source, "request"),
            RuntimeJsonDocuments.String(source, "planReportPath"),
            RuntimeJsonDocuments.Object(source, "plan"),
            RuntimeJsonDocuments.Object(source, "hostEvidence"),
            RuntimeJsonDocuments.Object(source, "approval"),
            RuntimeJsonDocuments.Object(source, "export"),
            RuntimeJsonDocuments.String(source, "packetHash"));

    public JsonObject ToJsonObject()
        => RuntimeJsonDocuments.Clone(Source);
}

internal sealed record ToolReportDocument(
    JsonObject Source,
    string? SchemaVersion,
    string? Mode,
    string? ReportType,
    string? Status,
    bool? CompletionReady,
    bool? ProductionReady,
    DateTimeOffset? GeneratedAtUtc,
    string? ReportPath,
    JsonObject? Summary,
    JsonArray? Requirements) : IRuntimeJsonDocument
{
    public RuntimeJsonDocumentKind Kind => RuntimeJsonDocumentKind.Report;

    public static ToolReportDocument FromJson(JsonObject source)
        => new(
            source,
            RuntimeJsonDocuments.String(source, "schema_version") ?? RuntimeJsonDocuments.String(source, "schemaVersion"),
            RuntimeJsonDocuments.String(source, "mode"),
            RuntimeJsonDocuments.String(source, "report_type"),
            RuntimeJsonDocuments.String(source, "status"),
            RuntimeJsonDocuments.Bool(source, "completion_ready"),
            RuntimeJsonDocuments.Bool(source, "production_ready"),
            RuntimeJsonDocuments.DateTimeOffset(source, "generated_at_utc"),
            RuntimeJsonDocuments.String(source, "report_path"),
            RuntimeJsonDocuments.Object(source, "summary"),
            RuntimeJsonDocuments.Array(source, "requirements"));

    public JsonObject ToJsonObject()
        => RuntimeJsonDocuments.Clone(Source);
}

internal sealed record ManifestDocument(
    JsonObject Source,
    string? SchemaVersion,
    string? PacketId,
    string? ArchiveId,
    DateTimeOffset? CreatedUtc,
    JsonArray? Entries,
    JsonArray? ArchiveItems) : IRuntimeJsonDocument
{
    public RuntimeJsonDocumentKind Kind => RuntimeJsonDocumentKind.Manifest;

    public static ManifestDocument FromJson(JsonObject source)
        => new(
            source,
            RuntimeJsonDocuments.String(source, "schemaVersion") ?? RuntimeJsonDocuments.String(source, "schema_version"),
            RuntimeJsonDocuments.String(source, "packetId"),
            RuntimeJsonDocuments.String(source, "archive_id"),
            RuntimeJsonDocuments.DateTimeOffset(source, "createdUtc") ?? RuntimeJsonDocuments.DateTimeOffset(source, "generated_at_utc"),
            RuntimeJsonDocuments.Array(source, "entries"),
            RuntimeJsonDocuments.Array(source, "archive_items"));

    public JsonObject ToJsonObject()
        => RuntimeJsonDocuments.Clone(Source);
}

internal sealed record QuarantineMetadataDocument(
    JsonObject Source,
    string? SchemaVersion,
    string? QuarantineId,
    string? Sha256,
    string? OriginalFile,
    string? StoredFile,
    string? Extension,
    bool? SourceKnown,
    bool? LicenseKnown,
    string? RiskSeverity,
    bool? ImportEligible,
    JsonObject? DependencyInformation) : IRuntimeJsonDocument
{
    public RuntimeJsonDocumentKind Kind => RuntimeJsonDocumentKind.QuarantineMetadata;

    public static QuarantineMetadataDocument FromJson(JsonObject source)
        => new(
            source,
            RuntimeJsonDocuments.String(source, "schemaVersion"),
            RuntimeJsonDocuments.String(source, "quarantineId"),
            RuntimeJsonDocuments.String(source, "sha256"),
            RuntimeJsonDocuments.String(source, "originalFile"),
            RuntimeJsonDocuments.String(source, "storedFile"),
            RuntimeJsonDocuments.String(source, "extension"),
            RuntimeJsonDocuments.Bool(source, "sourceKnown"),
            RuntimeJsonDocuments.Bool(source, "licenseKnown"),
            RuntimeJsonDocuments.String(source, "riskSeverity"),
            RuntimeJsonDocuments.Bool(source, "importEligible"),
            RuntimeJsonDocuments.Object(source, "dependencyInformation"));

    public JsonObject ToJsonObject()
        => RuntimeJsonDocuments.Clone(Source);
}
