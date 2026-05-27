# UE5 Production Goal - Visual QA Workflows

## Requirements covered
- Tracks visual QA evidence for the production-grade goal.
- Covers screenshots and generated evidence for visual code graphs, material graphs, Control Rig graphs, Niagara, mesh/skeleton/assets, and configurable frame capture where movement is required.

## Current status
- Current visual QA workflow has real-project rendered evidence across import, repair, skeletal, animation, widget, Control Rig, Niagara, material, and audio paths.
- Evidence includes commandlet observation bundles, live-editor observation bundles, audio playback probe, animation live preview frames, and clean crash audits.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Visual evidence directories were written under `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations`.

## Tests or commands run
- `rg --files`
- `rg -n "ue5-editor-inspect|Observe|LiveEditorObserve|screenshot|frame|24fps|capture|visual" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigCustomSolve`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigControls`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigModular`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioSettings`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAudioLivePlayback`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyFbxImportSettings`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletalWeightPaint`

## Screenshots/reports/evidence paths
- Texture visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163538-06527800f.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527163538-75f79ff89`.
- Static mesh visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170955-988c8319f.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170955-d457f1fd2`.
- Skeletal visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527171059-aa4da981a.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527171059-b3c25ed4a`.
- Animation live preview report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527164943-3a7699529.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527164943-2590849ce`.
- Widget live render report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165014-2529d5c46.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527165014-da40767de`.
- Control Rig visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170213-bb6eea83c.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170342-ecd788d52.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170512-9c9539b5b.json`.
- Niagara visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527170017-a043d4464.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170017-5badaad8f`.
- Material visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165456-3cb92b58d.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165620-aa2c0c5e3.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165747-b85ee6e79.json`.
- Audio waveform/settings visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170721-760939e34.json`; live playback visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527170832-4ea18973a.json`.
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527171356-ab2da1c3e.json` (`status: passed`, 7/7 loaded and opened).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527171356-ab2da1c3e\ue5-editor-viewport.png`.
- Clean crash audits include `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527125934.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130817.json`, and `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json`.

## Failures/blockers
- No current visual QA workflow blocker.

## Remaining limitations
- No workflow-specific limitation remains after final audit and visible UE5 inspection.
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- None for this workflow unless the specification changes.
