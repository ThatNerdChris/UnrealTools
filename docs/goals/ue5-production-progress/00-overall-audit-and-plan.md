# UE5 Production Goal - Overall Audit And Plan

## Requirements covered
- Tracks the overall UE5-only completion gate for the production-grade goal.
- Coordinates evidence across the per-workflow progress files in this directory.

## Current status
- Current audit selector implementation has been updated from fixed historical filenames to latest matching reports.
- Latest production audit passes after the broad smoke and focused refresh gates.
- `crash-status` reports `attention`, not `passed`, because historical real crash dump directories still exist; the latest smoke crash audit found no new or changed crash dumps.
- Final visible UE5 inspection passed and opened representative final assets in the real project editor.
- Authoritative spec remains read-only at `C:\Users\user\Desktop\UnrealTools\docs\goals\ue5-production-grade-full-spec.md`.
- Real UE5 project target confirmed as `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here`.

## Files/assets changed
- Created progress directory `C:\Users\user\Desktop\UnrealTools\docs\goals\ue5-production-progress`.
- Created this progress file.
- Created per-workflow progress files `01` through `09` in this directory.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Real UE5 project bridge refreshed at `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Content\Python\codex_ue5_editor_bridge.py`.
- Current focused smoke authored `/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/Materials/M_CodexSuperheroFemale_Textured_20260527122934`.
- Current focused smoke edited `/Game/CodexProductionExamples/Skeletal/BoneEditing/SK_CodexMeasuredBoneEdit`.
- Broad smoke and focused refreshes authored/edited assets under `/Game/CodexAutomationImportRegression`, `/Game/CodexAutomationAuthoring`, and `/Game/CodexProductionExamples`.

## Tests or commands run
- `Get-Content -Raw C:\Users\user\Desktop\UnrealTools\docs\goals\ue5-production-grade-full-spec.md`
- `git status --short`
- `rg --files`
- `Get-ChildItem C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here`
- `Get-Content -Raw C:\Users\user\Desktop\UnrealTools\.codexuefn\config.json`
- `rg -n "ue5-production-audit|production_ready|completion_ready|author-production-material|author-skeleton-edit|author-control-rig|author-niagara|ue5-editor-inspect|crash-status" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\scripts C:\Users\user\Desktop\UnrealTools\docs`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release --no-build -- capability --json`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigCustomSolve`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigControls`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigModular`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioSettings`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioLivePlayback`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyFbxImportSettings`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletalWeightPaint`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`

## Screenshots/reports/evidence paths
- Current audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527161328-79369d1ce.json`
- Dynamic-selector audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527161844-259d421e4.json` (8/9 rows passed; crash hygiene blocked before clean smoke).
- Current crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527161336-23be07bf4.json`
- Latest crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527163306-911afd23b.json` (`status: attention`).
- Latest production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527163306-94a1878e7.json` (`status: passed`, `completion_ready: true`, `production_ready: true`).
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527171347-d01559a16.json` (`status: passed`, `completion_ready: true`, `production_ready: true`, 9/9 requirements passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527171347-404bf976e.json` (`status: attention`; historical crash backlog visible, latest smoke crash audit clean).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527171356-ab2da1c3e.json` (`status: passed`, 7/7 assets loaded and opened).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527171356-ab2da1c3e\ue5-editor-viewport.png`.
- Broad smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json` (`status: passed`).
- Latest focused crash audits: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527125934.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130437.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130639.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130817.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130903.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json` (`status: passed`).
- Clean focused smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122924.json`.
- Current skeleton edit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5SkeletonEdit-20260527163000-db214122b.json`.
- Current skeleton observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163004-c67cf5df5.json`.
- Current material author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527162935-5d5c4e4b6.json`.
- Current material validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527162948-4b195cd4b.json`.

## Failures/blockers
- `crash-status --json` exits `1` with `status: attention` because historical crash dump folders remain on disk.
- Latest historical crash folder remains `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Saved\Crashes\UECC-Windows-B70B50E24CE9493D3E64649043B740C4_0000` at `2026-05-27T16:26:00.2337557Z`.
- Latest error text in historical crash status: `Unhandled Exception: EXCEPTION_ACCESS_VIOLATION reading address 0x0000000000000000`.
- This is not an active crash-loop or current smoke regression; the latest broad and focused smoke crash audits passed with no new or changed crash dumps.
- Fixed earlier audit weakness: `ue5-production-audit` had resolved several workflow entries from fixed `20260526...` report filenames; it now supports latest-report evidence selectors.
- Fixed live-editor robustness issues found during this pass: commandlet startup bridge no longer calls Slate/content browser sync, commandlet launches refresh the installed bridge, and direct live-editor Python launches clear stale pending requests.

## Remaining limitations
- Historical crash dumps remain on disk, so `crash-status` reports `attention` even though current smoke/audit evidence is clean.
- UE 5.7 commandlet limitations for complex material graph/function and non-empty Niagara authoring remain routed through live-editor workflows by design.
- UEFN ingestion, publishing, memory calculation, moderation, Verse/device authoring, and UEFN runtime activation are outside this UE5-only goal.

## Next actions
- Goal evidence is complete; keep the visible UE5 editor open for user inspection of the final assets.
