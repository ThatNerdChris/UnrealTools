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
    private static int UefnPythonMode(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"UefnPythonMode-{id}.json");
        var settingsPath = ResolveUefnEditorPerProjectUserSettingsPath();
        var uefnExe = ResolveUefnEditorExe(config);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var dryRun = Has(options, "dry-run");
        var backupOnly = Has(options, "backup-only");
        var allowRunningEditorWrite = Has(options, "allow-running-editor-write");
        var restoreOption = Get(options, "restore");
        var restrictiveModeOption = Get(options, "set-restrictive-mode") ?? Get(options, "restrictive-mode");
        var saveRestrictiveModeOption = Get(options, "set-save-restrictive-mode") ?? Get(options, "save-restrictive-mode");
        var lifecycleDynamicOption = Get(options, "set-lifecycle-dynamic")
            ?? Get(options, "lifecycle-dynamic")
            ?? Get(options, "set-python-lifecycle-dynamic");
        var valkyrieSettingsMutationRequested = !string.IsNullOrWhiteSpace(restrictiveModeOption)
            || !string.IsNullOrWhiteSpace(saveRestrictiveModeOption);
        var mutationRequested = !string.IsNullOrWhiteSpace(restoreOption)
            || valkyrieSettingsMutationRequested
            || !string.IsNullOrWhiteSpace(lifecycleDynamicOption);
        var before = BuildUefnLocalEditorPythonModeDiagnostics();
        var lifecycleBefore = BuildUefnPythonLifecycleDynamicConfigDiagnostics(config);
        var issues = new JsonArray();
        var warnings = new JsonArray();
        var requestedChanges = new JsonObject();
        var requestedLifecycleDynamic = !string.IsNullOrWhiteSpace(lifecycleDynamicOption)
            ? ParseBoolOption(lifecycleDynamicOption, "--set-lifecycle-dynamic")
            : (bool?)null;
        var changed = false;
        var backupPath = "";
        var backupRoot = "";
        var backupPaths = new JsonObject();
        var changedTargets = new JsonArray();
        var restoredTargets = new JsonArray();
        var restoreSourcePath = "";

        void AddIssue(string code, string message)
        {
            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            });
        }

        void AddWarning(string code, string message)
        {
            warnings.Add(new JsonObject
            {
                ["severity"] = "warning",
                ["code"] = code,
                ["message"] = message
            });
        }

        if (runningUefnProcesses.Count > 0 && mutationRequested && !dryRun && !allowRunningEditorWrite)
        {
            AddIssue(
                "uefn.python_mode_running_editor_write_refused",
                "UEFN is currently running. This command refuses to mutate local Python mode settings while the editor is open unless --allow-running-editor-write is provided. Close/reopen UEFN for a clean experiment.");
        }

        if ((valkyrieSettingsMutationRequested || backupOnly) && !File.Exists(settingsPath) && string.IsNullOrWhiteSpace(restoreOption))
        {
            AddIssue(
                "uefn.python_mode_settings_missing",
                $"UEFN EditorPerProjectUserSettings.ini is missing and no restore source was provided: {settingsPath}");
        }

        if (!string.IsNullOrWhiteSpace(restrictiveModeOption))
        {
            requestedChanges[UefnValkyrieRestrictiveModeKey] = ParseBoolOption(restrictiveModeOption, "--set-restrictive-mode");
        }
        if (!string.IsNullOrWhiteSpace(saveRestrictiveModeOption))
        {
            requestedChanges[UefnValkyrieSaveRestrictiveModeKey] = ParseBoolOption(saveRestrictiveModeOption, "--set-save-restrictive-mode");
        }
        if (requestedLifecycleDynamic.HasValue)
        {
            requestedChanges[UefnPythonLifecycleDynamicCvarKey] = requestedLifecycleDynamic.Value;
        }

        if (issues.Count == 0 && (mutationRequested || backupOnly) && !dryRun)
        {
            var backupDir = Path.Combine(StateRoot(), "backups", "uefn-python-mode", id);
            backupRoot = backupDir;
            Directory.CreateDirectory(backupDir);

            void BackupIfExists(string role, string path, string fileName)
            {
                var backupEntry = new JsonObject
                {
                    ["role"] = role,
                    ["path"] = path,
                    ["exists"] = File.Exists(path),
                    ["backup_path"] = ""
                };
                if (File.Exists(path))
                {
                    var target = Path.Combine(backupDir, fileName);
                    File.Copy(path, target, overwrite: true);
                    backupEntry["backup_path"] = target;
                    if (string.Equals(role, "editor_per_project_user_settings", StringComparison.OrdinalIgnoreCase))
                    {
                        backupPath = target;
                    }
                }
                backupPaths[role] = backupEntry;
            }

            BackupIfExists("editor_per_project_user_settings", settingsPath, "EditorPerProjectUserSettings.ini");
            foreach (var target in BuildUefnPythonLifecycleConfigTargets(config))
            {
                BackupIfExists(target.Role, target.Path, $"{target.Role}.ini");
            }
        }

        if (issues.Count == 0 && !string.IsNullOrWhiteSpace(restoreOption))
        {
            var restoredFromReport = RestoreUefnPythonModeReportBackups(config, restoreOption, dryRun, restoredTargets);
            if (restoredFromReport)
            {
                changed = !dryRun;
            }
            else
            {
                restoreSourcePath = ResolveUefnPythonModeRestoreSource(restoreOption);
                if (!File.Exists(restoreSourcePath))
                {
                    AddIssue(
                        "uefn.python_mode_restore_source_missing",
                        $"Restore source does not exist or could not be resolved to an ini backup: {restoreOption}");
                }
                else if (!dryRun)
                {
                    Directory.CreateDirectory(Path.GetDirectoryName(settingsPath) ?? StateRoot());
                    File.Copy(restoreSourcePath, settingsPath, overwrite: true);
                    restoredTargets.Add(new JsonObject
                    {
                        ["role"] = "editor_per_project_user_settings",
                        ["path"] = settingsPath,
                        ["backup_path"] = restoreSourcePath,
                        ["status"] = "restored"
                    });
                    changed = true;
                }
            }
        }
        else if (issues.Count == 0 && requestedChanges.Count > 0)
        {
            if (valkyrieSettingsMutationRequested)
            {
                var lines = File.Exists(settingsPath)
                    ? File.ReadAllLines(settingsPath, Encoding.UTF8).ToList()
                    : [];
                foreach (var change in requestedChanges.Where(change =>
                             string.Equals(change.Key, UefnValkyrieRestrictiveModeKey, StringComparison.OrdinalIgnoreCase)
                             || string.Equals(change.Key, UefnValkyrieSaveRestrictiveModeKey, StringComparison.OrdinalIgnoreCase)))
                {
                    var value = change.Value?.GetValue<bool>() == true ? "True" : "False";
                    if (SetIniScalarValue(lines, UefnValkyrieEditorConfigSection, change.Key, value))
                    {
                        changed = true;
                        changedTargets.Add(new JsonObject
                        {
                            ["role"] = "editor_per_project_user_settings",
                            ["path"] = settingsPath,
                            ["section"] = UefnValkyrieEditorConfigSection,
                            ["key"] = change.Key,
                            ["value"] = value
                        });
                    }
                }
                if (!dryRun && changed)
                {
                    WriteAllLinesIfChanged(settingsPath, lines);
                }
            }
            if (requestedLifecycleDynamic.HasValue)
            {
                changed |= SetUefnPythonLifecycleDynamicConfig(
                    config,
                    requestedLifecycleDynamic.Value,
                    dryRun,
                    changedTargets);
            }
        }

        var after = BuildUefnLocalEditorPythonModeDiagnostics();
        var lifecycleAfter = BuildUefnPythonLifecycleDynamicConfigDiagnostics(config);
        JsonObject runtimeDiagnostics;
        try
        {
            runtimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        }
        catch (Exception ex)
        {
            runtimeDiagnostics = new JsonObject
            {
                ["status"] = "unavailable",
                ["error"] = ex.Message
            };
        }
        var recentRestrictiveModeExperiment = BuildRecentUefnRestrictiveModeExperimentAssessment(
            (bool?)after[UefnValkyrieRestrictiveModeKey],
            settingsPath);

        if (mutationRequested)
        {
            AddWarning(
                "uefn.python_mode_experiment_requires_reopen_and_runtime_proof",
                "Changing UEFN local Python mode settings is only an experiment. It cannot prove package-load verification until the configured UEFN project is reopened and uefn-readiness shows Python interpreter initialization, an HTTP bridge, or a completed pending bridge report.");
        }
        if (requestedLifecycleDynamic.HasValue)
        {
            AddWarning(
                "uefn.python_lifecycle_dynamic_experiment_unproven",
                "Changing Engine.Python.IsPythonLifeCycleDynamic is a reversible diagnostic only. It must not be treated as a fix unless a reopened UEFN session logs Python interpreter initialization and a real bridge/load-asset verification passes.");
        }
        if (string.Equals(
                (string?)recentRestrictiveModeExperiment["status"],
                "requested_false_reverted_to_true_after_reopen",
                StringComparison.OrdinalIgnoreCase))
        {
            AddWarning(
                "uefn.python_mode_restrictive_mode_reverted_after_reopen",
                "The most recent successful restrictive-mode experiment requested bValkyrieRestrictiveMode=False, but the current UEFN settings read True. Treat this flag as not user-persistent in this install until UEFN evidence proves otherwise.");
        }
        if ((bool?)recentRestrictiveModeExperiment["untestedDurableRestrictiveModeVariant"] == true)
        {
            AddWarning(
                "uefn.python_mode_save_restrictive_variant_untested",
                "The previous restrictive-mode False experiment did not also request bSaveValkyrieRestrictiveMode=True. That durable-save variant remains an unproven diagnostic only, and still cannot prove package-load verification without reopened-editor bridge evidence.");
        }

        var status = issues.Count > 0
            ? (runningUefnProcesses.Count > 0 && mutationRequested && !dryRun && !allowRunningEditorWrite ? "blocked_running_editor" : "failed")
            : dryRun && mutationRequested
                ? "dry_run"
            : !string.IsNullOrWhiteSpace(restoreOption) && changed
                ? "restored_reopen_required"
            : requestedChanges.Count > 0 && changed
                ? "changed_reopen_required"
            : backupOnly
                ? "backup_created"
            : "checked";

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["mode"] = "uefn_python_mode",
            ["status"] = status,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["settingsPath"] = settingsPath,
            ["settingsExists"] = File.Exists(settingsPath),
            ["uefnProject"] = (string?)config["uefnProject"],
            ["uefnExecutable"] = uefnExe,
            ["runningUefnProcessIds"] = runningUefnProcesses.DeepClone(),
            ["runningUefnProcessCount"] = runningUefnProcesses.Count,
            ["dryRun"] = dryRun,
            ["backupOnly"] = backupOnly,
            ["allowRunningEditorWrite"] = allowRunningEditorWrite,
            ["mutationRequested"] = mutationRequested,
            ["changed"] = changed && !dryRun,
            ["changedTargets"] = changedTargets,
            ["backupPath"] = backupPath,
            ["backupRoot"] = backupRoot,
            ["backupPaths"] = backupPaths,
            ["restoreSourcePath"] = restoreSourcePath,
            ["restoredTargets"] = restoredTargets,
            ["requestedChanges"] = requestedChanges,
            ["before"] = before,
            ["after"] = after,
            ["pythonLifecycleDynamicConfigBefore"] = lifecycleBefore,
            ["pythonLifecycleDynamicConfigAfter"] = lifecycleAfter,
            ["runtimeDiagnostics"] = runtimeDiagnostics,
            ["recentRestrictiveModeExperiment"] = recentRestrictiveModeExperiment,
            ["requiresUefnReopenBeforeEffect"] = mutationRequested,
            ["settingsChangeCanProvePythonInitialization"] = false,
            ["proofRequiredAfterExperiment"] = "Rerun uefn-readiness after reopening the configured UEFN project. Treat the experiment as successful only if Python interpreter initialization, a running HTTP bridge, or a completed in-UEFN package-load bridge report is observed.",
            ["issues"] = issues,
            ["warnings"] = warnings
        };

        SaveJson(reportPath, report);
        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine(reportPath);
            Console.WriteLine($"Status: {status}");
            Console.WriteLine($"Settings: {settingsPath}");
            if (!string.IsNullOrWhiteSpace(backupPath))
            {
                Console.WriteLine($"Backup: {backupPath}");
            }
            if (!string.IsNullOrWhiteSpace(backupRoot))
            {
                Console.WriteLine($"Backup root: {backupRoot}");
            }
            if (runningUefnProcesses.Count > 0)
            {
                Console.WriteLine($"Running UEFN processes: {string.Join(", ", runningUefnProcesses.Select(processId => processId?.ToString()).Where(text => !string.IsNullOrWhiteSpace(text)))}");
            }
            if (mutationRequested)
            {
                Console.WriteLine("Any settings change requires reopening the configured UEFN project and proving interpreter/bridge activation before package-load verification can pass.");
            }
            var recentExperimentStatus = (string?)recentRestrictiveModeExperiment["status"];
            if (string.Equals(recentExperimentStatus, "requested_false_reverted_to_true_after_reopen", StringComparison.OrdinalIgnoreCase))
            {
                Console.WriteLine("Recent restrictive-mode experiment: requested False, current settings are True after reopen.");
            }
        }

        return issues.Count == 0 ? 0 : 1;
    }

    private static JsonObject BuildUefnReadinessPendingSummary(
        JsonObject config,
        Dictionary<string, List<string>> options,
        Action<string, string> addIssue,
        Action<string, string> addWarning)
    {
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var requirePendingPass = Has(options, "require-pending-pass");
        var pendingPathOption = Get(options, "pending-path") ?? Get(options, "pending");
        var pendingPath = string.IsNullOrWhiteSpace(pendingPathOption) && !string.IsNullOrWhiteSpace(contentPath)
            ? Path.Combine(contentPath, "Python", "codex_uefn_verify_pending.json")
            : pendingPathOption ?? "";
        if (!string.IsNullOrWhiteSpace(pendingPath) && !Path.IsPathRooted(pendingPath))
        {
            pendingPath = Path.GetFullPath(Path.Combine(WorkspaceRoot(), pendingPath));
        }

        var summary = new JsonObject
        {
            ["required"] = requirePendingPass,
            ["path"] = pendingPath,
            ["exists"] = !string.IsNullOrWhiteSpace(pendingPath) && File.Exists(pendingPath),
            ["passed"] = false
        };

        if (string.IsNullOrWhiteSpace(pendingPath))
        {
            if (requirePendingPass)
            {
                addIssue(
                    "uefn.readiness_pending_path_unresolved",
                    "A passing pending startup verification was required, but the pending request path could not be resolved.");
            }
            else
            {
                addWarning(
                    "uefn.readiness_pending_path_unresolved",
                    "The pending startup verification path could not be resolved.");
            }
            return summary;
        }

        if (!File.Exists(pendingPath))
        {
            if (requirePendingPass)
            {
                addIssue(
                    "uefn.readiness_pending_missing",
                    $"A passing pending startup verification was required, but no pending request exists at {pendingPath}.");
            }
            else
            {
                addWarning(
                    "uefn.readiness_pending_missing",
                    $"No queued startup verification request exists at {pendingPath}.");
            }
            return summary;
        }

        JsonObject? pending = null;
        try
        {
            pending = JsonNode.Parse(File.ReadAllText(pendingPath))?.AsObject();
        }
        catch (Exception ex)
        {
            var message = $"Queued startup verification JSON could not be read: {ex.Message}";
            if (requirePendingPass)
            {
                addIssue("uefn.readiness_pending_unreadable", message);
            }
            else
            {
                addWarning("uefn.readiness_pending_unreadable", message);
            }
        }

        if (pending is null)
        {
            return summary;
        }

        summary["request"] = pending.DeepClone();
        var pendingStatus = ((string?)pending["status"] ?? "").Trim().ToLowerInvariant();
        var pendingSyntaxStatus = ((string?)pending["python_syntax_status"] ?? "").Trim().ToLowerInvariant();
        summary["status"] = pendingStatus;
        summary["python_syntax_status"] = pendingSyntaxStatus;
        summary["request_id"] = (string?)pending["request_id"];

        if (pendingSyntaxStatus == "failed")
        {
            var message = "The queued startup verifier or bridge failed syntax compilation before UEFN startup verification could run.";
            if (requirePendingPass)
            {
                addIssue("uefn.readiness_pending_python_syntax_failed", message);
            }
            else
            {
                addWarning("uefn.readiness_pending_python_syntax_failed", message);
            }
        }

        var linkedReportPath = (string?)pending["report_path"] ?? "";
        JsonObject? linkedReport = null;
        if (!string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath))
        {
            try
            {
                linkedReport = JsonNode.Parse(File.ReadAllText(linkedReportPath))?.AsObject();
            }
            catch (Exception ex)
            {
                var message = $"Linked UEFN verification report could not be read: {ex.Message}";
                if (requirePendingPass)
                {
                    addIssue("uefn.readiness_pending_report_unreadable", message);
                }
                else
                {
                    addWarning("uefn.readiness_pending_report_unreadable", message);
                }
            }
        }

        var linkedStatus = (string?)linkedReport?["status"] ?? "";
        var linkedPendingProvenancePassed = PendingStartupReportProvenancePassed(
            pending,
            linkedReport,
            pendingPath,
            out var linkedPendingProvenanceReason);
        var linked = new JsonObject
        {
            ["path"] = linkedReportPath,
            ["exists"] = !string.IsNullOrWhiteSpace(linkedReportPath) && File.Exists(linkedReportPath),
            ["status"] = linkedStatus,
            ["runtime"] = (string?)linkedReport?["runtime"],
            ["bridge_mode"] = (string?)linkedReport?["bridge"]?["mode"],
            ["request_id"] = (string?)linkedReport?["bridge"]?["request_id"],
            ["pending_file"] = (string?)linkedReport?["bridge"]?["pending_file"],
            ["issue_count"] = linkedReport?["issues"] is JsonArray linkedIssues ? linkedIssues.Count : null,
            ["pending_provenance_passed"] = linkedPendingProvenancePassed,
            ["pending_provenance_reason"] = linkedPendingProvenanceReason
        };
        summary["linked_report"] = linked;

        var passed = pendingStatus == "completed"
                     && string.Equals(linkedStatus, "passed", StringComparison.OrdinalIgnoreCase)
                     && linkedPendingProvenancePassed;
        summary["passed"] = passed;
        if (pendingStatus == "completed"
            && string.Equals(linkedStatus, "passed", StringComparison.OrdinalIgnoreCase)
            && !linkedPendingProvenancePassed)
        {
            var message = $"The linked report is passed but does not prove it came from the queued UEFN startup bridge: {linkedPendingProvenanceReason}";
            if (requirePendingPass)
            {
                addIssue("uefn.readiness_pending_report_provenance_failed", message);
            }
            else
            {
                addWarning("uefn.readiness_pending_report_provenance_failed", message);
            }
        }
        if (!passed && !requirePendingPass)
        {
            addWarning(
                "uefn.readiness_pending_not_passed",
                string.IsNullOrWhiteSpace(pendingStatus)
                    ? "Queued startup verification has no status yet."
                    : $"Queued startup verification status is '{pendingStatus}', linked report status is '{linkedStatus}'.");
        }

        return summary;
    }

    private static bool EnsureUefnProjectPythonEnabled(JsonObject config)
    {
        var uefnProjectPath = (string?)config["uefnProject"] ?? throw new InvalidOperationException("config.uefnProject is missing");
        var project = JsonNode.Parse(File.ReadAllText(uefnProjectPath))!.AsObject();
        var dataSets = project["dataSets"] as JsonObject;
        var experimental = dataSets?["experimental"] as JsonObject;
        var pythonExperimental = experimental?["pythonExperimental"] as JsonObject;
        if (pythonExperimental is null && project["pythonExperimental"] is JsonObject topLevelPythonExperimental)
        {
            pythonExperimental = topLevelPythonExperimental;
        }
        if (pythonExperimental is null)
        {
            dataSets ??= new JsonObject();
            project["dataSets"] = dataSets;
            experimental ??= new JsonObject();
            dataSets["experimental"] = experimental;
            pythonExperimental = new JsonObject();
            experimental["pythonExperimental"] = pythonExperimental;
        }

        var alreadyEnabled = (bool?)pythonExperimental["bEnablePythonForProject"] == true;
        if (!alreadyEnabled)
        {
            pythonExperimental["bEnablePythonForProject"] = true;
            SaveJson(uefnProjectPath, project);
        }
        return alreadyEnabled;
    }

    private static string EnsureUefnPythonRemoteExecutionConfig(JsonObject config)
    {
        var defaultEnginePath = ResolveUefnPythonRemoteExecutionConfigPath(config);
        EnsureUefnPythonSettingsConfig(config, defaultEnginePath, "127.0.0.1");
        var userDefaultEnginePath = ResolveUefnPythonUserConfigPath();
        EnsureUefnPythonSettingsConfig(config, userDefaultEnginePath, "127.0.0.1");
        var legacyUserDefaultEnginePath = ResolveUefnPythonLegacyUserConfigPath();
        EnsureUefnPythonSettingsConfig(config, legacyUserDefaultEnginePath, "127.0.0.1");
        return defaultEnginePath;
    }

}
