using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.Json.Serialization;

namespace CodexUefnTools.Tests;

internal static class JsonContractRoundTripTests
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        DefaultIgnoreCondition = JsonIgnoreCondition.Never,
        PropertyNamingPolicy = null,
        WriteIndented = true
    };

    public static void RoundTripFixtures()
    {
        RoundTrip<ToolConfigContract>("config", """
        {
          "schemaVersion": "1.0.0",
          "workspace": "C:\\Workspace",
          "sandboxProject": "C:\\Workspace\\Sandbox\\Sandbox.uproject",
          "sandboxRoot": "C:\\Workspace\\Sandbox",
          "unrealEditorCmd": "C:\\UE\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe",
          "unrealEditorExe": "C:\\UE\\Engine\\Binaries\\Win64\\UnrealEditor.exe",
          "engineRoot": "C:\\UE\\Engine",
          "uefnProject": "C:\\Fortnite\\Project\\Project.uefnproject",
          "uefnRoot": "C:\\Fortnite\\Project",
          "uefnContentPath": "C:\\Fortnite\\Project\\Content",
          "unrealEditorFortniteExe": "C:\\Fortnite\\FortniteGame\\Binaries\\Win64\\UnrealEditorFortnite-Win64-Shipping.exe",
          "createdUtc": "2026-01-01T00:00:00.0000000Z"
        }
        """);

        RoundTrip<PacketContract>("packet", """
        {
          "schemaVersion": "1.0.0",
          "packetId": "fixture-packet",
          "createdUtc": "2026-01-01T00:00:00.0000000Z",
          "request": {
            "schemaVersion": "1.0.0",
            "assets": [
              "/Game/Fixture/SM_Test"
            ],
            "conflict_policy": "ask"
          },
          "planReportPath": "C:\\Workspace\\.codexuefn\\reports\\PlanExport-fixture.json",
          "plan": {
            "status": "ready_for_approval",
            "validation": {
              "error_count": 0,
              "waiver_required_count": 0
            },
            "provenance_gate": {
              "status": "passed",
              "issues": []
            },
            "uefn_publish_validation": {
              "status": "out_of_scope"
            }
          },
          "hostEvidence": {
            "generatedUtc": "2026-01-01T00:00:00.0000000Z",
            "files": []
          },
          "approval": null,
          "packetHash": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
        }
        """);

        RoundTrip<ReportContract>("report", """
        {
          "mode": "builddoc_audit",
          "status": "passed",
          "completion_ready": true,
          "generated_at_utc": "2026-01-01T00:00:00.0000000Z",
          "summary": {
            "requirement_count": 1
          },
          "requirements": []
        }
        """);

        RoundTrip<RollbackManifestContract>("rollback manifest", """
        {
          "schemaVersion": "1.0.0",
          "packetId": "fixture-packet",
          "createdUtc": "2026-01-01T00:00:00.0000000Z",
          "entries": [
            {
              "destinationFile": "C:\\Fortnite\\Project\\Content\\SM_Test.uasset",
              "originalExists": false,
              "snapshotFile": null
            }
          ]
        }
        """);

        RoundTrip<QuarantineMetadataContract>("quarantine metadata", """
        {
          "schemaVersion": "1.1.0",
          "quarantineId": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
          "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
          "originalFile": "C:\\Downloads\\fixture.png",
          "storedFile": "C:\\Workspace\\.codexuefn\\quarantine\\aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\\fixture.png",
          "extension": ".png",
          "supportedBySandboxImport": true,
          "recommendedImportMethod": "FImageUtils::CreateTexture",
          "sourceKnown": true,
          "sourceUrl": "https://example.test/fixture.png",
          "license": "CC0-1.0",
          "licenseKnown": true,
          "riskSeverity": "passed",
          "importEligible": true,
          "dependencyInformation": {
            "blockingIssueCount": 0,
            "sidecarFiles": []
          }
        }
        """);
    }

    private static void RoundTrip<T>(string name, string json)
    {
        var model = JsonSerializer.Deserialize<T>(json, JsonOptions)
            ?? throw new InvalidOperationException($"{name} did not deserialize.");
        var serialized = JsonSerializer.Serialize(model, JsonOptions);
        var expected = JsonNode.Parse(json);
        var actual = JsonNode.Parse(serialized);
        if (!JsonNode.DeepEquals(expected, actual))
        {
            throw new InvalidOperationException($"{name} did not round-trip through its typed contract.");
        }
    }

    private sealed record ToolConfigContract(
        [property: JsonPropertyName("schemaVersion")] string SchemaVersion,
        [property: JsonPropertyName("workspace")] string Workspace,
        [property: JsonPropertyName("sandboxProject")] string SandboxProject,
        [property: JsonPropertyName("sandboxRoot")] string SandboxRoot,
        [property: JsonPropertyName("unrealEditorCmd")] string UnrealEditorCmd,
        [property: JsonPropertyName("unrealEditorExe")] string UnrealEditorExe,
        [property: JsonPropertyName("engineRoot")] string EngineRoot,
        [property: JsonPropertyName("uefnProject")] string UefnProject,
        [property: JsonPropertyName("uefnRoot")] string UefnRoot,
        [property: JsonPropertyName("uefnContentPath")] string UefnContentPath,
        [property: JsonPropertyName("unrealEditorFortniteExe")] string UnrealEditorFortniteExe,
        [property: JsonPropertyName("createdUtc")] string CreatedUtc);

    private sealed record PacketContract(
        [property: JsonPropertyName("schemaVersion")] string SchemaVersion,
        [property: JsonPropertyName("packetId")] string PacketId,
        [property: JsonPropertyName("createdUtc")] string CreatedUtc,
        [property: JsonPropertyName("request")] JsonObject Request,
        [property: JsonPropertyName("planReportPath")] string PlanReportPath,
        [property: JsonPropertyName("plan")] JsonObject Plan,
        [property: JsonPropertyName("hostEvidence")] JsonObject HostEvidence,
        [property: JsonPropertyName("approval")] JsonObject? Approval,
        [property: JsonPropertyName("packetHash")] string PacketHash);

    private sealed record ReportContract(
        [property: JsonPropertyName("mode")] string Mode,
        [property: JsonPropertyName("status")] string Status,
        [property: JsonPropertyName("completion_ready")] bool CompletionReady,
        [property: JsonPropertyName("generated_at_utc")] string GeneratedAtUtc,
        [property: JsonPropertyName("summary")] JsonObject Summary,
        [property: JsonPropertyName("requirements")] JsonArray Requirements);

    private sealed record RollbackManifestContract(
        [property: JsonPropertyName("schemaVersion")] string SchemaVersion,
        [property: JsonPropertyName("packetId")] string PacketId,
        [property: JsonPropertyName("createdUtc")] string CreatedUtc,
        [property: JsonPropertyName("entries")] JsonArray Entries);

    private sealed record QuarantineMetadataContract(
        [property: JsonPropertyName("schemaVersion")] string SchemaVersion,
        [property: JsonPropertyName("quarantineId")] string QuarantineId,
        [property: JsonPropertyName("sha256")] string Sha256,
        [property: JsonPropertyName("originalFile")] string OriginalFile,
        [property: JsonPropertyName("storedFile")] string StoredFile,
        [property: JsonPropertyName("extension")] string Extension,
        [property: JsonPropertyName("supportedBySandboxImport")] bool SupportedBySandboxImport,
        [property: JsonPropertyName("recommendedImportMethod")] string RecommendedImportMethod,
        [property: JsonPropertyName("sourceKnown")] bool SourceKnown,
        [property: JsonPropertyName("sourceUrl")] string SourceUrl,
        [property: JsonPropertyName("license")] string License,
        [property: JsonPropertyName("licenseKnown")] bool LicenseKnown,
        [property: JsonPropertyName("riskSeverity")] string RiskSeverity,
        [property: JsonPropertyName("importEligible")] bool ImportEligible,
        [property: JsonPropertyName("dependencyInformation")] JsonObject DependencyInformation);
}
