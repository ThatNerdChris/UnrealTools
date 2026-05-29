namespace CodexUefnTools.Cli;

internal static partial class Program
{
    private static string NormalizeUefnVerificationRuntime(string runtime)
    {
        var normalized = runtime.Trim().ToLowerInvariant();
        return normalized switch
        {
            "" or "auto" => "auto",
            "staging-integrity" or "staging" or "host" or "host-staging" or "host-integrity" or "file-integrity" => "staging-integrity",
            "reflection" or "asset-reflection" or "verse-reflection" or "verse-digest" or "asset-digest" => "reflection",
            "asset-registry" or "registry" or "uefn-asset-registry" or "asset-registry-cache" or "cached-asset-registry" => "asset-registry",
            "cmdlink-asset-registry" or "cmdlink-registry" or "live-asset-registry" or "uefn-live-asset-registry" or "live-registry" => "cmdlink-asset-registry",
            "remote" or "live" or "editor" or "live-editor" or "remote-execution" => "remote",
            "commandlet" or "python-commandlet" or "python_script_commandlet" or "http-bridge" or "http" or "live-http" or "live-bridge" or "verification-bridge" or "uefn-http-bridge" or "editor-script" or "execute-python-script" or "execute-python" or "editor-execute-python" or "editor-exec" or "startup" or "startup-bridge" or "editor-startup" or "pending" or "manual" or "manual-bridge" or "manual-pending" or "defer" or "deferred" or "startup-pending" or "pending-startup" or "pending-status" or "status" or "startup-status" or "pending_startup_status" => throw new InvalidOperationException($"Retired --runtime for verify-uefn: {runtime}. Use staging-integrity, reflection, asset-registry, cmdlink-asset-registry, or remote. Retired Python bridge transports no longer imply UEFN verification."),
            _ => throw new InvalidOperationException($"Unsupported --runtime for verify-uefn: {runtime}. Use auto, staging-integrity, remote, reflection, asset-registry, or cmdlink-asset-registry.")
        };
    }

    private static string UefnVerificationRuntimeName(string runtime)
        => runtime switch
        {
            "staging-integrity" => "uefn_host_staging_integrity",
            "reflection" => "uefn_generated_verse_asset_reflection",
            "asset-registry" => "uefn_generated_asset_registry_cache",
            "cmdlink-asset-registry" => "uefn_live_cmdlink_asset_registry",
            "remote" => "uefn_editor_python_remote_execution",
            _ => runtime
        };

    private static bool IsFreshUefnLaunchRuntime(string runtime)
        => false;
}
