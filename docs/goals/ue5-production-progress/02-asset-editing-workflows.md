# UE5 Production Goal - Asset Editing Workflows

## Requirements covered
- Tracks UE5 asset editing workflows for the production-grade goal.
- Covers reimport, replacement, material assignment, LOD/collision/settings edits, validation, rollback safety, and reportable results.

## Current status
- Current asset editing/repair workflow passed in the real UE5 project.
- Evidence covers static mesh collision/lightmap/LOD repair, texture repair, audio settings repair, stale export/provenance fail-closed behavior, validation, visual observation, and clean crash audits.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Edited assets include `/Game/CodexAutomationImportRegression/Obj/GeneratedGrid`, `/Game/CodexAutomationImportRegression/FbxImportSettings_20260527130910/Static/BlenderCube`, `/Game/CodexAutomationMaterialSmoke/CodexFlatNormal`, `/Game/CodexAutomationMaterialSmoke/Orm_20260527123419/CodexBaseColor`, and `/Game/CodexAutomationImportRegression/AudioSettings_20260527130646/SW_CodexSmokeTone`.

## Tests or commands run
- `rg --files`
- `rg -n "reimport|replacement|material assignment|collision|LOD|rollback|RepairAssets|Validate|Observe" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioSettings`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyFbxImportSettings`

## Screenshots/reports/evidence paths
- Static mesh repair report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527163639-4b162f90b.json` (`status: completed`).
- Static mesh validation and observation: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527163648-30ee7e03c.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163657-b2a6e2f0c.json` (`visual_rendered_count: 15`).
- Alembic static mesh repair/validate/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527164029-96fb8658e.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527164037-b2d8ffe23.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527164046-3061c3e4d.json`.
- Texture repair reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527165311-46ed6db21.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527165328-a8a89f5cb.json`.
- Focused FBX repair/validation/observation: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527170928-83be8036b.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527170946-26c38727e.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170955-988c8319f.json`.
- Audio settings repair report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527170654-9ff6daec8.json` (`status: completed`; loop, attenuation, spatialization, concurrency, virtualization recorded).
- Audio settings validation/observation: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527170711-899cb4260.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170721-760939e34.json`.
- Stale approved export/provenance fail-closed evidence appears in full-smoke output; packet `C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260527163750-db5342c6c.json` was rejected after provenance was temporarily removed.
- Clean crash audits: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130639.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130903.json`.

## Failures/blockers
- No current asset editing workflow blocker.
- Expected fail-closed evidence: focused FBX validation failed before repair and passed after repair; stale approved export was rejected after provenance changed.

## Remaining limitations
- No workflow-specific limitation remains after final audit and visible UE5 inspection.
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- None for this workflow unless the specification changes.
