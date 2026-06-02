using System.Text.Json;
using System.Text.Json.Nodes;
using FixtureWorkspace = CodexUefnTools.Tests.GoldenCliCharacterization.FixtureWorkspace;
using ProcessResult = CodexUefnTools.Tests.GoldenCliCharacterization.ProcessResult;

namespace CodexUefnTools.Tests;

internal static class CliFailureCoverageTests
{
    private sealed record FailureCase(
        string Name,
        Func<FixtureWorkspace, string[]> Arrange,
        int ExpectedExitCode,
        string ExpectedOutputFragment,
        Action<FixtureWorkspace, ProcessResult>? Assert = null);

    public static void FailureGatesRejectAdversarialFixtures()
    {
        var failures = new List<string>();
        var cases = BuildCases();
        var filter = Environment.GetEnvironmentVariable("CODEX_CLI_FAILURE_FILTER");
        if (!string.IsNullOrWhiteSpace(filter))
        {
            cases = cases
                .Where(testCase => testCase.Name.Contains(filter, StringComparison.OrdinalIgnoreCase))
                .ToArray();
            if (cases.Count == 0)
            {
                throw new InvalidOperationException($"No CLI failure case matched filter '{filter}'.");
            }
        }

        foreach (var testCase in cases)
        {
            using var fixture = FixtureWorkspace.Create("failure-" + testCase.Name);
            var args = testCase.Arrange(fixture);
            var result = GoldenCliCharacterization.RunCli(fixture, args);
            try
            {
                AssertEqual(testCase.ExpectedExitCode, result.ExitCode, $"{testCase.Name} exit code");
                AssertOutputContains(result, testCase.ExpectedOutputFragment);
                testCase.Assert?.Invoke(fixture, result);
            }
            catch (Exception ex)
            {
                failures.Add($"{testCase.Name}: {ex.Message}\n  args: {string.Join(" ", args)}\n  stdout: {OneLine(result.StandardOutput)}\n  stderr: {OneLine(result.StandardError)}");
            }
        }

        if (failures.Count > 0)
        {
            throw new InvalidOperationException("CLI failure coverage failed:\n" + string.Join("\n", failures));
        }
    }

    private static IReadOnlyList<FailureCase> BuildCases()
    {
        return
        [
            Case(
                "unknown command refused",
                _ => ["definitely-not-a-command"],
                "Unknown command 'definitely-not-a-command'"),

            Case(
                "retired uefn bridge command refused",
                _ => ["prepare-uefn-bridge"],
                "Retired UEFN Python bridge command."),

            Case(
                "init missing sandbox refused",
                fixture => ["init", "--sandbox", Path.Combine(fixture.Root, "Missing.uproject"), "--uefn", fixture.UefnProject, "--editor-cmd", fixture.FakeEditorExe],
                "Sandbox .uproject not found"),

            Case(
                "init missing uefn project refused",
                fixture => ["init", "--sandbox", fixture.SandboxProject, "--uefn", Path.Combine(fixture.Root, "Missing.uefnproject"), "--editor-cmd", fixture.FakeEditorExe],
                "UEFN .uefnproject not found"),

            Case(
                "init missing editor command refused",
                fixture => ["init", "--sandbox", fixture.SandboxProject, "--uefn", fixture.UefnProject, "--editor-cmd", Path.Combine(fixture.Root, "Missing-UnrealEditor-Cmd.exe")],
                "UnrealEditor-Cmd.exe not found"),

            Case(
                "init missing uefn content refused",
                fixture =>
                {
                    var uefnRoot = Path.Combine(fixture.Root, "NoContentUefn");
                    Directory.CreateDirectory(uefnRoot);
                    var uefnProject = Path.Combine(uefnRoot, "NoContent.uefnproject");
                    File.WriteAllText(uefnProject, "{}");
                    return ["init", "--sandbox", fixture.SandboxProject, "--uefn", uefnProject, "--editor-cmd", fixture.FakeEditorExe];
                },
                "UEFN Content folder not found"),

            Case(
                "capability missing config refused",
                fixture =>
                {
                    File.Delete(Path.Combine(fixture.Root, ".codexuefn", "config.json"));
                    return ["capability"];
                },
                "Tool config is missing"),

            Case(
                "validate requires asset refused",
                _ => ["validate"],
                "At least one --asset is required."),

            Case(
                "observe requires asset refused",
                _ => ["observe"],
                "At least one --asset is required."),

            Case(
                "asset command invalid conflict refused",
                _ => ["validate", "--asset", "/Game/Fixture/SM_Test", "--conflict", "maybe"],
                "--conflict must be 'ask', 'skip', or 'overwrite'."),

            Case(
                "ue5 editor inspect requires asset refused",
                _ => ["ue5-editor-inspect"],
                "--asset is required and must be a /Game/... asset path."),

            Case(
                "restore crashes requires manifest refused",
                _ => ["restore-crashes"],
                "restore-crashes requires --manifest"),

            Case(
                "install plugin missing source refused",
                fixture =>
                {
                    Directory.Delete(Path.Combine(fixture.Root, "unreal"), recursive: true);
                    return ["install-plugin"];
                },
                "Workspace plugin source not found"),

            Case(
                "build plugin missing build bat refused",
                _ => ["build-plugin"],
                "Build.bat not found"),

            Case(
                "import requires file refused",
                _ => ["import", "--dest", "/Game/Imported"],
                "At least one --file is required."),

            Case(
                "import requires game destination refused",
                fixture =>
                {
                    var file = fixture.CreateImportEligibleQuarantine();
                    return ["import", "--file", file, "--dest", "Game/Imported"];
                },
                "--dest must be a /Game/... sandbox content path."),

            Case(
                "import missing file refused",
                _ => ["import", "--file", "missing.png", "--dest", "/Game/Imported"],
                "Import file not found"),

            Case(
                "import non quarantined file refused",
                fixture =>
                {
                    var file = fixture.CreateDownloadedAsset();
                    return ["import", "--file", file, "--dest", "/Game/Imported"];
                },
                "File must be quarantined before import"),

            Case(
                "author static mesh requires path refused",
                _ => ["author-static-mesh"],
                "--path must be a /Game/... static mesh asset path."),

            Case(
                "author static mesh sides range refused",
                _ => ["author-static-mesh", "--path", "/Game/Generated/SM_Test", "--sides", "4"],
                "--sides must be between 8 and 128."),

            Case(
                "author static mesh invalid material refused",
                _ => ["author-static-mesh", "--path", "/Game/Generated/SM_Test", "--material", "Material/M_Test"],
                "--material must be a /Game/... material or material-instance asset path."),

            Case(
                "author vehicle skeletal mesh wheel sides refused",
                _ => ["author-vehicle-skeletal-mesh", "--path", "/Game/Generated/SK_Test", "--wheel-sides", "8"],
                "--wheel-sides must be between 16 and 96."),

            Case(
                "author vehicle showcase required skeletal mesh refused",
                _ => ["author-vehicle-showcase-blueprint", "--path", "/Game/Generated/BP_Vehicle"],
                "--skeletal-mesh is required."),

            Case(
                "author production material style refused",
                _ => ["author-production-material", "--path", "/Game/Generated/M_Test", "--style", "unknown-style"],
                "--style must be hero-sci-fi-panel"),

            Case(
                "author skeleton edit requires source refused",
                _ => ["author-skeleton-edit"],
                "--source must be a /Game/... skeletal mesh asset path."),

            Case(
                "author skeleton edit invalid material refused",
                _ => ["author-skeleton-edit", "--source", "/Game/Characters/SK_Source", "--path", "/Game/Characters/SK_Target", "--material", "Material/M_Test"],
                "--material must be a /Game/... material or material-instance asset path."),

            Case(
                "author material requires path refused",
                _ => ["author-material"],
                "--path must be a /Game/... asset path."),

            Case(
                "author material graph missing file refused",
                fixture => ["author-material", "--path", "/Game/Generated/M_Test", "--graph-file", Path.Combine(fixture.Root, "missing-graph.json")],
                "--graph-file not found"),

            Case(
                "author material graph malformed json refused",
                fixture =>
                {
                    var graph = Path.Combine(fixture.Root, "bad-graph.json");
                    File.WriteAllText(graph, "{ not json");
                    return ["author-material", "--path", "/Game/Generated/M_Test", "--graph-file", graph];
                },
                "material graph JSON is invalid"),

            Case(
                "author material graph duplicate node refused",
                fixture =>
                {
                    var graph = Path.Combine(fixture.Root, "duplicate-graph.json");
                    File.WriteAllText(graph, """
                    {
                      "nodes": [
                        { "id": "color", "type": "VectorParameter" },
                        { "id": "color", "type": "ScalarParameter" }
                      ]
                    }
                    """);
                    return ["author-material", "--path", "/Game/Generated/M_Test", "--graph-file", graph];
                },
                "material graph node id is duplicated"),

            Case(
                "author material graph invalid wiring refused",
                fixture =>
                {
                    var graph = Path.Combine(fixture.Root, "bad-wire-graph.json");
                    File.WriteAllText(graph, """
                    {
                      "nodes": [
                        { "id": "color", "type": "VectorParameter" }
                      ],
                      "connections": [
                        { "from": "missing", "to": "root", "input": "BaseColor" }
                      ]
                    }
                    """);
                    return ["author-material", "--path", "/Game/Generated/M_Test", "--graph-file", graph];
                },
                "material graph connection references unknown from node"),

            Case(
                "author material layer stack blend count refused",
                fixture =>
                {
                    var graph = Path.Combine(fixture.Root, "bad-layer-stack-count.json");
                    File.WriteAllText(graph, """
                    {
                      "nodes": [
                        {
                          "id": "stack",
                          "type": "MaterialAttributeLayers",
                          "properties": {
                            "layers": ["/Game/Generated/MF_Bottom", "/Game/Generated/MF_Top"],
                            "blends": []
                          }
                        }
                      ],
                      "connections": [
                        { "from": "stack", "to": "root", "input": "MaterialAttributes" }
                      ]
                    }
                    """);
                    return ["author-material", "--path", "/Game/Generated/M_Test", "--graph-file", graph, "--runtime", "editor"];
                },
                "requires exactly layers - 1 blend functions"),

            Case(
                "author material layer stack material attributes root refused",
                fixture =>
                {
                    var graph = Path.Combine(fixture.Root, "bad-layer-stack-root.json");
                    File.WriteAllText(graph, """
                    {
                      "nodes": [
                        {
                          "id": "stack",
                          "type": "MaterialAttributeLayers",
                          "properties": {
                            "layers": ["/Game/Generated/MF_Bottom", "/Game/Generated/MF_Top"],
                            "blends": ["/Game/Generated/MF_Blend"]
                          }
                        }
                      ],
                      "connections": [
                        { "from": "stack", "to": "root", "input": "BaseColor" }
                      ]
                    }
                    """);
                    return ["author-material", "--path", "/Game/Generated/M_Test", "--graph-file", graph, "--runtime", "editor"];
                },
                "must connect to root MaterialAttributes"),

            Case(
                "author material opacity conflict refused",
                _ => ["author-material", "--path", "/Game/Generated/M_Test", "--opacity", "0.5", "--opacity-mask", "0.5"],
                "--opacity and --opacity-mask are mutually exclusive."),

            Case(
                "author material blend mode refused",
                _ => ["author-material", "--path", "/Game/Generated/M_Test", "--blend-mode", "subsurface"],
                "--blend-mode must be opaque, masked, translucent, or additive."),

            Case(
                "author material base color texture path refused",
                _ => ["author-material", "--path", "/Game/Generated/M_Test", "--base-color-texture", "Texture/T_Test"],
                "--base-color-texture must be a /Game/... texture asset path."),

            Case(
                "author material advanced commandlet field refused",
                _ => ["author-material", "--path", "/Game/Generated/M_Test", "--runtime", "commandlet", "--emissive-color", "1,0,0,1"],
                "advanced material authoring fields require --runtime editor"),

            Case(
                "author material unsupported custom hlsl refused",
                _ => ["author-material", "--path", "/Game/Generated/M_Test", "--custom-hlsl", "return float3(0,1,0);", "--custom-output", "BaseColor"],
                "unsupported option(s) for author-material: --custom-hlsl, --custom-output",
                assert: AssertNoTrackedArtifactsChanged),

            Case(
                "author material unsupported triplanar refused",
                _ => ["author-material", "--path", "/Game/Generated/M_Test", "--triplanar", "true", "--projection-space", "world", "--projection-scale", "128"],
                "unsupported option(s) for author-material: --projection-scale, --projection-space, --triplanar",
                assert: AssertNoTrackedArtifactsChanged),

            Case(
                "author material function commandlet runtime refused",
                _ => ["author-material-function", "--path", "/Game/Generated/MF_Test", "--runtime", "commandlet"],
                "material function authoring requires --runtime editor"),

            Case(
                "author material function kind refused",
                _ => ["author-material-function", "--path", "/Game/Generated/MF_Test", "--runtime", "editor", "--kind", "strata"],
                "--kind must be default, material-layer, or material-layer-blend."),

            Case(
                "author material function unsupported custom hlsl refused",
                _ => ["author-material-function", "--path", "/Game/Generated/MF_Test", "--runtime", "editor", "--custom-hlsl", "return 1;"],
                "unsupported option(s) for author-material-function: --custom-hlsl",
                assert: AssertNoTrackedArtifactsChanged),

            Case(
                "author material instance requires parent refused",
                _ => ["author-material-instance", "--path", "/Game/Generated/MI_Test"],
                "--parent must be a /Game/... material asset path."),

            Case(
                "author material instance orm texture path refused",
                _ => ["author-material-instance", "--path", "/Game/Generated/MI_Test", "--parent", "/Game/Generated/M_Test", "--orm-texture", "Texture/T_Orm"],
                "--orm-texture must be a /Game/... texture asset path."),

            Case(
                "author material instance unsupported custom hlsl refused",
                _ => ["author-material-instance", "--path", "/Game/Generated/MI_Test", "--parent", "/Game/Generated/M_Test", "--custom-hlsl", "return 1;"],
                "unsupported option(s) for author-material-instance: --custom-hlsl",
                assert: AssertNoTrackedArtifactsChanged),

            Case(
                "author widget requires path refused",
                _ => ["author-widget"],
                "--path must be a /Game/... asset path."),

            Case(
                "author niagara emitter mode refused",
                _ => ["author-niagara", "--path", "/Game/Generated/NS_Test", "--emitter-mode", "unknown"],
                "--emitter-mode must be magenta-fire-trail"),

            Case(
                "author niagara mesh flame mesh refused",
                _ => ["author-niagara", "--path", "/Game/Generated/NS_Test", "--emitter-mode", "magenta-fire-trail-mesh"],
                "--flame-mesh is required for magenta-fire-trail-mesh"),

            Case(
                "author niagara runtime refused",
                _ => ["author-niagara", "--path", "/Game/Generated/NS_Test", "--runtime", "server"],
                "--runtime must be commandlet or editor."),

            Case(
                "author control rig include controls requires source refused",
                _ => ["author-control-rig", "--path", "/Game/Generated/CR_Test", "--include-controls"],
                "--source is required when --include-controls is used."),

            Case(
                "author control rig solve mode requires source refused",
                _ => ["author-control-rig", "--path", "/Game/Generated/CR_Test", "--solve-mode", "root-translation"],
                "--source is required when --solve-mode is used"),

            Case(
                "author control rig steer degrees range refused",
                _ => ["author-control-rig", "--path", "/Game/Generated/CR_Test", "--source", "/Game/Characters/SK_Source", "--solve-mode", "vehicle-wheel-spin-steer", "--steer-degrees", "90"],
                "--steer-degrees must be between -75 and 75"),

            Case(
                "repair static mesh requires asset refused",
                _ => ["repair-static-mesh"],
                "--asset must be a /Game/... static mesh asset path."),

            Case(
                "repair static mesh lod count refused",
                _ => ["repair-static-mesh", "--asset", "/Game/Fixture/SM_Test", "--lod-count", "0"],
                "--lod-count must be positive."),

            Case(
                "repair texture requires asset refused",
                _ => ["repair-texture"],
                "--asset must be a /Game/... texture asset path."),

            Case(
                "repair texture no actions refused",
                _ => ["repair-texture", "--asset", "/Game/Fixture/T_Test"],
                "repair-texture requested no supported repair actions."),

            Case(
                "repair audio requires asset refused",
                _ => ["repair-audio"],
                "--asset must be a /Game/... SoundWave asset path."),

            Case(
                "repair audio attenuation path refused",
                _ => ["repair-audio", "--asset", "/Game/Fixture/SW_Test", "--attenuation-path", "Audio/SA_Test"],
                "--attenuation-path must be a /Game/... SoundAttenuation asset path."),

            Case(
                "repair audio attenuation radius refused",
                _ => ["repair-audio", "--asset", "/Game/Fixture/SW_Test", "--attenuation-radius", "-1"],
                "--attenuation-radius must be non-negative."),

            Case(
                "repair audio no actions refused",
                _ => ["repair-audio", "--asset", "/Game/Fixture/SW_Test"],
                "repair-audio requested no supported repair actions."),

            Case(
                "plan requires asset refused",
                _ => ["plan"],
                "At least one --asset is required."),

            Case(
                "approve requires packet refused",
                _ => ["approve"],
                "--packet is required."),

            Case(
                "approve invalid overwrite decision refused",
                fixture =>
                {
                    var packet = fixture.CreateApprovalPacket(approved: false);
                    return ["approve", "--packet", packet, "--overwrite", "MAYBE"];
                },
                "--overwrite must be YES or NO."),

            Case(
                "export requires packet refused",
                _ => ["export"],
                "--packet is required."),

            Case(
                "export unapproved packet refused",
                fixture =>
                {
                    var packet = fixture.CreateApprovalPacket(approved: false);
                    return ["export", "--packet", packet];
                },
                "Packet is not approved. Run approve first."),

            Case(
                "verify uefn requires asset or packet refused",
                _ => ["verify-uefn"],
                "At least one --asset or --packet is required."),

            Case(
                "verify uefn retired runtime refused",
                _ => ["verify-uefn", "--asset", "/Game/Fixture/SM_Test", "--runtime", "pending"],
                "Retired --runtime for verify-uefn: pending"),

            Case(
                "verify uefn unsupported runtime refused",
                _ => ["verify-uefn", "--asset", "/Game/Fixture/SM_Test", "--runtime", "nonsense"],
                "Unsupported --runtime for verify-uefn: nonsense"),

            Case(
                "rollback requires manifest refused",
                _ => ["rollback"],
                "--manifest is required."),

            Case(
                "rollback missing manifest refused",
                _ => ["rollback", "--manifest", "missing-manifest"],
                "Rollback manifest not found: missing-manifest"),

            Case(
                "quarantine usage refused",
                _ => ["quarantine"],
                "Usage: quarantine add --file"),

            Case(
                "quarantine missing file refused",
                _ => ["quarantine", "add", "--file", "missing.png"],
                "Downloaded asset file not found"),

            Case(
                "builddoc audit missing evidence refused",
                _ => ["builddoc-audit"],
                "BuildDoc audit: attention"),

            Case(
                "ue5 production audit missing evidence refused",
                _ => ["ue5-production-audit"],
                "UE5 production audit: attention"),

            Case(
                "uefn export audit no packets refused",
                _ => ["uefn-export-audit"],
                "uefn_export.no_packets")
        ];
    }

    private static FailureCase Case(
        string name,
        Func<FixtureWorkspace, string[]> arrange,
        string expectedOutputFragment,
        int expectedExitCode = 1,
        Action<FixtureWorkspace, ProcessResult>? assert = null)
        => new(name, arrange, expectedExitCode, expectedOutputFragment, assert);

    private static void AssertEqual(int expected, int actual, string label)
    {
        if (expected != actual)
        {
            throw new InvalidOperationException($"Expected {label} '{expected}', got '{actual}'.");
        }
    }

    private static void AssertOutputContains(ProcessResult result, string expected)
    {
        var combined = result.StandardOutput + "\n" + result.StandardError;
        if (!combined.Contains(expected, StringComparison.Ordinal))
        {
            throw new InvalidOperationException($"Expected output to contain '{expected}'.");
        }
    }

    private static void AssertNoTrackedArtifactsChanged(FixtureWorkspace fixture, ProcessResult _)
    {
        var artifacts = Directory.EnumerateFiles(fixture.Root, "*", SearchOption.AllDirectories)
            .Where(fixture.IsTrackableArtifact)
            .OrderBy(path => fixture.RelativePath(path), StringComparer.Ordinal)
            .Select(path => fixture.RelativePath(path))
            .ToArray();
        if (artifacts.Any(path => path.StartsWith(".codexuefn/requests/", StringComparison.Ordinal)
            || path.StartsWith(".codexuefn/reports/", StringComparison.Ordinal)))
        {
            throw new InvalidOperationException("Expected no request or report artifacts to be written.");
        }
    }

    private static string OneLine(string text)
        => text.Replace("\r", "\\r", StringComparison.Ordinal)
            .Replace("\n", "\\n", StringComparison.Ordinal);
}
