using System.Text.Json.Nodes;
using FixtureWorkspace = CodexUefnTools.Tests.GoldenCliCharacterization.FixtureWorkspace;
using ProcessResult = CodexUefnTools.Tests.GoldenCliCharacterization.ProcessResult;

namespace CodexUefnTools.Tests;

internal static class Ue5CommandBridgeTests
{
    public static void BridgeGuardsProjectAndSessionBeforeDispatch()
    {
        var failures = new List<string>();
        using (var helpFixture = FixtureWorkspace.Create("ue5-bridge-help"))
        {
            try
            {
                HelpAdvertisesMandatoryFrontDoor(helpFixture);
            }
            catch (Exception ex)
            {
                failures.Add($"help advertises mandatory front door: {ex.Message}");
            }
        }

        foreach (var test in BuildCases())
        {
            using var fixture = FixtureWorkspace.Create("ue5-bridge-" + test.Name);
            try
            {
                test.Body(fixture);
            }
            catch (Exception ex)
            {
                failures.Add($"{test.Name}: {ex.Message}");
            }
        }

        if (failures.Count > 0)
        {
            throw new InvalidOperationException("UE5 command bridge regression coverage failed:\n" + string.Join("\n", failures));
        }
    }

    private sealed record BridgeCase(string Name, Action<FixtureWorkspace> Body);

    private static IReadOnlyList<BridgeCase> BuildCases()
        =>
        [
            new("invalid project fails closed", InvalidProjectFailsClosed),
            new("closed editor no-launch does not dispatch", ClosedEditorNoLaunchDoesNotDispatch),
            new("wrong project status does not dispatch", WrongProjectStatusDoesNotDispatch),
            new("loading status holds command", LoadingStatusHoldsCommand),
            new("stale ready status without process does not dispatch", StaleReadyStatusWithoutProcessDoesNotDispatch),
            new("valid configured project launches and dispatches", ValidConfiguredProjectLaunchesAndDispatches),
            new("direct invalid project fails closed before dispatch", DirectInvalidProjectFailsClosed),
            new("direct closed editor no-launch does not dispatch", DirectClosedEditorNoLaunchDoesNotDispatch),
            new("direct wrong project status does not dispatch", DirectWrongProjectStatusDoesNotDispatch),
            new("direct loading status holds command", DirectLoadingStatusHoldsCommand),
            new("direct stale ready status without process does not dispatch", DirectStaleReadyStatusWithoutProcessDoesNotDispatch),
            new("direct configured project launches and dispatches", DirectConfiguredProjectLaunchesAndDispatches)
        ];

    private static void HelpAdvertisesMandatoryFrontDoor(FixtureWorkspace fixture)
    {
        var result = GoldenCliCharacterization.RunCli(fixture, ["help"]);
        AssertExit(0, result, "help");
        AssertContains(result, "UE5-backed model-facing commands automatically run through the UE5 session bridge front door first.");
        AssertContains(result, "Internal/manual bridge front door.");
    }

    private static void InvalidProjectFailsClosed(FixtureWorkspace fixture)
    {
        var missing = Path.Combine(fixture.Root, "MissingProject");
        var result = RunBridge(fixture, ["--project", missing, "--command", "capability", "--arg=--timeout-seconds", "--arg", "5"]);
        AssertExit(1, result, "invalid project");
        AssertContains(result, "No existing Unreal project was found there");
        AssertFalse(Directory.Exists(missing), "Bridge must not create missing project directories.");
        AssertNoCapabilityReports(fixture);
    }

    private static void ClosedEditorNoLaunchDoesNotDispatch(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        DeleteBridgeStatus(fixture);
        var result = RunBridge(fixture, ["--command", "capability", "--arg=--timeout-seconds", "--arg", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "closed editor no-launch");
        AssertContains(result, "UE5 editor is not bridge-ready for the configured project.");
        AssertNoCapabilityReports(fixture);
    }

    private static void WrongProjectStatusDoesNotDispatch(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        WriteBridgeStatus(fixture, "ready", Path.Combine(fixture.Root, "Other", "Other.uproject"));
        var result = RunBridge(fixture, ["--command", "capability", "--arg=--timeout-seconds", "--arg", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "wrong project");
        AssertContains(result, "UE5 editor is not on the configured project.");
        AssertNoCapabilityReports(fixture);
    }

    private static void LoadingStatusHoldsCommand(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        WriteBridgeStatus(fixture, "loading", fixture.SandboxProject);
        var result = RunBridge(fixture, ["--command", "capability", "--arg=--timeout-seconds", "--arg", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "loading status");
        AssertContains(result, "UE5 editor is loading or bridge-not-ready.");
        AssertNoCapabilityReports(fixture);
    }

    private static void StaleReadyStatusWithoutProcessDoesNotDispatch(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        WriteBridgeStatus(fixture, "ready", fixture.SandboxProject);
        var result = RunBridge(fixture, ["--command", "capability", "--arg=--timeout-seconds", "--arg", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "stale ready status");
        AssertContains(result, "UE5 editor is not bridge-ready for the configured project.");
        AssertNoCapabilityReports(fixture);
    }

    private static void ValidConfiguredProjectLaunchesAndDispatches(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        DeleteBridgeStatus(fixture);
        var result = RunBridge(fixture, ["--command", "capability", "--arg=--timeout-seconds", "--arg", "5", "--timeout-seconds", "5", "--json"]);
        AssertExit(0, result, "valid launch");
        AssertContains(result, "UE5 command bridge: dispatching capability");
        AssertTrue(Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "Ue5BridgeReady-*.json").Any(), "Readiness probe report was not written.");
        AssertTrue(Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "Capability-*.json").Any(), "Backend capability report was not written.");
        AssertTrue(Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "Ue5BridgeDispatch-*.json").Any(), "Bridge dispatch report was not written.");
    }

    private static void DirectInvalidProjectFailsClosed(FixtureWorkspace fixture)
    {
        var missing = Path.Combine(fixture.Root, "MissingProject");
        var result = RunModelFacingCapability(fixture, ["--project", missing, "--timeout-seconds", "5"]);
        AssertExit(1, result, "direct invalid project");
        AssertContains(result, "No existing Unreal project was found there");
        AssertFalse(Directory.Exists(missing), "Front door must not create missing project directories.");
        AssertNoCapabilityReports(fixture);
    }

    private static void DirectClosedEditorNoLaunchDoesNotDispatch(FixtureWorkspace fixture)
    {
        DeleteBridgeStatus(fixture);
        var result = RunModelFacingCapability(fixture, ["--timeout-seconds", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "direct closed editor no-launch");
        AssertContains(result, "UE5 editor is not bridge-ready for the configured project.");
        AssertNoCapabilityReports(fixture);
    }

    private static void DirectWrongProjectStatusDoesNotDispatch(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        WriteBridgeStatus(fixture, "ready", Path.Combine(fixture.Root, "Other", "Other.uproject"));
        var result = RunModelFacingCapability(fixture, ["--timeout-seconds", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "direct wrong project");
        AssertContains(result, "UE5 editor is not on the configured project.");
        AssertNoCapabilityReports(fixture);
    }

    private static void DirectLoadingStatusHoldsCommand(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        WriteBridgeStatus(fixture, "loading", fixture.SandboxProject);
        var result = RunModelFacingCapability(fixture, ["--timeout-seconds", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "direct loading status");
        AssertContains(result, "UE5 editor is loading or bridge-not-ready.");
        AssertNoCapabilityReports(fixture);
    }

    private static void DirectStaleReadyStatusWithoutProcessDoesNotDispatch(FixtureWorkspace fixture)
    {
        SetBridgeProject(fixture);
        WriteBridgeStatus(fixture, "ready", fixture.SandboxProject);
        var result = RunModelFacingCapability(fixture, ["--timeout-seconds", "5", "--no-launch", "--json"]);
        AssertExit(1, result, "direct stale ready status");
        AssertContains(result, "UE5 editor is not bridge-ready for the configured project.");
        AssertNoCapabilityReports(fixture);
    }

    private static void DirectConfiguredProjectLaunchesAndDispatches(FixtureWorkspace fixture)
    {
        DeleteBridgeStatus(fixture);
        var result = RunModelFacingCapability(fixture, ["--timeout-seconds", "5", "--json"]);
        AssertExit(0, result, "direct valid launch");
        AssertContains(result, "UE5 command bridge: dispatching capability");
        AssertTrue(Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "Ue5BridgeReady-*.json").Any(), "Readiness probe report was not written.");
        AssertTrue(Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "Capability-*.json").Any(), "Backend capability report was not written.");
        AssertTrue(Directory.EnumerateFiles(Path.Combine(fixture.Root, ".codexuefn", "reports"), "Ue5BridgeDispatch-*.json").Any(), "Bridge dispatch report was not written.");
    }

    private static ProcessResult RunBridge(FixtureWorkspace fixture, string[] args)
        => GoldenCliCharacterization.RunCli(fixture, ["ue5-command-bridge", .. args]);

    private static ProcessResult RunModelFacingCapability(FixtureWorkspace fixture, string[] args)
        => GoldenCliCharacterization.RunCli(fixture, ["capability", .. args]);

    private static void SetBridgeProject(FixtureWorkspace fixture)
    {
        var result = GoldenCliCharacterization.RunCli(fixture, ["ue5-set-project", "--project", fixture.SandboxProject]);
        AssertExit(0, result, "set project");
    }

    private static void WriteBridgeStatus(FixtureWorkspace fixture, string status, string projectFile)
    {
        var projectRoot = Path.GetDirectoryName(fixture.SandboxProject)!;
        var statusPath = Path.Combine(projectRoot, "Saved", "CodexUe5EditorBridge", "status.json");
        Directory.CreateDirectory(Path.GetDirectoryName(statusPath)!);
        File.WriteAllText(statusPath, new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["mode"] = "ue5_editor_bridge_status",
            ["status"] = status,
            ["bridgeReady"] = string.Equals(status, "ready", StringComparison.OrdinalIgnoreCase),
            ["createdUtc"] = "2026-01-01T00:00:00Z",
            ["projectDir"] = Path.GetDirectoryName(projectFile),
            ["projectFile"] = projectFile,
            ["source"] = "fixture"
        }.ToJsonString());
    }

    private static void DeleteBridgeStatus(FixtureWorkspace fixture)
    {
        var statusPath = Path.Combine(Path.GetDirectoryName(fixture.SandboxProject)!, "Saved", "CodexUe5EditorBridge", "status.json");
        if (File.Exists(statusPath))
        {
            File.Delete(statusPath);
        }
    }

    private static void AssertNoCapabilityReports(FixtureWorkspace fixture)
    {
        var reports = Path.Combine(fixture.Root, ".codexuefn", "reports");
        if (Directory.Exists(reports) && Directory.EnumerateFiles(reports, "Capability-*.json").Any())
        {
            throw new InvalidOperationException("Backend capability report was written before bridge readiness.");
        }
    }

    private static void AssertContains(ProcessResult result, string expected)
    {
        var combined = result.StandardOutput + "\n" + result.StandardError;
        if (!combined.Contains(expected, StringComparison.Ordinal))
        {
            throw new InvalidOperationException($"Expected output to contain '{expected}', got stdout='{OneLine(result.StandardOutput)}' stderr='{OneLine(result.StandardError)}'.");
        }
    }

    private static void AssertExit(int expected, ProcessResult result, string label)
    {
        if (result.ExitCode != expected)
        {
            throw new InvalidOperationException($"Expected {label} exit {expected}, got {result.ExitCode}. stdout='{OneLine(result.StandardOutput)}' stderr='{OneLine(result.StandardError)}'.");
        }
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

    private static string OneLine(string text)
        => text.Replace("\r", "\\r", StringComparison.Ordinal).Replace("\n", "\\n", StringComparison.Ordinal);
}
