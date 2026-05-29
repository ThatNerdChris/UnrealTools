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
    private static int BuildDocAudit(Dictionary<string, List<string>> options)
    {
        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var requestedReportPath = Get(options, "report-path");
        var reportPath = string.IsNullOrWhiteSpace(requestedReportPath)
            ? Path.Combine(StateRoot(), "reports", $"BuildDocAudit-{id}.json")
            : Path.GetFullPath(requestedReportPath);
        Directory.CreateDirectory(Path.GetDirectoryName(reportPath) ?? StateRoot());

        var requirements = new BuildDocAuditRequirement[]
        {
            new(
                "architecture_cli_plugin_sandbox",
                ".NET CLI host, UE plugin/commandlet, sandbox UE project, configured UEFN target, and direct UE-side automation architecture",
                "yes",
                "yes",
                "passed",
                "No known architecture blocker; live-editor-only runtimes are tracked in the affected workflow rows.",
                [
                    "src/CodexUefnTools.Cli/Program.cs",
                    "unreal/CodexAssetAutomation/CodexAssetAutomation.uplugin",
                    "unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationCommandlet.cpp",
                    ".codexuefn/config.json",
                    ".codexuefn/reports/Capability-20260525004039-e2e5d8e9b.json"
                ]),
            new(
                "download_quarantine_provenance",
                "Downloaded asset quarantine, provenance, license metadata, hashes, file type gates, and suspicious-content handling before import/export eligibility",
                "yes",
                "yes",
                "passed",
                "No known quarantine-format blocker for tested formats; new file families still require explicit import support and validation evidence.",
                [
                    ".codexuefn/quarantine/a4194fe1bec3a4e444a517d82690f11fe0a4ba5c996253bdca5a99abd9e389a4/metadata.json",
                    ".codexuefn/reports/ImportAssetsPreflight-20260524163356-f2a12dc4c.json",
                    "skills/downloaded_assets_quarantine/SKILL.md"
                ]),
            new(
                "broad_asset_imports",
                "Broader UE asset import beyond images: textures, OBJ, FBX static/skeletal/animation, GLB/glTF, USD family, Alembic, and audio where UE supports it",
                "yes",
                "yes",
                "passed",
                "Raw source assets with degenerate UVs/collision/lightmaps still require repair and revalidation before export eligibility.",
                [
                    ".codexuefn/reports/ImportAssets-20260524173247-9dbd08fa0.json",
                    ".codexuefn/reports/ImportAssets-20260524233427-667cea186.json",
                    ".codexuefn/reports/ImportAssets-20260524190018-60c00b47a.json",
                    ".codexuefn/reports/ImportAssets-20260524190025-5d3d443be.json",
                    ".codexuefn/reports/ImportAssets-20260524230348-db7aa3092.json",
                    ".codexuefn/reports/ImportAssets-20260524185048-00ec656a5.json"
                ]),
            new(
                "static_mesh_collision_lod_uv_lightmap",
                "Static mesh repair, validation, collision, LOD, UV, lightmap, observation, and export workflows",
                "yes",
                "yes",
                "passed",
                "Fallback lightmap atlas repair is deterministic but should not be used to hide bad authored UVs on production art without review.",
                [
                    ".codexuefn/reports/RepairAssets-20260524233442-76d95a54c.json",
                    ".codexuefn/reports/Validate-20260524233500-019073401.json",
                    ".codexuefn/reports/Observe-20260524233509-c4bd41bea.json",
                    ".codexuefn/reports/ExecuteExport-20260524234104-01c616b45.json",
                    "skills/static_meshes/SKILL.md",
                    "skills/collision/SKILL.md",
                    "skills/lods/SKILL.md",
                    "skills/uvs/SKILL.md",
                    "skills/lightmaps/SKILL.md"
                ]),
            new(
                "textures_materials_material_instances",
                "Texture, material, material function, and material instance creation/editing workflows with validation and observation",
                "yes",
                "yes",
                "passed",
                "Production material graph authoring and material-function validation require the live UE editor runtime; UE 5.7 commandlet material graph persistence remains a documented unavailable path.",
                [
                    ".codexuefn/reports/LiveEditorObserve-20260524115743-80b56b7db.json",
                    ".codexuefn/reports/LiveEditorAuthor-20260524193946-3e20384ee.json",
                    ".codexuefn/reports/LiveEditorValidate-20260524194024-6511e9f44.json",
                    ".codexuefn/reports/ExecuteExport-20260524194016-d47d3f49a.json",
                    "docs/material-authoring-ue57-commandlet-blocker.md",
                    "docs/material-function-authoring-ue57-blocker.md",
                    "skills/materials/SKILL.md",
                    "skills/material_instances/SKILL.md",
                    "skills/textures/SKILL.md"
                ]),
            new(
                "skeletal_meshes_animations",
                "Skeletal mesh, skeleton, skin-weight, animation import, pose sampling, live preview, and validation workflows",
                "yes",
                "yes",
                "passed",
                "Interactive Persona viewport control, full gameplay playback, and golden-clip visual equivalence are not claimed.",
                [
                    ".codexuefn/reports/ImportAssets-20260524190018-60c00b47a.json",
                    ".codexuefn/reports/ImportAssets-20260524224646-34e56551a.json",
                    ".codexuefn/reports/Observe-20260524190125-1afbf8ce6.json",
                    ".codexuefn/reports/LiveEditorObserve-20260524224652-5e4a24981.json",
                    "skills/skeletal_meshes/SKILL.md",
                    "skills/animations/SKILL.md"
                ]),
            new(
                "control_rig_blueprints",
                "Control Rig Blueprint creation and inspection as far as available UE APIs allow",
                "yes",
                "yes",
                "passed_with_documented_limits",
                "Source-backed rigs, modular rigs, FK controls, shape metadata, RigVM graph inspection, and runtime eval are proven; arbitrary production rig systems, module graph assembly, and gameplay integration remain unclaimed and require targeted evidence before use.",
                [
                    ".codexuefn/reports/Validate-20260524222049-538d77448.json",
                    ".codexuefn/reports/Observe-20260524222057-d902943b3.json",
                    ".codexuefn/reports/ExecuteExport-20260524222247-40cc67b97.json",
                    "skills/control_rig/SKILL.md"
                ]),
            new(
                "niagara_vfx",
                "Niagara/VFX authoring, validation, observation, plan override, and export workflows",
                "yes",
                "yes",
                "passed_with_documented_limits",
                "Empty commandlet Niagara and non-empty live-editor stateless sprite workflows are proven; UE 5.7 non-empty commandlet authoring is a documented unavailable path and must fail closed.",
                [
                    ".codexuefn/reports/LiveEditorAuthor-20260524203426-4e6341082.json",
                    ".codexuefn/reports/LiveEditorValidate-20260524203438-e81cc7f8c.json",
                    ".codexuefn/reports/LiveEditorObserve-20260524203500-682b9abbd.json",
                    "docs/niagara-non-empty-authoring-ue57-commandlet-blocker.md",
                    "skills/niagara_vfx/SKILL.md"
                ]),
            new(
                "audio_workflows",
                "Audio import, waveform/spectrogram observation, live playback probes, attenuation, concurrency, virtualization, validation, and export",
                "yes",
                "yes",
                "passed",
                "Subjective audible quality, mix evaluation, and platform output-device capture are not claimed.",
                [
                    ".codexuefn/reports/ImportAssets-20260524230348-db7aa3092.json",
                    ".codexuefn/reports/LiveEditorObserve-20260524230355-4c2e92db5.json",
                    ".codexuefn/reports/RepairAssets-20260525001005-2fcb4f146.json",
                    ".codexuefn/reports/Validate-20260525001022-b68643886.json",
                    ".codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json",
                    "skills/audio/SKILL.md"
                ]),
            new(
                "widgets_ui_workflows",
                "Widget/UI authoring, validation, live rendering, animation-state observation, controller navigation, Slate focus, and quarantined isolated PIE input routing",
                "partial",
                "yes",
                "passed_with_documented_limits",
                "Default validation uses synthetic gamepad key events through live Slate virtual-window routing. The isolated PIE player-screen probe is quarantined by default after a real Optional.h:445 crash and is manual opt-in only.",
                [
                    ".codexuefn/reports/LiveEditorObserve-20260526051445-a3b20b4df.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260526011415.json",
                    ".codexuefn/reports/Validate-20260525182829-618deb66d.json",
                    ".codexuefn/reports/LiveEditorObserve-20260525182839-e327b9ee8.json",
                    ".codexuefn/reports/CrashStatus-20260526050646-46b6a65a8.json",
                    ".codexuefn/reports/LiveEditorObserve-20260525042358-363684b36.json",
                    "skills/widgets_ui/SKILL.md"
                ]),
            new(
                "observation_measurement_bundles",
                "Visual observation bundles paired with deterministic numeric measurements for mesh/material/audio/widget/control-rig workflows",
                "yes",
                "yes",
                "passed_with_documented_limits",
                "Multi-angle/static and live-render bundles are proven for representative assets; interactive editor overlay manipulation, physical controller capture, and golden-reference deformation comparison remain unclaimed specialized extensions.",
                [
                    ".codexuefn/reports/Observe-20260524141141-a288a0d9e.json",
                    ".codexuefn/reports/Observe-20260524141748-7776831a6.json",
                    ".codexuefn/reports/LiveEditorObserve-20260525042358-363684b36.json",
                    "skills/observation_bundles/SKILL.md"
                ]),
            new(
                "validation_unknown_fail_closed",
                "Validation gates for every asset domain, with unknown never silently becoming pass",
                "yes",
                "yes",
                "passed",
                "New validators must preserve fail-closed semantics and carry unknown/waiver fields into approval packets.",
                [
                    ".codexuefn/reports/Validate-20260524105543-a242ddfd6.json",
                    "skills/validation_repair/SKILL.md"
                ]),
            new(
                "approval_export_rollback",
                "Approval packets, conflict/dependency disclosure, stale approval gates, direct UEFN Content export, rollback manifests, and locked-file handling",
                "yes",
                "yes",
                "passed",
                "Export writes prove host filesystem staging only. Any claim that assets are registered or visible in UEFN requires the separate reflection, Asset Registry, or CmdLink Asset Registry verifier; full UObject load and publishability remain unclaimed.",
                [
                    ".codexuefn/packets/20260524141504-896254dd0.json",
                    ".codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json",
                    ".codexuefn/rollback/20260524115013-93c65cdb8/rollback.json",
                    "skills/approval_rollback/SKILL.md"
                ]),
            new(
                "uefn_direct_host_staging",
                "Approved `.uasset` packages and dependencies exported directly from UE into the configured UEFN Content directory using UE-side APIs",
                "yes",
                "yes",
                "passed",
                "Tier 1 host staging integrity requirement: host-level package migration into the real configured UEFN Content directory, dependency closure, rollback manifest, and post-export hash/size evidence. This does not prove UEFN ingestion or publishability.",
                [
                    "latest-report:UefnExportAudit;status=passed;mode=uefn_export_audit",
                    ".codexuefn/reports/ExecuteExport-20260524172712-4611b8dfa.json",
                    ".codexuefn/reports/ExecuteExport-20260524234104-01c616b45.json",
                    ".codexuefn/reports/ExecuteExport-20260525001133-8c8f9a9ca.json",
                    "skills/uefn_export_import/SKILL.md"
                ]),
            new(
                "uefn_tiered_verification_scope",
                "UEFN verification is tiered: host staging integrity, UEFN platform-aligned visibility, and optional best-effort remote load evidence when UEFN advertises it",
                "yes",
                "yes",
                "passed",
                    "Tier 1 proves only current files under the configured UEFN Content root with recorded SHA-256/size evidence. Tier 2 proves registered or visible project packages through reflection, generated Asset Registry cache, or live CmdLink Asset Registry. Python load_asset, loaded UObject pointers, memory calculation, moderation, and publishing are not claimed unless a current report proves that exact gate.",
                [
                    "latest-report:UefnExportAudit;status=passed;mode=uefn_export_audit",
                    "latest-report:CrashStatus",
                    "docs/uefn-publish-validation-boundary.md"
                ]),
            new(
                "crash_monitoring_and_diagnostics",
                "Crash monitoring, logs, diagnostics, current-session crash-loop distinction, and safe guarded runtime modes",
                "yes",
                "yes",
                "passed",
                "Historical crash backlog remains intentionally visible as attention in crash reports; current UEFN liveness must be rechecked before risky diagnostics.",
                [
                    "latest-report:CrashStatus",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525201458.json",
                    "skills/sandbox_project_safety/SKILL.md"
                ]),
            new(
                "real_regression_smoke",
                "Regression and smoke workflows that launch real UE commandlets/live editor paths or verify real output artifacts",
                "yes",
                "yes",
                "passed",
                    "Representative real smoke gates exist and pass for UE5 commandlet/live-editor paths, host staging integrity, and platform-aligned UEFN visibility through reflection, Asset Registry, and CmdLink evidence. These gates do not claim Python load_asset, memory calculation, moderation, or publishing.",
                [
                    "scripts/run-real-smoke.ps1",
                    "latest-report:UefnExportAudit;status=passed;mode=uefn_export_audit",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260526041142.json",
                    ".codexuefn/reports/LiveEditorObserve-20260526051445-a3b20b4df.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260526011415.json",
                    ".codexuefn/reports/VerifyUefn-20260526001632-e78099197.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525201458.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525174641.json",
                    ".codexuefn/reports/VerifyUefn-20260525214658-193cf6f3d.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525174058.json",
                    ".codexuefn/reports/VerifyUefn-20260525214116-34392a6de.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525173457.json",
                    ".codexuefn/reports/VerifyUefn-20260525213513-ae2f57ae4.json",
                    ".codexuefn/reports/RealSmokeCrashAudit-20260525144609.json",
                    ".codexuefn/reports/UefnReadiness-20260525184745-34ada5ffa.json",
                    ".codexuefn/reports/VerifyUefnPendingStatus-20260525184908-62c088dd7.json"
                ]),
            new(
                "skill_files",
                "Domain-specific SKILL.md files for all 20 required BuildDoc workflow areas, aligned to tested limits and stop rules",
                "yes",
                "yes",
                "passed",
                "Skill evidence must stay current as new smoke reports supersede old ones.",
                [
                    "scripts/check-skill-contract.ps1",
                    "skills/sandbox_project_safety/SKILL.md",
                    "skills/uefn_export_import/SKILL.md",
                    "skills/widgets_ui/SKILL.md",
                    "skills/downloaded_assets_quarantine/SKILL.md"
                ]),
            new(
                "out_of_scope_boundaries",
                "Out-of-scope boundaries: no autonomous full level design, no Verse device authoring, no unapproved live UEFN edits, no external DCC dependency, no UEFN UObject load or publishing requirement",
                "yes",
                "yes",
                "passed",
                "UEFN is in scope as an export destination and for platform-aligned package visibility evidence. UEFN Python/load_asset, loaded UObject pointers, memory calculation, moderation, publishing, and Creator Portal checks are explicitly out of scope unless a current report proves that exact gate.",
                [
                    "BuildDoc.md",
                    "docs/uefn-publish-validation-boundary.md"
                ])
        };

        var rows = new JsonArray();
        foreach (var requirement in requirements)
        {
            rows.Add(BuildBuildDocAuditRow(requirement));
        }

        var nonPassingIds = new JsonArray();
        var completionBlockingIds = new JsonArray();
        var documentedLimitIds = new JsonArray();
        var missingEvidenceIds = new JsonArray();
        var statusCounts = new JsonObject();
        var implementedCounts = new JsonObject();
        var testedCounts = new JsonObject();

        foreach (var rowNode in rows)
        {
            var row = rowNode!.AsObject();
            var status = (string?)row["status"] ?? "unknown";
            var implemented = (string?)row["implemented"] ?? "unknown";
            var tested = (string?)row["tested_with_real_ue_uefn"] ?? "unknown";
            var completionBlocking = (bool?)row["completion_blocking"] == true;

            IncrementJsonCount(statusCounts, status);
            IncrementJsonCount(implementedCounts, implemented);
            IncrementJsonCount(testedCounts, tested);

            if (!string.Equals(status, "passed", StringComparison.OrdinalIgnoreCase))
            {
                nonPassingIds.Add((string?)row["id"] ?? "unknown");
            }

            if (status.Contains("documented", StringComparison.OrdinalIgnoreCase))
            {
                documentedLimitIds.Add((string?)row["id"] ?? "unknown");
            }

            if (completionBlocking)
            {
                completionBlockingIds.Add((string?)row["id"] ?? "unknown");
            }

            if ((int?)row["missing_evidence_count"] > 0)
            {
                missingEvidenceIds.Add((string?)row["id"] ?? "unknown");
            }
        }

        var completionReady = completionBlockingIds.Count == 0 && missingEvidenceIds.Count == 0;
        var report = new JsonObject
        {
            ["mode"] = "builddoc_audit",
            ["status"] = completionReady ? "passed" : "attention",
            ["completion_ready"] = completionReady,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["source"] = "BuildDoc.md",
            ["truth_table_fields"] = new JsonArray("implemented", "tested_with_real_ue_uefn", "evidence", "remaining_limitation"),
            ["accepted_statuses"] = new JsonArray("passed", "passed_with_documented_limits", "documented_unavailable"),
            ["completion_rule"] = "The project is not complete until every row has an accepted status, completion_blocking=false, and missing_evidence_count=0.",
            ["summary"] = new JsonObject
            {
                ["requirement_count"] = rows.Count,
                ["status_counts"] = statusCounts,
                ["implemented_counts"] = implementedCounts,
                ["tested_with_real_ue_uefn_counts"] = testedCounts,
                ["non_passed_requirement_count"] = nonPassingIds.Count,
                ["completion_blocking_requirement_count"] = completionBlockingIds.Count,
                ["documented_limit_requirement_count"] = documentedLimitIds.Count,
                ["missing_evidence_requirement_count"] = missingEvidenceIds.Count
            },
            ["non_passed_requirement_ids"] = nonPassingIds,
            ["completion_blocking_requirement_ids"] = completionBlockingIds,
            ["documented_limit_requirement_ids"] = documentedLimitIds,
            ["missing_evidence_requirement_ids"] = missingEvidenceIds,
            ["requirements"] = rows
        };

        SaveJson(reportPath, report);

        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"BuildDoc audit: {(completionReady ? "passed" : "attention")}");
            Console.WriteLine($"Requirements: {rows.Count}; completion-blocking: {completionBlockingIds.Count}; non-passed: {nonPassingIds.Count}; missing-evidence rows: {missingEvidenceIds.Count}");

            foreach (var rowNode in rows)
            {
                var row = rowNode!.AsObject();
                var status = (string?)row["status"] ?? "unknown";
                if ((bool?)row["completion_blocking"] != true
                    && (int?)row["missing_evidence_count"] == 0)
                {
                    continue;
                }

                Console.WriteLine($"- {row["id"]}: {status}; blocking={row["completion_blocking"]}; implemented={row["implemented"]}; real_ue_uefn={row["tested_with_real_ue_uefn"]}; limitation={row["remaining_limitation"]}");
            }
        }

        Console.WriteLine($"Report: {reportPath}");
        return completionReady ? 0 : 1;
    }

}
