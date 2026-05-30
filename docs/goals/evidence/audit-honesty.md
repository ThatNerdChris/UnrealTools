# Audit Honesty Evidence

Workstream B inspected the current `builddoc-audit`, `ue5-production-audit`, and `uefn-export-audit` reports for overclaims. Verdict: no wording correction was needed. Each emitted pass is backed by present evidence in the report JSON, accepted JSON statuses where applicable, and explicit UEFN scope limits where the audit could otherwise overstate.

## Commands And Recorded Output

Command:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- builddoc-audit
```

Recorded output:

```text
BuildDoc audit: passed
Requirements: 19; completion-blocking: 0; non-passed: 4; missing-evidence rows: 0
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\BuildDocAudit-20260530020426-f16426b87.json
```

Command:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit
```

Recorded output:

```text
UE5 production audit: passed
Requirements: 9; completion-blocking: 0; missing-evidence rows: 0; json-status-failure rows: 0
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260530020438-542793d65.json
```

Command:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- uefn-export-audit
```

Recorded output:

```text
UEFN export audit: passed
Packets: 1; files: 15/15; issues: 0; warnings: 1; skipped conflicts: 0
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\UefnExportAudit-20260530020444-881e7058e.json
```

## Method

I inspected each report's requirement rows and summary fields. For `builddoc-audit`, a claim is honest when its row has `completion_blocking=false`, accepted status (`passed`, `passed_with_documented_limits`, or documented unavailable), and `missing_evidence_count=0`. For `ue5-production-audit`, a claim is honest when `missing_evidence_count=0` and `json_status_failure_count=0`. For `uefn-export-audit`, a claim is honest when the audit scope is Tier 1 host staging integrity, all selected files still match post-export size/hash evidence, skipped conflicts are not silently accepted, rollback evidence exists, and visibility/publishing/package-load claims remain explicitly outside this audit.

## BuildDoc Audit Mapping

Report inspected: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\BuildDocAudit-20260530020426-f16426b87.json`.

| Audit claim | Emitted status | Evidence backing | Verdict |
| --- | --- | --- | --- |
| architecture_cli_plugin_sandbox | passed | 5/5 evidence entries present, `missing_evidence_count=0`. | accurate |
| download_quarantine_provenance | passed | 3/3 evidence entries present, `missing_evidence_count=0`. | accurate |
| broad_asset_imports | passed | 6/6 evidence entries present, `missing_evidence_count=0`. | accurate |
| static_mesh_collision_lod_uv_lightmap | passed | 9/9 evidence entries present, `missing_evidence_count=0`. | accurate |
| textures_materials_material_instances | passed | 9/9 evidence entries present, `missing_evidence_count=0`; limitation preserves live-editor requirement for material graph/function validation. | accurate |
| skeletal_meshes_animations | passed | 6/6 evidence entries present, `missing_evidence_count=0`; limitation excludes Persona/gameplay equivalence claims. | accurate |
| control_rig_blueprints | passed_with_documented_limits | 4/4 evidence entries present, `missing_evidence_count=0`; documented limits keep arbitrary production rig systems unclaimed. | accurate |
| niagara_vfx | passed_with_documented_limits | 5/5 evidence entries present, `missing_evidence_count=0`; commandlet non-empty Niagara remains documented unavailable. | accurate |
| audio_workflows | passed | 6/6 evidence entries present, `missing_evidence_count=0`; subjective audio quality is not claimed. | accurate |
| widgets_ui_workflows | passed_with_documented_limits | 7/7 evidence entries present, `missing_evidence_count=0`; quarantined PIE probe remains opt-in only. | accurate |
| observation_measurement_bundles | passed_with_documented_limits | 4/4 evidence entries present, `missing_evidence_count=0`; interactive overlay/controller capture remains unclaimed. | accurate |
| validation_unknown_fail_closed | passed | 2/2 evidence entries present, `missing_evidence_count=0`. | accurate |
| approval_export_rollback | passed | 4/4 evidence entries present, `missing_evidence_count=0`; limitation says export writes prove host filesystem staging only. | accurate |
| uefn_direct_host_staging | passed | 5/5 evidence entries present, including latest passed `UefnExportAudit`; limitation says this does not prove UEFN ingestion or publishability. | accurate |
| uefn_tiered_verification_scope | passed | 3/3 evidence entries present; limitation splits Tier 1 host staging from Tier 2 visibility and excludes Python `load_asset`, memory, moderation, and publishing without a current report. | accurate |
| crash_monitoring_and_diagnostics | passed | 3/3 evidence entries present; limitation keeps historical crash backlog visible. | accurate |
| real_regression_smoke | passed | 16/16 evidence entries present; limitation excludes Python `load_asset`, memory calculation, moderation, and publishing. | accurate |
| skill_files | passed | 5/5 evidence entries present. | accurate |
| out_of_scope_boundaries | passed | 2/2 evidence entries present; limitation explicitly scopes UEFN publishing/Creator Portal checks out unless separately proven. | accurate |

## UE5 Production Audit Mapping

Report inspected: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260530020438-542793d65.json`.

| Audit claim | Emitted status | Evidence backing | Verdict |
| --- | --- | --- | --- |
| ue5_runtime_architecture | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; scope excludes UEFN ingestion/publishing/memory/moderation. | accurate |
| ue5_imports_quarantine | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; imported assets require quarantine, failed preflight evidence, and validation evidence. | accurate |
| ue5_asset_edit_repair_validation | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; repair reports, validation reports, observation reports, and skills are present. | accurate |
| ue5_materials_instances_functions | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; live-editor material/function evidence and blocker docs are present. | accurate |
| ue5_control_rig | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; source-backed/control/modular rig reports are present. | accurate |
| ue5_niagara_vfx | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; live-editor Niagara evidence and commandlet blocker doc are present. | accurate |
| ue5_visual_observation | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; observation selectors resolve to passed or ready reports. | accurate |
| ue5_validation_fail_closed | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; includes a deliberately failed validation report as negative fail-closed evidence. | accurate |
| ue5_crash_hygiene_real_smoke | passed | `missing_evidence_count=0`, `json_status_failure_count=0`; latest accepted crash evidence is `passed` or documented `attention`, not silently hidden. | accurate |

## UEFN Export Audit Mapping

Report inspected: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\UefnExportAudit-20260530020444-881e7058e.json`.

Summary evidence: `packet_count=1`, `expected_file_count=15`, `passed_file_count=15`, `skipped_conflict_count=0`, `issue_count=0`, `warning_count=1`, `requirement_count=6`, status counts `{ passed=6 }`.

Selected packet evidence: packet `20260528135807-a8163d03e`, export report status `completed`, export exit code `0`, approval hash matches, rollback manifest exists, skipped conflicts `0`. The one warning is `uefn_export.packet_approval_now_expired`, which the report states does not invalidate already-recorded export evidence.

| Audit claim | Emitted status | Evidence backing | Verdict |
| --- | --- | --- | --- |
| configured_real_projects | passed | Config file, UE5 sandbox project, UEFN project, and UEFN Content checks exist in the report. | accurate |
| approved_packet_and_completed_export | passed | Packet approval hash matches, export exit code is `0`, and ExecuteExport report status is `completed`. | accurate |
| uefn_content_file_hash_evidence | passed | 15/15 expected files under UEFN Content still match post-export SHA-256/size evidence; report labels this Tier 1 staging only. | accurate |
| conflict_handling | passed | `skipped_conflict_count=0`; skipped conflicts remain completion-blocking unless explicitly allowed. | accurate |
| rollback_manifest | passed | Rollback manifest exists for the selected export packet. | accurate |
| uefn_visibility_separate_gate | passed | Report says UEFN-visible package claims require `verify-uefn --runtime reflection`, `asset-registry`, or `cmdlink-asset-registry`; Python `load_asset`, memory, moderation, Creator Portal, and publishing remain outside this audit. | accurate |

## Corrections

No audit wording or production code was changed in Workstream B. No `corrected` or `cannot-verify` verdicts were found in the three current reports.

## Workstream B Final Gates

Command:

```powershell
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
```

Recorded output:

```text
Determining projects to restore...
  All projects are up-to-date for restore.
  CodexUefnTools.Cli -> C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\bin\Release\net9.0\CodexUefnTools.Cli.dll

Build succeeded.
    0 Warning(s)
    0 Error(s)

Time Elapsed 00:00:00.60
```

Command:

```powershell
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
```

Recorded output:

```text
PASS CLI options preserve repeated values, equals values, flags, and positionals
PASS Path containment rejects prefix siblings and traversal while accepting real children
PASS Host path keys normalize slash and case differences
PASS BuildDoc audit accepts only documented completion statuses
PASS UEFN packet selector aliases stay stable
PASS Game asset path rule accepts only /Game package paths
PASS Golden CLI characterization covers the dispatch surface
PASS Safety refusal gates reject adversarial CLI fixtures
PASS CLI failure gates reject adversarial fixtures
PASS Runtime JSON contracts round-trip through typed fixtures
All 10 generic tests passed.
```

Command:

```powershell
git diff --check
```

Recorded output: no output; exit code 0.
