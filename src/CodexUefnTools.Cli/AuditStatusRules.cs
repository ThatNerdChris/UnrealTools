namespace CodexUefnTools.Cli;

internal static class AuditStatusRules
{
    public static bool IsBuildDocAuditStatusAccepted(string status)
        => status.Equals("passed", StringComparison.OrdinalIgnoreCase)
            || status.Equals("passed_with_documented_limits", StringComparison.OrdinalIgnoreCase)
            || status.Equals("documented_unavailable", StringComparison.OrdinalIgnoreCase);
}
