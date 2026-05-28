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
    private static int RunEditAssetsWithFreshValidation(string mode, Dictionary<string, List<string>> options, JsonObject request, string assetPath)
    {
        var authorExit = RunCommandletMode(mode, options, request);
        if (authorExit != 0)
        {
            return authorExit;
        }

        var validationRequest = BaseRequest(options);
        validationRequest["assets"] = new JsonArray(JsonValue.Create(assetPath));
        var validationRun = RunCommandletModeWithReport("Validate", options, validationRequest);
        if (validationRun.ExitCode != 0 && !File.Exists(validationRun.ReportPath))
        {
            Console.Error.WriteLine($"Fresh validation commandlet produced no report for {assetPath}; retrying once.");
            Thread.Sleep(TimeSpan.FromSeconds(2));
            validationRun = RunCommandletModeWithReport("Validate", options, validationRequest);
        }
        if (validationRun.ExitCode != 0)
        {
            Console.Error.WriteLine($"Fresh validation failed for authored asset: {assetPath}");
        }
        return validationRun.ExitCode;
    }

    private static bool IsGameAssetPath(string? assetPath)
        => AssetPathRules.IsGameAssetPath(assetPath);

    private static double ParseDoubleOption(string value, string optionName)
    {
        if (!double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out var parsed))
        {
            throw new InvalidOperationException($"{optionName} must be a number.");
        }
        return parsed;
    }

    private static int ParseIntOption(string value, string optionName)
    {
        if (!int.TryParse(value, NumberStyles.Integer, CultureInfo.InvariantCulture, out var parsed))
        {
            throw new InvalidOperationException($"{optionName} must be an integer.");
        }
        return parsed;
    }

    private static JsonArray ParseColorArray(string value, string optionName)
    {
        var parts = value.Split(',', StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length is not (3 or 4))
        {
            throw new InvalidOperationException($"{optionName} must contain r,g,b or r,g,b,a.");
        }

        var array = new JsonArray();
        foreach (var part in parts)
        {
            array.Add(ParseDoubleOption(part, optionName));
        }
        if (parts.Length == 3)
        {
            array.Add(1.0);
        }
        return array;
    }

    private static JsonArray ParseVector3Array(
        string value,
        string optionName,
        Func<double, bool>? isValid = null,
        string? validationMessage = null)
    {
        var parts = value.Split(',', StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length != 3)
        {
            throw new InvalidOperationException($"{optionName} must contain x,y,z.");
        }

        var array = new JsonArray();
        foreach (var part in parts)
        {
            var parsed = ParseDoubleOption(part, optionName);
            if (isValid is not null && !isValid(parsed))
            {
                throw new InvalidOperationException($"{optionName} {validationMessage ?? "contains an invalid value"}.");
            }
            array.Add(parsed);
        }
        return array;
    }

    private static JsonArray ParseDoubleArrayOption(string value, string optionName, Func<double, bool> isValid, string validationMessage)
    {
        var parts = value.Split(',', StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length == 0)
        {
            throw new InvalidOperationException($"{optionName} must contain at least one comma-separated number.");
        }

        var array = new JsonArray();
        foreach (var part in parts)
        {
            var parsed = ParseDoubleOption(part, optionName);
            if (!isValid(parsed))
            {
                throw new InvalidOperationException($"{optionName} {validationMessage}.");
            }
            array.Add(parsed);
        }
        return array;
    }

    private static bool ParseBoolOption(string value, string optionName)
    {
        if (!bool.TryParse(value, out var parsed))
        {
            throw new InvalidOperationException($"{optionName} must be true or false.");
        }
        return parsed;
    }

    private static JsonObject ParseScalarParameterMap(Dictionary<string, List<string>> options)
    {
        var result = new JsonObject();
        foreach (var item in GetMany(options, "scalar"))
        {
            var split = item.Split('=', 2, StringSplitOptions.TrimEntries);
            if (split.Length != 2 || string.IsNullOrWhiteSpace(split[0]))
            {
                throw new InvalidOperationException("--scalar must use Name=value.");
            }
            result[split[0]] = ParseDoubleOption(split[1], "--scalar");
        }
        return result;
    }

    private static JsonObject ParseVectorParameterMap(Dictionary<string, List<string>> options)
    {
        var result = new JsonObject();
        foreach (var item in GetMany(options, "vector"))
        {
            var split = item.Split('=', 2, StringSplitOptions.TrimEntries);
            if (split.Length != 2 || string.IsNullOrWhiteSpace(split[0]))
            {
                throw new InvalidOperationException("--vector must use Name=r,g,b,a.");
            }
            result[split[0]] = ParseColorArray(split[1], "--vector");
        }
        return result;
    }

    private static JsonObject ParseTextureParameterMap(Dictionary<string, List<string>> options)
    {
        var result = new JsonObject();
        foreach (var item in GetMany(options, "texture"))
        {
            var split = item.Split('=', 2, StringSplitOptions.TrimEntries);
            if (split.Length != 2 || string.IsNullOrWhiteSpace(split[0]))
            {
                throw new InvalidOperationException("--texture must use Name=/Game/Texture.");
            }
            if (!IsGameAssetPath(split[1]))
            {
                throw new InvalidOperationException("--texture value must be a /Game/... texture asset path.");
            }
            result[split[0]] = split[1];
        }
        return result;
    }

}
