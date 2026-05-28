namespace CodexUefnTools.Cli;

internal static class CliOptions
{
    public static Dictionary<string, List<string>> Parse(string[] args)
    {
        var result = new Dictionary<string, List<string>>(StringComparer.OrdinalIgnoreCase);
        for (var i = 0; i < args.Length; i++)
        {
            var token = args[i];
            if (!token.StartsWith("--", StringComparison.Ordinal))
            {
                result.TryAdd("_", []);
                result["_"].Add(token);
                continue;
            }

            var key = token[2..];
            var value = "true";
            var equalsIndex = key.IndexOf('=');
            if (equalsIndex >= 0)
            {
                value = key[(equalsIndex + 1)..];
                key = key[..equalsIndex];
            }
            else if (i + 1 < args.Length && !args[i + 1].StartsWith("--", StringComparison.Ordinal))
            {
                value = args[++i];
            }

            result.TryAdd(key, []);
            result[key].Add(value);
        }
        return result;
    }

    public static string? Get(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) && values.Count > 0 ? values[^1] : null;

    public static bool Has(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) && values.Any(v => v.Equals("true", StringComparison.OrdinalIgnoreCase));

    public static List<string> GetMany(Dictionary<string, List<string>> options, string key)
        => options.TryGetValue(key, out var values) ? values : [];
}
