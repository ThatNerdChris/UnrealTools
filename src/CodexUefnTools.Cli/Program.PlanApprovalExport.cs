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
    private static int PlanExport(Dictionary<string, List<string>> options)
    {
        var assets = CollectAssets(options);
        if (assets.Count == 0)
        {
            return Fail("At least one --asset is required.");
        }

        var config = LoadConfig();
        var request = BaseRequest(options);
        request["assets"] = new JsonArray(assets.Select(x => JsonValue.Create(x)).ToArray());

        var id = $"{DateTimeOffset.UtcNow:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestPath = Path.Combine(StateRoot(), "requests", $"PlanExport-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"PlanExport-{id}.json");
        SaveJson(requestPath, request);

        var exit = RunUnrealCommandlet(config, "PlanExport", requestPath, reportPath, CommandletTimeoutSeconds(options));
        if (exit != 0)
        {
            return exit;
        }

        var plan = JsonNode.Parse(File.ReadAllText(reportPath))!.AsObject();
        if (string.Equals(Get(options, "runtime"), "editor", StringComparison.OrdinalIgnoreCase))
        {
            ApplyLiveEditorValidationToPlan(options, request, plan);
        }
        ApplyImportedAssetProvenanceToPlan(plan);
        plan["uefn_project_verification"] = BuildUefnProjectVerificationBoundary(config);
        plan["uefn_publish_validation"] = BuildUefnPublishValidationBoundary(config);
        plan["publish_ready"] = false;
        plan["publish_status"] = "out_of_scope";
        SaveJson(reportPath, plan);
        var destinationContentPath = (string?)request["destination_content_path"] ?? (string?)config["uefnContentPath"] ?? "";
        var hostEvidence = BuildHostEvidence(plan, destinationContentPath);
        ApplyOverwriteDecisionGate(plan, request, hostEvidence, id);

        var packet = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["packetId"] = id,
            ["createdUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["request"] = request.DeepClone(),
            ["planReportPath"] = reportPath,
            ["plan"] = plan,
            ["hostEvidence"] = hostEvidence,
            ["approval"] = null
        };
        packet["packetHash"] = HashPacketForApproval(packet);

        var packetPath = Path.Combine(StateRoot(), "packets", $"{id}.json");
        SaveJson(packetPath, packet);
        SaveJson(reportPath, plan);
        if ((bool?)plan["overwrite_decision"]?["required"] == true)
        {
            Console.WriteLine($"Overwrite decision required: approve --packet {id} --overwrite YES|NO");
        }
        Console.WriteLine(packetPath);
        return 0;
    }

    private static void ApplyLiveEditorValidationToPlan(Dictionary<string, List<string>> options, JsonObject request, JsonObject plan)
    {
        var commandletValidation = plan["validation"]?.DeepClone().AsObject();
        if (commandletValidation is null)
        {
            plan["validation_runtime_resolution"] = new JsonObject
            {
                ["runtime"] = "live_unreal_editor_python",
                ["status"] = "not_applied",
                ["reason"] = "Commandlet plan did not include a validation object to compare against."
            };
            return;
        }

        var liveRun = RunLiveEditorValidationReport(options, request.DeepClone().AsObject());
        var resolution = new JsonObject
        {
            ["runtime"] = "live_unreal_editor_python",
            ["status"] = "not_applied",
            ["liveValidationExitCode"] = liveRun.ExitCode,
            ["liveValidationRequestPath"] = liveRun.RequestPath,
            ["liveValidationReportPath"] = liveRun.ReportPath,
            ["commandletValidationStatus"] = (string?)commandletValidation["status"] ?? "unknown"
        };

        if (liveRun.Report is null)
        {
            resolution["reason"] = "Live editor validation did not produce a readable report.";
            plan["validation_runtime_resolution"] = resolution;
            return;
        }

        if (TryBuildLiveEditorValidationOverride(request, commandletValidation, liveRun.Report, liveRun.ReportPath, out var effectiveValidation, out var validationOverride, out var reason))
        {
            plan["commandlet_validation_baseline"] = commandletValidation;
            plan["validation"] = effectiveValidation;
            plan["validation_override"] = validationOverride;
            resolution["status"] = "applied";
            resolution["reason"] = reason;
            RecomputePlanReadiness(plan);
        }
        else
        {
            resolution["reason"] = reason;
        }

        plan["validation_runtime_resolution"] = resolution;
    }

    private static bool TryBuildLiveEditorValidationOverride(
        JsonObject request,
        JsonObject commandletValidation,
        JsonObject liveValidation,
        string liveValidationReportPath,
        out JsonObject effectiveValidation,
        out JsonObject validationOverride,
        out string reason)
    {
        effectiveValidation = new JsonObject();
        validationOverride = new JsonObject();
        reason = "";

        if (!string.Equals((string?)liveValidation["status"], "passed", StringComparison.OrdinalIgnoreCase)
            || (bool?)liveValidation["ready"] != true
            || JsonNumberOrZero(liveValidation, "error_count") > 0
            || JsonNumberOrZero(liveValidation, "waiver_required_count") > 0)
        {
            reason = "Live editor validation did not pass cleanly.";
            return false;
        }

        if ((bool?)liveValidation["unknown_is_pass"] != false)
        {
            reason = "Live editor validation did not explicitly preserve unknown_is_pass=false.";
            return false;
        }

        var missingAssets = RequestedAssetsMissingFromLiveValidation(request, liveValidation);
        if (missingAssets.Count > 0)
        {
            reason = "Live editor validation did not cover every requested asset: " + string.Join(", ", missingAssets);
            return false;
        }

        var blockingCommandletIssues = CollectIssues(commandletValidation)
            .Where(x => x.Severity.Equals("error", StringComparison.OrdinalIgnoreCase)
                || x.Severity.Equals("waiver_required", StringComparison.OrdinalIgnoreCase))
            .ToList();
        var hasMaterialGraphBlindSpot = blockingCommandletIssues.Any(x => x.Code.Equals("material.graph_empty", StringComparison.OrdinalIgnoreCase));
        var hasMaterialFunctionCommandletGraphBlindSpot = blockingCommandletIssues.Any(x => IsMaterialFunctionCommandletGraphBlindSpotCode(x.Code));
        var hasNiagaraEmitterHandleBlindSpot = blockingCommandletIssues.Any(x => x.Code.Equals("niagara.emitter_handles_empty_with_inner_emitters", StringComparison.OrdinalIgnoreCase));
        var disallowed = blockingCommandletIssues
            .Where(x => !IsAllowedLiveEditorValidationOverrideCode(x.Code, hasMaterialGraphBlindSpot, hasMaterialFunctionCommandletGraphBlindSpot, hasNiagaraEmitterHandleBlindSpot))
            .Select(x => $"{x.Severity}:{x.Code}")
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();
        if (disallowed.Count > 0)
        {
            reason = "Commandlet validation had blocking issues outside the known UE 5.7 material graph, material-function graph, and Niagara live-editor emitter-handle commandlet blind spots: " + string.Join(", ", disallowed);
            return false;
        }

        effectiveValidation = liveValidation.DeepClone().AsObject();
        CopyValidationPackageArrays(commandletValidation, effectiveValidation);
        effectiveValidation["runtime"] = "live_unreal_editor_python";
        effectiveValidation["validation_report_path"] = liveValidationReportPath;
        effectiveValidation["dependency_source"] = "commandlet_plan_validation";
        effectiveValidation["commandlet_validation_overridden"] = blockingCommandletIssues.Count > 0;
        effectiveValidation["accepted_commandlet_blocking_issue_codes"] = new JsonArray(
            blockingCommandletIssues.Select(x => JsonValue.Create(x.Code)).ToArray());

        reason = blockingCommandletIssues.Count > 0
            ? BuildLiveEditorValidationOverrideReason(hasMaterialGraphBlindSpot, hasMaterialFunctionCommandletGraphBlindSpot, hasNiagaraEmitterHandleBlindSpot)
            : "Applied live editor validation because the plan explicitly requested --runtime editor.";

        validationOverride = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "accepted",
            ["runtime"] = "live_unreal_editor_python",
            ["reason"] = reason,
            ["liveValidationReportPath"] = liveValidationReportPath,
            ["commandletValidationStatus"] = (string?)commandletValidation["status"] ?? "unknown",
            ["acceptedCommandletBlockingIssueCodes"] = new JsonArray(
                blockingCommandletIssues.Select(x => JsonValue.Create(x.Code)).ToArray()),
            ["validation"] = effectiveValidation.DeepClone()
        };
        return true;
    }

    private static string BuildLiveEditorValidationOverrideReason(
        bool hasMaterialGraphBlindSpot,
        bool hasMaterialFunctionCommandletGraphBlindSpot,
        bool hasNiagaraEmitterHandleBlindSpot)
    {
        var blindSpots = new List<string>();
        if (hasMaterialGraphBlindSpot)
        {
            blindSpots.Add("material.graph_empty editor-only graph visibility");
        }
        if (hasMaterialFunctionCommandletGraphBlindSpot)
        {
            blindSpots.Add("material_function editor graph extraction");
        }
        if (hasNiagaraEmitterHandleBlindSpot)
        {
            blindSpots.Add("Niagara live-editor stateless-emitter handle visibility");
        }

        if (blindSpots.Count == 0)
        {
            return "Applied live editor validation because the plan explicitly requested --runtime editor.";
        }

        return "Applied live editor validation because commandlet validation only failed on documented UE 5.7 commandlet blind spots: "
            + string.Join("; ", blindSpots)
            + ", plus their direct commandlet-only follow-on validation codes.";
    }

    private static bool IsAllowedLiveEditorValidationOverrideCode(
        string code,
        bool hasMaterialGraphBlindSpot,
        bool hasMaterialFunctionCommandletGraphBlindSpot,
        bool hasNiagaraEmitterHandleBlindSpot)
    {
        if (code.Equals("material.graph_empty", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        if (IsMaterialFunctionCommandletGraphBlindSpotCode(code))
        {
            return true;
        }

        if (code.Equals("niagara.emitter_handles_empty_with_inner_emitters", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        return (hasMaterialGraphBlindSpot
                && (code.Equals("material.compile_status", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("validation.unknown_fields", StringComparison.OrdinalIgnoreCase)))
            || (hasMaterialFunctionCommandletGraphBlindSpot
                && (code.Equals("material_function.validation_status", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("material_function.output_missing", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("material_function.layer_blend_inputs_missing", StringComparison.OrdinalIgnoreCase)
                    || code.Equals("validation.failed_fields", StringComparison.OrdinalIgnoreCase)))
            || (hasNiagaraEmitterHandleBlindSpot
                && code.Equals("validation.failed_fields", StringComparison.OrdinalIgnoreCase));
    }

    private static bool IsMaterialFunctionCommandletGraphBlindSpotCode(string code)
    {
        return code.Equals("material_function.graph_empty", StringComparison.OrdinalIgnoreCase)
            || code.Equals("material_function.graph_unavailable", StringComparison.OrdinalIgnoreCase)
            || code.Equals("material_function.graph_missing", StringComparison.OrdinalIgnoreCase);
    }

    private static void RecomputePlanReadiness(JsonObject plan)
    {
        var validationReady = (bool?)plan["validation"]?["ready"] == true;
        var destinationExists = (bool?)plan["destination_exists"] == true;
        var ready = validationReady && destinationExists;
        plan["ready"] = ready;
        plan["status"] = ready ? "ready_for_approval" : "blocked";
    }

    private static void ApplyOverwriteDecisionGate(JsonObject plan, JsonObject request, JsonObject hostEvidence, string packetId)
    {
        var conflictPolicy = ((string?)request["conflict_policy"] ?? "ask").Trim().ToLowerInvariant();
        var conflictPolicyExplicit = (bool?)request["conflict_policy_explicit"] == true;
        var conflicts = BuildOverwriteConflictSummaries(hostEvidence);
        var conflictCount = conflicts.Count;

        var decision = new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "not_required",
            ["required"] = false,
            ["conflictCount"] = conflictCount,
            ["requestedConflictPolicy"] = conflictPolicy,
            ["conflictPolicyExplicit"] = conflictPolicyExplicit,
            ["effectiveConflictPolicy"] = conflictPolicy.Equals("overwrite", StringComparison.OrdinalIgnoreCase) ? "overwrite" : "skip",
            ["conflicts"] = conflicts
        };

        if (conflictCount > 0 && conflictPolicy.Equals("skip", StringComparison.OrdinalIgnoreCase))
        {
            decision["status"] = "predecided_no_overwrite";
            decision["decision"] = "NO";
            decision["required"] = false;
            decision["effectiveConflictPolicy"] = "skip";
            decision["reason"] = "The plan explicitly selected --conflict skip, so existing UEFN target files will not be overwritten.";
        }
        else if (conflictCount > 0)
        {
            decision["status"] = "required";
            decision["required"] = true;
            decision["effectiveConflictPolicy"] = null;
            decision["question"] = "Existing files were found in the target UEFN Content directory. Return YES to overwrite them, or NO to leave existing target files in place.";
            decision["modelResponseContract"] = "Approve this packet with --overwrite YES or --overwrite NO.";
            decision["options"] = new JsonArray
            {
                new JsonObject
                {
                    ["answer"] = "YES",
                    ["meaning"] = "Overwrite existing UEFN target files during IAssetTools::MigratePackages.",
                    ["approvalCommand"] = $"approve --packet {packetId} --overwrite YES"
                },
                new JsonObject
                {
                    ["answer"] = "NO",
                    ["meaning"] = "Do not overwrite existing UEFN target files; migration uses the UE skip-conflict policy.",
                    ["approvalCommand"] = $"approve --packet {packetId} --overwrite NO"
                }
            };

            plan["ready"] = false;
            plan["status"] = "overwrite_decision_required";
            plan["approval_blocked_reason"] = "overwrite_decision_required";
        }

        plan["overwrite_decision"] = decision;
    }

    private static JsonArray BuildOverwriteConflictSummaries(JsonObject hostEvidence)
    {
        var conflicts = new JsonArray();
        foreach (var file in ((hostEvidence["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            if ((bool?)file["destinationExists"] != true)
            {
                continue;
            }

            conflicts.Add(new JsonObject
            {
                ["package"] = (string?)file["package"],
                ["sourceFile"] = (string?)file["sourceFile"],
                ["sourceSha256"] = (string?)file["sourceSha256"],
                ["destinationFile"] = (string?)file["destinationFile"],
                ["destinationSha256"] = (string?)file["destinationSha256"],
                ["destinationLastWriteUtc"] = (string?)file["destinationLastWriteUtc"],
                ["actionIfYes"] = "overwrite",
                ["actionIfNo"] = "skip_existing_target"
            });
        }
        return conflicts;
    }

    private static string? NormalizeOverwriteDecision(string? value)
    {
        if (string.IsNullOrWhiteSpace(value))
        {
            return null;
        }

        var normalized = Regex.Replace(value, "[^A-Za-z0-9]", "").ToLowerInvariant();
        return normalized switch
        {
            "yes" or "y" or "overwrite" or "overwritetarget" or "true" => "YES",
            "no" or "n" or "skip" or "dontoverwrite" or "donotoverwrite" or "false" => "NO",
            _ => throw new InvalidOperationException("--overwrite must be YES or NO.")
        };
    }

    private static JsonObject ResolveOverwriteDecisionForApproval(JsonObject packet, Dictionary<string, List<string>> options, out string? error)
    {
        error = null;
        var requestPolicy = ((string?)packet["request"]?["conflict_policy"] ?? "ask").Trim().ToLowerInvariant();
        var suppliedDecision = NormalizeOverwriteDecision(Get(options, "overwrite") ?? Get(options, "overwrite-decision") ?? Get(options, "overwrite-conflicts"));
        var planDecision = packet["plan"]?["overwrite_decision"] as JsonObject;
        var conflictCount = planDecision is null ? 0 : (int)JsonNumberOrZero(planDecision, "conflictCount");
        var required = (bool?)planDecision?["required"] == true;

        if (conflictCount <= 0)
        {
            return new JsonObject
            {
                ["status"] = "not_required",
                ["required"] = false,
                ["decision"] = suppliedDecision,
                ["effectiveConflictPolicy"] = requestPolicy.Equals("overwrite", StringComparison.OrdinalIgnoreCase) ? "overwrite" : "skip",
                ["conflictCount"] = 0
            };
        }

        if (requestPolicy.Equals("skip", StringComparison.OrdinalIgnoreCase))
        {
            if (suppliedDecision == "YES")
            {
                error = "This packet was planned with --conflict skip. Recreate the plan with --conflict ask or --conflict overwrite before approving an overwrite.";
            }
            return new JsonObject
            {
                ["status"] = "predecided_no_overwrite",
                ["required"] = false,
                ["decision"] = "NO",
                ["decisionSource"] = suppliedDecision is null ? "plan_conflict_policy_skip" : "approve_cli",
                ["effectiveConflictPolicy"] = "skip",
                ["conflictCount"] = conflictCount
            };
        }

        if (suppliedDecision is null)
        {
            error = $"Overwrite decision required for {conflictCount} existing UEFN target file(s). Re-run approve with --overwrite YES or --overwrite NO.";
            return new JsonObject
            {
                ["status"] = required ? "required_missing" : "missing",
                ["required"] = required,
                ["effectiveConflictPolicy"] = null,
                ["conflictCount"] = conflictCount
            };
        }

        if (requestPolicy.Equals("overwrite", StringComparison.OrdinalIgnoreCase) && suppliedDecision == "NO")
        {
            error = "This packet was planned with --conflict overwrite. Recreate the plan with --conflict ask or --conflict skip before approving NO.";
        }

        return new JsonObject
        {
            ["status"] = "resolved",
            ["required"] = required,
            ["decision"] = suppliedDecision,
            ["decisionSource"] = "approve_cli",
            ["effectiveConflictPolicy"] = suppliedDecision == "YES" ? "overwrite" : "skip",
            ["conflictCount"] = conflictCount
        };
    }

    private static string ResolveEffectiveConflictPolicyForExport(JsonObject packet, JsonObject approval, out string? error)
    {
        error = null;
        var requestPolicy = ((string?)packet["request"]?["conflict_policy"] ?? "skip").Trim().ToLowerInvariant();
        if (requestPolicy is "skip" or "overwrite")
        {
            return requestPolicy;
        }

        var planDecision = packet["plan"]?["overwrite_decision"] as JsonObject;
        if (planDecision is null)
        {
            return "skip";
        }

        var conflictCount = (int)JsonNumberOrZero(planDecision, "conflictCount");
        if (conflictCount <= 0)
        {
            return "skip";
        }

        var approvalDecision = approval["overwriteDecision"] as JsonObject;
        var effectivePolicy = (string?)approvalDecision?["effectiveConflictPolicy"];
        if (effectivePolicy is "skip" or "overwrite")
        {
            return effectivePolicy;
        }

        error = "Approved packet is missing its resolved overwrite decision. Recreate and approve the export plan.";
        return "skip";
    }

    private static void CopyValidationPackageArrays(JsonObject source, JsonObject destination)
    {
        foreach (var field in new[] { "root_packages", "dependency_packages", "external_dependency_packages" })
        {
            if (source[field] is JsonArray array)
            {
                destination[field] = array.DeepClone();
            }
        }
    }

    private static double JsonNumberOrZero(JsonObject obj, string key)
        => (double?)obj[key] ?? 0;

    private static List<string> RequestedAssetsMissingFromLiveValidation(JsonObject request, JsonObject liveValidation)
    {
        var requested = ((request["assets"] as JsonArray) ?? [])
            .OfType<JsonValue>()
            .Select(x => x.GetValue<string>())
            .Where(IsGameAssetPath)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .ToList();
        var readyRequested = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var assetReport in ((liveValidation["assets"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var requestedPath = (string?)assetReport["requested_path"] ?? "";
            if (IsGameAssetPath(requestedPath) && (bool?)assetReport["ready"] == true)
            {
                readyRequested.Add(requestedPath);
            }
        }

        return requested.Where(x => !readyRequested.Contains(x)).ToList();
    }

    private static List<(string Severity, string Code)> CollectIssues(JsonNode? node)
    {
        var issues = new List<(string Severity, string Code)>();
        Walk(node);
        return issues;

        void Walk(JsonNode? current)
        {
            switch (current)
            {
                case JsonObject obj:
                    var severity = (string?)obj["severity"];
                    var code = (string?)obj["code"];
                    if (!string.IsNullOrWhiteSpace(severity) && !string.IsNullOrWhiteSpace(code))
                    {
                        issues.Add((severity, code));
                    }
                    foreach (var value in obj.Select(x => x.Value))
                    {
                        Walk(value);
                    }
                    break;
                case JsonArray array:
                    foreach (var value in array)
                    {
                        Walk(value);
                    }
                    break;
            }
        }
    }


    private static JsonObject BuildUefnPublishValidationBoundary(JsonObject config)
    {
        var uefnProject = (string?)config["uefnProject"] ?? "";
        var uefnExe = ResolveDefaultUefnEditorExe();
        var urc2Exe = @"C:\Program Files\Epic Games\Fortnite\FortniteGame\Binaries\Win64\urc2.exe";
        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "out_of_scope",
            ["automatedHeadlessValidationAvailable"] = false,
            ["publishReady"] = false,
            ["blocksPublishReady"] = false,
            ["blocksMigrationExport"] = false,
            ["reason"] = "UEFN publishing, memory calculation, Creator Portal readiness, and moderation are outside this tool's automated scope. Host staging integrity and platform-aligned UEFN visibility can be verified separately, but neither is a Fortnite publishability claim.",
            ["uefnProject"] = uefnProject,
            ["localTooling"] = new JsonObject
            {
                ["unrealEditorFortniteExe"] = uefnExe,
                ["unrealEditorFortniteExeExists"] = File.Exists(uefnExe),
                ["urc2Exe"] = urc2Exe,
                ["urc2ExeExists"] = File.Exists(urc2Exe),
                ["urc2Scope"] = "revision_control_only"
            },
            ["officialEvidence"] = new JsonArray
            {
                new JsonObject
                {
                    ["url"] = "https://dev.epicgames.com/documentation/fortnite/publishing-projects-in-unreal-editor-for-fortnite",
                    ["finding"] = "Publishing flow begins in UEFN with session launch and memory calculation, then continues in Creator Portal."
                },
                new JsonObject
                {
                    ["url"] = "https://dev.epicgames.com/documentation/fortnite/importing-assets-in-unreal-editor-for-fortnite",
                    ["finding"] = "UEFN import accepts only supported asset types and failed criteria can reject imports."
                },
                new JsonObject
                {
                    ["url"] = "https://dev.epicgames.com/documentation/fortnite/unreal-revision-control-command-line-interface-in-unreal-editor-for-fortnite",
                    ["finding"] = "Documented UEFN CLI coverage is Unreal Revision Control, not publish validation."
                }
            },
            ["requiredManualGates"] = new JsonArray
            {
                "None for publishing because publication is outside this tool's automated scope.",
                "Run uefn-export-audit after migration for Tier 1 host staging integrity.",
                "Run verify-uefn with reflection, asset-registry, or cmdlink-asset-registry when claiming registered/visible UEFN package evidence."
            }
        };
    }

    private static JsonObject BuildUefnProjectVerificationBoundary(JsonObject config)
    {
        var uefnProject = (string?)config["uefnProject"] ?? "";
        var uefnExe = ResolveDefaultUefnEditorExe();
        return new JsonObject
        {
            ["schemaVersion"] = "1.0.0",
            ["status"] = "tiered_verification_required_after_export",
            ["runtime"] = "host_staging_integrity_then_platform_aligned_visibility",
            ["blocksMigrationExport"] = false,
            ["blocksProductionReady"] = false,
            ["reason"] = "After export, Tier 1 host staging integrity proves destination files under the configured UEFN Content directory still match post-export SHA-256/size evidence. Any claim that the assets are registered or visible in UEFN requires Tier 2 reflection, generated Asset Registry, or live CmdLink Asset Registry evidence. Python load_asset, loaded UObject pointers, memory calculation, moderation, and publishing remain unclaimed unless a current report proves that exact gate.",
            ["uefnProject"] = uefnProject,
            ["localTooling"] = new JsonObject
            {
                ["unrealEditorFortniteExe"] = uefnExe,
                ["unrealEditorFortniteExeExists"] = File.Exists(uefnExe)
            },
            ["stagingIntegrityCommand"] = "uefn-export-audit --packet <packet-id-or-path>",
            ["visibilityVerificationCommand"] = "verify-uefn --packet <packet-id-or-path> --runtime cmdlink-asset-registry",
            ["optionalDiagnosticsCommand"] = "verify-uefn --packet <packet-id-or-path> --runtime reflection",
            ["checks"] = new JsonArray
            {
                "Tier 1: expected migrated files exist under the configured UEFN Content directory and match the post-export SHA-256/size evidence.",
                "Tier 2: when UEFN-visible status is claimed, platform-aligned reflection, generated Asset Registry, or live CmdLink Asset Registry evidence proves mounted package presence and class identity.",
                "Each migrated package and dependency listed in the packet has current host filesystem evidence under the configured UEFN Content directory.",
                "Skipped conflicts are not accepted unless the audit is intentionally run with --allow-skipped-conflicts.",
                "A rollback manifest exists for the export packet.",
                "Full Python load_asset, loaded UObject pointers, memory calculation, moderation, and publishing are manual or out-of-scope gates unless a current report proves them.",
                "Failures produce a JSON report and nonzero CLI exit."
            }
        };
    }

    private static JsonObject BuildHostEvidence(JsonObject plan, string uefnContentPath)
    {
        var files = new JsonArray();
        foreach (var node in (plan["package_files"] as JsonArray) ?? [])
        {
            if (node is not JsonObject file)
            {
                continue;
            }
            var source = (string?)file["source_file"] ?? "";
            var dest = (string?)file["destination_file"] ?? "";
            var requiresExternalProvenance = (bool?)file["requires_external_provenance"] == true;
            var provenance = file["import_provenance"] as JsonObject;
            var provenanceRecordPath = (string?)file["provenance_record_path"] ?? (string?)provenance?["provenanceRecordPath"];
            files.Add(new JsonObject
            {
                ["package"] = (string?)file["package"],
                ["sourceFile"] = source,
                ["sourceExists"] = File.Exists(source),
                ["sourceSha256"] = File.Exists(source) ? Sha256File(source) : null,
                ["sourceLastWriteUtc"] = File.Exists(source) ? File.GetLastWriteTimeUtc(source).ToString("O") : null,
                ["destinationFile"] = dest,
                ["destinationInsideUefnContent"] = IsUnder(dest, uefnContentPath),
                ["destinationExists"] = File.Exists(dest),
                ["destinationSha256"] = File.Exists(dest) ? Sha256File(dest) : null,
                ["destinationLastWriteUtc"] = File.Exists(dest) ? File.GetLastWriteTimeUtc(dest).ToString("O") : null,
                ["requiresExternalProvenance"] = requiresExternalProvenance,
                ["provenanceRecordPath"] = provenanceRecordPath,
                ["provenanceRecordExists"] = !string.IsNullOrWhiteSpace(provenanceRecordPath) && File.Exists(provenanceRecordPath),
                ["provenanceRecordSha256"] = !string.IsNullOrWhiteSpace(provenanceRecordPath) && File.Exists(provenanceRecordPath) ? Sha256File(provenanceRecordPath) : null,
                ["quarantineId"] = (string?)provenance?["quarantineId"],
                ["provenancePackage"] = (string?)provenance?["package"]
            });
        }
        return new JsonObject
        {
            ["generatedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["uefnContentPath"] = uefnContentPath,
            ["files"] = files
        };
    }

    private static List<string> ValidateHostEvidence(JsonObject packet)
    {
        var errors = new List<string>();
        foreach (var file in ((packet["hostEvidence"]?["files"] as JsonArray) ?? []).OfType<JsonObject>())
        {
            var source = (string?)file["sourceFile"] ?? "";
            var dest = (string?)file["destinationFile"] ?? "";
            if ((bool?)file["sourceExists"] != true)
            {
                errors.Add($"Source package file is missing: {source}");
            }
            if ((bool?)file["destinationInsideUefnContent"] != true)
            {
                errors.Add($"Destination is outside configured UEFN Content: {dest}");
            }
            if ((bool?)file["requiresExternalProvenance"] == true && (bool?)file["provenanceRecordExists"] != true)
            {
                errors.Add($"Required provenance record is missing for exported package: {source}");
            }
        }
        return errors;
    }

    private static List<string> ValidatePlanProvenanceGate(JsonObject? plan)
    {
        var errors = new List<string>();
        if (plan is null)
        {
            errors.Add("Packet is missing a plan.");
            return errors;
        }
        if (plan["provenance_gate"] is not JsonObject gate)
        {
            errors.Add("Packet lacks an imported-asset provenance gate. Recreate the export plan before approval/export.");
            return errors;
        }
        if (!string.Equals((string?)gate["status"], "passed", StringComparison.OrdinalIgnoreCase))
        {
            errors.Add($"Imported-asset provenance gate is {(string?)gate["status"] ?? "missing"}.");
            foreach (var issue in ((gate["issues"] as JsonArray) ?? []).OfType<JsonObject>())
            {
                var severity = (string?)issue["severity"] ?? "unknown";
                var code = (string?)issue["code"] ?? "provenance.issue";
                var package = (string?)issue["package"] ?? "unknown package";
                var message = (string?)issue["message"] ?? "no message";
                errors.Add($"{severity} {code} for {package}: {message}");
            }
        }
        return errors;
    }

    private static int ApprovePacket(Dictionary<string, List<string>> options)
    {
        var packetPath = ResolvePacketPath(Get(options, "packet"));
        var packet = JsonNode.Parse(File.ReadAllText(packetPath))!.AsObject();
        var expectedHash = (string?)packet["packetHash"];
        var actualHash = HashPacketForApproval(packet);
        if (!string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
        {
            return Fail("Packet content hash does not match. Recreate the export plan before approval.");
        }

        var validation = packet["plan"]?["validation"]?.AsObject();
        var errors = (double?)validation?["error_count"] ?? 0;
        var waivers = (double?)validation?["waiver_required_count"] ?? 0;
        var allowWaivers = Has(options, "allow-waivers");
        var hostEvidenceErrors = ValidateHostEvidence(packet);
        var provenanceGateErrors = ValidatePlanProvenanceGate(packet["plan"]?.AsObject());
        if (hostEvidenceErrors.Count > 0 || provenanceGateErrors.Count > 0)
        {
            foreach (var error in hostEvidenceErrors.Concat(provenanceGateErrors))
            {
                Console.Error.WriteLine(error);
            }
            return 1;
        }
        var uefnPublishValidation = packet["plan"]?["uefn_publish_validation"]?.AsObject();
        if (uefnPublishValidation is null)
        {
            return Fail("Packet lacks UEFN boundary metadata. Recreate the export plan before approval.");
        }
        var uefnValidationStatus = (string?)uefnPublishValidation["status"] ?? "unknown";
        var acknowledgeUefnValidation = Has(options, "acknowledge-uefn-validation-required");
        if (string.Equals(uefnValidationStatus, "manual_required", StringComparison.OrdinalIgnoreCase) && !acknowledgeUefnValidation)
        {
            return Fail("This legacy packet marks UEFN publish validation as manual-required. Re-run approve with --acknowledge-uefn-validation-required to approve migration only; current packets mark publishing out of scope and require verify-uefn after export.");
        }
        if (errors > 0)
        {
            return Fail($"Packet has {errors:0} validation error(s); approval refused.");
        }
        if (waivers > 0 && !allowWaivers)
        {
            return Fail($"Packet has {waivers:0} waiver-required item(s). Re-run approve with --allow-waivers to make that explicit.");
        }

        var overwriteApproval = ResolveOverwriteDecisionForApproval(packet, options, out var overwriteApprovalError);
        if (!string.IsNullOrWhiteSpace(overwriteApprovalError))
        {
            return Fail(overwriteApprovalError);
        }

        packet["approval"] = new JsonObject
        {
            ["approvedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["approvedPacketHash"] = expectedHash,
            ["allowWaivers"] = allowWaivers,
            ["uefnPublishValidationAcknowledged"] = acknowledgeUefnValidation,
            ["overwriteDecision"] = overwriteApproval,
            ["expiresUtc"] = DateTimeOffset.UtcNow.AddHours(24).ToString("O"),
            ["approvedBy"] = Environment.UserName
        };
        SaveJson(packetPath, packet);
        Console.WriteLine($"Approved {packetPath}");
        return 0;
    }

    private static int ExecuteApprovedExport(Dictionary<string, List<string>> options)
    {
        var config = LoadConfig();
        var packetPath = ResolvePacketPath(Get(options, "packet"));
        var packet = JsonNode.Parse(File.ReadAllText(packetPath))!.AsObject();
        var approval = packet["approval"]?.AsObject();
        if (approval is null)
        {
            return Fail("Packet is not approved. Run approve first.");
        }

        var expectedHash = (string?)approval["approvedPacketHash"];
        var actualHash = HashPacketForApproval(packet);
        if (!string.Equals(expectedHash, actualHash, StringComparison.OrdinalIgnoreCase))
        {
            return Fail("Approved packet hash is stale. Recreate and approve the export plan.");
        }
        if (DateTimeOffset.TryParse((string?)approval["expiresUtc"], out var expires) && expires < DateTimeOffset.UtcNow)
        {
            return Fail("Approval expired. Recreate or reapprove the packet.");
        }
        var uefnPublishValidation = packet["plan"]?["uefn_publish_validation"]?.AsObject();
        if (uefnPublishValidation is null)
        {
            return Fail("Approved packet predates UEFN boundary metadata. Recreate and approve the export plan.");
        }
        if (string.Equals((string?)uefnPublishValidation["status"], "manual_required", StringComparison.OrdinalIgnoreCase)
            && (bool?)approval["uefnPublishValidationAcknowledged"] != true)
        {
            return Fail("Approved legacy packet did not acknowledge that UEFN publish validation is manual-required. Recreate and approve the export plan.");
        }

        var provenanceGateErrors = ValidatePlanProvenanceGate(packet["plan"]?.AsObject());
        if (provenanceGateErrors.Count > 0)
        {
            foreach (var error in provenanceGateErrors)
            {
                Console.Error.WriteLine(error);
            }
            return 1;
        }

        var uefnContentPath = (string?)packet["request"]?["destination_content_path"]
            ?? (string?)config["uefnContentPath"]
            ?? throw new InvalidOperationException("config.uefnContentPath is missing");
        var currentEvidence = BuildHostEvidence(packet["plan"]!.AsObject(), uefnContentPath);
        var evidenceDiff = CompareEvidence(packet["hostEvidence"]!.AsObject(), currentEvidence);
        if (evidenceDiff.Count > 0)
        {
            Console.Error.WriteLine("Packet is stale:");
            foreach (var diff in evidenceDiff)
            {
                Console.Error.WriteLine($"  {diff}");
            }
            return 1;
        }

        var effectiveConflictPolicy = ResolveEffectiveConflictPolicyForExport(packet, approval, out var conflictPolicyError);
        if (!string.IsNullOrWhiteSpace(conflictPolicyError))
        {
            return Fail(conflictPolicyError);
        }

        var rollbackManifest = CreateRollbackManifest(packet, uefnContentPath);
        var request = packet["request"]!.DeepClone().AsObject();
        request["conflict_policy"] = effectiveConflictPolicy;
        if (approval["overwriteDecision"] is JsonObject overwriteDecision)
        {
            request["overwrite_decision"] = overwriteDecision.DeepClone();
        }
        request["approved"] = true;
        request["allow_waivers"] = (bool?)approval["allowWaivers"] ?? false;
        if (packet["plan"]?["validation_override"] is JsonObject validationOverride)
        {
            request["validation_override"] = validationOverride.DeepClone();
        }
        var id = (string?)packet["packetId"] ?? Path.GetFileNameWithoutExtension(packetPath);
        var requestPath = Path.Combine(StateRoot(), "requests", $"ExecuteExport-{id}.json");
        var reportPath = Path.Combine(StateRoot(), "reports", $"ExecuteExport-{id}.json");
        SaveJson(requestPath, request);

        var exit = RunUnrealCommandlet(config, "ExecuteExport", requestPath, reportPath, CommandletTimeoutSeconds(options));
        var reportStatusExit = exit;
        if (File.Exists(reportPath))
        {
            var exportReport = JsonNode.Parse(File.ReadAllText(reportPath))!.AsObject();
            AugmentExportReportWithPostExportFileEvidence(exportReport, uefnContentPath);
            var blockingReason = GetBlockingExecuteExportReason(exportReport);
            if (!string.IsNullOrWhiteSpace(blockingReason))
            {
                Console.Error.WriteLine(blockingReason);
                reportStatusExit = 1;
            }
            if (exportReport["plan"] is JsonObject exportPlan)
            {
                exportPlan["uefn_project_verification"] = packet["plan"]?["uefn_project_verification"]?.DeepClone();
                exportPlan["uefn_publish_validation"] = packet["plan"]?["uefn_publish_validation"]?.DeepClone();
                exportPlan["publish_ready"] = false;
                exportPlan["publish_status"] = "out_of_scope";
                SaveJson(reportPath, exportReport);
            }
        }
        packet["export"] = new JsonObject
        {
            ["executedUtc"] = DateTimeOffset.UtcNow.ToString("O"),
            ["requestPath"] = requestPath,
            ["reportPath"] = reportPath,
            ["rollbackManifest"] = rollbackManifest,
            ["processExitCode"] = exit,
            ["exitCode"] = reportStatusExit
        };
        SaveJson(packetPath, packet);
        Console.WriteLine(reportPath);
        Console.WriteLine($"Rollback manifest: {rollbackManifest}");
        return reportStatusExit;
    }

    private static void AugmentExportReportWithPostExportFileEvidence(JsonObject exportReport, string uefnContentPath)
    {
        var expectedFiles = exportReport["expected_files"] as JsonArray;
        if (expectedFiles is null || expectedFiles.Count == 0)
        {
            return;
        }

        var checks = new JsonArray();
        foreach (var file in expectedFiles.OfType<JsonObject>())
        {
            var destination = (string?)file["destination_file"] ?? "";
            var exists = File.Exists(destination);
            var check = new JsonObject
            {
                ["checked_by"] = "host_after_execute_export",
                ["package"] = (string?)file["package"],
                ["destination_file"] = destination,
                ["inside_uefn_content"] = IsUnder(destination, uefnContentPath),
                ["exists"] = exists
            };
            file["post_export_exists"] = exists;
            file["post_export_inside_uefn_content"] = (bool?)check["inside_uefn_content"];
            if (exists)
            {
                var info = new FileInfo(destination);
                var sha256 = Sha256File(destination);
                check["size_bytes"] = info.Length;
                check["sha256"] = sha256;
                check["last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
                file["post_export_size_bytes"] = info.Length;
                file["post_export_sha256"] = sha256;
                file["post_export_last_write_utc"] = info.LastWriteTimeUtc.ToString("O");
            }
            checks.Add(check);
        }

        exportReport["post_export_file_checks"] = checks;
    }

    private static string? GetBlockingExecuteExportReason(JsonObject exportReport)
    {
        var status = (string?)exportReport["status"] ?? "";
        if (string.Equals(status, "failed", StringComparison.OrdinalIgnoreCase)
            || string.Equals(status, "blocked", StringComparison.OrdinalIgnoreCase))
        {
            return $"ExecuteExport report status is '{status}'.";
        }

        var expectedFileCount = Convert.ToInt32((double?)exportReport["expected_file_count"] ?? 0);
        var existingAfterExportCount = Convert.ToInt32((double?)exportReport["existing_after_export_count"] ?? 0);
        if (expectedFileCount > 0 && existingAfterExportCount < expectedFileCount)
        {
            return $"ExecuteExport staged {existingAfterExportCount} of {expectedFileCount} expected files.";
        }

        if (exportReport["post_export_file_checks"] is JsonArray checks && checks.Count > 0)
        {
            var expectedChecks = 0;
            var existingChecks = 0;
            foreach (var node in checks.OfType<JsonObject>())
            {
                expectedChecks++;
                if ((bool?)node["exists"] == true)
                {
                    existingChecks++;
                }
            }

            if (expectedChecks > 0 && existingChecks < expectedChecks)
            {
                return $"ExecuteExport post-export evidence found {existingChecks} of {expectedChecks} expected files.";
            }
        }

        return null;
    }


    private sealed record ExportedPacketRecord(string Path, DateTimeOffset ExecutedUtc, DateTime LastWriteUtc);

    private static List<string> ResolveVerificationPacketPaths(IReadOnlyList<string> packetOptions)
    {
        if (packetOptions.Count == 0)
        {
            return [];
        }

        var records = new Dictionary<string, ExportedPacketRecord>(StringComparer.OrdinalIgnoreCase);
        foreach (var option in packetOptions)
        {
            var trimmed = option.Trim();
            if (IsAllExportedSelector(trimmed)
                || IsAllExportedCurrentUefnContentFilesSelector(trimmed)
                || IsAllExportedCurrentHashBackedUefnContentFilesSelector(trimmed))
            {
                foreach (var record in ResolveExportedPacketRecords())
                {
                    records[NormalizeHostPathKey(record.Path)] = record;
                }
                continue;
            }

            var path = ResolvePacketPath(trimmed, allowLatestExportedAlias: true);
            var explicitRecord = BuildPacketRecord(path);
            records[NormalizeHostPathKey(explicitRecord.Path)] = explicitRecord;
        }

        return records.Values
            .OrderBy(record => record.ExecutedUtc)
            .ThenBy(record => record.LastWriteUtc)
            .Select(record => record.Path)
            .ToList();
    }

    private static bool IsAllExportedSelector(string value)
        => UefnPacketSelectorRules.IsAllExportedSelector(value);

    private static bool IsAllExportedCurrentUefnContentFilesSelector(string value)
        => UefnPacketSelectorRules.IsAllExportedCurrentUefnContentFilesSelector(value);

    private static bool IsAllExportedCurrentHashBackedUefnContentFilesSelector(string value)
        => UefnPacketSelectorRules.IsAllExportedCurrentHashBackedUefnContentFilesSelector(value);

    private static List<string> FilterExportAuditPacketsForCurrentUefnEvidence(
        IReadOnlyList<string> packetPaths,
        string uefnContentPath,
        bool requireHashBackedEvidence,
        JsonObject packetSelection)
    {
        var selected = new List<string>();
        var skippedPackets = packetSelection["skipped_packets"] as JsonArray ?? new JsonArray();
        packetSelection["candidate_packet_count"] = packetPaths.Count;
        var selectedExpectedFileCount = 0;
        var skippedExpectedFileCount = 0;

        foreach (var packetPath in packetPaths)
        {
            var packetId = Path.GetFileNameWithoutExtension(packetPath);
            var packet = TryLoadJsonObject(packetPath);
            if (packet is null)
            {
                skippedPackets.Add(new JsonObject
                {
                    ["packet_id"] = packetId,
                    ["packet_path"] = packetPath,
                    ["reason"] = "packet_unreadable"
                });
                continue;
            }

            var packageFiles = ((packet["plan"]?["package_files"] as JsonArray) ?? [])
                .OfType<JsonObject>()
                .ToList();
            if (packageFiles.Count == 0)
            {
                skippedPackets.Add(new JsonObject
                {
                    ["packet_id"] = packetId,
                    ["packet_path"] = packetPath,
                    ["reason"] = "no_package_files"
                });
                continue;
            }

            var postExportEvidence = BuildPostExportFileEvidenceByDestination(packet);
            var reasons = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (var packageFile in packageFiles)
            {
                var cloned = packageFile.DeepClone().AsObject();
                ApplyPostExportFileEvidence(cloned, postExportEvidence);
                RefreshVerificationPackageFileDestinationState(cloned, uefnContentPath);

                var insideContent = (bool?)cloned["destination_inside_uefn_content"] == true;
                var destinationExists = (bool?)cloned["destination_exists"] == true;
                var expectedSha256 = ((string?)cloned["expected_destination_sha256"] ?? "").Trim();
                var currentSha256 = ((string?)cloned["destination_sha256"] ?? "").Trim();
                var expectedSizeBytes = (long?)cloned["expected_destination_size_bytes"];
                var currentSizeBytes = (long?)cloned["destination_size_bytes"];

                if (!insideContent)
                {
                    reasons.Add("destination_outside_configured_uefn_content");
                }
                if (!destinationExists)
                {
                    reasons.Add("destination_missing_from_configured_uefn_content");
                }
                if (requireHashBackedEvidence)
                {
                    if (string.IsNullOrWhiteSpace(expectedSha256))
                    {
                        reasons.Add("expected_destination_sha256_missing");
                    }
                    else if (destinationExists && !expectedSha256.Equals(currentSha256, StringComparison.OrdinalIgnoreCase))
                    {
                        reasons.Add("destination_sha256_mismatch");
                    }

                    if (!expectedSizeBytes.HasValue)
                    {
                        reasons.Add("expected_destination_size_bytes_missing");
                    }
                    else if (destinationExists && currentSizeBytes.HasValue && currentSizeBytes.Value != expectedSizeBytes.Value)
                    {
                        reasons.Add("destination_size_bytes_mismatch");
                    }
                }
            }

            if (reasons.Count == 0)
            {
                selected.Add(packetPath);
                selectedExpectedFileCount += packageFiles.Count;
                continue;
            }

            skippedExpectedFileCount += packageFiles.Count;
            skippedPackets.Add(new JsonObject
            {
                ["packet_id"] = packetId,
                ["packet_path"] = packetPath,
                ["expected_file_count"] = packageFiles.Count,
                ["reasons"] = BuildJsonStringArray(reasons)
            });
        }

        packetSelection["selected_packet_count"] = selected.Count;
        packetSelection["skipped_packet_count"] = skippedPackets.Count;
        packetSelection["selected_expected_file_count"] = selectedExpectedFileCount;
        packetSelection["skipped_expected_file_count"] = skippedExpectedFileCount;
        packetSelection["skipped_packets"] = skippedPackets;
        return selected;
    }

    private static ExportedPacketRecord BuildPacketRecord(string path)
    {
        var info = new FileInfo(path);
        DateTimeOffset? executedUtc = null;
        try
        {
            var packet = JsonNode.Parse(File.ReadAllText(path))?.AsObject();
            executedUtc = TryParseDateTimeOffset((string?)packet?["export"]?["executedUtc"]);
        }
        catch
        {
            // Packet resolution already proved the file exists; fall back to last-write time for ordering.
        }

        return new ExportedPacketRecord(
            info.FullName,
            executedUtc ?? new DateTimeOffset(info.LastWriteTimeUtc, TimeSpan.Zero),
            info.LastWriteTimeUtc);
    }

    private static string ResolvePacketPath(string? idOrPath, bool allowLatestExportedAlias = false)
    {
        if (string.IsNullOrWhiteSpace(idOrPath))
        {
            throw new InvalidOperationException("--packet is required.");
        }
        if (allowLatestExportedAlias && idOrPath.Equals("latest", StringComparison.OrdinalIgnoreCase))
        {
            return ResolveLatestExportedPacketPath();
        }
        if (File.Exists(idOrPath))
        {
            return Path.GetFullPath(idOrPath);
        }
        var path = Path.Combine(StateRoot(), "packets", idOrPath.EndsWith(".json", StringComparison.OrdinalIgnoreCase) ? idOrPath : $"{idOrPath}.json");
        if (!File.Exists(path))
        {
            throw new InvalidOperationException($"Packet not found: {idOrPath}");
        }
        return path;
    }

    private static string ResolveLatestExportedPacketPath()
    {
        var latest = ResolveExportedPacketRecords()
            .OrderByDescending(packet => packet.ExecutedUtc)
            .ThenByDescending(packet => packet.LastWriteUtc)
            .First();

        return latest.Path;
    }

    private static List<ExportedPacketRecord> ResolveExportedPacketRecords()
    {
        var packetsDir = Path.Combine(StateRoot(), "packets");
        if (!Directory.Exists(packetsDir))
        {
            throw new InvalidOperationException("No packet directory exists for exported packet resolution.");
        }

        var exportedPackets = new List<ExportedPacketRecord>();
        foreach (var candidate in Directory.EnumerateFiles(packetsDir, "*.json"))
        {
            JsonObject? packet;
            try
            {
                packet = JsonNode.Parse(File.ReadAllText(candidate))?.AsObject();
            }
            catch
            {
                continue;
            }

            var export = packet?["export"] as JsonObject;
            if (export is null)
            {
                continue;
            }

            var exitCode = (int?)export["exitCode"] ?? (int?)export["processExitCode"];
            if (exitCode.HasValue && exitCode.Value != 0)
            {
                continue;
            }

            var reportPath = (string?)export["reportPath"];
            if (string.IsNullOrWhiteSpace(reportPath) || !File.Exists(reportPath))
            {
                continue;
            }

            var info = new FileInfo(candidate);
            var executedUtc = TryParseDateTimeOffset((string?)export["executedUtc"])
                ?? new DateTimeOffset(info.LastWriteTimeUtc, TimeSpan.Zero);
            exportedPackets.Add(new ExportedPacketRecord(info.FullName, executedUtc, info.LastWriteTimeUtc));
        }

        if (exportedPackets.Count == 0)
        {
            throw new InvalidOperationException("No successful exported packets were found.");
        }

        return exportedPackets;
    }

    private static string ResolveRollbackPath(string? idOrPath)
    {
        if (string.IsNullOrWhiteSpace(idOrPath))
        {
            throw new InvalidOperationException("--manifest is required.");
        }
        if (File.Exists(idOrPath))
        {
            return Path.GetFullPath(idOrPath);
        }
        var path = Path.Combine(StateRoot(), "rollback", idOrPath, "rollback.json");
        if (!File.Exists(path))
        {
            throw new InvalidOperationException($"Rollback manifest not found: {idOrPath}");
        }
        return path;
    }

}
