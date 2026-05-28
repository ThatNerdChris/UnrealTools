namespace CodexUefnTools.Cli;

internal static class AssetPathRules
{
    public static bool IsGameAssetPath(string? assetPath)
        => !string.IsNullOrWhiteSpace(assetPath) && assetPath.StartsWith("/Game/", StringComparison.Ordinal);
}
