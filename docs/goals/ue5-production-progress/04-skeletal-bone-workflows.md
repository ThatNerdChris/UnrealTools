# UE5 Production Goal - Skeletal Bone Workflows

## Requirements covered
- Tracks UE5 skeletal mesh and bone workflows for the production-grade goal.
- Covers bone creation, editing, moving, renaming, reparenting, measuring, committing, validating, and visual measurement evidence.

## Current status
- Focused skeletal/bone workflow now has current real-project pass evidence.
- The prior commandlet/live-editor bridge crash path was reproduced, fixed, and revalidated with a clean crash audit.
- Latest supervised broad real-project suite also passed skeletal mesh and animation import/visual coverage with wrapper exit `0` and a clean smoke crash audit.
- Final refreshed cross-workflow audit and visible UE5 inspection passed after the latest broad suite.
- Latest final visible inspection passed again with `/Game/CodexProductionExamples/Skeletal/BoneEditing/SK_CodexMeasuredBoneEdit` loaded and a skeletal preview actor spawned.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Latest focused run authored material `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527162935-5d5c4e4b6.json`.
- Latest focused run validated material `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527162948-4b195cd4b.json`.
- Latest focused run wrote skeleton edit report `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5SkeletonEdit-20260527163000-db214122b.json`.
- Edited UE asset: `/Game/CodexProductionExamples/Skeletal/BoneEditing/SK_CodexMeasuredBoneEdit`.
- Assigned material: `/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/Materials/M_CodexSuperheroFemale_Textured_20260527122934`.
- Latest broad suite skeletal assets under `/Game/CodexAutomationImportRegression/FbxSmoke_20260527152431/AnimatedCharacter` and `/Game/CodexAutomationImportRegression/FbxSmoke_20260527152431/Animation`.

## Tests or commands run
- `rg --files`
- `rg -n "author-skeleton-edit|author-bone-edit|SkeletonModifier|bone|reparent|rename|measure|skeletal mesh|LiveEditorObserve" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised by `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`

## Screenshots/reports/evidence paths
- Clean smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122924.json` (`status: passed`, 0 new crash dumps).
- Skeleton edit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5SkeletonEdit-20260527163000-db214122b.json` (`status: passed`).
- Observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163004-c67cf5df5.json` (`status: observation_bundle_ready`, `visual_rendered_count: 13`).
- Viewport screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5SkeletonEdit-20260527163000-db214122b\ue5-editor-viewport.png`.
- Visual evidence directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527163004-e402ed78c`.
- Commandlet observation log: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\UnrealEditor-Cmd-20260527163004-2c4db510a44448e08e8bce579c87cefb.log`.
- Current skeletal weight-paint observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527171059-aa4da981a.json` (`status: observation_bundle_ready`, `visual_rendered_count: 13`).
- Current skeletal weight-paint visual directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527171059-b3c25ed4a`.
- Current skeletal weight-paint crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json` (`status: passed`).
- Latest broad skeletal mesh import report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193806-c05664013.json`.
- Latest broad animation import report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ImportAssets-20260527193812-b9c5fd33b.json`.
- Latest broad skeletal observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193818-a43d1b84b.json`.
- Latest broad animation observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193913-a6bd1df46.json`.
- Latest broad animation live preview report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194006-8647248fe.json`.
- Latest supervised broad suite crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, baseline/current crash dump count `0`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203326-841edfaaf.json` (`status: passed`; skeletal mesh actor spawned and animation asset loaded).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527203326-841edfaaf\ue5-editor-viewport.png`.
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527203430-a6cd821ca.json` (`status: passed`).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203435-a720c7ec6.json` (`status: passed`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`; skeletal mesh actor `CodexUE5Inspect_2_SK_CodexMeasuredBoneEdit` spawned).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.
- Final release production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current skeletal workflow blocker after the clean focused rerun.
- Resolved blocker: commandlet observation previously crashed from startup bridge `EditorAssetLibrary.SyncBrowserToObjects` in commandlet runtime; the installed bridge now skips Slate/content-browser sync in commandlets and commandlet launches refresh the bridge.
- Resolved blocker: a stale visible-editor pending request was processed during an unrelated live material run; direct UE5 live-editor Python launches now clear stale pending requests before launch.

## Remaining limitations
- No workflow-specific blocker remains.
- Final refreshed audit and visible UE5 inspection include this latest broad-suite evidence.

## Next actions
- No remaining skeletal workflow action for this UE5-only goal closeout.
