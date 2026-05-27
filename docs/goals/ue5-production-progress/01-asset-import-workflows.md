# UE5 Production Goal - Asset Import Workflows

## Requirements covered
- Tracks UE5 asset import workflows for the production-grade goal.
- Covers static mesh, skeletal mesh, texture, material, animation, and audio import evidence.

## Current status
- Current real-project import workflow passed through the broader smoke plus focused FBX/audio gates.
- Evidence covers quarantine eligibility, blocked unsafe preflight, texture formats, static mesh, skeletal mesh, animation, audio, OBJ, FBX, glTF sidecar, GLB, Alembic, USD variants, validation, and visual observation.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Imported assets under `/Game/CodexAutomationImportRegression/...`, including `TextureFormats_20260527123419`, `FbxSmoke_20260527123419`, `GltfSmoke_20260527123419`, `UsdSmoke_20260527123419`, `AudioFormats_20260527123419`, `FbxImportSettings_20260527130910`, and `AudioLivePlayback_20260527130824`.

## Tests or commands run
- `rg --files`
- `rg -n "import|ImportAssets|Validate|Observe|RepairAssets|sidecar|material|texture|skeletal|animation|audio" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioSettings`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioLivePlayback`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyFbxImportSettings`

## Screenshots/reports/evidence paths
- Texture import report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527165305-3032ca2e5.json` (`status: completed`).
- Texture-format observe report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163538-06527800f.json` (`status: observation_bundle_ready`, `visual_rendered_count: 3`).
- Static/OBJ import report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527163633-2dbaebe72.json` (`status: completed`).
- GLB import/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527163820-629aa0ca9.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163826-f39071aa9.json`.
- glTF sidecar import/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527163921-e91a7501f.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163928-097207b3a.json`.
- Alembic import/repair/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527164022-691a6f1be.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527164029-96fb8658e.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527164046-3061c3e4d.json`.
- USD import/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527164412-7e9b2a289.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527164418-256c0c7ee.json`.
- Audio import/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527164635-3d5ac6df7.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527164641-69d7112ef.json`.
- Skeletal mesh and animation import/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527164743-fa6e731b5.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527164750-1f1c35be7.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527164756-59f57af61.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527164943-3a7699529.json`.
- Unsafe import preflight rejection: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssetsPreflight-20260527164150-8e80aa445.json` (`status: failed` as expected).
- Focused FBX import settings report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527170912-34ee9651d.json` (`status: completed`).
- Focused FBX post-repair observation: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170955-988c8319f.json` (`status: observation_bundle_ready`, `visual_rendered_count: 15`).
- Clean crash audits: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130903.json`.

## Failures/blockers
- No current import workflow blocker.
- Expected fail-closed evidence: unsafe `.ps1` import preflight is rejected.
- Expected repair gate: focused FBX import validation failed before static mesh repair and passed after repair.

## Remaining limitations
- No workflow-specific limitation remains after final audit and visible UE5 inspection.
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- None for this workflow unless the specification changes.
