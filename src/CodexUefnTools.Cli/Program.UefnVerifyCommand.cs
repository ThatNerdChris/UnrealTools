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
    private static int VerifyUefn(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var requestedRuntime = NormalizeUefnVerificationRuntime(Get(options, "runtime") ?? "auto");
        if (requestedRuntime.Equals("pending-status", StringComparison.OrdinalIgnoreCase))
        {
            return ReportUefnPendingStartupVerificationStatus(config, options);
        }

        var assets = new HashSet<string>(CollectAssets(options), StringComparer.OrdinalIgnoreCase);
        var packageFiles = new JsonArray();
        var packetPathOptions = GetMany(options, "packet")
            .Where(value => !string.IsNullOrWhiteSpace(value))
            .ToList();
        var hashBackedCurrentUefnContentFilesOnly = packetPathOptions.Any(IsAllExportedCurrentHashBackedUefnContentFilesSelector);
        var currentUefnContentFilesOnly = packetPathOptions.Any(IsAllExportedCurrentUefnContentFilesSelector)
            || hashBackedCurrentUefnContentFilesOnly;
        var packetPaths = ResolveVerificationPacketPaths(packetPathOptions);
        var packageFileIndexByKey = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        var packageFileCandidateCount = 0;
        var packageFileSkippedCount = 0;
        var packageFileSkippedOutsideContentCount = 0;
        var packageFileSkippedMissingCount = 0;
        var packageFileSkippedExpectedHashMissingCount = 0;
        var packageFileSkippedExpectedSizeMissingCount = 0;
        var packageFileSkippedHashEvidenceMissingCount = 0;
        var packageFileSkipReasonCounts = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        var skippedPackageFiles = new JsonArray();
        var uefnContentPath = (string?)config["uefnContentPath"] ?? "";
        void IncrementPackageFileSkipReason(string reason)
        {
            packageFileSkipReasonCounts[reason] = packageFileSkipReasonCounts.TryGetValue(reason, out var skipReasonCount)
                ? skipReasonCount + 1
                : 1;
        }
        foreach (var resolvedPacketPath in packetPaths)
        {
            var packet = JsonNode.Parse(File.ReadAllText(resolvedPacketPath))!.AsObject();
            var postExportEvidence = BuildPostExportFileEvidenceByDestination(packet);
            var assetClassByPackage = BuildPacketAssetClassByPackage(packet);
            var packetId = Path.GetFileNameWithoutExtension(resolvedPacketPath);
            var packetExecutedUtc = (string?)packet["export"]?["executedUtc"] ?? "";
            if (!currentUefnContentFilesOnly)
            {
                foreach (var asset in ((packet["request"]?["assets"] as JsonArray) ?? []).OfType<JsonValue>())
                {
                    var value = asset.GetValue<string>();
                    if (IsGameAssetPath(value))
                    {
                        assets.Add(value);
                    }
                }
            }
            foreach (var file in ((packet["plan"]?["package_files"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                var cloned = file.DeepClone().AsObject();
                cloned["packet_path"] = resolvedPacketPath;
                cloned["packet_id"] = packetId;
                cloned["packet_executed_utc"] = packetExecutedUtc;
                ApplyPacketAssetClassEvidence(cloned, assetClassByPackage);
                ApplyPostExportFileEvidence(cloned, postExportEvidence);
                RefreshVerificationPackageFileDestinationState(cloned, uefnContentPath);
                packageFileCandidateCount++;
                if (currentUefnContentFilesOnly)
                {
                    var destination = (string?)cloned["destination_file"] ?? "";
                    var insideContent = (bool?)cloned["destination_inside_uefn_content"] == true;
                    var destinationExists = (bool?)cloned["destination_exists"] == true;
                    var expectedSha256 = ((string?)cloned["expected_destination_sha256"] ?? "").Trim();
                    var expectedSizeBytes = (long?)cloned["expected_destination_size_bytes"];
                    var expectedHashMissing = string.IsNullOrWhiteSpace(expectedSha256);
                    var expectedSizeMissing = !expectedSizeBytes.HasValue;
                    var hashEvidenceMissing = hashBackedCurrentUefnContentFilesOnly
                        && (expectedHashMissing || expectedSizeMissing);
                    if (!insideContent || !destinationExists || hashEvidenceMissing)
                    {
                        packageFileSkippedCount++;
                        if (!insideContent)
                        {
                            packageFileSkippedOutsideContentCount++;
                            IncrementPackageFileSkipReason("destination_outside_configured_uefn_content");
                        }
                        if (!destinationExists)
                        {
                            packageFileSkippedMissingCount++;
                            IncrementPackageFileSkipReason("destination_missing_from_configured_uefn_content");
                        }
                        if (hashBackedCurrentUefnContentFilesOnly && expectedHashMissing)
                        {
                            packageFileSkippedExpectedHashMissingCount++;
                            IncrementPackageFileSkipReason("expected_destination_sha256_missing");
                        }
                        if (hashBackedCurrentUefnContentFilesOnly && expectedSizeMissing)
                        {
                            packageFileSkippedExpectedSizeMissingCount++;
                            IncrementPackageFileSkipReason("expected_destination_size_missing");
                        }
                        if (hashEvidenceMissing)
                        {
                            packageFileSkippedHashEvidenceMissingCount++;
                        }

                        var skipReason = !insideContent
                            ? "destination_outside_configured_uefn_content"
                            : !destinationExists
                                ? "destination_missing_from_configured_uefn_content"
                                : expectedHashMissing
                                    ? "expected_destination_sha256_missing"
                                    : "expected_destination_size_missing";

                        skippedPackageFiles.Add(new JsonObject
                        {
                            ["package"] = (string?)cloned["package"],
                            ["destination_file"] = destination,
                            ["packet_id"] = packetId,
                            ["packet_path"] = resolvedPacketPath,
                            ["destination_inside_uefn_content"] = insideContent,
                            ["destination_exists"] = destinationExists,
                            ["expected_destination_sha256_present"] = !expectedHashMissing,
                            ["expected_destination_size_bytes_present"] = !expectedSizeMissing,
                            ["expected_destination_hash_source"] = (string?)cloned["expected_destination_hash_source"] ?? "",
                            ["skip_reason"] = skipReason
                        });
                        continue;
                    }
                }
                AddVerificationPackageFile(
                    packageFiles,
                    packageFileIndexByKey,
                    cloned,
                    allowOverwrite: packetPaths.Count > 1);
            }
        }

        var packageFileDeduplicatedOrSupersededCount = Math.Max(0, packageFileCandidateCount - packageFileSkippedCount - packageFiles.Count);
        var packageFileSkipReasonCountsJson = new JsonObject();
        foreach (var pair in packageFileSkipReasonCounts.OrderBy(pair => pair.Key, StringComparer.OrdinalIgnoreCase))
        {
            packageFileSkipReasonCountsJson[pair.Key] = pair.Value;
        }

        if (assets.Count == 0 && packageFiles.Count == 0)
        {
            return Fail("At least one --asset or --packet is required.");
        }

        var timeoutSeconds = ParseIntOption(Get(options, "timeout-seconds") ?? "1200", "--timeout-seconds");
        var uefnExe = ResolveUefnEditorExe(config);
        var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
        var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var revisionControlIgnore = BuildUefnBridgeRevisionControlIgnoreStatus(config);
        var autoRunningEditorRequiresRestart = (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true;
        var autoLocalProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
        var autoManualBridgeCanRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
        var autoManualBridgeCanActivate = UefnManualBridgeCanBeActivatedInCurrentEditor(hostRuntimeDiagnostics);
        var remoteMessageBusReady = (bool?)hostRuntimeDiagnostics["remote_execution_message_bus_ready"] == true;
        var remoteMessageBusStatus = ((string?)hostRuntimeDiagnostics["remote_execution_message_bus_status"] ?? "").Trim();
        var pythonRemoteExecutionSocketReady = (bool?)hostRuntimeDiagnostics["python_remote_execution_socket_bound_by_uefn"] == true;
        var pythonRemoteExecutionSocketStatus = ((string?)hostRuntimeDiagnostics["python_remote_execution_socket_status"] ?? "").Trim();
        var httpBridgeProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var httpBridgeReady = string.Equals((string?)httpBridgeProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var allowCmdLinkPythonActivationProbe = !requestedRuntime.Equals("reflection", StringComparison.OrdinalIgnoreCase)
            && !requestedRuntime.Equals("asset-registry", StringComparison.OrdinalIgnoreCase)
            && !requestedRuntime.Equals("cmdlink-asset-registry", StringComparison.OrdinalIgnoreCase);
        var autoPythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(
            config,
            uefnExe,
            hostRuntimeDiagnostics,
            httpBridgeProbe,
            allowCmdLinkPythonActivationProbe);
        var autoPythonActivationStatus = ((string?)autoPythonActivationSurface["status"] ?? "").Trim();
        var autoPythonInterpreterNotInitialized = string.Equals(
            autoPythonActivationStatus,
            "python_enabled_interpreter_not_initialized",
            StringComparison.OrdinalIgnoreCase);

        string AutoPendingSelection(string prefix)
        {
            if (autoManualBridgeCanRun)
            {
                return $"{prefix}_pending_manual_bridge";
            }

            if (autoManualBridgeCanActivate)
            {
                return $"{prefix}_pending_manual_activation";
            }

            return autoPythonInterpreterNotInitialized
                ? $"{prefix}_pending_python_interpreter_not_initialized"
                : $"{prefix}_pending_activation_surface_unproven";
        }

        var effectiveRuntime = requestedRuntime.Equals("auto", StringComparison.OrdinalIgnoreCase)
            ? (httpBridgeReady ? "http-bridge" : runningUefnProcesses.Count > 0 && !autoRunningEditorRequiresRestart && remoteMessageBusReady && pythonRemoteExecutionSocketReady ? "remote" : "pending")
            : requestedRuntime;
        var autoSelection = runningUefnProcesses.Count == 0
            ? "auto_no_live_uefn_pending_open_editor"
            : httpBridgeReady
                ? "auto_existing_live_uefn_http_bridge"
                : !remoteMessageBusReady
                ? remoteMessageBusStatus.Equals("missing_messaging_argument", StringComparison.OrdinalIgnoreCase)
                        ? AutoPendingSelection("auto_running_uefn_missing_messaging")
                        : remoteMessageBusStatus.Equals("unknown_command_line_unavailable", StringComparison.OrdinalIgnoreCase)
                            ? AutoPendingSelection("auto_running_uefn_message_bus_unknown")
                            : AutoPendingSelection("auto_running_uefn_message_bus_unavailable")
                : autoRunningEditorRequiresRestart
                    ? autoLocalProjectPythonReloadRequired && !autoManualBridgeCanActivate
                        ? "auto_running_uefn_precedes_local_project_python_permission_pending_reopen"
                        : AutoPendingSelection("auto_running_uefn_precedes_startup_remote_config")
                    : !pythonRemoteExecutionSocketReady
                    ? pythonRemoteExecutionSocketStatus.Equals("not_bound_by_uefn", StringComparison.OrdinalIgnoreCase)
                        ? AutoPendingSelection("auto_running_uefn_python_remote_execution_socket_unbound")
                        : AutoPendingSelection("auto_running_uefn_python_remote_execution_socket_unknown")
                    : "auto_existing_live_uefn_remote_execution";

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"VerifyUefn-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"VerifyUefn-{id}.json");
        var scriptPath = Path.Combine(StateRoot(), "scripts", $"VerifyUefn-{id}.py");
        var uefnProjectMounts = BuildUefnProjectMounts(config);
        var request = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefn_project"] = (string?)config["uefnProject"],
            ["uefn_content_path"] = (string?)config["uefnContentPath"],
            ["uefn_project_mounts"] = new JsonArray(uefnProjectMounts.Select(x => JsonValue.Create(x)).ToArray()),
            ["packet_path"] = packetPaths.Count == 1 ? packetPaths[0] : null,
            ["packet_paths"] = new JsonArray(packetPaths.Select(path => JsonValue.Create(path)).ToArray()),
            ["packet_count"] = packetPaths.Count,
            ["packet_selection"] = new JsonObject
            {
                ["mode"] = hashBackedCurrentUefnContentFilesOnly
                    ? "all_exported_current_hash_backed_uefn_content_files"
                    : currentUefnContentFilesOnly
                    ? "all_exported_current_uefn_content_files"
                    : packetPathOptions.Count > 0 ? "packet_paths" : "asset_only",
                ["packet_options"] = new JsonArray(packetPathOptions.Select(value => JsonValue.Create(value)).ToArray()),
                ["current_uefn_content_files_only"] = currentUefnContentFilesOnly,
                ["hash_backed_current_uefn_content_files_only"] = hashBackedCurrentUefnContentFilesOnly,
                ["requires_expected_destination_sha256"] = hashBackedCurrentUefnContentFilesOnly,
                ["requires_expected_destination_size_bytes"] = hashBackedCurrentUefnContentFilesOnly,
                ["candidate_package_file_count"] = packageFileCandidateCount,
                ["selected_package_file_count"] = packageFiles.Count,
                ["deduplicated_or_superseded_package_file_count"] = packageFileDeduplicatedOrSupersededCount,
                ["skipped_package_file_count"] = packageFileSkippedCount,
                ["skipped_outside_uefn_content_count"] = packageFileSkippedOutsideContentCount,
                ["skipped_missing_destination_count"] = packageFileSkippedMissingCount,
                ["skipped_expected_hash_missing_count"] = packageFileSkippedExpectedHashMissingCount,
                ["skipped_expected_size_missing_count"] = packageFileSkippedExpectedSizeMissingCount,
                ["skipped_hash_evidence_missing_count"] = packageFileSkippedHashEvidenceMissingCount,
                ["skipped_destination_counts_are_nonexclusive"] = true,
                ["skipped_reason_counts"] = packageFileSkipReasonCountsJson,
                ["skipped_package_files"] = skippedPackageFiles
            },
            ["requested_runtime"] = requestedRuntime,
            ["effective_runtime"] = effectiveRuntime,
            ["verification_runtime"] = UefnVerificationRuntimeName(effectiveRuntime),
            ["verification_bridge"] = new JsonObject
            {
                ["mode"] = UefnVerificationBridgeMode(effectiveRuntime),
                ["selection"] = requestedRuntime.Equals("auto", StringComparison.OrdinalIgnoreCase)
                    ? autoSelection
                    : "explicit",
                ["running_process_ids"] = CloneJsonArray(runningUefnProcesses),
                ["host_runtime_diagnostics"] = hostRuntimeDiagnostics,
                ["revision_control_ignore"] = revisionControlIgnore,
                ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
                ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
                ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
                ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
                ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
                ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
                ["http_bridge_status_path"] = BuildUefnHttpBridgeStatusPath(config),
                ["http_bridge_probe"] = httpBridgeProbe.DeepClone(),
                ["python_activation_surface"] = autoPythonActivationSurface.DeepClone(),
                ["manual_bridge_activation"] = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics)
            },
            ["assets"] = new JsonArray(assets.OrderBy(x => x, StringComparer.OrdinalIgnoreCase).Select(x => JsonValue.Create(x)).ToArray()),
            ["package_files"] = packageFiles
        };
        SaveJson(requestPath, request);
        File.WriteAllText(scriptPath, BuildUefnVerificationPython(requestPath, reportPath), Encoding.UTF8);
        var verifierSyntaxCheck = RunUefnPythonSyntaxCheck(config, scriptPath, "generated_uefn_verifier");
        if (request["verification_bridge"] is JsonObject verificationBridge)
        {
            verificationBridge["generated_verifier_syntax_check"] = verifierSyntaxCheck.DeepClone();
        }
        SaveJson(requestPath, request);
        if (!PythonSyntaxCheckPassed(verifierSyntaxCheck))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.generated_verifier_python_syntax_failed",
                "Generated UEFN verification Python failed syntax compilation with the UEFN-bundled Python runtime.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = scriptPath,
                    ["generated_verifier_syntax_check"] = verifierSyntaxCheck.DeepClone(),
                    ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                UefnVerificationRuntimeName(effectiveRuntime));
            Console.WriteLine(reportPath);
            return 1;
        }

        if (IsFreshUefnLaunchRuntime(effectiveRuntime)
            && runningUefnProcesses.Count == 0
            && !Has(options, "allow-unstable-uefn-launch"))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.unsafe_launch_runtime_requires_opt_in",
                "This UEFN verification runtime launches a fresh UnrealEditorFortnite process. Fresh UEFN launches are opt-in because previous startup and commandlet probes produced crashes or silent bridge activation failures. Use the manual pending bridge path, or pass --allow-unstable-uefn-launch only for an intentional diagnostic experiment.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = scriptPath,
                    ["requested_runtime"] = requestedRuntime,
                    ["effective_runtime"] = effectiveRuntime,
                    ["safe_runtime"] = "pending",
                    ["safe_status_runtime"] = "pending-status",
                    ["manual_bridge_start_command"] = BuildUefnManualBridgeStartCommand(config),
                    ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                    ["manual_bridge_unreal_console_command"] = BuildUefnManualBridgeUnrealConsoleCommand(config),
                    ["manual_bridge_script_path"] = BuildUefnManualBridgeScriptPath(config),
                    ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                    ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                    ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
                    ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
                    ["http_bridge_script_path"] = BuildUefnHttpBridgeScriptPath(config),
                    ["http_bridge_probe"] = httpBridgeProbe.DeepClone(),
                    ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                UefnVerificationRuntimeName(effectiveRuntime));
            AugmentUefnReportWithHostFilePreflight(reportPath, request);
            Console.WriteLine(reportPath);
            return 1;
        }

        var exit = effectiveRuntime switch
        {
            "commandlet" => RunUefnPythonCommandletVerification(config, scriptPath, reportPath, timeoutSeconds),
            "editor-script" => RunUefnEditorExecutePythonScriptVerification(config, scriptPath, reportPath, timeoutSeconds),
            "http-bridge" => RunUefnHttpBridgeVerification(config, requestPath, scriptPath, reportPath, timeoutSeconds),
            "reflection" => RunUefnAssetReflectionDigestVerification(config, request, requestPath, reportPath),
            "asset-registry" => RunUefnAssetRegistryCacheVerification(config, request, requestPath, reportPath),
            "cmdlink-asset-registry" => RunUefnCmdLinkAssetRegistryVerification(config, request, requestPath, reportPath),
            "remote" => RunUefnRemoteExistingPythonVerification(config, scriptPath, reportPath, uefnProjectMounts, timeoutSeconds),
            "startup" => RunUefnStartupPythonVerification(config, requestPath, scriptPath, reportPath, timeoutSeconds),
            "pending" => RunUefnPendingStartupVerification(
                config,
                requestPath,
                scriptPath,
                reportPath,
                timeoutSeconds,
                requestedRuntime.Equals("auto", StringComparison.OrdinalIgnoreCase) ? autoSelection : "explicit_pending_runtime"),
            _ => throw new InvalidOperationException($"Unhandled UEFN verification runtime: {effectiveRuntime}")
        };
        if (File.Exists(reportPath))
        {
            AugmentUefnReportWithHostFilePreflight(reportPath, request);
            if (effectiveRuntime.Equals("remote", StringComparison.OrdinalIgnoreCase))
            {
                TryQueuePendingStartupVerificationAfterRemoteFailure(config, requestPath, scriptPath, reportPath, timeoutSeconds);
            }
            Console.WriteLine(reportPath);
            var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
            if (!string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase))
            {
                return 1;
            }
        }
        else if (exit == 0)
        {
            Console.Error.WriteLine($"UEFN verification did not write a report: {reportPath}");
            return 1;
        }
        return exit;
    }

    private static void AddVerificationPackageFile(
        JsonArray packageFiles,
        Dictionary<string, int> packageFileIndexByKey,
        JsonObject packageFile,
        bool allowOverwrite)
    {
        var key = VerificationPackageFileKey(packageFile);
        if (allowOverwrite
            && !string.IsNullOrWhiteSpace(key)
            && packageFileIndexByKey.TryGetValue(key, out var existingIndex))
        {
            packageFiles[existingIndex] = packageFile;
            return;
        }

        if (!string.IsNullOrWhiteSpace(key))
        {
            packageFileIndexByKey[key] = packageFiles.Count;
        }
        packageFiles.Add(packageFile);
    }

    private static string VerificationPackageFileKey(JsonObject packageFile)
    {
        var destination = (string?)packageFile["destination_file"] ?? "";
        var destinationKey = NormalizeHostPathKey(destination);
        if (!string.IsNullOrWhiteSpace(destinationKey))
        {
            return $"destination:{destinationKey}";
        }

        var package = NormalizePackageKey((string?)packageFile["package"]);
        return string.IsNullOrWhiteSpace(package) ? "" : $"package:{package}";
    }

    private static Dictionary<string, JsonObject> BuildPostExportFileEvidenceByDestination(JsonObject packet)
    {
        var result = new Dictionary<string, JsonObject>(StringComparer.OrdinalIgnoreCase);
        var exportReportPath = (string?)packet["export"]?["reportPath"];
        if (string.IsNullOrWhiteSpace(exportReportPath) || !File.Exists(exportReportPath))
        {
            return result;
        }

        JsonObject? exportReport;
        try
        {
            exportReport = JsonNode.Parse(File.ReadAllText(exportReportPath))?.AsObject();
        }
        catch
        {
            return result;
        }
        if (exportReport is null)
        {
            return result;
        }

        foreach (var check in ((exportReport["post_export_file_checks"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var destination = (string?)check["destination_file"] ?? "";
            var key = NormalizeHostPathKey(destination);
            if (!string.IsNullOrWhiteSpace(key))
            {
                result[key] = check;
            }
        }

        foreach (var file in ((exportReport["expected_files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var destination = (string?)file["destination_file"] ?? "";
            var key = NormalizeHostPathKey(destination);
            var sha256 = (string?)file["post_export_sha256"];
            if (string.IsNullOrWhiteSpace(key) || string.IsNullOrWhiteSpace(sha256) || result.ContainsKey(key))
            {
                continue;
            }

            result[key] = new JsonObject
            {
                ["checked_by"] = "host_after_execute_export",
                ["package"] = (string?)file["package"],
                ["destination_file"] = destination,
                ["inside_uefn_content"] = (bool?)file["post_export_inside_uefn_content"],
                ["exists"] = (bool?)file["post_export_exists"],
                ["size_bytes"] = (long?)file["post_export_size_bytes"],
                ["sha256"] = sha256,
                ["last_write_utc"] = (string?)file["post_export_last_write_utc"]
            };
        }

        return result;
    }

    private static void ApplyPostExportFileEvidence(JsonObject packageFile, IReadOnlyDictionary<string, JsonObject> postExportEvidence)
    {
        var destination = (string?)packageFile["destination_file"] ?? "";
        var key = NormalizeHostPathKey(destination);
        if (string.IsNullOrWhiteSpace(key) || !postExportEvidence.TryGetValue(key, out var evidence))
        {
            return;
        }

        packageFile["expected_destination_sha256"] = (string?)evidence["sha256"];
        packageFile["expected_destination_size_bytes"] = (long?)evidence["size_bytes"];
        packageFile["expected_destination_last_write_utc"] = (string?)evidence["last_write_utc"];
        packageFile["expected_destination_hash_source"] = (string?)evidence["checked_by"] ?? "host_after_execute_export";
    }

    private sealed record PacketAssetClassEvidence(string AssetClass, string Source);

    private static Dictionary<string, PacketAssetClassEvidence> BuildPacketAssetClassByPackage(JsonObject packet)
    {
        var result = new Dictionary<string, PacketAssetClassEvidence>(StringComparer.OrdinalIgnoreCase);
        AddAssetClassRecords(result, packet["plan"]?["assets"] as JsonArray, "packet_plan_asset");
        AddAssetClassRecords(result, packet["plan"]?["validation"]?["assets"] as JsonArray, "packet_validation_asset");
        AddAssetClassRecords(result, packet["plan"]?["commandlet_validation_baseline"]?["assets"] as JsonArray, "packet_commandlet_validation_baseline_asset");
        AddAssetClassRecords(result, packet["plan"]?["live_validation"]?["assets"] as JsonArray, "packet_live_validation_asset");
        AddAssetClassRecords(result, packet["plan"]?["package_files"] as JsonArray, "packet_package_file");
        AddAssetClassRecords(result, packet["export"]?["expectedFiles"] as JsonArray, "packet_export_expected_file");
        AddAssetClassRecords(result, packet["export"]?["expected_files"] as JsonArray, "packet_export_expected_file");
        return result;
    }

    private static void AddAssetClassRecords(Dictionary<string, PacketAssetClassEvidence> result, JsonArray? records, string source)
    {
        if (records is null)
        {
            return;
        }

        foreach (var record in records.OfType<JsonObject>())
        {
            var assetClass = FirstJsonString(record, "asset_class", "assetClass");
            if (string.IsNullOrWhiteSpace(assetClass))
            {
                continue;
            }

            var package = FirstJsonString(record, "package");
            if (string.IsNullOrWhiteSpace(package))
            {
                package = PackageFromObjectPath(FirstJsonString(record, "object_path", "objectPath", "asset_path", "assetPath", "requested_path", "requestedPath"));
            }

            if (!string.IsNullOrWhiteSpace(package))
            {
                result[NormalizePackageKey(package)] = new PacketAssetClassEvidence(assetClass, source);
            }
        }
    }

    private static string? FirstJsonString(JsonObject record, params string[] names)
    {
        foreach (var name in names)
        {
            var value = (string?)record[name];
            if (!string.IsNullOrWhiteSpace(value))
            {
                return value;
            }
        }

        return null;
    }

    private static string PackageFromObjectPath(string? objectPath)
    {
        var value = (objectPath ?? "").Trim();
        var dot = value.LastIndexOf('.');
        if (dot > "/Game/".Length)
        {
            return value[..dot];
        }

        return value;
    }

    private static void ApplyPacketAssetClassEvidence(JsonObject packageFile, IReadOnlyDictionary<string, PacketAssetClassEvidence> assetClassByPackage)
    {
        var package = (string?)packageFile["package"];
        if (string.IsNullOrWhiteSpace(package))
        {
            return;
        }

        var existingAssetClass = ((string?)packageFile["asset_class"] ?? "").Trim();
        var existingAssetClassSource = ((string?)packageFile["asset_class_source"] ?? "").Trim();
        if (!assetClassByPackage.TryGetValue(NormalizePackageKey(package), out var evidence) || string.IsNullOrWhiteSpace(evidence.AssetClass))
        {
            if (!string.IsNullOrWhiteSpace(existingAssetClass) && string.IsNullOrWhiteSpace(existingAssetClassSource))
            {
                packageFile["asset_class_source"] = "packet_package_file";
            }
            return;
        }

        if (!string.IsNullOrWhiteSpace(existingAssetClass))
        {
            if (string.IsNullOrWhiteSpace(existingAssetClassSource))
            {
                packageFile["asset_class_source"] = existingAssetClass.Equals(evidence.AssetClass, StringComparison.OrdinalIgnoreCase)
                    ? evidence.Source
                    : "packet_package_file";
            }
            return;
        }

        packageFile["asset_class"] = evidence.AssetClass;
        packageFile["asset_class_source"] = evidence.Source;
    }

    private static void RefreshVerificationPackageFileDestinationState(JsonObject packageFile, string uefnContentPath)
    {
        var destination = (string?)packageFile["destination_file"] ?? "";
        var exists = File.Exists(destination);
        packageFile["destination_exists"] = exists;
        packageFile["destination_state_checked_by"] = "host_before_uefn_verification_request";
        packageFile["destination_inside_uefn_content"] = IsUnder(destination, uefnContentPath);
        if (!exists)
        {
            packageFile.Remove("destination_size_bytes");
            packageFile.Remove("destination_sha256");
            packageFile.Remove("destination_last_write_utc");
            return;
        }

        var info = new FileInfo(destination);
        packageFile["destination_size_bytes"] = info.Length;
        packageFile["destination_sha256"] = Sha256File(destination);
        packageFile["destination_last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
    }

    private static void AugmentUefnReportWithHostFilePreflight(string reportPath, JsonObject request)
    {
        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        if (report is null)
        {
            return;
        }

        var reportRuntime = (string?)report["runtime"] ?? "";
        var isReflectionRuntime = reportRuntime.Equals(
            "uefn_generated_verse_asset_reflection",
            StringComparison.OrdinalIgnoreCase)
            || reportRuntime.Equals(
                "uefn_generated_verse_asset_reflection_digest",
                StringComparison.OrdinalIgnoreCase);
        var isAssetRegistryRuntime = reportRuntime.Equals(
            "uefn_generated_asset_registry_cache",
            StringComparison.OrdinalIgnoreCase)
            || reportRuntime.Equals(
            "uefn_live_cmdlink_asset_registry",
            StringComparison.OrdinalIgnoreCase);
        var isHostGeneratedUefnRuntime = isReflectionRuntime || isAssetRegistryRuntime;

        if (report["bridge"] is not JsonObject bridge)
        {
            bridge = new JsonObject();
            report["bridge"] = bridge;
        }

        var requestBridge = request["verification_bridge"] as JsonObject;
        if (requestBridge?["host_runtime_diagnostics"] is JsonObject hostRuntimeDiagnostics)
        {
            bridge["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone();
            bridge["manual_bridge_activation"] = BuildUefnManualBridgeActivation(hostRuntimeDiagnostics);
            if (!isHostGeneratedUefnRuntime
                && (bool?)hostRuntimeDiagnostics["restart_required_for_running_processes"] == true)
            {
                var manualBridgeCanRun = UefnManualBridgeCanRunInCurrentEditor(hostRuntimeDiagnostics);
                var localProjectPythonReloadRequired = (bool?)hostRuntimeDiagnostics["local_project_python_user_setting_reload_required"] == true;
                if (localProjectPythonReloadRequired && !manualBridgeCanRun)
                {
                    AppendReportIssueIfMissing(
                        report,
                        "error",
                        "uefn.running_editor_precedes_local_project_python_permission",
                        (string?)hostRuntimeDiagnostics["restart_reason"]
                        ?? "A running UEFN editor started before the local Valkyrie per-project Python permission was enabled for this project id; reopen the configured UEFN project before expecting Python interpreter initialization or bridge activation.");
                }
                AppendReportIssueIfMissing(
                    report,
                    "error",
                    "uefn.running_editor_precedes_bridge_config",
                    manualBridgeCanRun
                        ? "A running UEFN editor started before the latest startup/remote bridge config, so those automatic paths require an editor restart. The live log still shows Python initialized/enabled and the target project loaded, so package_bridge_python_console_command or manual_bridge_python_console_command can run in the current UEFN Python console, or manual_bridge_unreal_console_command can run in UE's console command box."
                        : (string?)hostRuntimeDiagnostics["restart_reason"]
                    ?? "A running UEFN editor must be restarted before the prepared Python remote-execution config can take effect.");
            }
        }
        if (requestBridge?["revision_control_ignore"] is JsonObject revisionControlIgnore)
        {
            bridge["revision_control_ignore"] = revisionControlIgnore.DeepClone();
            if (!isHostGeneratedUefnRuntime && !UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
            {
                AppendReportIssueIfMissing(
                    report,
                    "error",
                    "uefn.bridge_revision_control_ignore_missing",
                    "UEFN verification bridge files are written under Content/Python, but the configured UEFN project .urcignore does not cover Content/Python. Run prepare-uefn-bridge before treating bridge-based verification as production-safe.");
            }
        }

        var existingChecks = report["file_checks"] as JsonArray;
        if (existingChecks is { Count: > 0 })
        {
            SaveJson(reportPath, report);
            return;
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is null || packageFiles.Count == 0)
        {
            SaveJson(reportPath, report);
            return;
        }

        var contentRoot = (string?)request["uefn_content_path"] ?? "";
        var checks = new JsonArray();
        var hostPreflightIssueCount = 0;
        var hostPreflightPassedCheckCount = 0;
        var hostPreflightFailedCheckCount = 0;
        var hostPreflightIssueCodeCounts = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        void AddHostPreflightIssue(string code, string message, string destination)
        {
            report["status"] = "failed";
            hostPreflightIssueCount++;
            hostPreflightIssueCodeCounts[code] = hostPreflightIssueCodeCounts.TryGetValue(code, out var count)
                ? count + 1
                : 1;
            if (report["issues"] is not JsonArray issues)
            {
                issues = new JsonArray();
                report["issues"] = issues;
            }

            issues.Add(new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message,
                ["destination_file"] = destination
            });
        }

        foreach (var packageFile in packageFiles.OfType<JsonObject>())
        {
            var destination = (string?)packageFile["destination_file"] ?? "";
            var exists = File.Exists(destination);
            var expectedSha256 = (string?)packageFile["expected_destination_sha256"] ?? "";
            var expectedSizeBytes = (long?)packageFile["expected_destination_size_bytes"];
            var checkIssueCodes = new JsonArray();
            var check = new JsonObject
            {
                ["checked_by"] = isReflectionRuntime
                    ? "host_preflight_for_uefn_reflection"
                    : isAssetRegistryRuntime
                    ? reportRuntime.Equals("uefn_live_cmdlink_asset_registry", StringComparison.OrdinalIgnoreCase)
                        ? "host_preflight_for_uefn_cmdlink_asset_registry"
                        : "host_preflight_for_uefn_asset_registry"
                    : "host_preflight_before_uefn_python",
                ["package"] = (string?)packageFile["package"],
                ["destination_file"] = destination,
                ["inside_uefn_content"] = IsUnder(destination, contentRoot),
                ["exists"] = exists,
                ["expected_sha256"] = expectedSha256,
                ["expected_size_bytes"] = expectedSizeBytes,
                ["expected_hash_source"] = (string?)packageFile["expected_destination_hash_source"] ?? ""
            };

            void AddCheckIssue(string code, string message)
            {
                checkIssueCodes.Add(code);
                AddHostPreflightIssue(code, message, destination);
            }

            if (string.IsNullOrWhiteSpace(expectedSha256))
            {
                AddCheckIssue(
                    "uefn.host_preflight_expected_hash_missing",
                    "post-export expected file hash is missing before UEFN ingestion verification");
            }
            if (exists)
            {
                var info = new FileInfo(destination);
                var actualSha256 = Sha256File(destination);
                check["size_bytes"] = info.Length;
                check["sha256"] = actualSha256;
                if (!string.IsNullOrWhiteSpace(expectedSha256))
                {
                    check["sha256_matches_expected"] = string.Equals(actualSha256, expectedSha256, StringComparison.OrdinalIgnoreCase);
                    if ((bool?)check["sha256_matches_expected"] != true)
                    {
                        AddCheckIssue(
                            "uefn.host_preflight_file_hash_mismatch",
                            "host preflight found a migrated file hash mismatch before UEFN ingestion verification");
                    }
                }
                if (expectedSizeBytes.HasValue)
                {
                    check["size_matches_expected"] = info.Length == expectedSizeBytes.Value;
                    if ((bool?)check["size_matches_expected"] != true)
                    {
                        AddCheckIssue(
                            "uefn.host_preflight_file_size_mismatch",
                            "host preflight found a migrated file size mismatch before UEFN ingestion verification");
                    }
                }
            }
            else
            {
                AddCheckIssue(
                    "uefn.host_preflight_file_missing",
                    "host preflight could not find an expected migrated file before UEFN ingestion verification");
            }
            if ((bool?)check["inside_uefn_content"] != true)
            {
                AddCheckIssue(
                    "uefn.host_preflight_path_outside_content",
                    "host preflight found a destination outside the configured UEFN Content folder");
            }
            check["issue_codes"] = checkIssueCodes;
            check["blocking_issue_count"] = checkIssueCodes.Count;
            check["status"] = checkIssueCodes.Count == 0 ? "passed" : "failed";
            if (checkIssueCodes.Count == 0)
            {
                hostPreflightPassedCheckCount++;
            }
            else
            {
                hostPreflightFailedCheckCount++;
            }
            checks.Add(check);
        }

        report["file_checks"] = checks;
        var hostPreflightIssueCodeCountsJson = new JsonObject();
        foreach (var pair in hostPreflightIssueCodeCounts.OrderBy(pair => pair.Key, StringComparer.OrdinalIgnoreCase))
        {
            hostPreflightIssueCodeCountsJson[pair.Key] = pair.Value;
        }
        bridge["host_file_preflight"] = new JsonObject
        {
            ["status"] = "completed",
            ["checked_file_count"] = checks.Count,
            ["passed_file_count"] = hostPreflightPassedCheckCount,
            ["failed_file_count"] = hostPreflightFailedCheckCount,
            ["issue_count"] = hostPreflightIssueCount,
            ["issue_code_counts"] = hostPreflightIssueCodeCountsJson,
            ["note"] = isReflectionRuntime
                ? "Host file checks are diagnostic only; reflection verification passes only when UEFN generated project Verse reflection outputs for the running editor session and reflected every requested package."
                : isAssetRegistryRuntime
                ? reportRuntime.Equals("uefn_live_cmdlink_asset_registry", StringComparison.OrdinalIgnoreCase)
                    ? "Host file checks are diagnostic only; CmdLink Asset Registry verification passes only when the live UEFN editor's native AssetRegistry.GetByName command returns FAssetData and class identity for every requested mounted project package."
                    : "Host file checks are diagnostic only; asset-registry verification passes only when UEFN generated a current-session Asset Registry cache, indexed every requested package path, and either indexed nearby class metadata or the matching UEFN Content package still matches post-export SHA-256/size evidence and contains expected class metadata."
                : "Host file checks are diagnostic only; UEFN asset ingestion is not passed until UEFN Python loads the assets."
        };
        SaveJson(reportPath, report);
    }

    private static void AppendReportIssueIfMissing(JsonObject report, string severity, string code, string message)
    {
        if (report["issues"] is not JsonArray issues)
        {
            issues = new JsonArray();
            report["issues"] = issues;
        }

        if (issues
            .OfType<JsonObject>()
            .Any(issue => string.Equals((string?)issue["code"], code, StringComparison.OrdinalIgnoreCase)))
        {
            return;
        }

        if (severity.Equals("error", StringComparison.OrdinalIgnoreCase))
        {
            report["status"] = "failed";
        }

        issues.Add(new JsonObject
        {
            ["severity"] = severity,
            ["code"] = code,
            ["message"] = message
        });
    }

}
