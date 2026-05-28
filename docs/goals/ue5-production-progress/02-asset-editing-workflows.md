# UE5 Production Goal - Asset Editing Workflows

## Requirements covered
- Tracks UE5 asset editing workflows for the production-grade goal.
- Covers reimport, replacement, material assignment, LOD/collision/settings edits, validation, rollback safety, and reportable results.

## Current status
- Current asset editing/repair workflow passed in the real UE5 project.
- Evidence covers static mesh collision/lightmap/LOD repair, texture repair, audio settings repair, stale export/provenance fail-closed behavior, validation, visual observation, and clean crash audits.
- Current supervised broad retry run passed with exit `0`, empty stderr, and fresh repair/validation evidence.
- Final closeout audit and visible inspection passed after the latest repair/validation evidence, with final crash status clean.
- Latest final visible inspection passed again with edited/repaired static, skeletal, material, animation, and audio examples loaded in the real UE5 project.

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
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised retry log `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`, exit file `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.exit` (`0`).
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`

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
- Current supervised broad static mesh repair/validation/observation: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527192655-849f9f08f.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527192704-a2ba4b14b.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192714-d909bc178.json`.
- Current supervised broad Alembic repair/validation/observation: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527193046-3c88e59d6.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527193054-fc45458d9.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193104-c41f108ca.json`.
- Current supervised broad texture repairs: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527194333-f32781728.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527194341-27995df08.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527194350-f31ffa3ff.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527194358-4a266580f.json`.
- Current supervised broad stale approved export fail-closed evidence: packet `C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260527192809-47dbbe5f4.json` was rejected after provenance changed.
- Current supervised broad crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, current crash dump count `0`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203326-841edfaaf.json` (`status: passed`).
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527203430-a6cd821ca.json` (`status: passed`, `ue5_asset_edit_repair_validation` passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203435-a720c7ec6.json` (`status: passed`).
- Final release production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`, `ue5_asset_edit_repair_validation` passed).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`, 9/9 assets loaded, preview actors spawned where supported).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current asset editing workflow blocker.
- Expected fail-closed evidence: focused FBX validation failed before repair and passed after repair; stale approved export was rejected after provenance changed.

## Remaining limitations
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- No remaining asset editing workflow action for this UE5-only goal closeout.
