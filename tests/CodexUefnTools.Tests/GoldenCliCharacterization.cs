using System.Diagnostics;
using System.Security.Cryptography;
using System.Text;
using System.Text.Encodings.Web;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;
using CodexUefnTools.Cli;

namespace CodexUefnTools.Tests;

internal static class GoldenCliCharacterization
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping,
        WriteIndented = true
    };

    private sealed record GoldenCase(
        string Command,
        Func<FixtureWorkspace, string[]> Args,
        string ExpectedHash,
        Action<FixtureWorkspace>? Arrange = null);

    internal sealed record ProcessResult(int ExitCode, string StandardOutput, string StandardError);

    public static void CoversCommandDispatch()
    {
        var cases = BuildCases();
        AssertDispatchCoverage(cases);

        var failures = new List<string>();
        foreach (var testCase in cases)
        {
            using var fixture = FixtureWorkspace.Create(testCase.Command);
            testCase.Arrange?.Invoke(fixture);
            var before = SnapshotFiles(fixture.Root);
            var result = RunCli(fixture, testCase.Args(fixture));
            var snapshot = BuildNormalizedSnapshot(testCase.Command, fixture, result, before);
            var actualHash = Sha256Text(snapshot);
            if (Environment.GetEnvironmentVariable("CODEX_GOLDEN_DUMP") is string dumpRoot
                && !string.IsNullOrWhiteSpace(dumpRoot))
            {
                Directory.CreateDirectory(dumpRoot);
                File.WriteAllText(Path.Combine(dumpRoot, $"{testCase.Command}.json"), snapshot);
            }

            if (!string.Equals(testCase.ExpectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
            {
                failures.Add($"{testCase.Command}: expected {testCase.ExpectedHash}, actual {actualHash}");
            }
        }

        if (failures.Count > 0)
        {
            throw new InvalidOperationException("Golden CLI characterization mismatch:\n" + string.Join("\n", failures));
        }
    }

    private static IReadOnlyList<GoldenCase> BuildCases()
        =>
        [
            Case("discover", f => ["discover"]),
            Case("init", f => ["init", "--sandbox", f.SandboxProject, "--uefn", f.UefnProject, "--editor-cmd", f.FakeEditorExe]),
            Case("prepare-uefn-bridge", f => ["prepare-uefn-bridge"]),
            Case("uefn-bridge-command", f => ["uefn-bridge-command", "--json"]),
            Case("uefn-readiness", f => ["uefn-readiness", "--json"]),
            Case("uefn-python-mode", f => ["uefn-python-mode", "--json", "--dry-run"]),
            Case("crash-status", f => ["crash-status"]),
            Case("builddoc-audit", f => ["builddoc-audit", "--json"]),
            Case("ue5-production-audit", f => ["ue5-production-audit", "--json"]),
            Case("uefn-export-audit", f => ["uefn-export-audit", "--packet", "all-exported-current-hash-backed", "--json"]),
            Case("ue5-set-project", f => ["ue5-set-project", "--project", f.SandboxProject]),
            Case("ue5-command-bridge", f => ["ue5-command-bridge", "--project", f.SandboxProject, "--command", "capability", "--arg=--timeout-seconds", "--arg", "5", "--no-launch", "--json"]),
            Case("ue5-editor-inspect", f => ["ue5-editor-inspect", "--asset", "/Game/Fixture/SM_Test", "--no-remote", "--no-launch", "--json", "--timeout-seconds", "1"]),
            Case("archive-crashes", f => ["archive-crashes", "--dry-run"]),
            Case("restore-crashes", f => ["restore-crashes", "--manifest", f.CreateCrashArchiveManifest(), "--dry-run"]),
            Case("install-plugin", f => ["install-plugin"]),
            Case("build-plugin", f => ["build-plugin"]),
            Case("capability", f => ["capability", "--timeout-seconds", "5"]),
            Case("validate", f => ["validate", "--asset", "/Game/Fixture/SM_Test", "--timeout-seconds", "5"]),
            Case("observe", f => ["observe", "--asset", "/Game/Fixture/SM_Test", "--timeout-seconds", "5"]),
            Case("import", f => ["import", "--file", f.CreateImportEligibleQuarantine(), "--dest", "/Game/Imported", "--timeout-seconds", "5"]),
            Case("author-static-mesh", f => ["author-static-mesh", "--path", "/Game/Generated/SM_Test", "--timeout-seconds", "5"]),
            Case("author-vehicle-skeletal-mesh", f => ["author-vehicle-skeletal-mesh", "--path", "/Game/Generated/SK_Vehicle", "--timeout-seconds", "5"]),
            Case("author-vehicle-showcase-blueprint", f =>
            [
                "author-vehicle-showcase-blueprint",
                "--path", "/Game/Generated/BP_Showcase",
                "--skeletal-mesh", "/Game/Generated/SK_Vehicle",
                "--paint-material", "/Game/Generated/M_Paint",
                "--tire-material", "/Game/Generated/M_Tire",
                "--hub-material", "/Game/Generated/M_Hub",
                "--trim-material", "/Game/Generated/M_Trim",
                "--niagara-system", "/Game/Generated/NS_Trail",
                "--control-rig", "/Game/Generated/CR_Vehicle",
                "--engine-sound", "/Game/Generated/SW_Engine",
                "--acceleration-sound", "/Game/Generated/SW_Accel",
                "--brake-sound", "/Game/Generated/SW_Brake",
                "--hard-turn-sound", "/Game/Generated/SW_Turn",
                "--timeout-seconds", "5"
            ]),
            Case("author-production-material", f => ["author-production-material", "--path", "/Game/Generated/M_Production", "--no-remote", "--no-launch", "--json", "--timeout-seconds", "1"]),
            Case("author-skeleton-edit", f => ["author-skeleton-edit", "--source", "/Game/Generated/SK_Source", "--path", "/Game/Generated/SK_Target", "--no-remote", "--no-launch", "--json", "--timeout-seconds", "1"]),
            Case("author-bone-edit", f => ["author-bone-edit", "--source", "/Game/Generated/SK_Source", "--path", "/Game/Generated/SK_Target", "--no-remote", "--no-launch", "--json", "--timeout-seconds", "1"]),
            Case("author-material", f => ["author-material", "--path", "/Game/Generated/M_Test", "--timeout-seconds", "5"]),
            Case("author-material-function", f => ["author-material-function", "--path", "/Game/Generated/MF_Test", "--runtime", "commandlet"]),
            Case("author-material-instance", f => ["author-material-instance", "--path", "/Game/Generated/MI_Test", "--parent", "/Game/Generated/M_Test", "--timeout-seconds", "5"]),
            Case("author-widget", f => ["author-widget", "--path", "/Game/Generated/WBP_Test", "--timeout-seconds", "5"]),
            Case("author-niagara", f => ["author-niagara", "--path", "/Game/Generated/NS_Test", "--timeout-seconds", "5"]),
            Case("author-niagara-system", f => ["author-niagara-system", "--path", "/Game/Generated/NS_Test", "--timeout-seconds", "5"]),
            Case("author-control-rig", f => ["author-control-rig", "--path", "/Game/Generated/CR_Test", "--timeout-seconds", "5"]),
            Case("repair-static-mesh", f => ["repair-static-mesh", "--asset", "/Game/Generated/SM_Test", "--add-box-collision", "--timeout-seconds", "5"]),
            Case("repair-texture", f => ["repair-texture", "--asset", "/Game/Generated/T_Test", "--normal-map", "--timeout-seconds", "5"]),
            Case("repair-audio", f => ["repair-audio", "--asset", "/Game/Generated/SW_Test", "--looping", "true", "--timeout-seconds", "5"]),
            Case("plan", f => ["plan", "--asset", "/Game/Fixture/SM_Test", "--timeout-seconds", "5"]),
            Case("approve", f => ["approve", "--packet", f.CreateApprovalPacket(approved: false)]),
            Case("export", f => ["export", "--packet", f.CreateApprovalPacket(approved: true), "--timeout-seconds", "5"]),
            Case("verify-uefn", f => ["verify-uefn", "--asset", "/Game/Fixture/SM_Test", "--runtime", "staging-integrity", "--timeout-seconds", "1"]),
            Case("rollback", f => ["rollback", "--manifest", f.CreateRollbackManifest()]),
            Case("quarantine", f => ["quarantine", "add", "--file", f.CreateDownloadedAsset(), "--source-url", "https://example.test/fixture.png", "--license", "CC0-1.0", "--attribution", "Codex fixture"])
        ];

    private static GoldenCase Case(string command, Func<FixtureWorkspace, string[]> args)
        => new(command, args, ExpectedHashes.TryGetValue(command, out var hash) ? hash : "missing");

    private static readonly Dictionary<string, string> ExpectedHashes = new(StringComparer.Ordinal)
    {
        ["discover"] = "06cf9fb0b05ea84a04f81b12965db67e190c63ab81f7ffc325a072406f39d09d",
        ["init"] = "4f9bbf2b89e9d568cc55cc446b2607609872776359657441a0fff231fbd8c2c8",
        ["prepare-uefn-bridge"] = "78daea70152cc9c14346e7eface2a70385b6dae55bbd64c3ce837e1c24aa80e6",
        ["uefn-bridge-command"] = "788332e87773673a5eb363e5dad899bb2bce36762c9546a0efa2cf2b28932b88",
        ["uefn-readiness"] = "e559ed673eac27ad1bbeb6f278123caca8b594cee8330254f8a37e96486f33ec",
        ["uefn-python-mode"] = "d4652370aa94279110775c9aa97b66c611c3f166c3653de5d291fb5b35fafa78",
        ["crash-status"] = "d7a9fb1609d8a052be5338ee0797696f58b63880cd0762daf5977f1b39bc7364",
        ["builddoc-audit"] = "8a69dbc01cac534e5dc8a4447f17a3b37a8b1a3c20e48ce923015d967e07080e",
        ["ue5-production-audit"] = "e2b7bedc500ecce6de95e15fdf6b60655a3d9e6e8b21b56fcff2175ed9ed9a06",
        ["uefn-export-audit"] = "e719d2e052b5ce2d13615db5a8d6e91c311f527e966e9ba6c30601536b386458",
        ["ue5-set-project"] = "0621738746a3d478309391c4ba4e61e1519fbe094b3cdc743e8398c52ed52657",
        ["ue5-command-bridge"] = "e8f79d0a4f48fa48582d2ffb5d61eecda00f35dc2412320bd9fc610d30715e91",
        ["ue5-editor-inspect"] = "467a2f9884d26fc23aa729dbd9cfd38351315325649fab38e1663f3ed61653e2",
        ["archive-crashes"] = "0d148a55f0c28c8cde555d4e9224f3514712ed68bba02aff9330d324deae914b",
        ["restore-crashes"] = "6eddb4feed2728221ca1c44123d3c95b34dc28c935c03861bfdc4e8af8e272bb",
        ["install-plugin"] = "16b3223e2e2416ea8f4a851c30833bcade6dfe6d90c91bd8f3e5e26f48f92772",
        ["build-plugin"] = "4b79ac0fab4fb70ab5674b9ec49eec5f1fe6e9bf5a3c419d256f17691d5e49e5",
        ["capability"] = "f83020ea615a9974f4ba9ff06859d21cbc3960abe42c79b922d6b5db1ffdc5fd",
        ["validate"] = "6e0feaa47f7534950cc263e70df19060e4a728a056e29b464c1e232a82aee7fc",
        ["observe"] = "1afebc9521aae0abe3d32c550002c8937b2cfa5ff0ca299f76487910627f64d7",
        ["import"] = "da0d5ee53580f43b6e53607c2362034668da9e86640ea23f473cdd8ed6f015dc",
        ["author-static-mesh"] = "cd10b6cfc40e2d1c758fd9ba4fbc81746b8f4e1075012ef7769a13d76ecadd9e",
        ["author-vehicle-skeletal-mesh"] = "8c480777f891f73ec69cf7aa23d8e7332791ad1d3076fc60d58d2dd194bfd1a4",
        ["author-vehicle-showcase-blueprint"] = "887a153b3bae614cfb92e20a438c305ca54454da07abe82eaa4e54ad3a302b7f",
        ["author-production-material"] = "14504476b193a7f42facdee68d4e656afad90ae67f737aa44ef10ec40a6e2581",
        ["author-skeleton-edit"] = "290f60306b8828ffe49e9c7847284cd96a1c2d44a2fe03887a84385e89d2568a",
        ["author-bone-edit"] = "1d6625b0e2e9ea9b0e4e548505de551b756207e2bb3267af3ecf559a3ec6286e",
        ["author-material"] = "54d1b5492dfe6795e7228d7cc22dcd9c22d14abf6ac70445d60e55d3eeb6ff59",
        ["author-material-function"] = "df49287c0558c687c6c1472c74c34192f4d4d7c860b17e253ddca0e37aa3d109",
        ["author-material-instance"] = "31822077208258c5a838682badd85505031632db331ba86b01c06f916230b696",
        ["author-widget"] = "c91ca10554523838d90c75dddf5b174557e7d362edaccc2a810bee10f4a5dc80",
        ["author-niagara"] = "c59271bfe211aa60edfd4aa99717b74f63d03e63c57ebbc1ff567bbcf9bd1759",
        ["author-niagara-system"] = "27e5cf77f65ef539c8e5dc0aecce93e5b1402239d184e7b9160e3a4f3002702c",
        ["author-control-rig"] = "0af0376d53786f8caa6d324138c362de937f4979a998e25e10bc764cf3726d1a",
        ["repair-static-mesh"] = "fa90cb7f2d392f149ba8050f320039aedc23b47f2a8f87b04642aa0af9fa78e3",
        ["repair-texture"] = "97352cfefd1009b969fa1f5fe79c97aa9bbfb598b0bd1403d677b70d6daa16ce",
        ["repair-audio"] = "cc5284852ac2d4a122d8eeb7ca8eba2e014ba496c37f4d59a1fd709b54640ab8",
        ["plan"] = "75869eeb7ff5b68ae65839572df472f1883b27bd7ebaa16b9d754bde3a330728",
        ["approve"] = "b57f89d9c78a8f6056d78bd481f756966e84dc04d1b9d292ba7119b27417afe6",
        ["export"] = "2d066d2c6b1512cdf4a89b66f399ac44a99375b1b6a3784812d147fbed591db3",
        ["verify-uefn"] = "7292c6e350c2debcd73355869a6cd19e8d0584a8cdc9a6c489edf3e4500f88ba",
        ["rollback"] = "e5d27651c1ddc1d48725f78c1400ce669c3ed69a92fa438e17bbd9176e7cbd4a",
        ["quarantine"] = "6375bdad9305fb515745f4bc2eee7f2945b20406b6b0307b9d7e679e74840e4d"
    };

    private static void AssertDispatchCoverage(IReadOnlyList<GoldenCase> cases)
    {
        var covered = cases.Select(testCase => testCase.Command).ToHashSet(StringComparer.Ordinal);
        var source = File.ReadAllText(Path.Combine(FindRepoRoot(), "src", "CodexUefnTools.Cli", "Program.cs"));
        var switchStart = source.IndexOf("return command switch", StringComparison.Ordinal);
        var switchEnd = source.IndexOf("_ => Fail", switchStart, StringComparison.Ordinal);
        if (switchStart < 0 || switchEnd < 0)
        {
            throw new InvalidOperationException("Could not locate command dispatch switch.");
        }

        var switchBody = source[switchStart..switchEnd];
        var dispatched = new HashSet<string>(StringComparer.Ordinal);
        foreach (var line in switchBody.Split('\n'))
        {
            var arrowIndex = line.IndexOf("=>", StringComparison.Ordinal);
            if (arrowIndex < 0)
            {
                continue;
            }

            var armPattern = line[..arrowIndex];
            foreach (Match match in Regex.Matches(armPattern, "\"([^\"]+)\""))
            {
                dispatched.Add(match.Groups[1].Value);
            }
        }

        var missing = dispatched.Except(covered, StringComparer.Ordinal).OrderBy(value => value, StringComparer.Ordinal).ToArray();
        var extra = covered.Except(dispatched, StringComparer.Ordinal).OrderBy(value => value, StringComparer.Ordinal).ToArray();
        if (missing.Length > 0 || extra.Length > 0)
        {
            throw new InvalidOperationException(
                $"Golden command coverage mismatch. Missing: {string.Join(", ", missing)}. Extra: {string.Join(", ", extra)}.");
        }
    }

    internal static ProcessResult RunCli(FixtureWorkspace fixture, string[] args)
    {
        var psi = fixture.CliProcessStartInfo();
        foreach (var arg in args)
        {
            psi.ArgumentList.Add(arg);
        }

        using var process = Process.Start(psi) ?? throw new InvalidOperationException("Failed to start CLI fixture.");
        var stdout = new StringBuilder();
        var stderr = new StringBuilder();
        process.OutputDataReceived += (_, e) => { if (e.Data is not null) stdout.AppendLine(e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data is not null) stderr.AppendLine(e.Data); };
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        if (!process.WaitForExit(TimeSpan.FromSeconds(45)))
        {
            process.Kill(entireProcessTree: true);
            throw new TimeoutException($"CLI fixture timed out for {string.Join(" ", args)}.");
        }
        process.WaitForExit();
        return new ProcessResult(process.ExitCode, stdout.ToString(), stderr.ToString());
    }

    private static string BuildNormalizedSnapshot(string command, FixtureWorkspace fixture, ProcessResult result, IReadOnlyDictionary<string, string> before)
    {
        var stdout = NormalizeStdoutForCommand(command, result.StandardOutput);

        var snapshot = new JsonObject
        {
            ["command"] = command,
            ["exitCode"] = result.ExitCode,
            ["stdout"] = fixture.Normalize(stdout),
            ["stderr"] = fixture.Normalize(result.StandardError),
            ["artifacts"] = new JsonArray(ChangedTextArtifacts(command, fixture, before).Select(artifact => artifact).ToArray())
        };
        return snapshot.ToJsonString(JsonOptions);
    }

    private static string NormalizeStdoutForCommand(string command, string stdout)
        => command switch
        {
            "discover" => NormalizeDiscoverStdout(stdout),
            "builddoc-audit" or "ue5-production-audit" or "uefn-export-audit" => SummarizeAuditOutput(stdout),
            _ => stdout
        };

    private static string NormalizeDiscoverStdout(string stdout)
    {
        try
        {
            var parsed = JsonNode.Parse(stdout)?.AsObject();
            if (parsed is null)
            {
                return stdout;
            }

            foreach (var key in new[] { "unrealEditorCmd", "unrealProjects", "uefnProjects" })
            {
                if (parsed[key] is JsonArray)
                {
                    parsed[key] = new JsonArray("<DISCOVERED_PATHS>");
                }
            }

            if (parsed["epicManifests"] is JsonArray)
            {
                parsed["epicManifests"] = new JsonArray("<EPIC_MANIFESTS>");
            }

            return parsed.ToJsonString(JsonOptions);
        }
        catch (JsonException)
        {
            return stdout;
        }
    }

    private static JsonObject[] ChangedTextArtifacts(string command, FixtureWorkspace fixture, IReadOnlyDictionary<string, string> before)
    {
        var files = Directory.EnumerateFiles(fixture.Root, "*", SearchOption.AllDirectories)
            .Where(fixture.IsTrackableArtifact)
            .OrderBy(path => fixture.RelativePath(path), StringComparer.Ordinal)
            .ToArray();

        var artifacts = new List<JsonObject>();
        foreach (var file in files)
        {
            var hash = Sha256File(file);
            if (before.TryGetValue(file, out var previousHash) && string.Equals(previousHash, hash, StringComparison.Ordinal))
            {
                continue;
            }

            var text = File.ReadAllText(file, Encoding.UTF8);
            var relativePath = fixture.RelativePath(file);
            artifacts.Add(new JsonObject
            {
                ["path"] = fixture.Normalize(relativePath),
                ["content"] = fixture.Normalize(NormalizeArtifactContent(command, relativePath, text))
            });
        }

        return artifacts.ToArray();
    }

    private static string NormalizeArtifactContent(string command, string relativePath, string text)
        => command switch
        {
            "builddoc-audit" or "ue5-production-audit" or "uefn-export-audit" => SummarizeAuditOutput(text),
            "plan" => SummarizePlanArtifact(relativePath, text),
            _ => NormalizeJsonIfPossible(text)
        };

    private static string SummarizeAuditOutput(string text)
    {
        var parsed = TryParseJsonObjectFromText(text);
        if (parsed is null)
        {
            return NormalizeJsonIfPossible(text);
        }

        var summary = new JsonObject();
        AddClonedProperties(summary, parsed,
            "schema_version",
            "mode",
            "status",
            "completion_ready",
            "production_ready",
            "production_ready_scope",
            "proves_uefn_ingestion",
            "source",
            "summary",
            "non_passed_requirement_ids",
            "completion_blocking_requirement_ids",
            "documented_limit_requirement_ids",
            "missing_evidence_requirement_ids",
            "json_status_failure_requirement_ids",
            "packet_selectors",
            "packet_selection",
            "allow_skipped_conflicts");

        if (parsed["requirements"] is JsonArray requirements)
        {
            summary["requirements"] = SummarizeRequirements(requirements);
        }

        if (parsed["issues"] is JsonArray issues)
        {
            summary["issues"] = SummarizeIssues(issues);
        }

        if (parsed["config_checks"] is JsonArray configChecks)
        {
            summary["config_checks"] = SummarizeConfigChecks(configChecks);
        }

        return summary.ToJsonString(JsonOptions);
    }

    private static string SummarizePlanArtifact(string relativePath, string text)
    {
        if (relativePath.EndsWith(".py", StringComparison.OrdinalIgnoreCase))
        {
            return new JsonObject
            {
                ["kind"] = PlanArtifactKind(relativePath),
                ["content"] = "<PYTHON_SCRIPT>"
            }.ToJsonString(JsonOptions);
        }

        if (relativePath.EndsWith("pending_request.txt", StringComparison.OrdinalIgnoreCase))
        {
            return new JsonObject
            {
                ["kind"] = PlanArtifactKind(relativePath),
                ["content"] = "<PENDING_REQUEST_POINTER>"
            }.ToJsonString(JsonOptions);
        }

        var parsed = TryParseJsonObjectFromText(text);
        if (parsed is null)
        {
            return NormalizeJsonIfPossible(text);
        }

        var summary = new JsonObject
        {
            ["kind"] = PlanArtifactKind(relativePath)
        };
        AddClonedProperties(summary, parsed,
            "schemaVersion",
            "schema_version",
            "mode",
            "status",
            "command",
            "ready",
            "origin",
            "backendDispatchExitCode",
            "backendDispatchAttempted",
            "readinessStatus",
            "provesLoadedProjectIdentity",
            "provesEventBasedReadiness",
            "provesBackendDispatch",
            "publish_ready",
            "publish_status");

        if (parsed["request"] is JsonObject request)
        {
            summary["request"] = SummarizeRequest(request);
        }

        if (parsed["plan"] is JsonObject plan)
        {
            summary["plan"] = SummarizePlanReport(plan);
        }
        else if (parsed["mode"]?.GetValue<string>() == "plan_export")
        {
            summary["plan"] = SummarizePlanReport(parsed);
        }

        if (parsed["hostEvidence"] is JsonObject hostEvidence)
        {
            summary["host_evidence_file_count"] = CountArray(hostEvidence["files"]);
        }

        AddNestedProperty(summary, parsed, "validation", "status", "validation_status");
        AddNestedProperty(summary, parsed, "provenance_gate", "status", "provenance_gate_status");
        AddNestedProperty(summary, parsed, "uefn_project_verification", "status", "uefn_project_verification_status");
        AddNestedProperty(summary, parsed, "uefn_publish_validation", "status", "uefn_publish_validation_status");
        AddNestedProperty(summary, parsed, "overwrite_decision", "status", "overwrite_decision_status");
        AddNestedProperty(summary, parsed, "backendRuntimePolicy", "runtimeKind", "backend_runtime_kind");
        AddNestedProperty(summary, parsed, "readinessReport", "status", "readiness_report_status");

        if (parsed["bridgeReadyEvent"] is JsonObject)
        {
            AddNestedProperty(summary, parsed, "bridgeReadyEvent", "status", "bridge_ready_event_status");
            AddNestedProperty(summary, parsed, "bridgeReadyEvent", "source", "bridge_ready_event_source");
        }

        if (parsed["hostDispatch"] is JsonObject hostDispatch)
        {
            AddNestedProperty(summary, hostDispatch, "visibleEditorLaunch", "status", "visible_editor_launch_status");
            summary["running_editor_process_count"] = CountArray(hostDispatch["runningEditorProcessesBeforeLaunch"]);
        }

        summary["top_level_keys"] = new JsonArray(parsed.Select(pair => JsonValue.Create(pair.Key)!).ToArray());
        return summary.ToJsonString(JsonOptions);
    }

    private static JsonObject SummarizeRequest(JsonObject request)
    {
        var summary = new JsonObject();
        AddClonedProperties(summary, request, "schemaVersion", "schema_version", "conflict_policy", "conflict_policy_explicit");
        summary["asset_count"] = CountArray(request["assets"]);
        return summary;
    }

    private static JsonObject SummarizePlanReport(JsonObject plan)
    {
        var summary = new JsonObject();
        AddClonedProperties(summary, plan, "mode", "status", "ready", "publish_ready", "publish_status");
        summary["package_file_count"] = CountArray(plan["package_files"]);
        summary["imported_asset_provenance_count"] = CountArray(plan["imported_asset_provenance"]);
        AddNestedProperty(summary, plan, "validation", "status", "validation_status");
        AddNestedProperty(summary, plan, "provenance_gate", "status", "provenance_gate_status");
        AddNestedProperty(summary, plan, "uefn_project_verification", "status", "uefn_project_verification_status");
        AddNestedProperty(summary, plan, "uefn_publish_validation", "status", "uefn_publish_validation_status");
        AddNestedProperty(summary, plan, "overwrite_decision", "status", "overwrite_decision_status");
        return summary;
    }

    private static JsonArray SummarizeRequirements(JsonArray requirements)
    {
        var summarized = new JsonArray();
        foreach (var node in requirements)
        {
            if (node is not JsonObject requirement)
            {
                continue;
            }

            var item = new JsonObject();
            AddClonedProperties(item, requirement,
                "id",
                "status",
                "declared_status",
                "completion_blocking",
                "missing_evidence_count",
                "json_status_failure_count");
            item["evidence_count"] = CountArray(requirement["evidence"]);
            item["issue_count"] = CountArray(requirement["issues"]);
            summarized.Add(item);
        }

        return summarized;
    }

    private static JsonArray SummarizeIssues(JsonArray issues)
    {
        var summarized = new JsonArray();
        foreach (var node in issues)
        {
            if (node is not JsonObject issue)
            {
                continue;
            }

            var item = new JsonObject();
            AddClonedProperties(item, issue, "severity", "category", "code");
            summarized.Add(item);
        }

        return summarized;
    }

    private static JsonArray SummarizeConfigChecks(JsonArray configChecks)
    {
        var summarized = new JsonArray();
        foreach (var node in configChecks)
        {
            if (node is not JsonObject check)
            {
                continue;
            }

            var item = new JsonObject();
            AddClonedProperties(item, check, "id", "kind", "exists");
            summarized.Add(item);
        }

        return summarized;
    }

    private static JsonObject? TryParseJsonObjectFromText(string text)
    {
        var normalized = text.Trim();
        var start = normalized.IndexOf('{');
        var end = normalized.LastIndexOf('}');
        if (start < 0 || end <= start)
        {
            return null;
        }

        try
        {
            return JsonNode.Parse(normalized[start..(end + 1)]) as JsonObject;
        }
        catch (JsonException)
        {
            return null;
        }
    }

    private static string PlanArtifactKind(string relativePath)
    {
        if (relativePath.Equals(".codexuefn/config.json", StringComparison.OrdinalIgnoreCase))
        {
            return "fixture_config";
        }

        if (relativePath.Contains("/packets/", StringComparison.OrdinalIgnoreCase))
        {
            return "approval_packet";
        }

        if (relativePath.Contains("/reports/PlanExport-", StringComparison.OrdinalIgnoreCase))
        {
            return "plan_report";
        }

        if (relativePath.Contains("/reports/Ue5BridgeDispatch-", StringComparison.OrdinalIgnoreCase))
        {
            return "bridge_dispatch_report";
        }

        if (relativePath.Contains("/reports/Ue5BridgeReady-", StringComparison.OrdinalIgnoreCase))
        {
            return "bridge_ready_report";
        }

        if (relativePath.Contains("/requests/", StringComparison.OrdinalIgnoreCase))
        {
            return "bridge_request";
        }

        if (relativePath.Contains("/scripts/", StringComparison.OrdinalIgnoreCase))
        {
            return "bridge_script";
        }

        if (relativePath.EndsWith("DefaultEngine.ini", StringComparison.OrdinalIgnoreCase))
        {
            return "default_engine_ini";
        }

        if (relativePath.EndsWith("codex_ue5_editor_bridge.py", StringComparison.OrdinalIgnoreCase))
        {
            return "project_bridge_script";
        }

        if (relativePath.EndsWith("pending_request.txt", StringComparison.OrdinalIgnoreCase))
        {
            return "pending_request_pointer";
        }

        if (relativePath.EndsWith("status.json", StringComparison.OrdinalIgnoreCase))
        {
            return "bridge_status";
        }

        return "text_artifact";
    }

    private static void AddClonedProperties(JsonObject target, JsonObject source, params string[] keys)
    {
        foreach (var key in keys)
        {
            if (source.TryGetPropertyValue(key, out var value) && value is not null)
            {
                target[key] = value.DeepClone();
            }
        }
    }

    private static void AddNestedProperty(JsonObject target, JsonObject source, string parentKey, string childKey, string targetKey)
    {
        if (source[parentKey] is JsonObject parent
            && parent.TryGetPropertyValue(childKey, out var value)
            && value is not null)
        {
            target[targetKey] = value.DeepClone();
        }
    }

    private static int CountArray(JsonNode? node)
        => node is JsonArray array ? array.Count : 0;

    private static Dictionary<string, string> SnapshotFiles(string root)
    {
        using var fixture = FixtureWorkspace.ForSnapshot(root);
        return Directory.EnumerateFiles(root, "*", SearchOption.AllDirectories)
            .Where(fixture.IsTrackableArtifact)
            .ToDictionary(path => path, Sha256File, StringComparer.OrdinalIgnoreCase);
    }

    private static string NormalizeJsonIfPossible(string text)
    {
        try
        {
            return JsonNode.Parse(text)?.ToJsonString(JsonOptions) ?? text;
        }
        catch (JsonException)
        {
            return text;
        }
    }

    private static string FindRepoRoot()
    {
        var candidates = new[]
        {
            Directory.GetCurrentDirectory(),
            AppContext.BaseDirectory
        };

        foreach (var candidate in candidates)
        {
            var dir = new DirectoryInfo(candidate);
            while (dir is not null)
            {
                if (File.Exists(Path.Combine(dir.FullName, "BuildDoc.md"))
                    && File.Exists(Path.Combine(dir.FullName, "src", "CodexUefnTools.Cli", "Program.cs")))
                {
                    return dir.FullName;
                }
                dir = dir.Parent;
            }
        }

        throw new InvalidOperationException("Could not find repository root.");
    }

    private static string Sha256Text(string text)
        => Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(text))).ToLowerInvariant();

    private static string Sha256File(string path)
    {
        using var stream = File.OpenRead(path);
        return Convert.ToHexString(SHA256.HashData(stream)).ToLowerInvariant();
    }

    internal sealed class FixtureWorkspace : IDisposable
    {
        private readonly bool ownsDirectory;

        private FixtureWorkspace(string root, bool ownsDirectory)
        {
            Root = root;
            this.ownsDirectory = ownsDirectory;
            RepoRoot = FindRepoRoot();
            TestExe = ResolveTestExecutable();
        }

        public string Root { get; }

        public string RepoRoot { get; }

        public string TestExe { get; }

        public string ToolExe { get; private set; } = "";

        public bool ToolUsesDotnet { get; private set; }

        public string SandboxProject { get; private set; } = "";

        public string UefnProject { get; private set; } = "";

        public string UefnContentPath { get; private set; } = "";

        public string FixtureLocalAppData { get; private set; } = "";

        public string FakeEditorExe => TestExe;

        public static FixtureWorkspace Create(string command)
        {
            var root = Path.Combine(Path.GetTempPath(), "CodexUefnGolden", Sanitize(command) + "-" + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(root);
            var fixture = new FixtureWorkspace(root, ownsDirectory: true);
            fixture.Initialize();
            return fixture;
        }

        public static FixtureWorkspace ForSnapshot(string root)
            => new(root, ownsDirectory: false);

        public ProcessStartInfo CliProcessStartInfo()
        {
            var psi = ToolUsesDotnet
                ? new ProcessStartInfo("dotnet")
                : new ProcessStartInfo(ToolExe);
            if (ToolUsesDotnet)
            {
                psi.ArgumentList.Add(ToolExe);
            }

            psi.WorkingDirectory = Root;
            psi.UseShellExecute = false;
            psi.RedirectStandardOutput = true;
            psi.RedirectStandardError = true;
            psi.Environment["DOTNET_NOLOGO"] = "1";
            psi.Environment["CODEX_CRASH_STATUS_LOCALAPPDATA_ROOT"] = FixtureLocalAppData;
            return psi;
        }

        public string CreateDownloadedAsset()
        {
            var path = Path.Combine(Root, "downloads", "fixture.png");
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            File.WriteAllBytes(path, [0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x00]);
            return path;
        }

        public string CreateImportEligibleQuarantine()
        {
            var original = CreateDownloadedAsset();
            var hash = Sha256File(original);
            var quarantineDir = Path.Combine(Root, ".codexuefn", "quarantine", hash);
            Directory.CreateDirectory(quarantineDir);
            var stored = Path.Combine(quarantineDir, Path.GetFileName(original));
            File.Copy(original, stored, overwrite: true);
            var metadata = new JsonObject
            {
                ["schemaVersion"] = "1.1.0",
                ["quarantineId"] = hash,
                ["sha256"] = hash,
                ["originalFile"] = original,
                ["storedFile"] = stored,
                ["extension"] = ".png",
                ["supportedBySandboxImport"] = true,
                ["recommendedImportMethod"] = "FImageUtils::CreateTexture",
                ["sourceKnown"] = true,
                ["sourceUrl"] = "https://example.test/fixture.png",
                ["license"] = "CC0-1.0",
                ["licenseKnown"] = true,
                ["riskSeverity"] = "passed",
                ["importEligible"] = true,
                ["dependencyInformation"] = new JsonObject
                {
                    ["blockingIssueCount"] = 0,
                    ["sidecarFiles"] = new JsonArray()
                }
            };
            File.WriteAllText(Path.Combine(quarantineDir, "metadata.json"), metadata.ToJsonString(JsonOptions));
            return original;
        }

        public string CreateCrashArchiveManifest()
        {
            var manifestPath = Path.Combine(Root, ".codexuefn", "crash-archive", "fixture", "manifest.json");
            Directory.CreateDirectory(Path.GetDirectoryName(manifestPath)!);
            var manifest = new JsonObject
            {
                ["schema_version"] = "1.0.0",
                ["archive_id"] = "fixture",
                ["archive_root"] = Path.GetDirectoryName(manifestPath),
                ["archive_items"] = new JsonArray()
            };
            File.WriteAllText(manifestPath, manifest.ToJsonString(JsonOptions));
            return manifestPath;
        }

        public string CreateRollbackManifest()
        {
            var manifestPath = Path.Combine(Root, ".codexuefn", "rollback", "fixture", "rollback.json");
            Directory.CreateDirectory(Path.GetDirectoryName(manifestPath)!);
            var manifest = new JsonObject
            {
                ["schemaVersion"] = "1.0.0",
                ["packetId"] = "fixture",
                ["createdUtc"] = "2026-01-01T00:00:00.0000000Z",
                ["entries"] = new JsonArray()
            };
            File.WriteAllText(manifestPath, manifest.ToJsonString(JsonOptions));
            return manifestPath;
        }

        public string CreateApprovalPacket(bool approved)
        {
            var packetPath = Path.Combine(Root, ".codexuefn", "packets", "fixture-packet.json");
            Directory.CreateDirectory(Path.GetDirectoryName(packetPath)!);
            var sourceFile = Path.Combine(Root, ".codexuefn", "fake-packages", "SM_Test.uasset");
            Directory.CreateDirectory(Path.GetDirectoryName(sourceFile)!);
            File.WriteAllText(sourceFile, "fixture package");
            var sourceHash = Sha256File(sourceFile);
            var destinationFile = Path.Combine(UefnContentPath, "SM_Test.uasset");

            var packet = new JsonObject
            {
                ["schemaVersion"] = "1.0.0",
                ["packetId"] = "fixture-packet",
                ["createdUtc"] = "2026-01-01T00:00:00.0000000Z",
                ["request"] = new JsonObject
                {
                    ["schemaVersion"] = "1.0.0",
                    ["createdUtc"] = "2026-01-01T00:00:00.0000000Z",
                    ["assets"] = new JsonArray("/Game/Fixture/SM_Test"),
                    ["destination_content_path"] = UefnContentPath,
                    ["conflict_policy"] = "ask",
                    ["conflict_policy_explicit"] = false
                },
                ["planReportPath"] = Path.Combine(Root, ".codexuefn", "reports", "PlanExport-fixture.json"),
                ["plan"] = new JsonObject
                {
                    ["status"] = "ready_for_approval",
                    ["ready"] = true,
                    ["validation"] = new JsonObject
                    {
                        ["status"] = "passed",
                        ["ready"] = true,
                        ["error_count"] = 0,
                        ["waiver_required_count"] = 0,
                        ["unknown_is_pass"] = false
                    },
                    ["package_files"] = new JsonArray
                    {
                        new JsonObject
                        {
                            ["package"] = "/Game/Fixture/SM_Test",
                            ["source_file"] = sourceFile,
                            ["destination_file"] = destinationFile,
                            ["requires_external_provenance"] = false
                        }
                    },
                    ["provenance_gate"] = new JsonObject
                    {
                        ["status"] = "passed",
                        ["issues"] = new JsonArray()
                    },
                    ["uefn_publish_validation"] = new JsonObject
                    {
                        ["status"] = "out_of_scope"
                    },
                    ["overwrite_decision"] = new JsonObject
                    {
                        ["status"] = "not_required",
                        ["required"] = false,
                        ["conflictCount"] = 0,
                        ["effectiveConflictPolicy"] = "skip"
                    }
                },
                ["hostEvidence"] = new JsonObject
                {
                    ["generatedUtc"] = "2026-01-01T00:00:00.0000000Z",
                    ["uefnContentPath"] = UefnContentPath,
                    ["files"] = new JsonArray
                    {
                        new JsonObject
                        {
                            ["package"] = "/Game/Fixture/SM_Test",
                            ["sourceFile"] = sourceFile,
                            ["sourceExists"] = true,
                            ["sourceSha256"] = sourceHash,
                            ["sourceLastWriteUtc"] = File.GetLastWriteTimeUtc(sourceFile).ToString("O"),
                            ["destinationFile"] = destinationFile,
                            ["destinationInsideUefnContent"] = true,
                            ["destinationExists"] = false,
                            ["destinationSha256"] = null,
                            ["destinationLastWriteUtc"] = null,
                            ["requiresExternalProvenance"] = false,
                            ["provenanceRecordPath"] = null,
                            ["provenanceRecordExists"] = false,
                            ["provenanceRecordSha256"] = null,
                            ["quarantineId"] = null,
                            ["provenancePackage"] = null
                        }
                    }
                },
                ["approval"] = null
            };

            packet["packetHash"] = PacketHash(packet);
            if (approved)
            {
                packet["approval"] = new JsonObject
                {
                    ["approvedUtc"] = "2026-01-01T00:00:00.0000000Z",
                    ["approvedPacketHash"] = (string?)packet["packetHash"],
                    ["allowWaivers"] = false,
                    ["uefnPublishValidationAcknowledged"] = false,
                    ["overwriteDecision"] = new JsonObject
                    {
                        ["status"] = "not_required",
                        ["required"] = false,
                        ["decision"] = null,
                        ["effectiveConflictPolicy"] = "skip",
                        ["conflictCount"] = 0
                    },
                    ["expiresUtc"] = "2099-01-01T00:00:00.0000000Z",
                    ["approvedBy"] = "fixture"
                };
            }

            File.WriteAllText(packetPath, packet.ToJsonString(JsonOptions));
            return packetPath;
        }

        public bool IsTrackableArtifact(string path)
        {
            var full = Path.GetFullPath(path);
            if (!full.StartsWith(Path.GetFullPath(Root), StringComparison.OrdinalIgnoreCase))
            {
                return false;
            }

            var relative = RelativePath(full);
            if (relative.StartsWith(".tool/", StringComparison.Ordinal)
                || relative.Contains("/FakeUefnInstall/Engine/Binaries/ThirdParty/Python3/Win64/", StringComparison.Ordinal))
            {
                return false;
            }

            var extension = Path.GetExtension(full);
            return extension.Equals(".json", StringComparison.OrdinalIgnoreCase)
                || extension.Equals(".py", StringComparison.OrdinalIgnoreCase)
                || extension.Equals(".ini", StringComparison.OrdinalIgnoreCase)
                || extension.Equals(".uproject", StringComparison.OrdinalIgnoreCase)
                || extension.Equals(".uefnproject", StringComparison.OrdinalIgnoreCase)
                || extension.Equals(".uplugin", StringComparison.OrdinalIgnoreCase)
                || extension.Equals(".txt", StringComparison.OrdinalIgnoreCase);
        }

        public string RelativePath(string path)
            => Path.GetRelativePath(Root, path).Replace('\\', '/');

        public string Normalize(string text)
        {
            var result = text.Replace("\r\n", "\n", StringComparison.Ordinal);
            foreach (var (path, placeholder) in KnownPathReplacements())
            {
                result = ReplaceOrdinalIgnoreCase(result, path, placeholder);
                result = ReplaceOrdinalIgnoreCase(result, path.Replace("\\", "\\\\", StringComparison.Ordinal), placeholder);
                result = ReplaceOrdinalIgnoreCase(result, path.Replace('\\', '/'), placeholder);
            }

            result = Regex.Replace(result, @"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?\\u002[Bb]\d{2}:\d{2}", "<TIMESTAMP>");
            result = Regex.Replace(result, @"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?(?:Z|[+-]\d{2}:\d{2})", "<TIMESTAMP>");
            result = Regex.Replace(result, @"codex-backup-\d{14}", "codex-backup-<TIMESTAMP>");
            result = Regex.Replace(result, @"\d{14}-[a-f0-9]{9,32}", "<RUN_ID>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}", "<GUID>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"\b[0-9a-f]{64}\b", "<SHA256>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"\b[0-9a-f]{32}\b", "<HEX32>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"(""(?:processId|process_id)""\s*:\s*)\d+", "$1\"<PID>\"");
            result = Regex.Replace(result, @"(?<![A-Za-z0-9])[A-Za-z]:[\\/][^\n\r""']+", "<HOST_PATH>");
            result = result.Replace(Environment.UserName, "<USER>", StringComparison.OrdinalIgnoreCase);
            return result;
        }

        public void Dispose()
        {
            if (!ownsDirectory)
            {
                return;
            }

            try
            {
                Directory.Delete(Root, recursive: true);
            }
            catch
            {
                // Best effort cleanup for diagnostics-friendly tests.
            }
        }

        private void Initialize()
        {
            File.WriteAllText(Path.Combine(Root, "BuildDoc.md"), "# Fixture BuildDoc\n");
            InitializeFixtureLocalAppData();
            CopyCliToFixture();
            CreateFakeProjects();
            CreateFakePluginSource();
            SaveConfig();
        }

        private void InitializeFixtureLocalAppData()
        {
            FixtureLocalAppData = Path.Combine(Root, "FakeLocalAppData");
            Directory.CreateDirectory(FixtureLocalAppData);
        }

        private void CopyCliToFixture()
        {
            var sourceDir = Path.GetDirectoryName(typeof(CliOptions).Assembly.Location)!;
            var toolDir = Path.Combine(Root, ".tool");
            Directory.CreateDirectory(toolDir);
            foreach (var file in Directory.EnumerateFiles(sourceDir, "CodexUefnTools.Cli.*"))
            {
                File.Copy(file, Path.Combine(toolDir, Path.GetFileName(file)), overwrite: true);
            }
            var pythonSourceDir = Path.Combine(sourceDir, "Python");
            if (Directory.Exists(pythonSourceDir))
            {
                var pythonToolDir = Path.Combine(toolDir, "Python");
                Directory.CreateDirectory(pythonToolDir);
                foreach (var file in Directory.EnumerateFiles(pythonSourceDir, "*.py", SearchOption.AllDirectories))
                {
                    var relativePath = Path.GetRelativePath(pythonSourceDir, file);
                    var destination = Path.Combine(pythonToolDir, relativePath);
                    Directory.CreateDirectory(Path.GetDirectoryName(destination)!);
                    File.Copy(file, destination, overwrite: true);
                }
            }

            var exe = Path.Combine(toolDir, "CodexUefnTools.Cli.exe");
            if (File.Exists(exe))
            {
                ToolExe = exe;
                ToolUsesDotnet = false;
                return;
            }

            ToolExe = Path.Combine(toolDir, "CodexUefnTools.Cli.dll");
            ToolUsesDotnet = true;
        }

        private void CreateFakeProjects()
        {
            var sandboxRoot = Path.Combine(Root, "FakeUE", "Sandbox");
            Directory.CreateDirectory(sandboxRoot);
            SandboxProject = Path.Combine(sandboxRoot, "Sandbox.uproject");
            File.WriteAllText(SandboxProject, new JsonObject
            {
                ["FileVersion"] = 3,
                ["Plugins"] = new JsonArray()
            }.ToJsonString(JsonOptions));

            var uefnRoot = Path.Combine(Root, "FakeFortniteProject", "UEFN_Test_Here");
            UefnContentPath = Path.Combine(uefnRoot, "Content");
            Directory.CreateDirectory(UefnContentPath);
            UefnProject = Path.Combine(uefnRoot, "UEFN_Test_Here.uefnproject");
            File.WriteAllText(UefnProject, new JsonObject
            {
                ["bindings"] = new JsonObject
                {
                    ["projectId"] = "fixture-project"
                },
                ["dataSets"] = new JsonObject
                {
                    ["experimental"] = new JsonObject
                    {
                        ["pythonExperimental"] = new JsonObject
                        {
                            ["bEnablePythonForProject"] = true
                        }
                    }
                }
            }.ToJsonString(JsonOptions));

            var uefnInstallRoot = Path.Combine(Root, "FakeUefnInstall");
            var fakeUefnExe = Path.Combine(uefnInstallRoot, "FortniteGame", "Binaries", "Win64", "UnrealEditorFortnite-Win64-Shipping.exe");
            Directory.CreateDirectory(Path.GetDirectoryName(fakeUefnExe)!);
            File.WriteAllText(fakeUefnExe, "");

            var pythonDir = Path.Combine(uefnInstallRoot, "Engine", "Binaries", "ThirdParty", "Python3", "Win64");
            Directory.CreateDirectory(pythonDir);
            CopyTestAppHost(pythonDir, "python.exe");

            var remoteExecution = Path.Combine(uefnInstallRoot, "Engine", "Plugins", "Experimental", "PythonScriptPlugin", "Content", "Python", "remote_execution.py");
            Directory.CreateDirectory(Path.GetDirectoryName(remoteExecution)!);
            File.WriteAllText(remoteExecution, "# fixture remote execution\n");
        }

        private void CreateFakePluginSource()
        {
            var pluginRoot = Path.Combine(Root, "unreal", "CodexAssetAutomation");
            var sourceDir = Path.Combine(pluginRoot, "Source", "CodexAssetAutomation");
            Directory.CreateDirectory(sourceDir);
            File.WriteAllText(Path.Combine(pluginRoot, "CodexAssetAutomation.uplugin"), new JsonObject
            {
                ["FileVersion"] = 3,
                ["FriendlyName"] = "Codex Asset Automation Fixture"
            }.ToJsonString(JsonOptions));
            File.WriteAllText(Path.Combine(sourceDir, "Fixture.txt"), "fixture plugin source\n");
        }

        private void SaveConfig()
        {
            var configPath = Path.Combine(Root, ".codexuefn", "config.json");
            Directory.CreateDirectory(Path.GetDirectoryName(configPath)!);
            var uefnInstallRoot = Path.Combine(Root, "FakeUefnInstall");
            var fakeUefnExe = Path.Combine(uefnInstallRoot, "FortniteGame", "Binaries", "Win64", "UnrealEditorFortnite-Win64-Shipping.exe");
            var config = new JsonObject
            {
                ["schemaVersion"] = "1.0.0",
                ["workspace"] = Root,
                ["sandboxProject"] = SandboxProject,
                ["sandboxRoot"] = Path.GetDirectoryName(SandboxProject),
                ["unrealEditorCmd"] = FakeEditorExe,
                ["unrealEditorExe"] = FakeEditorExe,
                ["engineRoot"] = Path.Combine(uefnInstallRoot, "Engine"),
                ["uefnProject"] = UefnProject,
                ["uefnRoot"] = Path.GetDirectoryName(UefnProject),
                ["uefnContentPath"] = UefnContentPath,
                ["unrealEditorFortniteExe"] = fakeUefnExe,
                ["createdUtc"] = "2026-01-01T00:00:00.0000000Z"
            };
            File.WriteAllText(configPath, config.ToJsonString(JsonOptions));
        }

        private void CopyTestAppHost(string directory, string executableName)
        {
            Directory.CreateDirectory(directory);
            var testDir = AppContext.BaseDirectory;
            foreach (var file in Directory.EnumerateFiles(testDir, "CodexUefnTools.Tests.*"))
            {
                File.Copy(file, Path.Combine(directory, Path.GetFileName(file)), overwrite: true);
            }
            File.Copy(TestExe, Path.Combine(directory, executableName), overwrite: true);
        }

        private IReadOnlyList<(string Path, string Placeholder)> KnownPathReplacements()
        {
            var paths = new List<(string, string)>
            {
                (Root, "<WORKSPACE>"),
                (RepoRoot, "<REPO>"),
                (TestExe, "<TEST_EXE>"),
                (ToolExe, "<CLI_TOOL>"),
                (AppContext.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar), "<TEST_BIN>")
            };

            var userProfile = Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
            if (!string.IsNullOrWhiteSpace(userProfile))
            {
                paths.Add((userProfile, "<USERPROFILE>"));
            }

            var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            if (!string.IsNullOrWhiteSpace(localAppData))
            {
                paths.Add((localAppData, "<LOCALAPPDATA>"));
            }

            return paths
                .Where(item => !string.IsNullOrWhiteSpace(item.Item1))
                .OrderByDescending(item => item.Item1.Length)
                .Select(item => (item.Item1, item.Item2))
                .ToArray();
        }

        private static string ResolveTestExecutable()
        {
            var exe = Path.ChangeExtension(typeof(Program).Assembly.Location, ".exe");
            if (File.Exists(exe))
            {
                return exe;
            }

            throw new InvalidOperationException("Golden tests require the executable apphost for fake external tool processes.");
        }

        private static string Sanitize(string value)
            => Regex.Replace(value, "[^A-Za-z0-9_-]", "_");

        private static string PacketHash(JsonObject packet)
        {
            var clone = packet.DeepClone().AsObject();
            clone.Remove("approval");
            clone.Remove("export");
            clone.Remove("packetHash");
            return Sha256Text(clone.ToJsonString(new JsonSerializerOptions { WriteIndented = false }));
        }

        private static string ReplaceOrdinalIgnoreCase(string value, string oldValue, string newValue)
        {
            if (string.IsNullOrEmpty(oldValue))
            {
                return value;
            }

            var result = new StringBuilder();
            var previousIndex = 0;
            var index = value.IndexOf(oldValue, StringComparison.OrdinalIgnoreCase);
            while (index >= 0)
            {
                result.Append(value, previousIndex, index - previousIndex);
                result.Append(newValue);
                previousIndex = index + oldValue.Length;
                index = value.IndexOf(oldValue, previousIndex, StringComparison.OrdinalIgnoreCase);
            }
            result.Append(value, previousIndex, value.Length - previousIndex);
            return result.ToString();
        }
    }
}
