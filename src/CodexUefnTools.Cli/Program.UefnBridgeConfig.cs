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
    private static void EnsureUefnPythonSettingsConfig(JsonObject config, string defaultEnginePath, string multicastBindAddress)
    {
        var configDir = Path.GetDirectoryName(defaultEnginePath) ?? throw new InvalidOperationException("Unable to resolve UEFN Config directory.");
        Directory.CreateDirectory(configDir);
        UpsertIniSection(
            defaultEnginePath,
            "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
            [
                ("bRemoteExecution", "True"),
                ("RemoteExecutionMulticastGroupEndpoint", UefnPythonRemoteExecutionMulticastGroupEndpoint),
                ("RemoteExecutionMulticastBindAddress", multicastBindAddress),
                ("RemoteExecutionSendBufferSizeBytes", "2097152"),
                ("RemoteExecutionReceiveBufferSizeBytes", "2097152"),
                ("RemoteExecutionMulticastTtl", "0"),
                ("bRunPipInstallOnStartup", "False")
            ]);
        var contentPath = (string?)config["uefnContentPath"];
        if (!string.IsNullOrWhiteSpace(contentPath))
        {
            var pythonDir = Path.Combine(contentPath, "Python");
            UpsertIniArrayValue(
                defaultEnginePath,
                "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
                "+AdditionalPaths",
                $"(Path=\"{ToUnrealConfigPath(pythonDir)}\")");
            foreach (var legacyStartupScript in UefnLegacyStartupScriptConfigValues)
            {
                RemoveIniArrayValue(
                    defaultEnginePath,
                    "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
                    "+StartupScripts",
                    legacyStartupScript);
            }
            UpsertIniArrayValue(
                defaultEnginePath,
                "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]",
                "+StartupScripts",
                UefnStartupScriptConfigCommand);
        }
    }

    private static JsonObject BuildUefnPythonConfigVerification(JsonObject config, string defaultEnginePath)
    {
        const string section = "[/Script/PythonScriptPlugin.PythonScriptPluginSettings]";
        var checks = new JsonArray();
        var status = "passed";
        var configExists = File.Exists(defaultEnginePath);
        var lines = configExists
            ? File.ReadAllLines(defaultEnginePath, Encoding.UTF8).ToList()
            : [];
        var sectionIndex = lines.FindIndex(line => string.Equals(line.Trim(), section, StringComparison.OrdinalIgnoreCase));
        var sectionLines = new List<string>();
        if (sectionIndex >= 0)
        {
            var endIndex = sectionIndex + 1;
            while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
            {
                endIndex++;
            }
            sectionLines = lines
                .Skip(sectionIndex + 1)
                .Take(endIndex - sectionIndex - 1)
                .Select(line => line.Trim())
                .Where(line => !string.IsNullOrWhiteSpace(line))
                .ToList();
        }

        void AddCheck(string name, string expectedLine, bool passed)
        {
            if (!passed)
            {
                status = "failed";
            }
            checks.Add(new JsonObject
            {
                ["name"] = name,
                ["expected"] = expectedLine,
                ["passed"] = passed
            });
        }

        bool HasLine(string expectedLine)
            => sectionLines.Any(line => string.Equals(line, expectedLine, StringComparison.OrdinalIgnoreCase));

        AddCheck("python_settings_section", section, sectionIndex >= 0);
        AddCheck("remote_execution_enabled", "bRemoteExecution=True", HasLine("bRemoteExecution=True"));
        AddCheck("remote_execution_multicast_group", $"RemoteExecutionMulticastGroupEndpoint={UefnPythonRemoteExecutionMulticastGroupEndpoint}", HasLine($"RemoteExecutionMulticastGroupEndpoint={UefnPythonRemoteExecutionMulticastGroupEndpoint}"));
        AddCheck("remote_execution_bind_address", $"RemoteExecutionMulticastBindAddress={UefnPythonRemoteExecutionMulticastBindAddress}", HasLine($"RemoteExecutionMulticastBindAddress={UefnPythonRemoteExecutionMulticastBindAddress}"));
        AddCheck("remote_execution_send_buffer", "RemoteExecutionSendBufferSizeBytes=2097152", HasLine("RemoteExecutionSendBufferSizeBytes=2097152"));
        AddCheck("remote_execution_receive_buffer", "RemoteExecutionReceiveBufferSizeBytes=2097152", HasLine("RemoteExecutionReceiveBufferSizeBytes=2097152"));
        AddCheck("remote_execution_ttl", "RemoteExecutionMulticastTtl=0", HasLine("RemoteExecutionMulticastTtl=0"));
        AddCheck("pip_install_disabled", "bRunPipInstallOnStartup=False", HasLine("bRunPipInstallOnStartup=False"));

        var contentPath = (string?)config["uefnContentPath"];
        if (!string.IsNullOrWhiteSpace(contentPath))
        {
            var pythonDir = ToUnrealConfigPath(Path.Combine(contentPath, "Python"));
            AddCheck("startup_python_additional_path", $"+AdditionalPaths=(Path=\"{pythonDir}\")", HasLine($"+AdditionalPaths=(Path=\"{pythonDir}\")"));
            AddCheck("startup_python_bootstrap_script", $"+StartupScripts={UefnStartupScriptConfigCommand}", HasLine($"+StartupScripts={UefnStartupScriptConfigCommand}"));
        }
        else
        {
            AddCheck("startup_python_additional_path", "config.uefnContentPath", false);
            AddCheck("startup_python_bootstrap_script", "config.uefnContentPath", false);
        }

        return new JsonObject
        {
            ["status"] = status,
            ["path"] = defaultEnginePath,
            ["exists"] = configExists,
            ["section"] = section,
            ["sectionFound"] = sectionIndex >= 0,
            ["checks"] = checks
        };
    }

    private static bool UefnPythonConfigVerificationPassed(JsonObject verification)
        => string.Equals((string?)verification["status"], "passed", StringComparison.OrdinalIgnoreCase);

    private static bool UefnTransientUserConfigMissingIsAllowed(JsonObject userVerification, JsonObject projectVerification, JsonObject legacyUserVerification)
        => (bool?)userVerification["exists"] == false
            && UefnPythonConfigVerificationPassed(projectVerification)
            && UefnPythonConfigVerificationPassed(legacyUserVerification);

    private static string ResolveUefnRoot(JsonObject config)
    {
        var uefnRoot = (string?)config["uefnRoot"];
        if (!string.IsNullOrWhiteSpace(uefnRoot))
        {
            return uefnRoot;
        }

        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        return Path.GetDirectoryName(uefnProjectPath) ?? throw new InvalidOperationException("Unable to resolve UEFN project root.");
    }

    private static string ResolveUefnRevisionControlIgnorePath(JsonObject config)
        => Path.Combine(ResolveUefnRoot(config), ".urcignore");

    private static JsonObject EnsureUefnBridgeRevisionControlIgnore(JsonObject config)
    {
        var path = ResolveUefnRevisionControlIgnorePath(config);
        var status = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var missingPatterns = status["missing_patterns"] as JsonArray ?? new JsonArray();
        if (missingPatterns.Count == 0)
        {
            return status;
        }

        try
        {
            var existedBefore = File.Exists(path);
            var existing = existedBefore ? File.ReadAllText(path, Encoding.UTF8) : "";
            string? backupPath = null;
            if (existedBefore)
            {
                backupPath = Path.Combine(
                    StateRoot(),
                    "backups",
                    "uefn-urcignore",
                    $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24],
                    ".urcignore");
                Directory.CreateDirectory(Path.GetDirectoryName(backupPath)!);
                File.Copy(path, backupPath, overwrite: false);
            }

            var builder = new StringBuilder(existing.TrimEnd('\r', '\n'));
            if (builder.Length > 0)
            {
                builder.AppendLine();
                builder.AppendLine();
            }
            builder.AppendLine("# Codex UEFN verification bridge files.");
            foreach (var pattern in UefnBridgeUrcIgnorePatterns)
            {
                var normalized = NormalizeUrcIgnorePattern(pattern);
                var alreadyPresent = existing
                    .Split(["\r\n", "\n"], StringSplitOptions.None)
                    .Select(NormalizeUrcIgnorePattern)
                    .Any(line => string.Equals(line, normalized, StringComparison.OrdinalIgnoreCase));
                if (!alreadyPresent)
                {
                    builder.AppendLine(pattern);
                }
            }

            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            WriteTextIfChanged(path, builder.ToString());
            status = BuildUefnBridgeRevisionControlIgnoreStatus(config);
            status["changed"] = true;
            status["status"] = (bool?)status["covers_content_python"] == true
                ? existedBefore ? "updated" : "created"
                : "failed";
            status["backup_path"] = backupPath;
            status["existed_before"] = existedBefore;
            return status;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            status["status"] = "failed";
            status["changed"] = false;
            status["error"] = ex.Message;
            return status;
        }
    }

    private static JsonObject BuildUefnBridgeRevisionControlIgnoreStatus(JsonObject config)
    {
        var path = ResolveUefnRevisionControlIgnorePath(config);
        var exists = File.Exists(path);
        var normalizedLines = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        string? readError = null;
        if (exists)
        {
            try
            {
                foreach (var line in File.ReadAllLines(path, Encoding.UTF8))
                {
                    var normalized = NormalizeUrcIgnorePattern(line);
                    if (!string.IsNullOrWhiteSpace(normalized))
                    {
                        normalizedLines.Add(normalized);
                    }
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                readError = ex.Message;
            }
        }

        var requiredPatterns = new JsonArray();
        var missingPatterns = new JsonArray();
        foreach (var pattern in UefnBridgeUrcIgnorePatterns)
        {
            requiredPatterns.Add(pattern);
            if (!normalizedLines.Contains(NormalizeUrcIgnorePattern(pattern)))
            {
                missingPatterns.Add(pattern);
            }
        }

        var coversContentPython = exists && readError is null && missingPatterns.Count == 0;
        var result = new JsonObject
        {
            ["path"] = path,
            ["exists"] = exists,
            ["status"] = readError is not null ? "failed" : coversContentPython ? "passed" : "missing_patterns",
            ["changed"] = false,
            ["purpose"] = "Keep verification-only UEFN Python bridge/status/request files under Content/Python out of UEFN revision control.",
            ["required_patterns"] = requiredPatterns,
            ["missing_patterns"] = missingPatterns,
            ["covers_content_python"] = coversContentPython
        };
        if (readError is not null)
        {
            result["error"] = readError;
        }
        if (exists)
        {
            try
            {
                result["sha256"] = Sha256File(path);
                result["last_write_utc"] = File.GetLastWriteTimeUtc(path).ToString("O");
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                result["hash_error"] = ex.Message;
            }
        }
        return result;
    }

    private static bool UefnBridgeRevisionControlIgnorePassed(JsonObject status)
        => (bool?)status["covers_content_python"] == true
            && !string.Equals((string?)status["status"], "failed", StringComparison.OrdinalIgnoreCase);

    private static string NormalizeUrcIgnorePattern(string? value)
    {
        var trimmed = (value ?? "").Trim();
        if (trimmed.Length == 0 || trimmed.StartsWith("#", StringComparison.Ordinal))
        {
            return "";
        }
        return trimmed
            .Replace('\\', '/')
            .TrimStart('/')
            .TrimStart('.', '/');
    }

    private static string ResolveUefnPythonRemoteExecutionConfigPath(JsonObject config)
        => Path.Combine(ResolveUefnRoot(config), "Config", "DefaultEngine.ini");

    private static string ResolveUefnPythonUserConfigPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrWhiteSpace(localAppData))
        {
            throw new InvalidOperationException("LOCALAPPDATA is unavailable; cannot resolve UEFN user Python config.");
        }
        return Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Config", "WindowsEditor", "Engine.ini");
    }

    private static string ResolveUefnPythonLegacyUserConfigPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrWhiteSpace(localAppData))
        {
            throw new InvalidOperationException("LOCALAPPDATA is unavailable; cannot resolve UEFN legacy user Python config.");
        }
        return Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Config", "WindowsEditor", "DefaultEngine.ini");
    }

    private static string ResolveUefnBridgeConfigStampPath(JsonObject config)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        return Path.Combine(contentPath, "Python", UefnBridgeConfigStampFileName);
    }

    private static IReadOnlyList<UefnBridgeTrackedFile> BuildUefnBridgeTrackedFiles(JsonObject config)
    {
        var files = new List<UefnBridgeTrackedFile>
        {
            new("project_remote_execution_config", ResolveUefnPythonRemoteExecutionConfigPath(config), IsRemoteConfig: true, RequiresStartupReload: true),
            new("user_remote_execution_config", ResolveUefnPythonUserConfigPath(), IsRemoteConfig: true, RequiresStartupReload: true),
            new("legacy_user_remote_execution_config", ResolveUefnPythonLegacyUserConfigPath(), IsRemoteConfig: true, RequiresStartupReload: true),
            new("project_revision_control_ignore", ResolveUefnRevisionControlIgnorePath(config), IsRemoteConfig: false, RequiresStartupReload: false)
        };

        var contentPath = (string?)config["uefnContentPath"];
        if (!string.IsNullOrWhiteSpace(contentPath))
        {
            var pythonDir = Path.Combine(contentPath, "Python");
            files.Add(new("startup_bridge_module", Path.Combine(pythonDir, "codex_uefn_verify_bridge.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("startup_script", Path.Combine(pythonDir, "codex_uefn_verify_startup.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("startup_init_unreal", Path.Combine(pythonDir, "init_unreal.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("package_bridge_init", Path.Combine(pythonDir, "codex_uefn_verify", "__init__.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("python_activation_probe_script", Path.Combine(pythonDir, "codex_uefn_python_probe.py"), IsRemoteConfig: false, RequiresStartupReload: true));
            files.Add(new("manual_bridge_script", Path.Combine(pythonDir, "codex_uefn_verify_manual.py"), IsRemoteConfig: false, RequiresStartupReload: false));
            files.Add(new("http_verification_bridge_script", Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py"), IsRemoteConfig: false, RequiresStartupReload: false));
        }

        return files;
    }

    private static string WriteUefnBridgeConfigStamp(JsonObject config)
    {
        var stampPath = ResolveUefnBridgeConfigStampPath(config);
        SaveJson(stampPath, BuildUefnBridgeConfigStamp(config, ReadUefnBridgeConfigStamp(stampPath)));
        return stampPath;
    }

    private static JsonObject? ReadUefnBridgeConfigStamp(string stampPath)
    {
        if (!File.Exists(stampPath))
        {
            return null;
        }

        try
        {
            return JsonNode.Parse(File.ReadAllText(stampPath, Encoding.UTF8))?.AsObject();
        }
        catch (Exception ex) when (ex is JsonException or IOException or UnauthorizedAccessException)
        {
            return null;
        }
    }

    private static Dictionary<string, JsonObject> BuildPreviousUefnBridgeStampFiles(JsonObject? previousStamp)
    {
        var files = new Dictionary<string, JsonObject>(StringComparer.OrdinalIgnoreCase);
        if (previousStamp?["files"] is not JsonArray previousFiles)
        {
            return files;
        }

        foreach (var entry in previousFiles.OfType<JsonObject>())
        {
            var role = (string?)entry["role"];
            if (!string.IsNullOrWhiteSpace(role) && !files.ContainsKey(role))
            {
                files[role] = entry;
            }
        }
        return files;
    }

    private static JsonObject BuildUefnBridgeConfigStamp(JsonObject config, JsonObject? previousStamp = null)
    {
        var files = new JsonArray();
        var previousFiles = BuildPreviousUefnBridgeStampFiles(previousStamp);
        foreach (var trackedFile in BuildUefnBridgeTrackedFiles(config))
        {
            previousFiles.TryGetValue(trackedFile.Role, out var previousFile);
            files.Add(BuildUefnBridgeTrackedFileSnapshot(trackedFile, previousFile));
        }

        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["purpose"] = "UEFN Python bridge config and local Python permission content stamp used to distinguish real bridge changes from UEFN rewriting identical user config at startup.",
            ["files"] = files,
            ["localProjectPythonUserSetting"] = BuildUefnLocalProjectPythonUserSettingStampSnapshot(config, previousStamp?["localProjectPythonUserSetting"] as JsonObject)
        };
    }

    private static JsonObject BuildUefnBridgeTrackedFileSnapshot(UefnBridgeTrackedFile trackedFile, JsonObject? previousStampFile = null)
    {
        var snapshot = new JsonObject
        {
            ["role"] = trackedFile.Role,
            ["path"] = trackedFile.Path,
            ["is_remote_config"] = trackedFile.IsRemoteConfig,
            ["requires_startup_reload"] = trackedFile.RequiresStartupReload,
            ["exists"] = File.Exists(trackedFile.Path)
        };

        if ((bool?)snapshot["exists"] == true)
        {
            var currentLastWriteUtc = File.GetLastWriteTimeUtc(trackedFile.Path);
            snapshot["last_write_utc"] = currentLastWriteUtc.ToString("O");
            snapshot["last_write_utc_source"] = "current_file_mtime";
            try
            {
                var currentSha256 = Sha256File(trackedFile.Path);
                snapshot["sha256"] = currentSha256;
                var previousSha256 = (string?)previousStampFile?["sha256"];
                var previousLastWrite = TryParseDateTimeOffset((string?)previousStampFile?["last_write_utc"]);
                if (!string.IsNullOrWhiteSpace(previousSha256)
                    && string.Equals(currentSha256, previousSha256, StringComparison.OrdinalIgnoreCase)
                    && previousLastWrite.HasValue)
                {
                    var preservedLastWriteUtc = previousLastWrite.Value.UtcDateTime <= currentLastWriteUtc
                        ? previousLastWrite.Value.UtcDateTime
                        : currentLastWriteUtc;
                    snapshot["last_write_utc"] = preservedLastWriteUtc.ToString("O");
                    snapshot["last_write_utc_source"] = "previous_stamp_matching_content";
                    snapshot["current_file_last_write_utc"] = currentLastWriteUtc.ToString("O");
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                snapshot["sha256_error"] = ex.GetType().Name;
            }
        }

        return snapshot;
    }

    private static JsonObject BuildUefnBridgeConfigStampStatus(JsonObject config)
    {
        var stampPath = ResolveUefnBridgeConfigStampPath(config);
        var status = new JsonObject
        {
            ["path"] = stampPath,
            ["exists"] = File.Exists(stampPath),
            ["status"] = "missing",
            ["files"] = new JsonArray()
        };

        JsonObject? stamp = null;
        if (File.Exists(stampPath))
        {
            try
            {
                stamp = JsonNode.Parse(File.ReadAllText(stampPath, Encoding.UTF8))?.AsObject();
                status["status"] = stamp is null ? "unreadable" : "matched";
                status["generated_utc"] = (string?)stamp?["generatedUtc"];
            }
            catch (Exception ex) when (ex is JsonException or IOException or UnauthorizedAccessException)
            {
                status["status"] = "unreadable";
                status["read_error"] = ex.GetType().Name;
            }
        }

        var stampedFiles = new Dictionary<string, JsonObject>(StringComparer.OrdinalIgnoreCase);
        if (stamp?["files"] is JsonArray stampFileArray)
        {
            foreach (var entry in stampFileArray.OfType<JsonObject>())
            {
                var role = (string?)entry["role"];
                if (!string.IsNullOrWhiteSpace(role) && !stampedFiles.ContainsKey(role))
                {
                    stampedFiles[role] = entry;
                }
            }
        }

        var missingStampEntryCount = 0;
        var missingCurrentFileCount = 0;
        var contentMismatchCount = 0;
        var stampMatchedContentCount = 0;
        var fallbackMtimeCount = 0;
        var files = (JsonArray)status["files"]!;
        foreach (var trackedFile in BuildUefnBridgeTrackedFiles(config))
        {
            var current = BuildUefnBridgeTrackedFileSnapshot(trackedFile);
            var currentExists = (bool?)current["exists"] == true;
            var currentSha256 = (string?)current["sha256"];
            var currentLastWrite = TryParseDateTimeOffset((string?)current["last_write_utc"]);
            stampedFiles.TryGetValue(trackedFile.Role, out var stamped);
            var stampEntryExists = stamped is not null;
            var stampedSha256 = (string?)stamped?["sha256"];
            var stampedLastWrite = TryParseDateTimeOffset((string?)stamped?["last_write_utc"]);
            var contentMatchesStamp = currentExists
                && !string.IsNullOrWhiteSpace(currentSha256)
                && !string.IsNullOrWhiteSpace(stampedSha256)
                && string.Equals(currentSha256, stampedSha256, StringComparison.OrdinalIgnoreCase);

            if (!stampEntryExists)
            {
                missingStampEntryCount++;
            }
            if (!currentExists)
            {
                missingCurrentFileCount++;
            }
            if (stampEntryExists && currentExists && !contentMatchesStamp)
            {
                contentMismatchCount++;
            }

            DateTimeOffset? effectiveLastWrite = currentLastWrite;
            var effectiveLastWriteSource = "current_file_mtime";
            if (contentMatchesStamp && stampedLastWrite.HasValue)
            {
                effectiveLastWrite = stampedLastWrite.Value;
                effectiveLastWriteSource = "stamp_matching_content";
                stampMatchedContentCount++;
            }
            else if (!currentExists)
            {
                effectiveLastWriteSource = "missing_file";
            }
            else
            {
                fallbackMtimeCount++;
            }

            current["stamp_entry_exists"] = stampEntryExists;
            current["stamp_sha256"] = stampedSha256;
            current["stamp_last_write_utc"] = stampedLastWrite?.ToString("O");
            current["stamp_last_write_utc_source"] = (string?)stamped?["last_write_utc_source"];
            current["stamp_current_file_last_write_utc"] = (string?)stamped?["current_file_last_write_utc"];
            current["content_matches_stamp"] = contentMatchesStamp;
            current["effective_last_write_source"] = effectiveLastWriteSource;
            if (effectiveLastWrite.HasValue)
            {
                current["effective_last_write_utc"] = effectiveLastWrite.Value.UtcDateTime.ToString("O");
            }
            files.Add(current);
        }

        var fileObjects = files.OfType<JsonObject>().ToArray();
        var transientUserConfigMissing = fileObjects.Any(file =>
            string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase)
            && (bool?)file["exists"] != true);
        var durableRemoteConfigsMatchStamp = fileObjects
            .Where(file =>
            {
                var role = (string?)file["role"];
                return string.Equals(role, "project_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(role, "legacy_user_remote_execution_config", StringComparison.OrdinalIgnoreCase);
            })
            .All(file => (bool?)file["exists"] == true && (bool?)file["content_matches_stamp"] == true);
        var transientUserConfigMissingAllowed = missingStampEntryCount == 0
            && contentMismatchCount == 0
            && missingCurrentFileCount == 1
            && transientUserConfigMissing
            && durableRemoteConfigsMatchStamp;

        if (transientUserConfigMissingAllowed)
        {
            foreach (var file in fileObjects)
            {
                if (string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                    && (bool?)file["exists"] != true)
                {
                    file["missing_allowed"] = true;
                    file["missing_allowed_reason"] = "uefn.transient_user_engine_config_removed";
                }
            }
        }

        if (File.Exists(stampPath) && stamp is not null)
        {
            status["status"] = missingStampEntryCount == 0 && contentMismatchCount == 0
                ? missingCurrentFileCount == 0
                    ? "matched"
                    : transientUserConfigMissingAllowed
                        ? "matched_with_transient_user_config_missing"
                        : "mismatched"
                : "mismatched";
        }
        status["missing_stamp_entry_count"] = missingStampEntryCount;
        status["missing_current_file_count"] = missingCurrentFileCount;
        status["missing_allowed_current_file_count"] = transientUserConfigMissingAllowed ? 1 : 0;
        status["content_mismatch_count"] = contentMismatchCount;
        status["stamp_matched_content_count"] = stampMatchedContentCount;
        status["fallback_current_mtime_count"] = fallbackMtimeCount;
        status["local_project_python_user_setting"] = BuildUefnLocalProjectPythonUserSettingStampStatus(
            config,
            stamp?["localProjectPythonUserSetting"] as JsonObject);
        return status;
    }

    private static bool ShouldIgnoreTransientUserRemoteConfigForRestartCutoff(IReadOnlyCollection<JsonObject> files)
    {
        var durableConfigsMatch = files
            .Where(file =>
            {
                var role = (string?)file["role"];
                return string.Equals(role, "project_remote_execution_config", StringComparison.OrdinalIgnoreCase)
                    || string.Equals(role, "legacy_user_remote_execution_config", StringComparison.OrdinalIgnoreCase);
            })
            .ToArray();
        return durableConfigsMatch.Length == 2
            && durableConfigsMatch.All(file =>
                (bool?)file["exists"] == true
                && (bool?)file["content_matches_stamp"] == true
                && TryParseDateTimeOffset((string?)file["effective_last_write_utc"]).HasValue);
    }

    private static DateTime? MaxEffectiveTrackedFileLastWriteUtc(
        JsonObject stampStatus,
        string boolPropertyName,
        bool ignoreTransientUserRemoteConfigWhenDurableConfigsMatch = false)
    {
        if (stampStatus["files"] is not JsonArray files)
        {
            return null;
        }

        var fileObjects = files.OfType<JsonObject>().ToArray();
        var ignoreTransientUserRemoteConfig = ignoreTransientUserRemoteConfigWhenDurableConfigsMatch
            && ShouldIgnoreTransientUserRemoteConfigForRestartCutoff(fileObjects);
        DateTime? latest = null;
        foreach (var file in fileObjects)
        {
            if ((bool?)file[boolPropertyName] != true)
            {
                continue;
            }
            if (ignoreTransientUserRemoteConfig
                && string.Equals((string?)file["role"], "user_remote_execution_config", StringComparison.OrdinalIgnoreCase))
            {
                file["ignored_for_restart_cutoff"] = true;
                file["ignored_for_restart_cutoff_reason"] = "durable_project_and_legacy_remote_configs_match";
                continue;
            }
            var parsed = TryParseDateTimeOffset((string?)file["effective_last_write_utc"]);
            if (!parsed.HasValue)
            {
                continue;
            }
            var value = parsed.Value.UtcDateTime;
            if (!latest.HasValue || value > latest.Value)
            {
                latest = value;
            }
        }
        return latest;
    }

    private static bool? ReadUefnProjectPythonEnabled(JsonObject config)
    {
        var uefnProjectPath = (string?)config["uefnProject"];
        if (string.IsNullOrWhiteSpace(uefnProjectPath) || !File.Exists(uefnProjectPath))
        {
            return null;
        }

        try
        {
            var project = JsonNode.Parse(File.ReadAllText(uefnProjectPath))?.AsObject();
            var dataSets = project?["dataSets"] as JsonObject;
            var experimental = dataSets?["experimental"] as JsonObject;
            var pythonExperimental = experimental?["pythonExperimental"] as JsonObject;
            if (pythonExperimental is null && project?["pythonExperimental"] is JsonObject topLevelPythonExperimental)
            {
                pythonExperimental = topLevelPythonExperimental;
            }
            return (bool?)pythonExperimental?["bEnablePythonForProject"];
        }
        catch
        {
            return null;
        }
    }

    private static JsonObject BuildUefnLocalProjectPythonUserSettingStampSnapshot(JsonObject config, JsonObject? previousStamp = null)
    {
        var diagnostics = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var settingsPath = (string?)diagnostics["settings_path"] ?? ResolveUefnEditorPerProjectUserSettingsPath();
        var projectId = ((string?)diagnostics["project_id"] ?? "").Trim();
        var enabled = (bool?)diagnostics["enabled"];
        var snapshot = new JsonObject
        {
            ["role"] = "local_project_python_user_setting",
            ["path"] = settingsPath,
            ["section"] = UefnValkyrieEditorConfigSection,
            ["key"] = UefnValkyrieLocalPythonPerProjectKey,
            ["project_id"] = projectId,
            ["sha256_scope"] = "normalized_project_entry",
            ["exists"] = File.Exists(settingsPath),
            ["section_found"] = (bool?)diagnostics["section_found"] == true,
            ["entry_found"] = (bool?)diagnostics["entry_found"] == true,
            ["enabled"] = enabled,
            ["raw_line"] = (string?)diagnostics["raw_line"] ?? "",
            ["requires_local_project_python_reload"] = true
        };

        if ((bool?)snapshot["exists"] != true)
        {
            return snapshot;
        }

        var currentLastWriteUtc = File.GetLastWriteTimeUtc(settingsPath);
        snapshot["last_write_utc"] = currentLastWriteUtc.ToString("O");
        snapshot["last_write_utc_source"] = "current_file_mtime";

        if (string.IsNullOrWhiteSpace(projectId) || !enabled.HasValue)
        {
            return snapshot;
        }

        var normalizedEntry = BuildUefnLocalProjectPythonUserSettingSignature(projectId, enabled.Value);
        snapshot["normalized_entry"] = normalizedEntry;
        snapshot["sha256"] = Sha256Text(normalizedEntry);

        var previousSha256 = (string?)previousStamp?["sha256"];
        var previousLastWrite = TryParseDateTimeOffset((string?)previousStamp?["last_write_utc"]);
        if (!string.IsNullOrWhiteSpace(previousSha256)
            && string.Equals((string?)snapshot["sha256"], previousSha256, StringComparison.OrdinalIgnoreCase)
            && previousLastWrite.HasValue)
        {
            var preservedLastWriteUtc = previousLastWrite.Value.UtcDateTime <= currentLastWriteUtc
                ? previousLastWrite.Value.UtcDateTime
                : currentLastWriteUtc;
            snapshot["last_write_utc"] = preservedLastWriteUtc.ToString("O");
            snapshot["last_write_utc_source"] = "previous_stamp_matching_normalized_entry";
            snapshot["current_file_last_write_utc"] = currentLastWriteUtc.ToString("O");
        }

        return snapshot;
    }

    private static JsonObject BuildUefnLocalProjectPythonUserSettingStampStatus(JsonObject config, JsonObject? stamped)
    {
        var current = BuildUefnLocalProjectPythonUserSettingStampSnapshot(config);
        var currentExists = (bool?)current["exists"] == true;
        var currentSha256 = (string?)current["sha256"];
        var currentLastWrite = TryParseDateTimeOffset((string?)current["last_write_utc"]);
        var stampEntryExists = stamped is not null;
        var stampedSha256 = (string?)stamped?["sha256"];
        var stampedLastWrite = TryParseDateTimeOffset((string?)stamped?["last_write_utc"]);
        var contentMatchesStamp = currentExists
            && !string.IsNullOrWhiteSpace(currentSha256)
            && !string.IsNullOrWhiteSpace(stampedSha256)
            && string.Equals(currentSha256, stampedSha256, StringComparison.OrdinalIgnoreCase);

        DateTimeOffset? effectiveLastWrite = currentLastWrite;
        var effectiveLastWriteSource = currentExists ? "current_file_mtime" : "missing_file";
        if (contentMatchesStamp && stampedLastWrite.HasValue)
        {
            effectiveLastWrite = stampedLastWrite.Value;
            effectiveLastWriteSource = "stamp_matching_normalized_entry";
        }

        current["stamp_entry_exists"] = stampEntryExists;
        current["stamp_sha256"] = stampedSha256;
        current["stamp_last_write_utc"] = stampedLastWrite?.ToString("O");
        current["stamp_last_write_utc_source"] = (string?)stamped?["last_write_utc_source"];
        current["stamp_current_file_last_write_utc"] = (string?)stamped?["current_file_last_write_utc"];
        current["content_matches_stamp"] = contentMatchesStamp;
        current["effective_last_write_source"] = effectiveLastWriteSource;
        if (effectiveLastWrite.HasValue)
        {
            current["effective_last_write_utc"] = effectiveLastWrite.Value.UtcDateTime.ToString("O");
        }

        var sameContentRewriteObserved = contentMatchesStamp
            && currentLastWrite.HasValue
            && effectiveLastWrite.HasValue
            && currentLastWrite.Value.UtcDateTime > effectiveLastWrite.Value.UtcDateTime;
        current["same_content_rewrite_observed"] = sameContentRewriteObserved;
        current["rewrite_ignored_for_restart_cutoff"] = sameContentRewriteObserved;
        current["restart_cutoff_policy"] = "local_project_python_setting_uses_stamp_matching_normalized_entry_when_content_matches";
        current["status"] = !stampEntryExists
            ? "missing_stamp_entry"
            : contentMatchesStamp
                ? "matched"
                : currentExists
                    ? "mismatched"
                    : "current_setting_missing";
        return current;
    }

}
