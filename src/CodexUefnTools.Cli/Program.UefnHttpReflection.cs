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
    private static JsonObject BuildUefnHttpBridgeRuntimeState(JsonObject config, string uefnExe, JsonObject? probe = null, JsonObject? hostRuntimeDiagnostics = null)
    {
        var effectiveProbe = probe ?? ProbeUefnHttpVerificationBridge(TimeSpan.FromMilliseconds(500));
        var effectiveDiagnostics = hostRuntimeDiagnostics ?? BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var statusPath = BuildUefnHttpBridgeStatusPath(config);
        var statusSnapshot = BuildJsonFileSnapshot(statusPath);
        var statusJson = statusSnapshot["json"] as JsonObject;
        var runningProcessIds = GetRunningProcessIdsByExecutableName(uefnExe);
        var runningProcessCount = (int?)effectiveDiagnostics["running_uefn_process_count"] ?? runningProcessIds.Count;
        var bridgeRunning = string.Equals((string?)effectiveProbe["status"], "running", StringComparison.OrdinalIgnoreCase);
        var statusExists = (bool?)statusSnapshot["exists"] == true;
        var state = bridgeRunning
            ? "running"
            : runningProcessCount == 0
                ? "no_live_uefn_editor"
                : statusExists
                    ? "stale_status_no_listener"
                    : "not_running";

        var result = new JsonObject
        {
            ["state"] = state,
            ["http_bridge_running"] = bridgeRunning,
            ["running_uefn_process_count"] = runningProcessCount,
            ["running_process_ids"] = runningProcessIds,
            ["status_file"] = statusSnapshot,
            ["probe"] = effectiveProbe.DeepClone(),
            ["host_runtime_diagnostics"] = effectiveDiagnostics.DeepClone()
        };

        if (statusJson is not null)
        {
            var statusUpdatedUtc = TryParseDateTimeOffset((string?)statusJson["updated_utc"]);
            if (statusUpdatedUtc.HasValue)
            {
                result["status_updated_utc"] = statusUpdatedUtc.Value.ToString("O");
                result["status_age_seconds"] = Math.Max(0, (long)Math.Round((DateTimeOffset.UtcNow - statusUpdatedUtc.Value).TotalSeconds));
            }

            var statusPid = (int?)statusJson["pid"];
            if (statusPid.HasValue)
            {
                result["status_pid"] = statusPid.Value;
                try
                {
                    using var process = Process.GetProcessById(statusPid.Value);
                    result["status_pid_running"] = !process.HasExited;
                    result["status_pid_process_name"] = process.ProcessName;
                }
                catch
                {
                    result["status_pid_running"] = false;
                }
            }
        }

        result["stale_reason"] = state switch
        {
            "no_live_uefn_editor" => "No UEFN editor process for the configured executable is currently running.",
            "stale_status_no_listener" => "The HTTP bridge status file exists, but no bridge listener responded on the configured localhost port range.",
            "not_running" => "No live HTTP bridge listener responded and no status file exists yet.",
            _ => ""
        };

        return result;
    }

    private static JsonObject ProbeUefnHttpVerificationBridge(TimeSpan timeout)
    {
        var attempts = new JsonArray();
        for (var port = UefnHttpVerificationBridgeDefaultPort; port <= UefnHttpVerificationBridgeMaxPort; port++)
        {
            var url = $"http://127.0.0.1:{port}/";
            var attempt = new JsonObject
            {
                ["url"] = url,
                ["port"] = port
            };
            try
            {
                using var client = new HttpClient { Timeout = timeout };
                using var response = client.GetAsync(url).GetAwaiter().GetResult();
                var body = response.Content.ReadAsStringAsync().GetAwaiter().GetResult();
                attempt["http_status"] = (int)response.StatusCode;
                attempt["body"] = body.Length > 2048 ? body[..2048] : body;
                if (response.IsSuccessStatusCode)
                {
                    var parsed = JsonNode.Parse(body)?.AsObject();
                    var app = (string?)parsed?["app"] ?? "";
                    if (app.Contains("CodexUefnTools Verification Bridge", StringComparison.OrdinalIgnoreCase))
                    {
                        attempts.Add(attempt);
                        return new JsonObject
                        {
                            ["status"] = "running",
                            ["url"] = url.TrimEnd('/'),
                            ["port"] = port,
                            ["response"] = parsed?.DeepClone(),
                            ["attempts"] = attempts
                        };
                    }
                    attempt["app"] = app;
                }
            }
            catch (Exception ex) when (ex is HttpRequestException or TaskCanceledException or InvalidOperationException or JsonException)
            {
                attempt["error"] = ex.GetType().Name;
                attempt["message"] = ex.Message;
            }
            attempts.Add(attempt);
        }

        return new JsonObject
        {
            ["status"] = "not_running",
            ["port_range"] = $"{UefnHttpVerificationBridgeDefaultPort}-{UefnHttpVerificationBridgeMaxPort}",
            ["attempts"] = attempts
        };
    }

    private static JsonObject PostJsonToUefnHttpVerificationBridge(string url, JsonObject payload, TimeSpan timeout)
    {
        using var client = new HttpClient { Timeout = timeout };
        using var content = new StringContent(payload.ToJsonString(JsonOptions), Encoding.UTF8, "application/json");
        using var response = client.PostAsync(url, content).GetAwaiter().GetResult();
        var body = response.Content.ReadAsStringAsync().GetAwaiter().GetResult();
        var parsed = string.IsNullOrWhiteSpace(body)
            ? new JsonObject()
            : JsonNode.Parse(body)?.AsObject() ?? new JsonObject();
        parsed["http_status"] = (int)response.StatusCode;
        parsed["http_success"] = response.IsSuccessStatusCode;
        parsed["url"] = url;
        if (!response.IsSuccessStatusCode && parsed["error"] is null)
        {
            parsed["error"] = body;
        }
        return parsed;
    }

    private static int RunUefnHttpBridgeVerification(JsonObject config, string requestPath, string verifierScriptPath, string reportPath, int timeoutSeconds)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var id = Path.GetFileNameWithoutExtension(verifierScriptPath).Replace("VerifyUefn-", "", StringComparison.OrdinalIgnoreCase);
        var effectiveTimeoutSeconds = timeoutSeconds > 0 ? timeoutSeconds : 1200;
        var revisionControlIgnore = EnsureUefnBridgeRevisionControlIgnore(config);
        var contentPath = (string?)config["uefnContentPath"] ?? "";
        var pythonDir = Path.Combine(contentPath, "Python");
        var httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        var httpBridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge_status.json");
        if (!UefnBridgeRevisionControlIgnorePassed(revisionControlIgnore))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_revision_control_ignore_failed",
                "The live UEFN HTTP bridge writes verification-only files under Content/Python, but the configured UEFN project .urcignore could not be verified or updated to exclude that path.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["http_bridge_script_path"] = httpBridgeScriptPath,
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }
        var startupBridgePath = EnsureUefnStartupVerificationBridge(config);
        pythonDir = Path.GetDirectoryName(startupBridgePath) ?? pythonDir;
        httpBridgeScriptPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge.py");
        httpBridgeStatusPath = Path.Combine(pythonDir, "codex_uefn_verify_http_bridge_status.json");
        var syntaxCheck = RunUefnPythonSyntaxCheck(config, httpBridgeScriptPath, "http_verification_bridge_script");
        if (!PythonSyntaxCheckPassed(syntaxCheck))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_python_syntax_failed",
                "The UEFN HTTP verification bridge failed syntax compilation with the UEFN-bundled Python runtime.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["http_bridge_script_path"] = httpBridgeScriptPath,
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var probe = ProbeUefnHttpVerificationBridge(TimeSpan.FromSeconds(1));
        if (!string.Equals((string?)probe["status"], "running", StringComparison.OrdinalIgnoreCase))
        {
            var runningUefnProcesses = GetRunningProcessIdsByExecutableName(uefnExe);
            var hostRuntimeDiagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
            var httpBridgeRuntimeState = BuildUefnHttpBridgeRuntimeState(config, uefnExe, probe, hostRuntimeDiagnostics);
            var pythonActivationSurface = BuildUefnPythonActivationSurfaceDiagnostics(config, uefnExe, hostRuntimeDiagnostics, probe);
            var bridgeState = (string?)httpBridgeRuntimeState["state"] ?? "";
            var issueCode = bridgeState switch
            {
                "no_live_uefn_editor" => "uefn.http_bridge_no_live_uefn_editor",
                "stale_status_no_listener" => "uefn.http_bridge_status_stale",
                _ => "uefn.http_bridge_not_running"
            };
            var issueMessage = bridgeState switch
            {
                "no_live_uefn_editor" => "No live UEFN editor process is running for the configured executable, so the live Python HTTP verification bridge cannot be reached. Open the configured UEFN project and run http_bridge_python_console_command in the UEFN Python console.",
                "stale_status_no_listener" => "A UEFN HTTP bridge status file exists, but no bridge listener responded on localhost. Restart the bridge in the current UEFN Python console before treating UEFN-side verification as available.",
                _ => "The live UEFN HTTP verification bridge is not running. Open the configured UEFN project and run http_bridge_python_console_command in the UEFN Python console."
            };
            WriteUefnBridgeFailureReport(
                reportPath,
                issueCode,
                issueMessage,
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["http_bridge_script_path"] = httpBridgeScriptPath,
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["http_bridge_python_console_command"] = BuildUefnHttpBridgePythonConsoleCommand(config),
                    ["http_bridge_unreal_console_command"] = BuildUefnHttpBridgeUnrealConsoleCommand(config),
                    ["manual_bridge_python_console_command"] = BuildUefnManualBridgePythonConsoleCommand(config),
                    ["package_bridge_python_console_command"] = BuildUefnPackageBridgePythonConsoleCommand(config),
                    ["package_bridge_init_path"] = BuildUefnBridgePackageInitPath(config),
                    ["running_process_ids"] = runningUefnProcesses,
                    ["probe"] = probe.DeepClone(),
                    ["http_bridge_runtime_state"] = httpBridgeRuntimeState,
                    ["python_activation_surface"] = pythonActivationSurface,
                    ["host_runtime_diagnostics"] = hostRuntimeDiagnostics.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var bridgeUrl = ((string?)probe["url"] ?? "").TrimEnd('/');
        var request = new JsonObject
        {
            ["command"] = "verify_async",
            ["request_id"] = id,
            ["request_path"] = requestPath,
            ["verifier_script"] = verifierScriptPath,
            ["report_path"] = reportPath,
            ["timeout_seconds"] = effectiveTimeoutSeconds
        };

        JsonObject postResponse;
        try
        {
            postResponse = PostJsonToUefnHttpVerificationBridge(bridgeUrl, request, TimeSpan.FromSeconds(10));
        }
        catch (Exception ex) when (ex is HttpRequestException or TaskCanceledException or InvalidOperationException)
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_post_failed",
                "The live UEFN HTTP verification bridge did not accept the verification request.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["bridge_url"] = bridgeUrl,
                    ["post_error"] = ex.Message,
                    ["probe"] = probe.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        if ((bool?)postResponse["http_success"] != true)
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_rejected_request",
                "The live UEFN HTTP verification bridge rejected the verification request.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["bridge_url"] = bridgeUrl,
                    ["post_response"] = postResponse.DeepClone(),
                    ["probe"] = probe.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var deadline = DateTimeOffset.UtcNow.AddSeconds(effectiveTimeoutSeconds);
        while (DateTimeOffset.UtcNow < deadline)
        {
            if (File.Exists(reportPath))
            {
                break;
            }
            Thread.Sleep(TimeSpan.FromSeconds(1));
        }

        var finalProbe = ProbeUefnHttpVerificationBridge(TimeSpan.FromSeconds(1));
        var bridgeStatus = TryLoadJsonObject(httpBridgeStatusPath);
        if (!File.Exists(reportPath))
        {
            WriteUefnBridgeFailureReport(
                reportPath,
                "uefn.http_bridge_report_missing",
                "The live UEFN HTTP verification bridge accepted the request but no verification report was written before timeout.",
                new JsonObject
                {
                    ["request_path"] = requestPath,
                    ["verifier_script"] = verifierScriptPath,
                    ["bridge_url"] = bridgeUrl,
                    ["timeout_seconds"] = effectiveTimeoutSeconds,
                    ["post_response"] = postResponse.DeepClone(),
                    ["initial_probe"] = probe.DeepClone(),
                    ["final_probe"] = finalProbe.DeepClone(),
                    ["http_bridge_status_path"] = httpBridgeStatusPath,
                    ["http_bridge_status"] = bridgeStatus?.DeepClone(),
                    ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                    ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
                },
                "uefn_editor_python_http_bridge");
            return 1;
        }

        var report = JsonNode.Parse(File.ReadAllText(reportPath))?.AsObject();
        if (report is not null)
        {
            var bridge = report["bridge"] as JsonObject;
            if (bridge is null)
            {
                bridge = new JsonObject();
                report["bridge"] = bridge;
            }
            bridge["http_bridge"] = new JsonObject
            {
                ["bridge_url"] = bridgeUrl,
                ["request_path"] = requestPath,
                ["verifier_script"] = verifierScriptPath,
                ["http_bridge_script_path"] = httpBridgeScriptPath,
                ["http_bridge_status_path"] = httpBridgeStatusPath,
                ["http_bridge_status"] = bridgeStatus?.DeepClone(),
                ["post_response"] = postResponse.DeepClone(),
                ["initial_probe"] = probe.DeepClone(),
                ["final_probe"] = finalProbe.DeepClone(),
                ["http_bridge_syntax_check"] = syntaxCheck.DeepClone(),
                ["revision_control_ignore"] = revisionControlIgnore.DeepClone()
            };
            SaveJson(reportPath, report);
        }

        return string.Equals((string?)report?["status"], "passed", StringComparison.OrdinalIgnoreCase) ? 0 : 1;
    }

    private static int RunUefnAssetReflectionDigestVerification(JsonObject config, JsonObject request, string requestPath, string reportPath)
    {
        var uefnExe = ResolveUefnEditorExe(config);
        var diagnostics = BuildUefnVerificationHostRuntimeDiagnostics(config, uefnExe);
        var projectPath = (string?)config["uefnProject"] ?? "";
        var projectName = Path.GetFileNameWithoutExtension(projectPath);
        var digestPath = ResolveUefnVerseAssetReflectionDigestPath(projectName);
        var snapshotPath = ResolveUefnVerseAssetReflectionSnapshotPath(projectName);
        var digestExists = File.Exists(digestPath);
        var snapshotExists = File.Exists(snapshotPath);
        var digestText = digestExists ? File.ReadAllText(digestPath, Encoding.UTF8) : "";
        var snapshotText = snapshotExists ? File.ReadAllText(snapshotPath, Encoding.UTF8) : "";
        DateTimeOffset? digestLastWriteUtc = digestExists
            ? new DateTimeOffset(File.GetLastWriteTimeUtc(digestPath), TimeSpan.Zero)
            : null;
        DateTimeOffset? snapshotLastWriteUtc = snapshotExists
            ? new DateTimeOffset(File.GetLastWriteTimeUtc(snapshotPath), TimeSpan.Zero)
            : null;
        var latestProcessStartUtc = LatestRunningUefnProcessStartUtc(diagnostics);
        var digestGeneratedForCurrentSession = digestLastWriteUtc.HasValue
            && latestProcessStartUtc.HasValue
            && digestLastWriteUtc.Value >= latestProcessStartUtc.Value.AddSeconds(-5);
        var snapshotGeneratedForCurrentSession = snapshotLastWriteUtc.HasValue
            && latestProcessStartUtc.HasValue
            && snapshotLastWriteUtc.Value >= latestProcessStartUtc.Value.AddSeconds(-5);
        var reflectionOutputExists = digestExists || snapshotExists;
        var reflectionOutputGeneratedForCurrentSession = digestGeneratedForCurrentSession || snapshotGeneratedForCurrentSession;
        var logEvidence = diagnostics["editor_log_evidence"] as JsonObject;
        var targetProjectLogged = (bool?)logEvidence?["target_project_logged"] == true;
        var pythonEnabled = (bool?)logEvidence?["python_enabled"] == true;
        var runningProcessCount = (int?)diagnostics["running_uefn_process_count"] ?? 0;
        var requestPacketPaths = request["packet_paths"] as JsonArray;
        var requestPacketCount = requestPacketPaths?.Count ?? 0;
        var checks = new JsonArray();
        var issues = new JsonArray();

        void AddIssue(string code, string message, JsonObject? details = null)
        {
            var issue = new JsonObject
            {
                ["severity"] = "error",
                ["code"] = code,
                ["message"] = message
            };
            if (details is not null)
            {
                issue["details"] = details;
            }
            issues.Add(issue);
        }

        void AddReflectionFailureIssue(JsonObject check, string targetKind)
        {
            var package = (string?)check["package"] ?? "";
            var assetClass = (string?)check["asset_class"] ?? "";
            var typeMappingStatus = (string?)check["type_mapping_status"] ?? "";
            var code = typeMappingStatus switch
            {
                "asset_class_missing_fail_closed" => "uefn.reflection_asset_class_missing",
                "unknown_asset_class_fail_closed" => "uefn.reflection_asset_class_unknown",
                "known_class_not_reflected_by_current_digest_fail_closed" => "uefn.reflection_asset_class_not_exposed",
                _ => "uefn.reflection_asset_missing"
            };
            var message = typeMappingStatus switch
            {
                "asset_class_missing_fail_closed" =>
                    $"UEFN reflection verification cannot prove the {targetKind} because no asset class metadata was available and no exact snapshot type safely inferred it: {package}",
                "unknown_asset_class_fail_closed" =>
                    $"UEFN reflection verification cannot prove the {targetKind} because asset class '{assetClass}' has no known safe Verse reflection mapping: {package}",
                "known_class_not_reflected_by_current_digest_fail_closed" =>
                    $"UEFN's generated Verse asset reflection does not expose {assetClass} packages in this UEFN session, so full package-load verification is required for the {targetKind}: {package}",
                _ =>
                    $"UEFN's generated Verse asset reflection outputs did not prove the {targetKind} is reflected: {package}"
            };

            AddIssue(
                code,
                message,
                new JsonObject
                {
                    ["package"] = package,
                    ["asset_class"] = assetClass,
                    ["type_mapping_status"] = typeMappingStatus,
                    ["full_package_load_verification_required"] = (bool?)check["passed"] != true
                });
        }

        if (runningProcessCount == 0)
        {
            AddIssue(
                "uefn.reflection_requires_running_editor",
                "UEFN asset reflection verification requires the configured UEFN project to be open so generated Verse reflection outputs can be tied to a live editor session.");
        }
        if (!targetProjectLogged)
        {
            AddIssue(
                "uefn.reflection_project_identity_unverified",
                "The live UEFN log did not prove that the configured target project is loaded.");
        }
        if (!reflectionOutputExists)
        {
            AddIssue(
                "uefn.reflection_outputs_missing",
                "UEFN has not generated a Verse asset reflection digest or snapshot for this project.");
        }
        else if (!reflectionOutputGeneratedForCurrentSession)
        {
            AddIssue(
                "uefn.reflection_outputs_stale_or_unverified",
                "The UEFN Verse asset reflection outputs do not have a last-write timestamp tied to the current running UEFN session.");
        }

        var packageFiles = request["package_files"] as JsonArray;
        if (packageFiles is { Count: > 0 })
        {
            foreach (var packageFile in packageFiles.OfType<JsonObject>())
            {
                var check = BuildUefnVerseAssetReflectionCheck(packageFile, digestText, snapshotText, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddReflectionFailureIssue(check, "migrated package");
                }
            }
        }
        else
        {
            foreach (var asset in ((request["assets"] as JsonArray) ?? []).OfType<JsonValue>())
            {
                var packageFile = new JsonObject
                {
                    ["package"] = asset.GetValue<string>(),
                    ["asset_class"] = ""
                };
                var check = BuildUefnVerseAssetReflectionCheck(packageFile, digestText, snapshotText, projectName);
                checks.Add(check);
                if ((bool?)check["passed"] != true)
                {
                    AddReflectionFailureIssue(check, "requested asset");
                }
            }
        }

        var typeMappingSummary = BuildUefnReflectionTypeMappingSummary(checks);

        var report = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["tool"] = "CodexUefnTools.Cli",
            ["runtime"] = "uefn_generated_verse_asset_reflection",
            ["request_path"] = requestPath,
            ["packet_path"] = (string?)request["packet_path"],
            ["packet_paths"] = requestPacketPaths is null ? new JsonArray() : CloneJsonArray(requestPacketPaths),
            ["packet_count"] = requestPacketCount,
            ["packet_selection"] = request["packet_selection"]?.DeepClone(),
            ["uefn_project"] = projectPath,
            ["status"] = issues.Count == 0 ? "passed" : "failed",
            ["unknown_is_pass"] = false,
            ["project_context"] = new JsonObject
            {
                ["identity_verified"] = targetProjectLogged,
                ["python_enabled"] = pythonEnabled,
                ["running_uefn_process_count"] = runningProcessCount,
                ["latest_running_process_start_utc"] = latestProcessStartUtc?.ToString("O") ?? "",
                ["digest_generated_for_current_session"] = digestGeneratedForCurrentSession,
                ["snapshot_generated_for_current_session"] = snapshotGeneratedForCurrentSession,
                ["reflection_output_generated_for_current_session"] = reflectionOutputGeneratedForCurrentSession
            },
            ["bridge"] = new JsonObject
            {
                ["mode"] = "uefn_generated_verse_asset_reflection",
                ["selection"] = (string?)request["verification_bridge"]?["selection"] ?? "",
                ["host_runtime_diagnostics"] = diagnostics.DeepClone()
            },
            ["uefn_asset_reflection"] = new JsonObject
            {
                ["status"] = issues.Count == 0 ? "passed" : "failed",
                ["scope"] = "UEFN-generated Verse asset reflection digest and snapshot; proves reflected project assets only, not full Python load_asset coverage.",
                ["project_name"] = projectName,
                ["digest_path"] = digestPath,
                ["snapshot_path"] = snapshotPath,
                ["digest_exists"] = digestExists,
                ["snapshot_exists"] = snapshotExists,
                ["digest_last_write_utc"] = digestLastWriteUtc?.ToString("O") ?? "",
                ["snapshot_last_write_utc"] = snapshotLastWriteUtc?.ToString("O") ?? "",
                ["digest_generated_for_current_session"] = digestGeneratedForCurrentSession,
                ["snapshot_generated_for_current_session"] = snapshotGeneratedForCurrentSession,
                ["reflection_output_generated_for_current_session"] = reflectionOutputGeneratedForCurrentSession,
                ["packet_count"] = requestPacketCount,
                ["checked_package_count"] = checks.Count,
                ["passed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] == true),
                ["failed_package_count"] = checks.OfType<JsonObject>().Count(check => (bool?)check["passed"] != true),
                ["type_mapping_summary"] = typeMappingSummary
            },
            ["reflection_checks"] = checks,
            ["asset_checks"] = new JsonArray(),
            ["package_asset_checks"] = new JsonArray(),
            ["file_checks"] = new JsonArray(),
            ["issues"] = issues
        };
        SaveJson(reportPath, report);
        return issues.Count == 0 ? 0 : 1;
    }

}
