# UE5 Production Goal - Live Editor Automation Robustness

## Requirements covered
- Tracks live editor automation robustness for the production-grade goal.
- Covers visible editor operation, timeouts, crash detection, cancellation, recovery reports, clean relaunch, modal handling, and false-positive avoidance for long work.

## Current status
- Focused live-editor robustness regression is fixed and has current clean crash-audited smoke evidence.
- Broad and focused smoke coverage now has clean crash-audited evidence.
- Final visible UE5 inspection passed through remote dispatch into the already open real project editor.
- `crash-status` is currently `attention` because historical crash dumps exist, but the latest focused smoke crash audit is clean.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Installed UE5 bridge refreshed at `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Content\Python\codex_ue5_editor_bridge.py`.

## Tests or commands run
- `rg --files`
- `rg -n "crash-status|CrashStatus|RealSmokeCrashAudit|timeout|modal|relaunch|cancel|crash|LiveEditor" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release --no-build -- capability --json`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`

## Screenshots/reports/evidence paths
- Current audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527161328-79369d1ce.json`
- Dynamic-selector audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527161844-259d421e4.json`
- Current crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527161336-23be07bf4.json`
- Failed smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527121859.json`
- Failed stale-pending crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122537.json`
- Clean focused smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122924.json` (`status: passed`, baseline/current crash dump count both 36).
- Latest crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527163306-911afd23b.json` (`status: attention`).
- Latest production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527163306-94a1878e7.json` (`status: passed`).
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527171347-d01559a16.json` (`status: passed`, 9/9 requirements passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527171347-404bf976e.json` (`status: attention` due historical crash backlog).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527171356-ab2da1c3e.json` (`status: passed`, remote dispatch `command_sent`, 7/7 assets opened).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527171356-ab2da1c3e\ue5-editor-viewport.png`.
- Broad and focused clean crash audits include `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527125934.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130437.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130639.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130817.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130903.json`, and `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json`.
- Capability report after bridge refresh: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Capability-20260527162928-3013662c0.json`.
- Live material author report in clean smoke: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527162935-5d5c4e4b6.json` (`status: completed`).
- Live material validation report in clean smoke: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527162948-4b195cd4b.json` (`status: passed`).
- Skeleton observation report in clean smoke: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163004-c67cf5df5.json` (`status: observation_bundle_ready`).
- Candidate historical crash report references found under `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports`.

## Failures/blockers
- No current blocker for the focused live-editor/skeleton smoke after `RealSmokeCrashAudit-20260527122924.json`.
- Earlier crash-status failure detected real UE5 crash folder `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Saved\Crashes\UECC-Windows-A97298F449686FC3CE9486B2AABB9264_0000` at `2026-05-27T13:12:38.1708167Z`.
- Earlier focused smoke crash: commandlet startup bridge called `EditorAssetLibrary.SyncBrowserToObjects` without Slate and crashed on `CurrentApplication.IsValid()`.
- Earlier stale-pending crash: direct material authoring inherited an old skeleton pending request, opened Persona, then crashed on editor shutdown with `Unhandled Exception: EXCEPTION_ACCESS_VIOLATION` and `UnrealEditor_Persona` at the top of the call stack.
- Current status caveat: `crash-status` remains `attention` from historical crash folders, but current broad/focused smoke audits found no new or changed crash dumps.

## Remaining limitations
- Historical crash dump folders remain on disk; `crash-status` will continue to report `attention` until that backlog is handled outside this goal.
- No current live-editor automation blocker remains for the UE5-only goal.

## Next actions
- Keep the visible UE5 editor open for final user inspection.
