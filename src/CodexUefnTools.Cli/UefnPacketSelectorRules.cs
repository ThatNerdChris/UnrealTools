namespace CodexUefnTools.Cli;

internal static class UefnPacketSelectorRules
{
    public static bool IsAllExportedSelector(string value)
        => value.Equals("all-exported", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-successful-exports", StringComparison.OrdinalIgnoreCase)
           || value.Equals("exported", StringComparison.OrdinalIgnoreCase);

    public static bool IsAllExportedCurrentUefnContentFilesSelector(string value)
        => value.Equals("all-exported-current-content", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-uefn-content", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-files", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-successful-exports-current-content", StringComparison.OrdinalIgnoreCase)
           || value.Equals("exported-current-content", StringComparison.OrdinalIgnoreCase);

    public static bool IsAllExportedCurrentHashBackedUefnContentFilesSelector(string value)
        => value.Equals("all-exported-current-hash-backed", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-hashbacked", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-content-hash-backed", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-exported-current-content-hashbacked", StringComparison.OrdinalIgnoreCase)
           || value.Equals("all-successful-exports-current-hash-backed", StringComparison.OrdinalIgnoreCase)
           || value.Equals("exported-current-hash-backed", StringComparison.OrdinalIgnoreCase);
}
