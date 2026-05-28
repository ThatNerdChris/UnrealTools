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
    private static string BuildUefnLocalProjectPythonUserSettingSignature(string projectId, bool enabled)
        => string.Join(
            "\n",
            "uefn-local-project-python-user-setting/v1",
            $"section={UefnValkyrieEditorConfigSection}",
            $"key={UefnValkyrieLocalPythonPerProjectKey}",
            $"project_id={projectId.Trim().ToLowerInvariant()}",
            $"enabled={(enabled ? "true" : "false")}");

    private static JsonObject BuildUefnLocalEditorPythonModeDiagnostics()
    {
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var result = new JsonObject
        {
            ["settings_path"] = settingsPath,
            ["settings_exists"] = File.Exists(settingsPath),
            ["purpose"] = "surface UEFN local editor Python-related gates without mutating restrictive-mode or user override values"
        };

        if (!File.Exists(settingsPath))
        {
            result["status"] = "settings_missing";
            return result;
        }

        var lines = File.ReadAllLines(settingsPath, Encoding.UTF8);
        result["status"] = "checked";
        var valkyrieEditorConfig = BuildIniSectionValueDiagnostics(
            lines,
            UefnValkyrieEditorConfigSection,
            ["bValkyrieMode", "bValkyrieRestrictiveMode", "bSaveValkyrieRestrictiveMode", UefnValkyrieLocalPythonPerProjectKey]);
        var pythonScriptPluginUserSettings = BuildIniSectionValueDiagnostics(
            lines,
            UefnPythonScriptPluginUserSettingsSection,
            ["EnablePythonOverride"]);
        result["valkyrie_editor_config"] = valkyrieEditorConfig;
        result["python_script_plugin_user_settings"] = pythonScriptPluginUserSettings;

        var valkyrieValues = valkyrieEditorConfig["values"] as JsonObject;
        var pythonValues = pythonScriptPluginUserSettings["values"] as JsonObject;
        var valkyrieMode = ParseNullableIniBool((string?)valkyrieValues?["bValkyrieMode"]);
        var valkyrieRestrictiveMode = ParseNullableIniBool((string?)valkyrieValues?["bValkyrieRestrictiveMode"]);
        var saveValkyrieRestrictiveMode = ParseNullableIniBool((string?)valkyrieValues?["bSaveValkyrieRestrictiveMode"]);
        var enablePythonOverride = ((string?)pythonValues?["EnablePythonOverride"] ?? "").Trim();
        result["bValkyrieMode"] = valkyrieMode;
        result["bValkyrieRestrictiveMode"] = valkyrieRestrictiveMode;
        result["bSaveValkyrieRestrictiveMode"] = saveValkyrieRestrictiveMode;
        result["enablePythonOverride"] = enablePythonOverride;
        result["restrictive_mode_assessment"] = BuildUefnValkyrieRestrictiveModeAssessment(valkyrieRestrictiveMode);
        result["recentRestrictiveModeExperiment"] = BuildRecentUefnRestrictiveModeExperimentAssessment(valkyrieRestrictiveMode, settingsPath);
        return result;
    }

    private static IReadOnlyList<(string Role, string Path)> BuildUefnPythonLifecycleConfigTargets(JsonObject config)
        => new List<(string Role, string Path)>
        {
            ("project_default_engine_config", ResolveUefnPythonRemoteExecutionConfigPath(config)),
            ("user_engine_config", ResolveUefnPythonUserConfigPath()),
            ("legacy_user_default_engine_config", ResolveUefnPythonLegacyUserConfigPath())
        };

    private static JsonObject BuildUefnPythonLifecycleDynamicConfigDiagnostics(JsonObject config)
    {
        var targets = new JsonArray();
        var staticOverrideCount = 0;
        var dynamicOverrideCount = 0;
        var configuredCount = 0;

        foreach (var target in BuildUefnPythonLifecycleConfigTargets(config))
        {
            var targetObject = new JsonObject
            {
                ["role"] = target.Role,
                ["path"] = target.Path,
                ["exists"] = File.Exists(target.Path),
                ["section"] = UefnConsoleVariablesSection,
                ["key"] = UefnPythonLifecycleDynamicCvarKey,
                ["value"] = null,
                ["parsed_dynamic"] = null,
                ["line_number"] = null
            };

            if (File.Exists(target.Path))
            {
                try
                {
                    var lines = File.ReadAllLines(target.Path, Encoding.UTF8);
                    var sectionIndex = FindIniSectionIndex(lines, UefnConsoleVariablesSection);
                    targetObject["section_found"] = sectionIndex >= 0;
                    if (sectionIndex >= 0)
                    {
                        var entry = FindIniScalarValue(lines, sectionIndex, UefnPythonLifecycleDynamicCvarKey);
                        targetObject["value"] = entry.Value;
                        targetObject["line_number"] = entry.LineIndex >= 0 ? entry.LineIndex + 1 : null;
                        var parsed = ParseNullableIniBool(entry.Value);
                        targetObject["parsed_dynamic"] = parsed;
                        if (parsed.HasValue)
                        {
                            configuredCount++;
                            if (parsed.Value)
                            {
                                dynamicOverrideCount++;
                            }
                            else
                            {
                                staticOverrideCount++;
                            }
                        }
                    }
                }
                catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
                {
                    targetObject["read_error"] = ex.GetType().Name;
                }
            }
            else
            {
                targetObject["section_found"] = false;
            }

            targets.Add(targetObject);
        }

        var status = staticOverrideCount > 0 && dynamicOverrideCount > 0
            ? "conflicting_overrides"
            : staticOverrideCount > 0
                ? "static_override_configured"
                : dynamicOverrideCount > 0
                    ? "dynamic_override_configured"
                    : "not_configured";

        return new JsonObject
        {
            ["status"] = status,
            ["section"] = UefnConsoleVariablesSection,
            ["key"] = UefnPythonLifecycleDynamicCvarKey,
            ["configured_count"] = configuredCount,
            ["static_override_count"] = staticOverrideCount,
            ["dynamic_override_count"] = dynamicOverrideCount,
            ["targets"] = targets,
            ["settings_change_can_prove_python_initialization"] = false,
            ["message"] = status switch
            {
                "static_override_configured" => "One or more UEFN config files request Engine.Python.IsPythonLifeCycleDynamic=0. This is only a startup experiment until a reopened UEFN session logs Python interpreter initialization and bridge/load-asset proof.",
                "dynamic_override_configured" => "One or more UEFN config files explicitly request Engine.Python.IsPythonLifeCycleDynamic=1. Current live evidence still requires interpreter initialization before package-load verification can pass.",
                "conflicting_overrides" => "UEFN config files contain conflicting Engine.Python.IsPythonLifeCycleDynamic values; runtime log evidence decides what actually loaded.",
                _ => "No explicit Engine.Python.IsPythonLifeCycleDynamic override is configured in the tracked UEFN project/user engine config files."
            }
        };
    }

    private static bool SetUefnPythonLifecycleDynamicConfig(
        JsonObject config,
        bool lifecycleDynamic,
        bool dryRun,
        JsonArray changedTargets)
    {
        var changed = false;
        var value = lifecycleDynamic ? "1" : "0";
        foreach (var target in BuildUefnPythonLifecycleConfigTargets(config))
        {
            var lines = File.Exists(target.Path)
                ? File.ReadAllLines(target.Path, Encoding.UTF8).ToList()
                : [];
            var targetChanged = SetIniScalarValue(lines, UefnConsoleVariablesSection, UefnPythonLifecycleDynamicCvarKey, value);
            if (!targetChanged)
            {
                continue;
            }

            changed = true;
            changedTargets.Add(new JsonObject
            {
                ["role"] = target.Role,
                ["path"] = target.Path,
                ["section"] = UefnConsoleVariablesSection,
                ["key"] = UefnPythonLifecycleDynamicCvarKey,
                ["value"] = value,
                ["dry_run"] = dryRun
            });
            if (!dryRun)
            {
                Directory.CreateDirectory(Path.GetDirectoryName(target.Path) ?? StateRoot());
                WriteAllLinesIfChanged(target.Path, lines);
            }
        }
        return changed;
    }

    private static bool RestoreUefnPythonModeReportBackups(
        JsonObject config,
        string restoreOption,
        bool dryRun,
        JsonArray restoredTargets)
    {
        var reportPath = Path.GetFullPath(restoreOption);
        if (!File.Exists(reportPath) || !string.Equals(Path.GetExtension(reportPath), ".json", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }

        var report = TryLoadJsonObject(reportPath);
        if (report?["backupPaths"] is not JsonObject backupPaths || backupPaths.Count == 0)
        {
            return false;
        }

        var restoreTargets = BuildUefnPythonModeRestoreTargets(config);
        var restoredAny = false;
        foreach (var property in backupPaths)
        {
            var role = property.Key;
            if (!restoreTargets.TryGetValue(role, out var targetPath))
            {
                continue;
            }

            var backupObject = property.Value as JsonObject;
            var backupPath = ((string?)backupObject?["backup_path"] ?? "").Trim();
            var existedAtBackup = (bool?)backupObject?["exists"] == true;
            var restored = new JsonObject
            {
                ["role"] = role,
                ["path"] = targetPath,
                ["backup_path"] = backupPath,
                ["existed_at_backup"] = existedAtBackup,
                ["dry_run"] = dryRun
            };
            if (string.IsNullOrWhiteSpace(backupPath) || !File.Exists(backupPath))
            {
                if (!existedAtBackup)
                {
                    restoredAny = true;
                    restored["status"] = dryRun ? "would_remove_created_file" : "removed_created_file";
                    if (!dryRun && File.Exists(targetPath))
                    {
                        File.Delete(targetPath);
                    }
                    restoredTargets.Add(restored);
                    continue;
                }
                restored["status"] = "backup_missing_skipped";
                restoredTargets.Add(restored);
                continue;
            }

            restoredAny = true;
            if (!dryRun)
            {
                Directory.CreateDirectory(Path.GetDirectoryName(targetPath) ?? StateRoot());
                File.Copy(backupPath, targetPath, overwrite: true);
                restored["status"] = "restored";
            }
            else
            {
                restored["status"] = "would_restore";
            }
            restoredTargets.Add(restored);
        }

        return restoredAny;
    }

    private static Dictionary<string, string> BuildUefnPythonModeRestoreTargets(JsonObject config)
    {
        var targets = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
        {
            ["editor_per_project_user_settings"] = ResolveUefnEditorPerProjectUserSettingsPath()
        };
        foreach (var target in BuildUefnPythonLifecycleConfigTargets(config))
        {
            targets[target.Role] = target.Path;
        }
        return targets;
    }

    private static bool? ParseNullableIniBool(string? value)
    {
        if (string.IsNullOrWhiteSpace(value))
        {
            return null;
        }

        var normalized = value.Trim();
        if (string.Equals(normalized, "true", StringComparison.OrdinalIgnoreCase)
            || string.Equals(normalized, "1", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }
        if (string.Equals(normalized, "false", StringComparison.OrdinalIgnoreCase)
            || string.Equals(normalized, "0", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }
        return null;
    }

    private static JsonObject BuildUefnValkyrieRestrictiveModeAssessment(bool? valkyrieRestrictiveMode)
    {
        if (valkyrieRestrictiveMode == true)
        {
            return new JsonObject
            {
                ["status"] = "restrictive_mode_enabled_not_mutated",
                ["can_prove_python_blocker"] = false,
                ["message"] = "UEFN local editor settings have bValkyrieRestrictiveMode=True. Current evidence treats this as a relevant remaining gate for Python activation diagnostics, but does not mutate it or claim it alone proves the interpreter-initialization blocker."
            };
        }

        if (valkyrieRestrictiveMode == false)
        {
            return new JsonObject
            {
                ["status"] = "restrictive_mode_disabled",
                ["can_prove_python_blocker"] = false,
                ["message"] = "UEFN local editor settings have bValkyrieRestrictiveMode=False, so the current Python activation failure should not be attributed to that local restrictive-mode flag."
            };
        }

        return new JsonObject
        {
            ["status"] = "restrictive_mode_unknown",
            ["can_prove_python_blocker"] = false,
            ["message"] = "UEFN local editor restrictive-mode setting could not be parsed; keep package-load verification failed closed until runtime evidence proves Python initialized."
        };
    }

    private static JsonObject BuildRecentUefnRestrictiveModeExperimentAssessment(bool? currentRestrictiveMode, string settingsPath)
    {
        var reportsDir = Path.Combine(StateRoot(), "reports");
        var result = new JsonObject
        {
            ["status"] = "none_found",
            ["can_prove_python_blocker"] = false,
            ["settings_change_can_prove_python_initialization"] = false
        };

        if (!Directory.Exists(reportsDir))
        {
            return result;
        }

        foreach (var reportFile in Directory.EnumerateFiles(reportsDir, "UefnPythonMode-*.json")
                     .Select(path => new FileInfo(path))
                     .OrderByDescending(info => info.LastWriteTimeUtc)
                     .Take(200))
        {
            var report = TryLoadJsonObject(reportFile.FullName);
            if (report is null)
            {
                continue;
            }

            if (!string.Equals((string?)report["mode"], "uefn_python_mode", StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var status = ((string?)report["status"] ?? "").Trim();
            if (!string.Equals(status, "changed_reopen_required", StringComparison.OrdinalIgnoreCase)
                || ReadJsonBool(report["changed"]) != true)
            {
                continue;
            }

            var requestedChanges = report["requestedChanges"] as JsonObject;
            if (requestedChanges is null || !requestedChanges.ContainsKey(UefnValkyrieRestrictiveModeKey))
            {
                continue;
            }

            var requestedRestrictiveMode = ReadJsonBool(requestedChanges[UefnValkyrieRestrictiveModeKey]);
            if (requestedRestrictiveMode is null)
            {
                continue;
            }
            var requestedSaveRestrictiveMode = requestedChanges.ContainsKey(UefnValkyrieSaveRestrictiveModeKey)
                ? ReadJsonBool(requestedChanges[UefnValkyrieSaveRestrictiveModeKey])
                : null;

            var afterExperiment = report["after"] as JsonObject;
            var afterExperimentValue = ReadJsonBool(afterExperiment?[UefnValkyrieRestrictiveModeKey]);
            var afterSaveRestrictiveModeValue = ReadJsonBool(afterExperiment?[UefnValkyrieSaveRestrictiveModeKey]);
            var reportSettingsPath = (string?)report["settingsPath"] ?? "";
            var settingsPathMatches = string.IsNullOrWhiteSpace(reportSettingsPath)
                || PathsEqual(reportSettingsPath, settingsPath);

            if (requestedRestrictiveMode == true)
            {
                return new JsonObject
                {
                    ["status"] = "latest_successful_request_was_true",
                    ["can_prove_python_blocker"] = false,
                    ["settings_change_can_prove_python_initialization"] = false,
                    ["reportPath"] = reportFile.FullName,
                    ["reportCreatedUtc"] = (string?)report["createdUtc"],
                    ["requestedValue"] = requestedRestrictiveMode,
                    ["requestedSaveRestrictiveModeValue"] = requestedSaveRestrictiveMode,
                    ["afterExperimentValue"] = afterExperimentValue,
                    ["afterSaveRestrictiveModeValue"] = afterSaveRestrictiveModeValue,
                    ["currentValue"] = currentRestrictiveMode,
                    ["settingsPathMatchesCurrent"] = settingsPathMatches,
                    ["saveRestrictiveModeVariantTested"] = requestedSaveRestrictiveMode is not null,
                    ["untestedDurableRestrictiveModeVariant"] = false,
                    ["message"] = "The latest successful restrictive-mode mutation requested True, so no earlier False experiment is used to diagnose current state."
                };
            }

            var assessmentStatus = currentRestrictiveMode switch
            {
                true => "requested_false_reverted_to_true_after_reopen",
                false => "requested_false_still_current",
                _ => "requested_false_current_unknown"
            };

            return new JsonObject
            {
                ["status"] = assessmentStatus,
                ["can_prove_python_blocker"] = false,
                ["settings_change_can_prove_python_initialization"] = false,
                ["reportPath"] = reportFile.FullName,
                ["reportCreatedUtc"] = (string?)report["createdUtc"],
                ["requestedValue"] = requestedRestrictiveMode,
                ["requestedSaveRestrictiveModeValue"] = requestedSaveRestrictiveMode,
                ["afterExperimentValue"] = afterExperimentValue,
                ["afterSaveRestrictiveModeValue"] = afterSaveRestrictiveModeValue,
                ["currentValue"] = currentRestrictiveMode,
                ["settingsPathMatchesCurrent"] = settingsPathMatches,
                ["saveRestrictiveModeVariantTested"] = requestedSaveRestrictiveMode is not null,
                ["untestedDurableRestrictiveModeVariant"] = currentRestrictiveMode == true && requestedSaveRestrictiveMode != true,
                ["nextSafeExperimentIfUefnClosed"] = "uefn-python-mode --set-restrictive-mode false --set-save-restrictive-mode true, then reopen the configured UEFN project and require uefn-readiness/verify-uefn bridge evidence before any package-load pass claim",
                ["message"] = currentRestrictiveMode == true
                    ? requestedSaveRestrictiveMode == true
                        ? "The latest successful restrictive-mode mutation requested bValkyrieRestrictiveMode=False with bSaveValkyrieRestrictiveMode=True, but current settings read True. UEFN appears to restore the flag during or after startup in this install."
                        : "The latest successful restrictive-mode mutation set bValkyrieRestrictiveMode=False, but did not request bSaveValkyrieRestrictiveMode=True, and current settings read True. The durable-save variant remains an unproven diagnostic only."
                    : "The latest successful restrictive-mode mutation requested bValkyrieRestrictiveMode=False. Runtime package-load verification still requires separate UEFN interpreter or bridge evidence."
            };
        }

        return result;
    }

    private static bool? ReadJsonBool(JsonNode? node)
    {
        if (node is null)
        {
            return null;
        }

        if (node is JsonValue value)
        {
            if (value.TryGetValue<bool>(out var boolValue))
            {
                return boolValue;
            }
            if (value.TryGetValue<string>(out var stringValue))
            {
                return ParseNullableIniBool(stringValue);
            }
        }

        return null;
    }

    private static bool PathsEqual(string first, string second)
    {
        try
        {
            return string.Equals(Path.GetFullPath(first), Path.GetFullPath(second), StringComparison.OrdinalIgnoreCase);
        }
        catch
        {
            return string.Equals(first, second, StringComparison.OrdinalIgnoreCase);
        }
    }

    private static JsonObject BuildIniSectionValueDiagnostics(IReadOnlyList<string> lines, string section, IReadOnlyList<string> keys)
    {
        var sectionIndex = FindIniSectionIndex(lines, section);
        var result = new JsonObject
        {
            ["section"] = section,
            ["section_found"] = sectionIndex >= 0,
            ["values"] = new JsonObject()
        };

        var values = (JsonObject)result["values"]!;
        foreach (var key in keys)
        {
            var entry = sectionIndex >= 0
                ? FindIniScalarValue(lines, sectionIndex, key)
                : (-1, null);
            values[key] = entry.Value;
            values[$"{key}_line_number"] = entry.LineIndex >= 0 ? entry.LineIndex + 1 : null;
        }
        return result;
    }

    private static string ResolveUefnEditorPerProjectUserSettingsPath()
    {
        var localAppData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrWhiteSpace(localAppData))
        {
            throw new InvalidOperationException("LOCALAPPDATA is unavailable; cannot resolve UEFN editor per-project user settings.");
        }
        return Path.Combine(localAppData, "UnrealEditorFortnite", "Saved", "Config", "WindowsEditor", "EditorPerProjectUserSettings.ini");
    }

    private static string? ReadUefnProjectId(JsonObject config)
    {
        var uefnProjectPath = (string?)config["uefnProject"];
        if (string.IsNullOrWhiteSpace(uefnProjectPath) || !File.Exists(uefnProjectPath))
        {
            return null;
        }

        try
        {
            var project = JsonNode.Parse(File.ReadAllText(uefnProjectPath))?.AsObject();
            var bindings = project?["bindings"] as JsonObject;
            return ((string?)bindings?["projectId"])?.Trim();
        }
        catch
        {
            return null;
        }
    }

    private static JsonObject BuildUefnLocalProjectPythonUserSettingDiagnostics(JsonObject config)
    {
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var projectId = ReadUefnProjectId(config) ?? "";
        var result = new JsonObject
        {
            ["purpose"] = "detect UEFN's Valkyrie per-project local Python toggle, which can block interpreter startup even when the stock Python plugin logs settings-level enablement",
            ["settings_path"] = settingsPath,
            ["settings_exists"] = File.Exists(settingsPath),
            ["section"] = UefnValkyrieEditorConfigSection,
            ["key"] = UefnValkyrieLocalPythonPerProjectKey,
            ["project_id"] = projectId,
            ["expected_value"] = true,
            ["evidence_source"] = "UEFN packaged ValkyrieEditor strings expose EnablePythonLocallyPerProject, Enable Python Locally, and the notification text 'Python Editor Scripting is enabled for the project, enable it locally?'"
        };

        if (string.IsNullOrWhiteSpace(projectId))
        {
            result["status"] = "project_id_unresolved";
            result["enabled"] = null;
            result["issue"] = "The target .uefnproject bindings.projectId could not be read, so the local per-project Python toggle cannot be evaluated.";
            return result;
        }

        if (!File.Exists(settingsPath))
        {
            result["status"] = "settings_missing";
            result["enabled"] = null;
            result["issue"] = "UEFN EditorPerProjectUserSettings.ini does not exist yet; open UEFN once or run bridge preparation to write the local Python permission entry.";
            return result;
        }

        var lines = File.ReadAllLines(settingsPath, Encoding.UTF8);
        var sectionIndex = FindIniSectionIndex(lines, UefnValkyrieEditorConfigSection);
        result["section_found"] = sectionIndex >= 0;
        if (sectionIndex < 0)
        {
            result["status"] = "section_missing";
            result["enabled"] = null;
            result["issue"] = "UEFN's ValkyrieEditorConfig section is missing from EditorPerProjectUserSettings.ini.";
            return result;
        }

        var entry = FindUefnLocalProjectPythonEntry(lines, sectionIndex, projectId);
        result["entry_found"] = entry.LineIndex >= 0;
        result["raw_line"] = entry.RawLine ?? "";
        result["line_number"] = entry.LineIndex >= 0 ? entry.LineIndex + 1 : null;
        result["enabled"] = entry.Enabled;
        result["status"] = entry.Enabled switch
        {
            true => "passed",
            false => "local_project_python_disabled",
            _ => "entry_missing"
        };
        result["issue"] = entry.Enabled switch
        {
            true => "",
            false => "UEFN project Python is enabled in the .uefnproject, but this local editor profile has Python disabled for the same project id. The live editor can log stock Python settings as enabled while Valkyrie never starts a usable interpreter for this project.",
            _ => "No local EnablePythonLocallyPerProject entry exists for the target UEFN project id."
        };
        result["next_action"] = entry.Enabled == true
            ? ""
            : "Set EnablePythonLocallyPerProject for this project id to True, then restart/reopen the UEFN project before expecting startup scripts or remote execution to initialize.";
        return result;
    }

    private static JsonObject EnsureUefnLocalProjectPythonUserSetting(JsonObject config)
    {
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var before = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        var projectId = (string?)before["project_id"] ?? "";
        var changed = false;

        if (!string.IsNullOrWhiteSpace(projectId))
        {
            var settingsDir = Path.GetDirectoryName(settingsPath) ?? "";
            if (!string.IsNullOrWhiteSpace(settingsDir))
            {
                Directory.CreateDirectory(settingsDir);
            }

            var lines = File.Exists(settingsPath)
                ? File.ReadAllLines(settingsPath, Encoding.UTF8).ToList()
                : [];
            var sectionIndex = FindIniSectionIndex(lines, UefnValkyrieEditorConfigSection);
            if (sectionIndex < 0)
            {
                if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
                {
                    lines.Add("");
                }
                lines.Add(UefnValkyrieEditorConfigSection);
                lines.Add(BuildUefnLocalProjectPythonEntryLine(projectId, enabled: true));
                changed = true;
            }
            else
            {
                var entry = FindUefnLocalProjectPythonEntry(lines, sectionIndex, projectId);
                if (entry.LineIndex >= 0)
                {
                    var updated = SetUefnLocalProjectPythonEntryEnabled(lines[entry.LineIndex], projectId, enabled: true);
                    if (!string.Equals(lines[entry.LineIndex], updated, StringComparison.Ordinal))
                    {
                        lines[entry.LineIndex] = updated;
                        changed = true;
                    }
                }
                else
                {
                    lines.Insert(sectionIndex + 1, BuildUefnLocalProjectPythonEntryLine(projectId, enabled: true));
                    changed = true;
                }
            }

            if (changed)
            {
                WriteAllLinesIfChanged(settingsPath, lines);
            }
        }

        var after = BuildUefnLocalProjectPythonUserSettingDiagnostics(config);
        return new JsonObject
        {
            ["changed"] = changed,
            ["before"] = before,
            ["after"] = after
        };
    }

    private static int FindIniSectionIndex(IReadOnlyList<string> lines, string section)
        => Enumerable.Range(0, lines.Count)
            .FirstOrDefault(index => string.Equals(lines[index].Trim(), section, StringComparison.OrdinalIgnoreCase), -1);

    private static (int LineIndex, bool? Enabled, string? RawLine) FindUefnLocalProjectPythonEntry(IReadOnlyList<string> lines, int sectionIndex, string projectId)
    {
        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        for (var index = sectionIndex + 1; index < endIndex; index++)
        {
            var line = lines[index].Trim();
            if (!string.Equals(GetIniKey(line), UefnValkyrieLocalPythonPerProjectKey, StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }
            if (!line.Contains(projectId, StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var match = Regex.Match(
                line,
                "\\(\\(\\s*\"" + Regex.Escape(projectId) + "\"\\s*,\\s*(?<value>True|False)\\s*\\)\\)",
                RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
            var enabled = match.Success
                ? string.Equals(match.Groups["value"].Value, "True", StringComparison.OrdinalIgnoreCase)
                : (bool?)null;
            return (index, enabled, lines[index]);
        }

        return (-1, null, null);
    }

    private static (int LineIndex, string? Value) FindIniScalarValue(IReadOnlyList<string> lines, int sectionIndex, string key)
    {
        var endIndex = sectionIndex + 1;
        while (endIndex < lines.Count && !IsIniSectionHeader(lines[endIndex]))
        {
            endIndex++;
        }

        for (var index = sectionIndex + 1; index < endIndex; index++)
        {
            var line = lines[index].Trim();
            if (!string.Equals(GetIniKey(line), key, StringComparison.OrdinalIgnoreCase))
            {
                continue;
            }

            var equalsIndex = line.IndexOf('=');
            return equalsIndex >= 0
                ? (index, line[(equalsIndex + 1)..].Trim())
                : (index, "");
        }

        return (-1, null);
    }

    private static bool SetIniScalarValue(List<string> lines, string section, string key, string value)
    {
        var sectionIndex = FindIniSectionIndex(lines, section);
        if (sectionIndex < 0)
        {
            if (lines.Count > 0 && !string.IsNullOrWhiteSpace(lines[^1]))
            {
                lines.Add("");
            }
            lines.Add(section);
            lines.Add($"{key}={value}");
            return true;
        }

        var entry = FindIniScalarValue(lines, sectionIndex, key);
        if (entry.LineIndex >= 0)
        {
            var updated = $"{key}={value}";
            if (string.Equals(lines[entry.LineIndex].Trim(), updated, StringComparison.OrdinalIgnoreCase))
            {
                return false;
            }
            lines[entry.LineIndex] = updated;
            return true;
        }

        var insertIndex = sectionIndex + 1;
        while (insertIndex < lines.Count && !IsIniSectionHeader(lines[insertIndex]))
        {
            insertIndex++;
        }
        lines.Insert(insertIndex, $"{key}={value}");
        return true;
    }

    private static string ResolveUefnPythonModeRestoreSource(string restoreOption)
    {
        var candidate = Path.GetFullPath(restoreOption);
        if (Directory.Exists(candidate))
        {
            return Path.Combine(candidate, "EditorPerProjectUserSettings.ini");
        }

        if (File.Exists(candidate)
            && string.Equals(Path.GetExtension(candidate), ".json", StringComparison.OrdinalIgnoreCase))
        {
            var report = TryLoadJsonObject(candidate);
            var backupPath = ((string?)report?["backupPath"] ?? "").Trim();
            if (!string.IsNullOrWhiteSpace(backupPath))
            {
                return Path.GetFullPath(backupPath);
            }
        }

        return candidate;
    }

    private static string BuildUefnLocalProjectPythonEntryLine(string projectId, bool enabled)
        => $"{UefnValkyrieLocalPythonPerProjectKey}=((\"{projectId}\", {(enabled ? "True" : "False")}))";

    private static string SetUefnLocalProjectPythonEntryEnabled(string line, string projectId, bool enabled)
    {
        var value = enabled ? "True" : "False";
        var pattern = "\\(\\(\\s*\"" + Regex.Escape(projectId) + "\"\\s*,\\s*(True|False)\\s*\\)\\)";
        var replacement = $"((\"{projectId}\", {value}))";
        var updated = Regex.Replace(line, pattern, replacement, RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
        return string.Equals(updated, line, StringComparison.Ordinal)
            ? BuildUefnLocalProjectPythonEntryLine(projectId, enabled)
            : updated;
    }

}
