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
    private static int Ue5ProductionAudit(Dictionary<string, List<string>> options)
    {
        static Ue5ProductionAuditEvidence Evidence(string selector, params string[] acceptedJsonStatuses)
            => new(selector, acceptedJsonStatuses);

        var generatedAtUtc = DateTimeOffset.UtcNow;
        var id = $"{generatedAtUtc:yyyyMMddHHmmss}-{Guid.NewGuid():N}"[..24];
        var reportPath = Path.Combine(StateRoot(), "reports", $"Ue5ProductionAudit-{id}.json");

        var requirements = new Ue5ProductionAuditRequirement[]
        {
            new(
                "ue5_runtime_architecture",
                "Configured UE5 sandbox project, .NET CLI host, UE plugin/commandlet runtime, and live-editor runtime split for editor-only authoring paths",
                "Production readiness is judged against the configured UE5 project and Unreal Editor runtimes only. UEFN bridge, ingestion, publishing, memory calculation, and moderation checks are excluded from this audit.",
                [
                    "UE 5.7 commandlet blind spots are routed to live-editor authoring/validation where required instead of being treated as acceptable commandlet behavior.",
                    "The CLI keeps the commandlet path for deterministic import, repair, validation, and observation work that UE exposes safely outside the full editor."
                ],
                [
                    Evidence(".codexuefn/config.json"),
                    Evidence("src/CodexUefnTools.Cli/Program.cs"),
                    Evidence("unreal/CodexAssetAutomation/CodexAssetAutomation.uplugin"),
                    Evidence("unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationCommandlet.cpp"),
                    Evidence("latest-report:Capability")
                ]),
            new(
                "ue5_imports_quarantine",
                "Quarantined source asset import into UE5 with mesh material and texture dependencies preserved",
                "Mesh imports are expected to bring their referenced material and texture dependencies through UE importers; externally sourced mesh materials are not silently replaced with default grid materials.",
                [
                    "Unsupported or suspicious source files stay outside production eligibility until explicit import support, provenance, and validation evidence exists.",
                    "Raw art problems found after import are handled by the repair and validation gates rather than being hidden at import time."
                ],
                [
                    Evidence(".codexuefn/quarantine/be8c9549d0c466a45e54c0c4c26eaea4d44222704706f2bd3ca3225eba82b0ca/metadata.json"),
                    Evidence(".codexuefn/quarantine/362d9bf2c24d386b35f7e1e10592d1861d55bd2f3f3037d40356131ce01b67e5/metadata.json"),
                    Evidence("latest-report:ImportAssets;status=completed;mode=import_assets;contains=static_meshes", "completed"),
                    Evidence("latest-report:ImportAssets;status=completed;mode=import_assets;contains=skeletal_meshes", "completed"),
                    Evidence("latest-report:ImportAssets;status=completed;mode=import_assets;contains=animations", "completed"),
                    Evidence("latest-report:ImportAssets;status=completed;mode=import_assets;contains=textures", "completed"),
                    Evidence("latest-report:ImportAssets;status=completed;mode=import_assets;contains=audio", "completed"),
                    Evidence("latest-report:ImportAssetsPreflight;status=failed", "failed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=static_meshes", "passed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=static_mesh_material_slot_projection", "observation_bundle_ready"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=skeletal_reference_skeleton_projection", "observation_bundle_ready"),
                    Evidence("skills/downloaded_assets_quarantine/SKILL.md")
                ]),
            new(
                "ue5_asset_edit_repair_validation",
                "Asset editing and repair for production readiness: UE-authored mesh collision, UV/lightmap, LOD, audio settings, validation, and visual observation",
                "The repair pipeline edits UE assets, revalidates the resulting packages, and produces rendered/inspectable observation bundles before an asset is considered production-ready.",
                [
                    "Known fixable defects are repaired in UE and revalidated.",
                    "Validation and observation stay paired so a numerically valid asset also has inspectable rendered output."
                ],
                [
                    Evidence("latest-report:AuthorAssets;status=completed;mode=author_assets;contains=static_meshes", "completed"),
                    Evidence("latest-report:RepairAssets;status=completed;mode=repair_assets;contains=static_meshes", "completed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=static_meshes", "passed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=static_mesh_material_slot_projection", "observation_bundle_ready"),
                    Evidence("latest-report:RepairAssets;status=completed;mode=repair_assets;contains=audio", "completed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=audio", "passed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=sound_waveform_preview", "observation_bundle_ready"),
                    Evidence("skills/static_meshes/SKILL.md"),
                    Evidence("skills/collision/SKILL.md"),
                    Evidence("skills/lods/SKILL.md"),
                    Evidence("skills/uvs/SKILL.md"),
                    Evidence("skills/lightmaps/SKILL.md"),
                    Evidence("skills/audio/SKILL.md")
                ]),
            new(
                "ue5_materials_instances_functions",
                "Production material, material instance, and material-function authoring with live-editor validation and rendered inspection",
                "Production material graphs use the live UE editor runtime and procedural/material-parameter inputs for this pass; no texture imports are accepted as production evidence.",
                [
                    "The commandlet material-graph limitation is solved by a fail-closed runtime split: complex material authoring requires live-editor authoring and reload validation.",
                    "Material outputs are visibly inspected through rendered previews, not only package metadata."
                ],
                [
                    Evidence("latest-report:LiveEditorAuthor;status=completed;contains=create_material;not_contains=create_material_instance|create_material_function|niagara", "completed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;domain=materials", "passed"),
                    Evidence("latest-report:LiveEditorAuthor;status=completed;contains=create_material_instance", "completed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;domain=material_instances", "passed"),
                    Evidence("latest-report:LiveEditorAuthor;status=completed;contains=create_material_function", "completed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;domain=material_functions", "passed"),
                    Evidence("latest-report:LiveEditorObserve;status=observation_bundle_ready;mode=observe;contains=material_preview_scene_render", "observation_bundle_ready"),
                    Evidence("docs/material-authoring-ue57-commandlet-blocker.md"),
                    Evidence("docs/material-function-authoring-ue57-blocker.md"),
                    Evidence("skills/materials/SKILL.md"),
                    Evidence("skills/material_instances/SKILL.md")
                ]),
            new(
                "ue5_control_rig",
                "Control Rig Blueprint authoring, source-backed rig creation, controls, modular-rig metadata, validation, and runtime visual inspection",
                "The current production surface is source-backed Control Rig generation with validated RigVM/control metadata and rendered/runtime observation evidence.",
                [
                    "Arbitrary hand-authored gameplay rig systems are not silently claimed; the supported rig surface is tested and fail-closed by validation.",
                    "Control Rig output is validated through package metadata and visible pose/forward-solve evidence."
                ],
                [
                    Evidence("latest-report:AuthorAssets;status=completed;mode=author_assets;contains=control_rig", "completed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=control_rig", "passed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=control_rig_runtime_pose_projection", "observation_bundle_ready"),
                    Evidence("latest-report:AuthorAssets;status=completed;mode=author_assets;contains=source_fk_control", "completed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=source_fk_control", "passed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=source_fk_control", "observation_bundle_ready"),
                    Evidence("latest-report:AuthorAssets;status=completed;mode=author_assets;contains=modular", "completed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=modular", "passed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=modular", "observation_bundle_ready"),
                    Evidence("skills/control_rig/SKILL.md")
                ]),
            new(
                "ue5_niagara_vfx",
                "Niagara system authoring, validation, observation, and direct rendered 24fps stateless sprite VFX proof",
                "Production Niagara authoring uses the live UE editor runtime for non-empty systems, with commandlet non-empty authoring documented and gated unavailable.",
                [
                    "The UE 5.7 commandlet emitter-handle limitation is solved by requiring live-editor authoring/validation for non-empty Niagara systems.",
                    "VFX readiness requires non-empty emitter data plus direct live preview-scene frames with motion, not just an empty package or summary diagram."
                ],
                [
                    Evidence("latest-report:LiveEditorAuthor;status=completed;contains=niagara", "completed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;contains=niagara_vfx", "passed"),
                    Evidence("latest-report:LiveEditorObserve;status=observation_bundle_ready;mode=observe;contains=niagara_lit_preview_scene_frame;require=niagara_non_empty_visual|niagara_actual_visual", "observation_bundle_ready"),
                    Evidence("latest-report:Ue5EditorInspect;status=passed;mode=ue5_editor_inspect;contains=nativeNiagaraEvidence;require=niagara_non_empty_visual|niagara_actual_visual", "passed"),
                    Evidence("docs/niagara-non-empty-authoring-ue57-commandlet-blocker.md"),
                    Evidence("skills/niagara_vfx/SKILL.md")
                ]),
            new(
                "ue5_visual_observation",
                "Rendered, inspectable evidence for imported/repaired assets, materials, Control Rig output, and Niagara output",
                "A UE5 production claim must include nonblank observation bundles for representative assets from each requested production domain.",
                [
                    "Visual inspection is a required gate for material, rig, VFX, and repaired mesh workflows.",
                    "Observation bundles remain deterministic artifacts under .codexuefn/observations for later review."
                ],
                [
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=static_mesh_material_slot_projection", "observation_bundle_ready"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=skeletal_reference_skeleton_projection", "observation_bundle_ready"),
                    Evidence("latest-report:LiveEditorObserve;status=observation_bundle_ready;mode=observe;contains=material_preview_scene_render", "observation_bundle_ready"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=texture_source_preview", "observation_bundle_ready"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=sound_waveform_preview", "observation_bundle_ready"),
                    Evidence("latest-report:LiveEditorObserve;status=observation_bundle_ready;mode=observe;contains=animation_lit_preview_scene_frame", "observation_bundle_ready"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=control_rig_runtime_pose_projection", "observation_bundle_ready"),
                    Evidence("latest-report:LiveEditorObserve;status=observation_bundle_ready;mode=observe;contains=niagara_lit_preview_scene_frame;require=niagara_non_empty_visual|niagara_actual_visual", "observation_bundle_ready"),
                    Evidence("latest-report:Ue5EditorInspect;status=passed;mode=ue5_editor_inspect;contains=nativeNiagaraEvidence;require=niagara_non_empty_visual|niagara_actual_visual", "passed"),
                    Evidence("skills/observation_bundles/SKILL.md")
                ]),
            new(
                "ue5_validation_fail_closed",
                "Validation gates for every requested UE5 production domain, with unknown or unsupported states failing closed",
                "Production readiness depends on positive passed reports for supported assets and explicit negative evidence that unknown validation does not silently pass.",
                [
                    "Unsupported states remain blocked until a validator proves them.",
                    "Known commandlet limitations are represented as runtime gates and documented unavailable paths, not as green commandlet results."
                ],
                [
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=static_meshes", "passed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=skeletal_meshes", "passed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=audio", "passed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;domain=materials", "passed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;domain=material_functions", "passed"),
                    Evidence("latest-report:Validate;status=passed;mode=validate;contains=control_rig", "passed"),
                    Evidence("latest-report:LiveEditorValidate;status=passed;mode=validate;contains=niagara_vfx", "passed"),
                    Evidence("latest-report:Validate;status=failed;mode=validate", "failed"),
                    Evidence("skills/validation_repair/SKILL.md")
                ]),
            new(
                "ue5_crash_hygiene_real_smoke",
                "Real UE smoke gates and crash hygiene for material, Niagara, Control Rig, and import/edit/repair flows",
                "Representative UE5 production smoke runs must complete without new or changed crash dumps, and the latest domain gates must pass.",
                [
                    "Riskier live-editor paths are guarded by post-run crash audits.",
                    "Historical crash backlog stays visible, but this gate requires no new crash evidence from the current production smoke runs."
                ],
                [
                    Evidence("latest-report:AuthorAssets;status=completed;mode=author_assets;contains=static_meshes", "completed"),
                    Evidence("latest-report:LiveEditorAuthor;status=completed;contains=create_material;not_contains=create_material_instance|create_material_function|niagara", "completed"),
                    Evidence("latest-report:AuthorAssets;status=completed;mode=author_assets;contains=control_rig", "completed"),
                    Evidence("latest-report:LiveEditorAuthor;status=completed;contains=niagara", "completed"),
                    Evidence("latest-report:Observe;status=observation_bundle_ready;mode=observe;contains=skeletal_reference_skeleton_projection", "observation_bundle_ready"),
                    Evidence("latest-report:RealSmokeCrashAudit;status=passed", "passed"),
                    Evidence("latest-report:CrashStatus", "passed", "attention"),
                    Evidence("scripts/run-real-smoke.ps1"),
                    Evidence("skills/sandbox_project_safety/SKILL.md")
                ])
        };

        var rows = new JsonArray();
        foreach (var requirement in requirements)
        {
            rows.Add(BuildUe5ProductionAuditRow(requirement));
        }

        var blockingIds = new JsonArray();
        var missingEvidenceIds = new JsonArray();
        var jsonStatusFailureIds = new JsonArray();
        var statusCounts = new JsonObject();

        foreach (var rowNode in rows)
        {
            var row = rowNode!.AsObject();
            var status = (string?)row["status"] ?? "unknown";
            IncrementJsonCount(statusCounts, status);

            if ((bool?)row["completion_blocking"] == true)
            {
                blockingIds.Add((string?)row["id"] ?? "unknown");
            }

            if ((int?)row["missing_evidence_count"] > 0)
            {
                missingEvidenceIds.Add((string?)row["id"] ?? "unknown");
            }

            if ((int?)row["json_status_failure_count"] > 0)
            {
                jsonStatusFailureIds.Add((string?)row["id"] ?? "unknown");
            }
        }

        var completionReady = blockingIds.Count == 0;
        var report = new JsonObject
        {
            ["mode"] = "ue5_production_audit",
            ["status"] = completionReady ? "passed" : "attention",
            ["completion_ready"] = completionReady,
            ["production_ready"] = completionReady,
            ["generated_at_utc"] = generatedAtUtc.ToString("O"),
            ["scope"] = "UE5-only asset production readiness for import, edit/repair, materials, Control Rig, Niagara, observation, validation, and crash hygiene.",
            ["excluded_scope"] = "UEFN ingestion, UEFN Python bridge/runtime activation, UEFN publishing, Creator Portal moderation, memory calculation, and Verse/device authoring.",
            ["reference_patterns"] = new JsonArray(
                new JsonObject
                {
                    ["project"] = "EpicGamesExt/BlenderTools",
                    ["source_url"] = "https://github.com/EpicGamesExt/BlenderTools",
                    ["pattern_used"] = "Treat asset transfer and rig workflows as pipeline stages with explicit source metadata, repeatable export/import behavior, and testable outputs."
                },
                new JsonObject
                {
                    ["project"] = "ChiR24/Unreal_mcp",
                    ["source_url"] = "https://github.com/ChiR24/Unreal_mcp",
                    ["pattern_used"] = "Route editor automation through a native UE plugin/bridge, expose domain-specific tools, and keep dangerous operations guarded."
                },
                new JsonObject
                {
                    ["project"] = "PRQELT/Autonomix",
                    ["source_url"] = "https://github.com/PRQELT/Autonomix",
                    ["pattern_used"] = "Require auditable editor actions, checkpoints, verification loops, and viewport/PIE-style feedback before claiming production readiness."
                }),
            ["truth_table_fields"] = new JsonArray("production_resolution", "solved_limitations", "evidence", "json_status_checks"),
            ["completion_rule"] = "Every UE5 production row must have all evidence present and every JSON report evidence item with accepted_json_statuses must match one of those statuses.",
            ["summary"] = new JsonObject
            {
                ["requirement_count"] = rows.Count,
                ["status_counts"] = statusCounts,
                ["completion_blocking_requirement_count"] = blockingIds.Count,
                ["missing_evidence_requirement_count"] = missingEvidenceIds.Count,
                ["json_status_failure_requirement_count"] = jsonStatusFailureIds.Count
            },
            ["completion_blocking_requirement_ids"] = blockingIds,
            ["missing_evidence_requirement_ids"] = missingEvidenceIds,
            ["json_status_failure_requirement_ids"] = jsonStatusFailureIds,
            ["requirements"] = rows
        };

        SaveJson(reportPath, report);

        if (Has(options, "json"))
        {
            Console.WriteLine(report.ToJsonString(JsonOptions));
        }
        else
        {
            Console.WriteLine($"UE5 production audit: {(completionReady ? "passed" : "attention")}");
            Console.WriteLine($"Requirements: {rows.Count}; completion-blocking: {blockingIds.Count}; missing-evidence rows: {missingEvidenceIds.Count}; json-status-failure rows: {jsonStatusFailureIds.Count}");

            foreach (var rowNode in rows)
            {
                var row = rowNode!.AsObject();
                if ((bool?)row["completion_blocking"] != true)
                {
                    continue;
                }

                Console.WriteLine($"- {row["id"]}: {row["status"]}; missing={row["missing_evidence_count"]}; json-status-failures={row["json_status_failure_count"]}");
            }
        }

        Console.WriteLine($"Report: {reportPath}");
        return completionReady ? 0 : 1;
    }

}
