using System.Text.Json;
using System.Text.Json.Nodes;
using System.Reflection;

namespace CodexUefnTools.Tests;

internal static class JsonContractRoundTripTests
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        PropertyNamingPolicy = null,
        WriteIndented = true
    };

    public static void RoundTripFixtures()
    {
        if (!RuntimeModelApi.TryLoad(out var api))
        {
            return;
        }

        RoundTrip(
            api,
            "config",
            @"C:\Workspace\.codexuefn\config.json",
            "Config",
            """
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
            """,
            document =>
            {
                if (api.StringProperty(document, "SchemaVersion") != "1.0.0"
                    || api.Property(document, "CreatedUtc") is null
                    || !api.StringProperty(document, "UefnContentPath")!.EndsWith("Content", StringComparison.Ordinal))
                {
                    throw new InvalidOperationException("Config fixture did not expose typed config fields.");
                }
            });

        RoundTrip(
            api,
            "packet",
            @"C:\Workspace\.codexuefn\packets\fixture-packet.json",
            "Packet",
            """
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
            """,
            document =>
            {
                if (api.StringProperty(document, "PacketId") != "fixture-packet"
                    || api.Property(document, "Request") is null
                    || api.Property(document, "Plan") is null
                    || api.StringProperty(document, "PacketHash") is null)
                {
                    throw new InvalidOperationException("Packet fixture did not expose typed packet fields.");
                }
            });

        RoundTrip(
            api,
            "report",
            @"C:\Workspace\.codexuefn\reports\BuildDocAudit-fixture.json",
            "Report",
            """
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
            """,
            document =>
            {
                if (api.StringProperty(document, "Mode") != "builddoc_audit"
                    || api.StringProperty(document, "Status") != "passed"
                    || api.BoolProperty(document, "CompletionReady") != true
                    || api.Property(document, "Requirements") is null)
                {
                    throw new InvalidOperationException("Report fixture did not expose typed report fields.");
                }
            });

        RoundTrip(
            api,
            "rollback manifest",
            @"C:\Workspace\.codexuefn\rollback\fixture-packet\rollback.json",
            "Manifest",
            """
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
            """,
            document =>
            {
                if (api.StringProperty(document, "PacketId") != "fixture-packet"
                    || api.JsonArrayProperty(document, "Entries")?.Count != 1
                    || api.Property(document, "CreatedUtc") is null)
                {
                    throw new InvalidOperationException("Rollback fixture did not expose typed manifest fields.");
                }
            });

        RoundTrip(
            api,
            "quarantine metadata",
            @"C:\Workspace\.codexuefn\quarantine\aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\metadata.json",
            "QuarantineMetadata",
            """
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
            """,
            document =>
            {
                if (api.StringProperty(document, "SchemaVersion") != "1.1.0"
                    || api.BoolProperty(document, "ImportEligible") != true
                    || api.Property(document, "DependencyInformation") is null)
                {
                    throw new InvalidOperationException("Quarantine fixture did not expose typed metadata fields.");
                }
            });
    }

    private static void RoundTrip(
        RuntimeModelApi api,
        string name,
        string path,
        string expectedKind,
        string json,
        Action<object> assertTypedFields)
    {
        var parsed = JsonNode.Parse(json)?.AsObject()
            ?? throw new InvalidOperationException($"{name} did not parse as a JSON object.");
        var document = api.FromPath(path, parsed);
        var kind = api.KindName(document);
        if (kind != expectedKind)
        {
            throw new InvalidOperationException($"{name} classified as {kind}, expected {expectedKind}.");
        }

        assertTypedFields(document);

        var serialized = api.SerializeForPath(path, parsed, JsonOptions);
        var expected = JsonNode.Parse(json);
        var actual = JsonNode.Parse(serialized);
        if (!JsonNode.DeepEquals(expected, actual))
        {
            throw new InvalidOperationException($"{name} did not round-trip through its typed contract.");
        }
    }

    private sealed class RuntimeModelApi
    {
        private readonly MethodInfo fromPath;
        private readonly MethodInfo serializeForPath;

        private RuntimeModelApi(Type runtimeJsonDocuments)
        {
            fromPath = runtimeJsonDocuments.GetMethod("FromPath", BindingFlags.Public | BindingFlags.Static)
                ?? throw new InvalidOperationException("RuntimeJsonDocuments.FromPath was not found.");
            serializeForPath = runtimeJsonDocuments.GetMethod("SerializeForPath", BindingFlags.Public | BindingFlags.Static)
                ?? throw new InvalidOperationException("RuntimeJsonDocuments.SerializeForPath was not found.");
        }

        public static bool TryLoad(out RuntimeModelApi api)
        {
            try
            {
                var assembly = Assembly.Load("CodexUefnTools.Cli");
                var type = assembly.GetType("CodexUefnTools.Cli.RuntimeJsonDocuments", throwOnError: true)
                    ?? throw new InvalidOperationException("RuntimeJsonDocuments type was not found.");
                api = new RuntimeModelApi(type);
                return true;
            }
            catch (FileNotFoundException)
            {
                api = null!;
                return false;
            }
        }

        public object FromPath(string path, JsonObject json)
            => fromPath.Invoke(null, [path, json])
                ?? throw new InvalidOperationException("RuntimeJsonDocuments.FromPath returned null.");

        public string SerializeForPath(string path, JsonObject json, JsonSerializerOptions options)
            => (string?)serializeForPath.Invoke(null, [path, json, options])
                ?? throw new InvalidOperationException("RuntimeJsonDocuments.SerializeForPath returned null.");

        public string KindName(object document)
            => Property(document, "Kind")?.ToString() ?? "";

        public string? StringProperty(object document, string name)
            => Property(document, name) as string;

        public bool? BoolProperty(object document, string name)
            => Property(document, name) is bool value ? value : null;

        public JsonArray? JsonArrayProperty(object document, string name)
            => Property(document, name) as JsonArray;

        public object? Property(object document, string name)
            => document.GetType().GetProperty(name, BindingFlags.Public | BindingFlags.Instance)?.GetValue(document);
    }
}
