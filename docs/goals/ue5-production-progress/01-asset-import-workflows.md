# UE5 Production Goal - Asset Import Workflows

## Requirements covered
- Tracks UE5 asset import workflows for the production-grade goal.
- Covers static mesh, skeletal mesh, texture, material, animation, and audio import evidence.

## Current status
- Current real-project import workflow passed through the broader smoke plus focused FBX/audio gates.
- Evidence covers quarantine eligibility, blocked unsafe preflight, texture formats, static mesh, skeletal mesh, animation, audio, OBJ, FBX, glTF sidecar, GLB, Alembic, USD variants, validation, and visual observation.
- Current supervised broad retry run passed with exit `0`, empty stderr, and a clean smoke crash audit.
- Final closeout audit and visible inspection passed against the latest broad import assets, including static mesh, skeletal mesh, and animation assets from `FbxSmoke_20260527152431`.
- Latest final visible inspection passed again with 9/9 representative assets loaded, including static mesh, skeletal mesh, animation, and audio import products.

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
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised retry log `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`, exit file `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.exit` (`0`).
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`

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
- Current supervised broad import evidence:
- Texture base import/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527192433-d5e953556.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192439-bfed3f41c.json`.
- Texture format import/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527192547-bfec1ed99.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192553-118754c3c.json`.
- OBJ import/repair/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527192649-84537d71a.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527192655-849f9f08f.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192714-d909bc178.json`.
- FBX static import: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527192831-998025bec.json`.
- GLB import/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527192839-b47b09b42.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192845-ce83f5882.json`.
- glTF sidecar import/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527192939-c48d15732.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192945-9fbe6cd69.json`.
- Alembic import/repair/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193040-3917159ff.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RepairAssets-20260527193046-3c88e59d6.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193104-c41f108ca.json`.
- USD ASCII/binary/zip import-observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193210-d921f6029.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193216-24db24a24.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193321-71f0ac724.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193327-641869ece.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193432-dc1cac6a6.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193439-078d624d3.json`.
- Audio WAV and OGG/FLAC/AIFF import-observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193544-a8bc1c40f.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193550-1dae65b28.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193656-d6a85fb21.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193703-139f05e71.json`.
- Skeletal mesh, animation, and live animation preview: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193806-c05664013.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193812-b9c5fd33b.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193818-a43d1b84b.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194006-8647248fe.json`.
- Current expected unsafe preflight rejection: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssetsPreflight-20260527193208-380dc3621.json` (`status: failed` as expected).
- Current expected duplicate audio failure report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193759-bc27d359e.json`.
- Current supervised broad crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, current crash dump count `0`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203326-841edfaaf.json` (`status: passed`, 8/8 assets loaded).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527203326-841edfaaf\ue5-editor-viewport.png`.
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527203430-a6cd821ca.json` (`status: passed`, `ue5_imports_quarantine` passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203435-a720c7ec6.json` (`status: passed`).
- Final release production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`, `ue5_imports_quarantine` passed).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`; 9/9 loaded including static mesh `/Game/CodexAutomationImportRegression/FbxImportSettings_20260527130910/Static/BlenderCube`, skeletal mesh `/Game/CodexProductionExamples/Skeletal/BoneEditing/SK_CodexMeasuredBoneEdit`, animation `/Game/CodexAutomationImportRegression/FbxSmoke_20260527123419/Animation/AnimatedCharacter`, and audio `/Game/CodexAutomationImportRegression/AudioSettings_20260527130646/SW_CodexSmokeTone`).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current import workflow blocker.
- Expected fail-closed evidence: unsafe `.ps1` import preflight is rejected.
- Expected repair gate: focused FBX import validation failed before static mesh repair and passed after repair.

## Remaining limitations
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- No remaining import workflow action for this UE5-only goal closeout.
