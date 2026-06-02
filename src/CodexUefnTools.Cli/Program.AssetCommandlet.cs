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
    private static int RunAssetMode(string mode, Dictionary<string, List<string>> options)
    {
        var assets = CollectAssets(options);
        if (assets.Count == 0)
        {
            return Fail("At least one --asset is required.");
        }

        var request = BaseRequest(options);
        request["assets"] = new JsonArray(assets.Select(x => JsonValue.Create(x)).ToArray());
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase))
        {
            var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
            var outputDir = Path.Combine(StateRoot(), "observations", id);
            Directory.CreateDirectory(outputDir);
            request["observation_output_dir"] = outputDir;
        }
        if (mode.Equals("Observe", StringComparison.OrdinalIgnoreCase)
            && UseLiveEditorRuntimeOption(options))
        {
            return RunLiveEditorObservation(options, request);
        }
        if (mode.Equals("Validate", StringComparison.OrdinalIgnoreCase)
            && UseLiveEditorRuntimeOption(options))
        {
            return RunLiveEditorValidation(options, request);
        }
        return RunCommandletMode(mode, options, request);
    }

    private static bool UseLiveEditorRuntimeOption(Dictionary<string, List<string>> options)
    {
        var runtime = Get(options, "runtime");
        return string.Equals(runtime, "editor", StringComparison.OrdinalIgnoreCase)
            || string.Equals(runtime, "live", StringComparison.OrdinalIgnoreCase)
            || string.Equals(runtime, "live-editor", StringComparison.OrdinalIgnoreCase);
    }

    private static List<string> CollectAssets(Dictionary<string, List<string>> options)
    {
        var assets = new List<string>();
        assets.AddRange(GetMany(options, "asset"));
        foreach (var group in GetMany(options, "assets"))
        {
            assets.AddRange(group.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries));
        }
        return assets.Distinct(StringComparer.OrdinalIgnoreCase).ToList();
    }

    private static JsonObject BaseRequest(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var conflict = (Get(options, "conflict") ?? "ask").Trim().ToLowerInvariant();
        if (conflict is not ("ask" or "skip" or "overwrite"))
        {
            throw new InvalidOperationException("--conflict must be 'ask', 'skip', or 'overwrite'.");
        }

        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["destination_content_path"] = ResolveDestinationContentPath(config, options),
            ["conflict_policy"] = conflict,
            ["conflict_policy_explicit"] = options.ContainsKey("conflict")
        };
    }

    private static int RunCommandletMode(string mode, Dictionary<string, List<string>> options, JsonObject? request = null)
    {
        return RunCommandletModeWithReport(mode, options, request).ExitCode;
    }

    private static ToolReportRun RunCommandletModeWithReport(string mode, Dictionary<string, List<string>> options, JsonObject? request = null)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"{mode}-{id}.json");
        var outPath = Path.Combine(StateRoot(), "reports", $"{mode}-{id}.json");
        if (request is not null)
        {
            SaveJson(requestPath, request);
        }

        var exit = RunUnrealCommandlet(config, mode, request is null ? null : requestPath, outPath, CommandletTimeoutSeconds(options));
        var normalizedExit = exit;
        JsonObject? report = null;
        if (File.Exists(outPath))
        {
            Console.WriteLine(outPath);
            if (exit == 0)
            {
                report = JsonNode.Parse(File.ReadAllText(outPath))?.AsObject();
                if (string.Equals((string?)report?["status"], "failed", StringComparison.OrdinalIgnoreCase))
                {
                    normalizedExit = 1;
                }
                if (mode.Equals("Validate", StringComparison.OrdinalIgnoreCase)
                    && !string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase))
                {
                    normalizedExit = 1;
                }
            }
        }
        return new ToolReportRun(normalizedExit, requestPath, outPath, "", report);
    }

}
