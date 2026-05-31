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
        ["discover"] = "e0904c78c7f3d8ce941b95b6bbc6ce6654fe8cacfa06067f370751cbd8ae259c",
        ["init"] = "4f9bbf2b89e9d568cc55cc446b2607609872776359657441a0fff231fbd8c2c8",
        ["prepare-uefn-bridge"] = "78daea70152cc9c14346e7eface2a70385b6dae55bbd64c3ce837e1c24aa80e6",
        ["uefn-bridge-command"] = "788332e87773673a5eb363e5dad899bb2bce36762c9546a0efa2cf2b28932b88",
        ["uefn-readiness"] = "e559ed673eac27ad1bbeb6f278123caca8b594cee8330254f8a37e96486f33ec",
        ["uefn-python-mode"] = "d4652370aa94279110775c9aa97b66c611c3f166c3653de5d291fb5b35fafa78",
        ["crash-status"] = "d7a9fb1609d8a052be5338ee0797696f58b63880cd0762daf5977f1b39bc7364",
        ["builddoc-audit"] = "55bb215944299c67b51b0bdff806ebb2447af200a3a3ec9c15799fec554d6f31",
        ["ue5-production-audit"] = "69c3b7de69992ff07ff28d7e0a607d96fc3b42850522c961bbc2923579dd76a7",
        ["uefn-export-audit"] = "2461d3c747b877ed4a7e7272d5a240884ff42eceb5fb4cc9ce52321452847d71",
        ["ue5-editor-inspect"] = "ff871b12b9f0f32f8db3d6ca33e68af84fac4a555f4d6c74403de143a19b3d8e",
        ["archive-crashes"] = "0d148a55f0c28c8cde555d4e9224f3514712ed68bba02aff9330d324deae914b",
        ["restore-crashes"] = "6eddb4feed2728221ca1c44123d3c95b34dc28c935c03861bfdc4e8af8e272bb",
        ["install-plugin"] = "16b3223e2e2416ea8f4a851c30833bcade6dfe6d90c91bd8f3e5e26f48f92772",
        ["build-plugin"] = "4b79ac0fab4fb70ab5674b9ec49eec5f1fe6e9bf5a3c419d256f17691d5e49e5",
        ["capability"] = "ab2a960319172de9b31ce7eaa50a9983c675514b591d43c79c84f8ad1309b23f",
        ["validate"] = "0a9b6aed3fb9321c2d7fed472bcecc188b15a2bc3ff655ee6a9d3a4508d68fd9",
        ["observe"] = "3981ffcd66e70e8e6c25e0b3920d337d64ed78c77cf16fba3d85cc25b6ae66b1",
        ["import"] = "cc06de3315fa3abda6553db7079d76e13146b878021ce1fcb0c3145ff3f5148e",
        ["author-static-mesh"] = "ef0f2cbd05966d523e678b61e244ba605e248aaead3c1d5117b1d3b45360f944",
        ["author-vehicle-skeletal-mesh"] = "e376f9ac865c50fd8e1171df7eb13475d12a631aff63b9eb2b09aaaf0b830248",
        ["author-vehicle-showcase-blueprint"] = "cdd4fd1fc1b085e8a6ac0694e1065b823d507e1977d23aa3b5de8c1aff47682b",
        ["author-production-material"] = "a0bab815a4d9f6c50aa77fc38bf41dda33788818430c7f94506a96534d3f8701",
        ["author-skeleton-edit"] = "d95254af7372e636e47b9b2a08fc3509964966c27b88e4028bc70171a73a6407",
        ["author-bone-edit"] = "75e9d52da39b9e99e4f98368f9ab73c59eeb21efd42e46199de14f4c4399468f",
        ["author-material"] = "1ba8d90e1ef35d585afe08e7ad6eec6ff89d994209d28e6f2c928cc4ab5ef61d",
        ["author-material-function"] = "18976a6accb9231f536c7aeafedae89b27d6c1ba7de538415d1a4a84c2902ae4",
        ["author-material-instance"] = "1f1cbdf0da83d6e2d740ba7ba40d0efd7160e6e509b9bc3aeca3a4501a492b96",
        ["author-widget"] = "e1d549406a58e07cba89a46aa75ad5a4157110106ae7fa68f7c5d91b7ce24917",
        ["author-niagara"] = "07a7d6218e6d26cbc9dfc9caf311cb8ab8c7b8cdc3c9f0be0922658d0c44fb6e",
        ["author-niagara-system"] = "fd73645e345703c8f8affec1551a04dda071076cc42101576287b57f428c3a3a",
        ["author-control-rig"] = "a6a35296558ec212db38b81b01785d479936740484a4a2608491956c6eacf484",
        ["repair-static-mesh"] = "043f6d1f4d5fb8e87b8862fdcd41bde4eef955595eacd409443f187811e99a3a",
        ["repair-texture"] = "c17c5db156be6f7df5e18618e07b21382fcfc26dec1ce8266793edc6684b5b1e",
        ["repair-audio"] = "670a321fcaf456d3b293789ec3b0728692aa7b3d3a05a5925edda9f123394231",
        ["plan"] = "f37090b33ff26de0ab68eaff7ed2232c47d5f9e39b23defc975efa41745892c0",
        ["approve"] = "b57f89d9c78a8f6056d78bd481f756966e84dc04d1b9d292ba7119b27417afe6",
        ["export"] = "23c363c890264297c715f9f9581d387ef8a11a79ca1f0f17189b6590d3598166",
        ["verify-uefn"] = "7292c6e350c2debcd73355869a6cd19e8d0584a8cdc9a6c489edf3e4500f88ba",
        ["rollback"] = "e5d27651c1ddc1d48725f78c1400ce669c3ed69a92fa438e17bbd9176e7cbd4a",
        ["quarantine"] = "73dfc499c5608dc970d75c2e0d87b29d59f3342eb265e6708eb54c9acf09e7e1"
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
        var stdout = command.Equals("discover", StringComparison.Ordinal)
            ? NormalizeDiscoverStdout(result.StandardOutput)
            : result.StandardOutput;

        var snapshot = new JsonObject
        {
            ["command"] = command,
            ["exitCode"] = result.ExitCode,
            ["stdout"] = fixture.Normalize(stdout),
            ["stderr"] = fixture.Normalize(result.StandardError),
            ["artifacts"] = new JsonArray(ChangedTextArtifacts(fixture, before).Select(artifact => artifact).ToArray())
        };
        return snapshot.ToJsonString(JsonOptions);
    }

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
            return parsed.ToJsonString(JsonOptions);
        }
        catch (JsonException)
        {
            return stdout;
        }
    }

    private static JsonObject[] ChangedTextArtifacts(FixtureWorkspace fixture, IReadOnlyDictionary<string, string> before)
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
            artifacts.Add(new JsonObject
            {
                ["path"] = fixture.Normalize(fixture.RelativePath(file)),
                ["content"] = fixture.Normalize(NormalizeJsonIfPossible(text))
            });
        }

        return artifacts.ToArray();
    }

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
            result = Regex.Replace(result, @"\d{14}-[a-f0-9]{9,32}", "<RUN_ID>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}", "<GUID>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"\b[0-9a-f]{64}\b", "<SHA256>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"\b[0-9a-f]{32}\b", "<HEX32>", RegexOptions.IgnoreCase);
            result = Regex.Replace(result, @"[A-Za-z]:[\\/][^\n\r""']+", "<HOST_PATH>");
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
