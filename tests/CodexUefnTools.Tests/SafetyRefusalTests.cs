using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using FixtureWorkspace = CodexUefnTools.Tests.GoldenCliCharacterization.FixtureWorkspace;
using ProcessResult = CodexUefnTools.Tests.GoldenCliCharacterization.ProcessResult;

namespace CodexUefnTools.Tests;

internal static class SafetyRefusalTests
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true
    };

    private static readonly string ZeroHash = new('0', 64);
    private static readonly string OneHash = new('1', 64);

    private sealed record RefusalCase(
        string Name,
        Func<FixtureWorkspace, string[]> Arrange,
        int ExpectedExitCode,
        string? ExpectedOutputFragment,
        Action<FixtureWorkspace, ProcessResult>? Assert = null);

    public static void RefusalGatesRejectAdversarialFixtures()
    {
        var failures = new List<string>();
        var cases = BuildCases();
        var filter = Environment.GetEnvironmentVariable("CODEX_SAFETY_REFUSAL_FILTER");
        if (!string.IsNullOrWhiteSpace(filter))
        {
            cases = cases
                .Where(testCase => testCase.Name.Contains(filter, StringComparison.OrdinalIgnoreCase))
                .ToArray();
            if (cases.Count == 0)
            {
                throw new InvalidOperationException($"No safety refusal case matched filter '{filter}'.");
            }
        }

        foreach (var testCase in cases)
        {
            using var fixture = FixtureWorkspace.Create("safety-" + testCase.Name);
            var args = testCase.Arrange(fixture);
            var result = GoldenCliCharacterization.RunCli(fixture, args);
            try
            {
                AssertEqual(testCase.ExpectedExitCode, result.ExitCode, "exit code");
                if (!string.IsNullOrWhiteSpace(testCase.ExpectedOutputFragment))
                {
                    AssertOutputContains(result, testCase.ExpectedOutputFragment);
                }
                testCase.Assert?.Invoke(fixture, result);
            }
            catch (Exception ex)
            {
                failures.Add($"{testCase.Name}: {ex.Message}\n  args: {string.Join(" ", args)}\n  stdout: {OneLine(result.StandardOutput)}\n  stderr: {OneLine(result.StandardError)}");
            }
        }

        if (failures.Count > 0)
        {
            throw new InvalidOperationException("Safety refusal coverage failed:\n" + string.Join("\n", failures));
        }
    }

    private static IReadOnlyList<RefusalCase> BuildCases()
    {
        var cases = new List<RefusalCase>
        {
            PacketApproveCase(
                "approve packet content hash mismatch",
                approved: false,
                (fixture, packet) => Plan(packet)["validation"]!["error_count"] = 1,
                refreshPacketHash: false,
                args: packet => ["approve", "--packet", packet],
                expected: "Packet content hash does not match"),

            PacketApproveCase(
                "approve source package missing",
                approved: false,
                (_, packet) => FirstHostEvidenceFile(packet)["sourceExists"] = false,
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "Source package file is missing"),

            PacketApproveCase(
                "approve destination outside content",
                approved: false,
                (fixture, packet) =>
                {
                    var outside = Path.Combine(fixture.Root, "OutsideContent", "SM_Test.uasset");
                    FirstHostEvidenceFile(packet)["destinationFile"] = outside;
                    FirstHostEvidenceFile(packet)["destinationInsideUefnContent"] = false;
                },
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "Destination is outside configured UEFN Content"),

            PacketApproveCase(
                "approve required provenance record missing",
                approved: false,
                (_, packet) =>
                {
                    var hostFile = FirstHostEvidenceFile(packet);
                    hostFile["requiresExternalProvenance"] = true;
                    hostFile["provenanceRecordExists"] = false;
                },
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "Required provenance record is missing"),

            PacketApproveCase(
                "approve plan provenance gate failed",
                approved: false,
                (_, packet) => SetPlanProvenanceGateFailed(packet, "provenance.source_hash_mismatch", "Imported source hash in provenance does not match quarantine metadata"),
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "provenance.source_hash_mismatch"),

            PacketApproveCase(
                "approve missing UEFN boundary",
                approved: false,
                (_, packet) => Plan(packet).Remove("uefn_publish_validation"),
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "Packet lacks UEFN boundary metadata"),

            PacketApproveCase(
                "approve legacy manual UEFN boundary requires acknowledgement",
                approved: false,
                (_, packet) => Plan(packet)["uefn_publish_validation"] = new JsonObject { ["status"] = "manual_required" },
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "manual-required"),

            PacketApproveCase(
                "approve validation errors refused",
                approved: false,
                (_, packet) => Plan(packet)["validation"]!["error_count"] = 1,
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "validation error"),

            PacketApproveCase(
                "approve waiver requires explicit flag",
                approved: false,
                (_, packet) => Plan(packet)["validation"]!["waiver_required_count"] = 1,
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "waiver-required"),

            PacketApproveCase(
                "approve overwrite decision missing",
                approved: false,
                (_, packet) => RequireOverwriteDecision(packet, "ask"),
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet],
                expected: "Overwrite decision required"),

            PacketApproveCase(
                "approve conflict skip rejects overwrite yes",
                approved: false,
                (_, packet) => RequireOverwriteDecision(packet, "skip"),
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet, "--overwrite", "YES"],
                expected: "planned with --conflict skip"),

            PacketApproveCase(
                "approve conflict overwrite rejects overwrite no",
                approved: false,
                (_, packet) => RequireOverwriteDecision(packet, "overwrite"),
                refreshPacketHash: true,
                args: packet => ["approve", "--packet", packet, "--overwrite", "NO"],
                expected: "planned with --conflict overwrite"),

            PacketApproveCase(
                "export not approved refused",
                approved: false,
                (_, _) => { },
                refreshPacketHash: false,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "Packet is not approved"),

            PacketApproveCase(
                "export approved packet hash stale",
                approved: true,
                (_, packet) => Plan(packet)["validation"]!["unknown_is_pass"] = true,
                refreshPacketHash: false,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "Approved packet hash is stale"),

            PacketApproveCase(
                "export expired approval refused",
                approved: true,
                (_, packet) => packet["approval"]!["expiresUtc"] = "2000-01-01T00:00:00.0000000Z",
                refreshPacketHash: false,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "Approval expired"),

            PacketApproveCase(
                "export approved packet missing UEFN boundary",
                approved: true,
                (_, packet) => Plan(packet).Remove("uefn_publish_validation"),
                refreshPacketHash: true,
                refreshApprovedHash: true,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "predates UEFN boundary metadata"),

            PacketApproveCase(
                "export legacy manual acknowledgement missing",
                approved: true,
                (_, packet) => Plan(packet)["uefn_publish_validation"] = new JsonObject { ["status"] = "manual_required" },
                refreshPacketHash: true,
                refreshApprovedHash: true,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "did not acknowledge"),

            PacketApproveCase(
                "export plan provenance gate failed",
                approved: true,
                (_, packet) => SetPlanProvenanceGateFailed(packet, "provenance.source_file_changed", "Imported source file hash changed since provenance was recorded"),
                refreshPacketHash: true,
                refreshApprovedHash: true,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "provenance.source_file_changed"),

            PacketApproveCase(
                "export source hash drift stale",
                approved: true,
                (_, packet) => File.WriteAllText((string?)FirstHostEvidenceFile(packet)["sourceFile"] ?? "", "changed package"),
                refreshPacketHash: false,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "sourceSha256 changed"),

            PacketApproveCase(
                "export destination hash drift stale",
                approved: true,
                (_, packet) =>
                {
                    var destination = (string?)FirstHostEvidenceFile(packet)["destinationFile"] ?? "";
                    Directory.CreateDirectory(Path.GetDirectoryName(destination)!);
                    File.WriteAllText(destination, "new target content");
                },
                refreshPacketHash: false,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "destinationSha256 changed"),

            PacketApproveCase(
                "export provenance record hash drift stale",
                approved: true,
                (_, packet) => AddAndChangeHostProvenanceRecord(packet),
                refreshPacketHash: true,
                refreshApprovedHash: true,
                afterSave: packet =>
                {
                    var reloaded = ReadJsonObject(packet);
                    var recordPath = (string?)FirstHostEvidenceFile(reloaded)["provenanceRecordPath"] ?? "";
                    File.WriteAllText(recordPath, "{\"changed\":true}");
                },
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "provenanceRecordSha256 changed"),

            PacketApproveCase(
                "export missing resolved overwrite decision refused",
                approved: true,
                (_, packet) =>
                {
                    RequireOverwriteDecision(packet, "ask");
                    packet["approval"]!.AsObject().Remove("overwriteDecision");
                },
                refreshPacketHash: true,
                refreshApprovedHash: true,
                args: packet => ["export", "--packet", packet, "--timeout-seconds", "5"],
                expected: "missing its resolved overwrite decision"),

            ExportReportStatusCase("export failed report refused", "failed"),

            ExportReportStatusCase("export blocked report refused", "blocked"),

            ExportIncompleteStagingCase(),

            new(
                "plan overwrite decision required",
                fixture =>
                {
                    File.WriteAllText(Path.Combine(fixture.UefnContentPath, "SM_Test.uasset"), "existing target");
                    return ["plan", "--asset", "/Game/Fixture/SM_Test", "--timeout-seconds", "5"];
                },
                0,
                "Overwrite decision required",
                (fixture, _) =>
                {
                    var packet = LatestPacket(fixture);
                    AssertEqual("overwrite_decision_required", (string?)Plan(packet)["status"], "plan status");
                    AssertEqual("overwrite_decision_required", (string?)Plan(packet)["approval_blocked_reason"], "approval blocked reason");
                }),

            new(
                "plan missing imported provenance record",
                _ => ["plan", "--asset", "/Game/Fixture/NeedsProvenance", "--timeout-seconds", "5"],
                0,
                null,
                (fixture, _) => AssertLatestPlanIssueCode(fixture, "provenance.record_missing"))
        };

        foreach (var item in BuildPlanProvenanceCases())
        {
            cases.Add(item);
        }

        cases.AddRange(BuildImportPreflightCases());
        cases.AddRange(BuildQuarantineCases());
        cases.AddRange(BuildRollbackCases());
        return cases;
    }

    private static RefusalCase PacketApproveCase(
        string name,
        bool approved,
        Action<FixtureWorkspace, JsonObject> mutate,
        bool refreshPacketHash,
        Func<string, string[]> args,
        string expected,
        bool refreshApprovedHash = false,
        Action<string>? afterSave = null)
    {
        return new RefusalCase(
            name,
            fixture =>
            {
                var packetPath = fixture.CreateApprovalPacket(approved);
                MutatePacket(packetPath, packet => mutate(fixture, packet), refreshPacketHash, refreshApprovedHash);
                afterSave?.Invoke(packetPath);
                return args(packetPath);
            },
            1,
            expected);
    }

    private static RefusalCase ExportReportStatusCase(string name, string reportStatus)
    {
        return new RefusalCase(
            name,
            fixture =>
            {
                var packetPath = fixture.CreateApprovalPacket(approved: true);
                MutatePacket(
                    packetPath,
                    packet => packet["request"]!.AsObject()["fixture_execute_export_status"] = reportStatus,
                    refreshPacketHash: true,
                    refreshApprovedHash: true);
                return ["export", "--packet", packetPath, "--timeout-seconds", "5"];
            },
            1,
            null,
            (fixture, _) =>
            {
                var report = Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "ExecuteExport-*.json")
                    .OrderByDescending(File.GetLastWriteTimeUtc)
                    .First();
                var json = ReadJsonObject(report);
                AssertEqual(reportStatus, (string?)json["status"], "execute export report status");
            });
    }

    private static RefusalCase ExportIncompleteStagingCase()
    {
        return new RefusalCase(
            "export incomplete staging refused",
            fixture =>
            {
                var packetPath = fixture.CreateApprovalPacket(approved: true);
                var destination = Path.Combine(fixture.UefnContentPath, "MissingAsset.uasset");
                MutatePacket(
                    packetPath,
                    packet =>
                    {
                        var request = packet["request"]!.AsObject();
                        request["fixture_execute_export_status"] = "completed_with_warnings";
                        request["fixture_execute_export_expected_file_count"] = 1;
                        request["fixture_execute_export_existing_after_export_count"] = 0;
                        request["fixture_execute_export_expected_files"] = new JsonArray
                        {
                            new JsonObject
                            {
                                ["package"] = "/Game/Fixture/MissingAsset",
                                ["destination_file"] = destination
                            }
                        };
                    },
                    refreshPacketHash: true,
                    refreshApprovedHash: true);
                return ["export", "--packet", packetPath, "--timeout-seconds", "5"];
            },
            1,
            "ExecuteExport staged 0 of 1 expected files.",
            (fixture, _) =>
            {
                var report = Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "ExecuteExport-*.json")
                    .OrderByDescending(File.GetLastWriteTimeUtc)
                    .First();
                var json = ReadJsonObject(report);
                AssertEqual("completed_with_warnings", (string?)json["status"], "execute export report status");
                AssertEqual(1, Convert.ToInt32((double?)json["expected_file_count"] ?? 0), "expected file count");
                AssertEqual(0, Convert.ToInt32((double?)json["existing_after_export_count"] ?? 0), "existing after export count");
            });
    }

    private static IReadOnlyList<RefusalCase> BuildPlanProvenanceCases()
    {
        var cases = new List<(string Code, Action<JsonObject> Mutate)>
        {
            ("provenance.record_type_invalid", record => record["recordType"] = "wrong"),
            ("provenance.package_mismatch", record => record["package"] = "/Game/Other/Package"),
            ("provenance.quarantine_id_missing", record => record.Remove("quarantineId")),
            ("provenance.quarantine_metadata_missing", record => record.Remove("quarantineMetadata")),
            ("provenance.quarantine_schema_stale", record => record["quarantineMetadata"]!["schemaVersion"] = "1.0.0"),
            ("provenance.source_missing", record => record["quarantineMetadata"]!["sourceKnown"] = false),
            ("provenance.license_missing", record => record["quarantineMetadata"]!["licenseKnown"] = false),
            ("provenance.import_eligible_false", record => record["quarantineMetadata"]!["importEligible"] = false),
            ("provenance.risk_blocked", record => record["quarantineMetadata"]!["riskSeverity"] = "blocked"),
            ("provenance.dependency_information_missing", record => record["quarantineMetadata"]!.AsObject().Remove("dependencyInformation")),
            ("provenance.dependency_blocked", record => record["quarantineMetadata"]!["dependencyInformation"]!["blockingIssueCount"] = 1),
            ("provenance.source_hash_mismatch", record => record["quarantineMetadata"]!["sha256"] = ZeroHash),
            ("provenance.import_settings_missing", record => record.Remove("importSettings")),
            ("provenance.source_file_missing", record => record["sourceFile"] = Path.Combine(Path.GetTempPath(), "missing-source-file.png")),
            ("provenance.source_file_changed", record => record["sourceFileSha256"] = OneHash),
            ("provenance.record_file_missing", record => record["provenanceRecordPath"] = Path.Combine(Path.GetTempPath(), "missing-provenance-record.json"))
        };

        return cases
            .Select(item => new RefusalCase(
                "plan " + item.Code,
                fixture =>
                {
                    CreateProvenanceRecord(fixture, "/Game/Fixture/SM_Test", item.Mutate);
                    return ["plan", "--asset", "/Game/Fixture/SM_Test", "--timeout-seconds", "5"];
                },
                0,
                null,
                (fixture, _) => AssertLatestPlanIssueCode(fixture, item.Code)))
            .ToArray();
    }

    private static IReadOnlyList<RefusalCase> BuildImportPreflightCases()
        =>
        [
            ImportPreflightCase("import stale quarantine schema", (metadata, _) => metadata["schemaVersion"] = "1.0.0", "schemaVersion 1.1.0"),
            ImportPreflightCase("import quarantine extension mismatch", (metadata, _) => metadata["extension"] = ".jpg", "extension does not match"),
            ImportPreflightCase("import stale import policy", (metadata, _) => metadata["recommendedImportMethod"] = "stale", "import policy is stale"),
            ImportPreflightCase("import quarantine hash mismatch", (metadata, _) => metadata["sha256"] = ZeroHash, "quarantine hash does not match"),
            ImportPreflightCase("import quarantine source missing", (metadata, _) => metadata["sourceKnown"] = false, "source/provenance is missing"),
            ImportPreflightCase("import quarantine license missing", (metadata, _) => metadata["licenseKnown"] = false, "license is missing or unknown"),
            ImportPreflightCase("import quarantine risk blocked", (metadata, _) => metadata["riskSeverity"] = "blocked", "suspicious-content scan is blocked"),
            ImportPreflightCase("import quarantine importEligible false", (metadata, _) => metadata["importEligible"] = false, "quarantine importEligible is not true"),
            ImportPreflightCase("import dependency information missing", (metadata, _) => metadata.Remove("dependencyInformation"), "dependency information is missing"),
            ImportPreflightCase("import dependency blocking issue", (metadata, _) => metadata["dependencyInformation"]!["blockingIssueCount"] = 1, "dependency inspection has blocking issues"),
            ImportPreflightCase("import stored copy missing", (metadata, _) => File.Delete((string?)metadata["storedFile"] ?? ""), "stored quarantine copy is missing"),
            ImportPreflightCase("import stored copy hash mismatch", (metadata, _) => File.WriteAllText((string?)metadata["storedFile"] ?? "", "changed stored copy"), "stored quarantine copy hash does not match metadata"),

            new(
                "import requires prior quarantine",
                fixture =>
                {
                    var file = Path.Combine(fixture.Root, "downloads", "not-quarantined.png");
                    Directory.CreateDirectory(Path.GetDirectoryName(file)!);
                    File.WriteAllBytes(file, [0x89, 0x50, 0x4e, 0x47]);
                    return ["import", "--file", file, "--dest", "/Game/Imported", "--timeout-seconds", "5"];
                },
                1,
                "File must be quarantined before import")
        ];

    private static RefusalCase ImportPreflightCase(string name, Action<JsonObject, FixtureWorkspace> mutate, string expected)
    {
        return new RefusalCase(
            name,
            fixture =>
            {
                var file = fixture.CreateImportEligibleQuarantine();
                var metadataPath = QuarantineMetadataPathForFile(fixture, file);
                var metadata = ReadJsonObject(metadataPath);
                mutate(metadata, fixture);
                SaveJson(metadataPath, metadata);
                return ["import", "--file", file, "--dest", "/Game/Imported", "--timeout-seconds", "5"];
            },
            1,
            expected,
            (fixture, _) => AssertLatestImportPreflightReportFailed(fixture));
    }

    private static IReadOnlyList<RefusalCase> BuildQuarantineCases()
        =>
        [
            QuarantineCase(
                "quarantine missing source and license blocks import eligibility",
                fixture => CreateDownload(fixture, "fixture.png", [0x89, 0x50, 0x4e, 0x47]),
                file => ["quarantine", "add", "--file", file],
                "quarantine.source_missing",
                "quarantine.license_unknown"),

            QuarantineCase(
                "quarantine script extension blocked",
                fixture => CreateDownload(fixture, "script.ps1", Encoding.UTF8.GetBytes("Write-Host unsafe")),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/script.ps1", "--license", "CC0-1.0"],
                "quarantine.executable_or_script_extension"),

            QuarantineCase(
                "quarantine archive extension blocked",
                fixture => CreateDownload(fixture, "archive.zip", [0x50, 0x4b, 0x03, 0x04]),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/archive.zip", "--license", "CC0-1.0"],
                "quarantine.archive_extension"),

            QuarantineCase(
                "quarantine executable header blocked",
                fixture => CreateDownload(fixture, "image.png", [0x4d, 0x5a, 0x00, 0x00]),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/image.png", "--license", "CC0-1.0"],
                "quarantine.executable_header"),

            QuarantineCase(
                "quarantine script shebang blocked",
                fixture => CreateDownload(fixture, "image.png", Encoding.UTF8.GetBytes("#!/bin/sh\necho unsafe")),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/image.png", "--license", "CC0-1.0"],
                "quarantine.script_shebang"),

            QuarantineCase(
                "quarantine suspicious double extension blocked",
                fixture => CreateDownload(fixture, "texture.ps1.png", [0x89, 0x50, 0x4e, 0x47]),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/texture.png", "--license", "CC0-1.0"],
                "quarantine.suspicious_double_extension"),

            QuarantineCase(
                "quarantine gltf external sidecar URI blocked",
                fixture => CreateDownload(fixture, "mesh.gltf", Encoding.UTF8.GetBytes("{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"uri\":\"https://example.test/mesh.bin\"}]}")),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/mesh.gltf", "--license", "CC0-1.0"],
                "quarantine.dependency_external_uri",
                "quarantine.dependency_blocked"),

            QuarantineCase(
                "quarantine obj missing sidecar blocked",
                fixture => CreateDownload(fixture, "mesh.obj", Encoding.UTF8.GetBytes("mtllib missing.mtl\nv 0 0 0\n")),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/mesh.obj", "--license", "CC0-1.0"],
                "quarantine.dependency_missing",
                "quarantine.dependency_blocked"),

            QuarantineCase(
                "quarantine unsupported extension blocked",
                fixture => CreateDownload(fixture, "fixture.xyzasset", Encoding.UTF8.GetBytes("unknown")),
                file => ["quarantine", "add", "--file", file, "--source-url", "https://example.test/fixture.xyzasset", "--license", "CC0-1.0"],
                "quarantine.unsupported_extension",
                "quarantine.unsupported_type")
        ];

    private static RefusalCase QuarantineCase(
        string name,
        Func<FixtureWorkspace, string> createFile,
        Func<string, string[]> args,
        params string[] expectedCodes)
    {
        return new RefusalCase(
            name,
            fixture => args(createFile(fixture)),
            0,
            null,
            (_, result) =>
            {
                var metadataPath = result.StandardOutput.Trim().Split('\n', StringSplitOptions.RemoveEmptyEntries).Last().Trim();
                var metadata = ReadJsonObject(metadataPath);
                AssertEqual("quarantined_blocked", (string?)metadata["status"], "quarantine status");
                AssertEqual(false, (bool?)metadata["importEligible"], "quarantine importEligible");
                foreach (var expectedCode in expectedCodes)
                {
                    AssertJsonContainsIssueCode(metadata, expectedCode);
                }
            });
    }

    private static IReadOnlyList<RefusalCase> BuildRollbackCases()
        =>
        [
            new(
                "rollback outside UEFN content refused",
                fixture =>
                {
                    var manifest = CreateRollbackManifest(
                        fixture,
                        Path.Combine(fixture.Root, "OutsideContent", "Asset.uasset"),
                        existedBefore: false,
                        snapshotFile: null);
                    return ["rollback", "--manifest", manifest];
                },
                1,
                "Refusing rollback outside UEFN Content"),

            new(
                "rollback missing snapshot refused",
                fixture =>
                {
                    var dest = Path.Combine(fixture.UefnContentPath, "Locked", "Asset.uasset");
                    Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                    File.WriteAllText(dest, "current");
                    var manifest = CreateRollbackManifest(
                        fixture,
                        dest,
                        existedBefore: true,
                        snapshotFile: Path.Combine(fixture.Root, ".codexuefn", "rollback", "missing-snapshot.uasset"));
                    return ["rollback", "--manifest", manifest];
                },
                1,
                "Missing rollback snapshot"),

            new(
                "rollback locked target becomes pending",
                fixture =>
                {
                    var dest = Path.Combine(fixture.UefnContentPath, "Locked", "Asset.uasset");
                    Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                    File.WriteAllText(dest, "current");
                    var lockPath = Path.Combine(fixture.Root, "lock-path.txt");
                    File.WriteAllText(lockPath, dest);
                    var manifest = CreateRollbackManifest(fixture, dest, existedBefore: false, snapshotFile: null);
                    var lockStream = new FileStream(dest, FileMode.Open, FileAccess.ReadWrite, FileShare.None);
                    fixtureLocks.Add(fixture.Root, lockStream);
                    return ["rollback", "--manifest", manifest];
                },
                2,
                "Rollback is pending",
                (fixture, _) =>
                {
                    if (fixtureLocks.Remove(fixture.Root, out var stream))
                    {
                        stream.Dispose();
                    }
                    var manifest = Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "rollback"), "rollback.json", SearchOption.AllDirectories).Single();
                    var json = ReadJsonObject(manifest);
                    AssertTrue(json["pendingFailures"] is JsonArray { Count: > 0 }, "rollback manifest should record pending failures.");
                })
        ];

    private static readonly Dictionary<string, FileStream> fixtureLocks = new(StringComparer.OrdinalIgnoreCase);

    private static void MutatePacket(string packetPath, Action<JsonObject> mutate, bool refreshPacketHash, bool refreshApprovedHash = false)
    {
        var packet = ReadJsonObject(packetPath);
        mutate(packet);
        if (refreshPacketHash)
        {
            packet["packetHash"] = PacketHash(packet);
        }
        if (refreshApprovedHash && packet["approval"] is JsonObject approval)
        {
            approval["approvedPacketHash"] = (string?)packet["packetHash"];
        }
        SaveJson(packetPath, packet);
    }

    private static void RequireOverwriteDecision(JsonObject packet, string requestPolicy)
    {
        packet["request"]!["conflict_policy"] = requestPolicy;
        var plan = Plan(packet);
        plan["status"] = "overwrite_decision_required";
        plan["ready"] = false;
        plan["approval_blocked_reason"] = "overwrite_decision_required";
        plan["overwrite_decision"] = new JsonObject
        {
            ["status"] = "required",
            ["required"] = true,
            ["conflictCount"] = 1,
            ["requestedConflictPolicy"] = requestPolicy,
            ["effectiveConflictPolicy"] = null
        };
    }

    private static void SetPlanProvenanceGateFailed(JsonObject packet, string code, string message)
    {
        Plan(packet)["provenance_gate"] = new JsonObject
        {
            ["status"] = "failed",
            ["issues"] = new JsonArray
            {
                new JsonObject
                {
                    ["severity"] = "error",
                    ["code"] = code,
                    ["message"] = message,
                    ["package"] = "/Game/Fixture/SM_Test"
                }
            }
        };
    }

    private static void AddAndChangeHostProvenanceRecord(JsonObject packet)
    {
        var recordPath = Path.Combine(Path.GetDirectoryName((string?)FirstHostEvidenceFile(packet)["sourceFile"] ?? "")!, "provenance.json");
        File.WriteAllText(recordPath, "{\"stable\":true}");
        var hostFile = FirstHostEvidenceFile(packet);
        hostFile["requiresExternalProvenance"] = true;
        hostFile["provenanceRecordPath"] = recordPath;
        hostFile["provenanceRecordExists"] = true;
        hostFile["provenanceRecordSha256"] = Sha256File(recordPath);
    }

    private static void CreateProvenanceRecord(FixtureWorkspace fixture, string packageName, Action<JsonObject> mutate)
    {
        var sourceFile = CreateDownload(fixture, SanitizePackagePart(packageName) + ".png", [0x89, 0x50, 0x4e, 0x47]);
        var sourceHash = Sha256File(sourceFile);
        var recordPath = Path.Combine(fixture.Root, ".codexuefn", "provenance", Sha256Text(packageName.Trim().ToLowerInvariant()) + ".json");
        Directory.CreateDirectory(Path.GetDirectoryName(recordPath)!);
        var record = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["recordType"] = "imported_asset_provenance",
            ["package"] = packageName,
            ["quarantineId"] = sourceHash,
            ["sourceFile"] = sourceFile,
            ["sourceFileSha256"] = sourceHash,
            ["provenanceRecordPath"] = recordPath,
            ["quarantineMetadata"] = new JsonObject
            {
                ["schemaVersion"] = "1.1.0",
                ["quarantineId"] = sourceHash,
                ["sha256"] = sourceHash,
                ["sourceKnown"] = true,
                ["licenseKnown"] = true,
                ["importEligible"] = true,
                ["riskSeverity"] = "passed",
                ["dependencyInformation"] = new JsonObject
                {
                    ["blockingIssueCount"] = 0,
                    ["sidecarFiles"] = new JsonArray()
                }
            },
            ["importSettings"] = new JsonObject
            {
                ["destination_path"] = "/Game/Imported"
            }
        };
        mutate(record);
        SaveJson(recordPath, record);
    }

    private static string CreateRollbackManifest(FixtureWorkspace fixture, string destinationFile, bool existedBefore, string? snapshotFile)
    {
        var manifestPath = Path.Combine(fixture.Root, ".codexuefn", "rollback", Guid.NewGuid().ToString("N"), "rollback.json");
        Directory.CreateDirectory(Path.GetDirectoryName(manifestPath)!);
        var manifest = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["packetId"] = "safety-fixture",
            ["createdUtc"] = "2026-01-01T00:00:00.0000000Z",
            ["uefnContentPath"] = fixture.UefnContentPath,
            ["entries"] = new JsonArray
            {
                new JsonObject
                {
                    ["destinationFile"] = destinationFile,
                    ["existedBefore"] = existedBefore,
                    ["snapshotFile"] = snapshotFile,
                    ["sha256Before"] = snapshotFile is not null && File.Exists(snapshotFile) ? Sha256File(snapshotFile) : null
                }
            }
        };
        SaveJson(manifestPath, manifest);
        return manifestPath;
    }

    private static JsonObject LatestPacket(FixtureWorkspace fixture)
    {
        var packetPath = Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "packets"), "*.json")
            .OrderByDescending(File.GetLastWriteTimeUtc)
            .First();
        return ReadJsonObject(packetPath);
    }

    private static void AssertLatestPlanIssueCode(FixtureWorkspace fixture, string code)
    {
        var packet = LatestPacket(fixture);
        AssertEqual("failed", (string?)Plan(packet)["provenance_gate"]?["status"], "provenance gate status");
        AssertEqual("blocked", (string?)Plan(packet)["status"], "plan status");
        AssertJsonContainsIssueCode(Plan(packet)["provenance_gate"]!.AsObject(), code);
    }

    private static void AssertLatestImportPreflightReportFailed(FixtureWorkspace fixture)
    {
        var report = Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "ImportAssetsPreflight-*.json")
            .OrderByDescending(File.GetLastWriteTimeUtc)
            .First();
        var json = ReadJsonObject(report);
        AssertEqual("failed", (string?)json["status"], "import preflight status");
        AssertJsonContainsIssueCode(json, "quarantine.import_preflight_blocked");
    }

    private static void AssertJsonContainsIssueCode(JsonObject json, string code)
    {
        if (!ContainsIssueCode(json, code))
        {
            throw new InvalidOperationException($"Expected issue code '{code}' in {json.ToJsonString(JsonOptions)}.");
        }
    }

    private static bool ContainsIssueCode(JsonNode? node, string code)
    {
        switch (node)
        {
            case JsonObject obj:
                if (string.Equals((string?)obj["code"], code, StringComparison.Ordinal))
                {
                    return true;
                }
                return obj.Any(item => ContainsIssueCode(item.Value, code));
            case JsonArray array:
                return array.Any(item => ContainsIssueCode(item, code));
            default:
                return false;
        }
    }

    private static string QuarantineMetadataPathForFile(FixtureWorkspace fixture, string file)
        => Path.Combine(fixture.Root, ".codexuefn", "quarantine", Sha256File(file), "metadata.json");

    private static string CreateDownload(FixtureWorkspace fixture, string name, byte[] bytes)
    {
        var file = Path.Combine(fixture.Root, "downloads", name);
        Directory.CreateDirectory(Path.GetDirectoryName(file)!);
        File.WriteAllBytes(file, bytes);
        return file;
    }

    private static JsonObject ReadJsonObject(string path)
        => JsonNode.Parse(File.ReadAllText(path))?.AsObject()
            ?? throw new InvalidOperationException($"Expected JSON object: {path}");

    private static void SaveJson(string path, JsonObject json)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllText(path, json.ToJsonString(JsonOptions));
    }

    private static JsonObject Plan(JsonObject packet)
        => packet["plan"]?.AsObject() ?? throw new InvalidOperationException("Packet missing plan.");

    private static JsonObject FirstHostEvidenceFile(JsonObject packet)
        => ((packet["hostEvidence"]?["files"] as JsonArray) ?? []).OfType<JsonObject>().First();

    private static string PacketHash(JsonObject packet)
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
        => Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(text))).ToLowerInvariant();

    private static string SanitizePackagePart(string value)
    {
        var cleaned = new string(value.Split('/', StringSplitOptions.RemoveEmptyEntries).LastOrDefault("Asset")
            .Select(ch => char.IsLetterOrDigit(ch) || ch == '_' ? ch : '_')
            .ToArray());
        return string.IsNullOrWhiteSpace(cleaned) ? "Asset" : cleaned;
    }

    private static void AssertOutputContains(ProcessResult result, string expected)
    {
        var combined = result.StandardOutput + "\n" + result.StandardError;
        if (!combined.Contains(expected, StringComparison.OrdinalIgnoreCase))
        {
            throw new InvalidOperationException($"Expected output to contain '{expected}'.");
        }
    }

    private static void AssertEqual<T>(T expected, T actual, string label)
    {
        if (!EqualityComparer<T>.Default.Equals(expected, actual))
        {
            throw new InvalidOperationException($"Expected {label} '{expected}', got '{actual}'.");
        }
    }

    private static void AssertTrue(bool condition, string message)
    {
        if (!condition)
        {
            throw new InvalidOperationException(message);
        }
    }

    private static string OneLine(string value)
        => value.Replace("\r", "", StringComparison.Ordinal).Replace("\n", " | ", StringComparison.Ordinal);
}
