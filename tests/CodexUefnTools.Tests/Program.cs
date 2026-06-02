using CodexUefnTools.Cli;

namespace CodexUefnTools.Tests;

internal static class Program
{
    private sealed record TestCase(string Name, Action Body);

    private static int Main(string[] args)
    {
        if (FakeExternalTool.TryRun(args, out var fakeExitCode))
        {
            return fakeExitCode;
        }

        var tests = new TestCase[]
        {
            new("CLI options preserve repeated values, equals values, flags, and positionals", CliOptionsParseCoversGenericForms),
            new("Path containment rejects prefix siblings and traversal while accepting real children", PathContainmentRejectsEscapes),
            new("Host path keys normalize slash and case differences", HostPathKeysNormalizeEquivalentPaths),
            new("BuildDoc audit accepts only documented completion statuses", BuildDocStatusAcceptanceIsExplicit),
            new("UEFN packet selector aliases stay stable", UefnPacketSelectorAliasesStayStable),
            new("Game asset path rule accepts only /Game package paths", GameAssetPathRuleIsNarrow),
            new("Golden CLI characterization covers the dispatch surface", GoldenCliCharacterization.CoversCommandDispatch),
            new("UE5 command bridge guards project/session before dispatch", Ue5CommandBridgeTests.BridgeGuardsProjectAndSessionBeforeDispatch),
            new("Safety refusal gates reject adversarial CLI fixtures", SafetyRefusalTests.RefusalGatesRejectAdversarialFixtures),
            new("CLI failure gates reject adversarial fixtures", CliFailureCoverageTests.FailureGatesRejectAdversarialFixtures),
            new("Runtime JSON contracts round-trip through typed fixtures", JsonContractRoundTripTests.RoundTripFixtures)
        };

        var filter = Environment.GetEnvironmentVariable("CODEX_TEST_FILTER");
        if (!string.IsNullOrWhiteSpace(filter))
        {
            tests = tests
                .Where(test => test.Name.Contains(filter, StringComparison.OrdinalIgnoreCase))
                .ToArray();
        }

        var failures = new List<string>();
        foreach (var test in tests)
        {
            try
            {
                test.Body();
                Console.WriteLine($"PASS {test.Name}");
            }
            catch (Exception ex)
            {
                failures.Add($"{test.Name}: {ex.Message}");
                Console.Error.WriteLine($"FAIL {test.Name}: {ex.Message}");
            }
        }

        if (failures.Count == 0)
        {
            Console.WriteLine($"All {tests.Length} generic tests passed.");
            return 0;
        }

        Console.Error.WriteLine($"{failures.Count} generic test(s) failed.");
        return 1;
    }

    private static void CliOptionsParseCoversGenericForms()
    {
        var options = CliOptions.Parse(
        [
            "positional",
            "--asset", "/Game/A",
            "--asset=/Game/B",
            "--json",
            "--timeout-seconds", "30",
            "--dry-run=false",
            "--MIXED", "last"
        ]);

        AssertEqual("/Game/B", CliOptions.Get(options, "asset"));
        AssertSequence(["/Game/A", "/Game/B"], CliOptions.GetMany(options, "asset"));
        AssertTrue(CliOptions.Has(options, "json"), "--json should parse as true.");
        AssertFalse(CliOptions.Has(options, "dry-run"), "--dry-run=false should not satisfy Has.");
        AssertEqual("30", CliOptions.Get(options, "timeout-seconds"));
        AssertEqual("last", CliOptions.Get(options, "mixed"));
        AssertSequence(["positional"], CliOptions.GetMany(options, "_"));
    }

    private static void PathContainmentRejectsEscapes()
    {
        var root = Path.Combine(Path.GetTempPath(), "CodexUefnToolsPathRules", "Root");
        var child = Path.Combine(root, "Nested", "Asset.uasset");
        var sibling = root + "_Sibling";
        var siblingFile = Path.Combine(sibling, "Asset.uasset");

        AssertTrue(CodexPathRules.IsUnder(root, root), "Root should count as under itself.");
        AssertTrue(CodexPathRules.IsUnder(child, root), "Child file should count as under root.");
        AssertFalse(CodexPathRules.IsUnder(siblingFile, root), "Prefix sibling must not count as under root.");
        AssertFalse(CodexPathRules.IsUnder("", root), "Blank path should fail containment.");

        AssertTrue(CodexPathRules.IsPathWithinDirectory(root, root), "Directory should contain itself.");
        AssertTrue(CodexPathRules.IsPathWithinDirectory(child, root), "Directory should contain child.");
        AssertFalse(CodexPathRules.IsPathWithinDirectory(siblingFile, root), "Directory should not contain prefix sibling.");

        AssertFalse(CodexPathRules.IsUnsafeRelativePath(Path.Combine("Textures", "Albedo.png")), "Normal relative path should be safe.");
        AssertTrue(CodexPathRules.IsUnsafeRelativePath(Path.Combine("Textures", "..", "Outside.png")), "Traversal should be unsafe.");
        AssertTrue(CodexPathRules.IsUnsafeRelativePath(Path.GetFullPath(child)), "Absolute paths should be unsafe where a relative path is required.");
    }

    private static void HostPathKeysNormalizeEquivalentPaths()
    {
        var root = Path.Combine(Path.GetTempPath(), "CodexUefnToolsPathRules");
        var backslashPath = Path.Combine(root, "Mixed", "Asset.uasset");
        var slashPath = backslashPath.Replace(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);

        AssertEqual(
            CodexPathRules.NormalizeHostPathKey(backslashPath),
            CodexPathRules.NormalizeHostPathKey(slashPath));
        AssertEqual("", CodexPathRules.NormalizeHostPathKey(""));
    }

    private static void BuildDocStatusAcceptanceIsExplicit()
    {
        AssertTrue(AuditStatusRules.IsBuildDocAuditStatusAccepted("passed"), "passed should be accepted.");
        AssertTrue(AuditStatusRules.IsBuildDocAuditStatusAccepted("passed_with_documented_limits"), "documented limits should be accepted.");
        AssertTrue(AuditStatusRules.IsBuildDocAuditStatusAccepted("documented_unavailable"), "documented unavailable should be accepted.");
        AssertFalse(AuditStatusRules.IsBuildDocAuditStatusAccepted("attention"), "attention should not be accepted.");
        AssertFalse(AuditStatusRules.IsBuildDocAuditStatusAccepted("failed"), "failed should not be accepted.");
    }

    private static void UefnPacketSelectorAliasesStayStable()
    {
        AssertTrue(UefnPacketSelectorRules.IsAllExportedSelector("all-exported"), "all-exported should select exported packets.");
        AssertTrue(UefnPacketSelectorRules.IsAllExportedSelector("exported"), "exported alias should select exported packets.");
        AssertTrue(UefnPacketSelectorRules.IsAllExportedCurrentUefnContentFilesSelector("all-exported-current-uefn-content"), "current UEFN content alias should be accepted.");
        AssertTrue(UefnPacketSelectorRules.IsAllExportedCurrentHashBackedUefnContentFilesSelector("all-successful-exports-current-hash-backed"), "hash-backed alias should be accepted.");
        AssertFalse(UefnPacketSelectorRules.IsAllExportedCurrentHashBackedUefnContentFilesSelector("latest"), "latest is not the broad hash-backed selector.");
    }

    private static void GameAssetPathRuleIsNarrow()
    {
        AssertTrue(AssetPathRules.IsGameAssetPath("/Game/Folder/Asset"), "Normal game asset path should pass.");
        AssertFalse(AssetPathRules.IsGameAssetPath("/Engine/Folder/Asset"), "Engine paths should not pass as game assets.");
        AssertFalse(AssetPathRules.IsGameAssetPath("Game/Folder/Asset"), "Missing leading slash should fail.");
        AssertFalse(AssetPathRules.IsGameAssetPath(null), "Null should fail.");
    }

    private static void AssertTrue(bool condition, string message)
    {
        if (!condition)
        {
            throw new InvalidOperationException(message);
        }
    }

    private static void AssertFalse(bool condition, string message)
        => AssertTrue(!condition, message);

    private static void AssertEqual(string? expected, string? actual)
    {
        if (!string.Equals(expected, actual, StringComparison.Ordinal))
        {
            throw new InvalidOperationException($"Expected '{expected}', got '{actual}'.");
        }
    }

    private static void AssertSequence(IReadOnlyList<string> expected, IReadOnlyList<string> actual)
    {
        if (expected.Count != actual.Count)
        {
            throw new InvalidOperationException($"Expected {expected.Count} item(s), got {actual.Count}.");
        }

        for (var i = 0; i < expected.Count; i++)
        {
            if (!string.Equals(expected[i], actual[i], StringComparison.Ordinal))
            {
                throw new InvalidOperationException($"Expected item {i} to be '{expected[i]}', got '{actual[i]}'.");
            }
        }
    }
}
