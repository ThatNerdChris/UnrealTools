# UE5 Production Goal - Visual QA Workflows

## Requirements covered
- Tracks visual QA evidence for the production-grade goal.
- Covers screenshots and generated evidence for visual code graphs, material graphs, Control Rig graphs, Niagara, mesh/skeleton/assets, and configurable frame capture where movement is required.

## Current status
- Current status is complete for the UE5-only production goal.
- The stricter direct actual-visual gate now passes for Niagara, with three useful 24fps scene-capture frames, two motion pairs, and visible bright pixels from a real `UNiagaraComponent`.
- Final visual QA includes a current visible UE5 inspection of 9/9 representative assets plus direct viewed PNG evidence in Codex for the viewport screenshot and Niagara particle frame.
- Current visual QA workflow has real-project rendered evidence across import, repair, skeletal, animation, widget, Control Rig, Niagara, material, and audio paths.
- Evidence includes commandlet observation bundles, live-editor observation bundles, audio playback probe, animation live preview frames, and clean crash audits.
- Current focused widget evidence includes live-editor FWidgetRenderer renders at 1280x720 and 1920x1080, three animation state renders, live controller navigation checks, and a clean crash audit after the fresh-validation retry fix.
- Latest supervised broad real-project suite passed with wrapper exit `0`, empty stderr, and a clean smoke crash audit. Its visual evidence now covers refreshed import, skeletal, widget, Control Rig, Niagara, and material paths.
- Final refreshed visible UE5 inspection passed after the latest broad suite, wrote a 1920x1080 viewport screenshot, closed opened asset editors, forced GC, and final crash status stayed clean after editor shutdown.
- Follow-up Niagara visual QA is now stricter: visible inspection fails rendered-but-empty Niagara summaries and passes the live-authored Niagara system only when native evidence proves emitter, renderer, material, spawn rate, fixed bounds, and no handle/object mismatch.
- Audit selectors were tightened so material validation evidence must match JSON domains (`materials`, `material_instances`, `material_functions`) rather than a broad text hit that could be satisfied by a Niagara renderer material reference.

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
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyWidgetAnimatedState`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised by `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NS_CodexSmoke --restart-editor --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260527125941/NS_LiveStateless_20260527125941 --restart-editor --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `Start-Sleep -Seconds 20; Get-Process | Where-Object { $_.ProcessName -like '*Unreal*' -or $_.ProcessName -like '*Crash*' -or $_.ProcessName -like '*dotnet*' } | Select-Object ProcessName,Id,Path`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`

## Screenshots/reports/evidence paths
- Texture visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163538-06527800f.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527163538-75f79ff89`.
- Static mesh visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170955-988c8319f.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170955-d457f1fd2`.
- Skeletal visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527171059-aa4da981a.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527171059-b3c25ed4a`.
- Animation live preview report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527164943-3a7699529.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527164943-2590849ce`.
- Widget live render report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165014-2529d5c46.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527165014-da40767de`.
- Current focused widget animated-state visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527185913-9e24dd39f.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527185913-5f5c5b4c9`; rendered views include `widget_umg_render` at 1280x720 and 1920x1080 plus start/mid/end `widget_animation_state_render` frames.
- Control Rig visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170213-bb6eea83c.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170342-ecd788d52.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170512-9c9539b5b.json`.
- Niagara visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527170017-a043d4464.json`; directory `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170017-5badaad8f`.
- Material visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165456-3cb92b58d.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165620-aa2c0c5e3.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165747-b85ee6e79.json`.
- Audio waveform/settings visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170721-760939e34.json`; live playback visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527170832-4ea18973a.json`.
- Previous visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527171356-ab2da1c3e.json` (`status: passed`, 7/7 loaded and opened).
- Previous visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527171356-ab2da1c3e\ue5-editor-viewport.png`.
- Clean crash audits include `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527125934.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130817.json`, and `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json`.
- Current focused widget crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527145843.json` (`status: passed`, baseline/current crash dump count `0`).
- Latest broad texture/format visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192439-bfed3f41c.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192553-118754c3c.json`.
- Latest broad mesh/USD/audio visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192714-d909bc178.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192845-ce83f5882.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527192945-9fbe6cd69.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193104-c41f108ca.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193216-24db24a24.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193327-641869ece.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193439-078d624d3.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193550-1dae65b28.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193703-139f05e71.json`.
- Latest broad skeletal/animation visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193818-a43d1b84b.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527193913-a6bd1df46.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194006-8647248fe.json`.
- Latest broad widget visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194037-9600831f0.json` (`status: observation_bundle_ready`, `visual_rendered_count: 5`).
- Latest broad Niagara and Control Rig visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527194125-5ce105b51.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527194219-16040917d.json`.
- Latest broad material visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194520-5336ba9d6.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194646-0293d5404.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194810-705e5c293.json`.
- Latest supervised broad suite crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, baseline/current crash dump count `0`).
- Negative empty Niagara visible-inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527212449-d15423b39.json` (`status: failed`, issue `ue5.inspect.niagara_native_visual_evidence_empty`).
- Positive non-empty Niagara visible-inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527212525-b7d6d31c5.json` (`status: passed`, native evidence rendered with emitter `1`, renderer `1`, material `1`, spawn rate `60`, fixed bounds valid).
- Positive native Niagara visual evidence image: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527212525-b7d6d31c5\_Game_CodexAutomationAuthoring_NiagaraLiveStateless_20260527125941_NS_LiveStateless_20260527125941_niagara_system_summary.png`.
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527212602-05e290037.json` (`status: passed`).
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527212602-72563b098.json` (`status: passed`, `ue5_visual_observation` passed and requires `niagara_non_empty_visual`).
- Superseding strict Niagara actual-visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260528004320-9da0f7b75.json` (`status: failed`, `niagara.actual_visual_failed`).
- Superseding strict Niagara actual-visual directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528004320-77ea3a9a8`.
- Non-gating scene-capture diagnostic image: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528004320-77ea3a9a8\_Game_CodexAutomationAuthoring_NiagaraActualVisual_20260527200359_NS_ActualVisual_20260527200359_niagara_scene_capture_static_mesh_control.png`.
- Failing strict Niagara frames: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528004320-77ea3a9a8\_Game_CodexAutomationAuthoring_NiagaraActualVisual_20260527200359_NS_ActualVisual_20260527200359_niagara_lit_preview_scene_frame_00.png`, `_01.png`, `_02.png`.
- Repeated passed strict Niagara actual-visual reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015207-8574dfc52.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015259-f8282bb43.json`, and `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015330-47297f60a.json`.
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`, `loadedAssetCount: 9`, `requestedAssetCount: 9`, `warningCount: 0`, `errorCount: 0`).
- Final visible UE5 viewport screenshot viewed in Codex: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.
- Final Niagara actual-visual frame viewed in Codex: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\_Game_CodexAutomationAuthoring_NiagaraBrightParticle_20260528015130_NS_BrightParticle_20260528015130_niagara_lit_preview_scene_frame_01.png` (`bright_pixel_count: 653`, `max_luma: 251`, `motion_from_previous_passed: true`).
- Final release production audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`, `production_ready: true`).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current visual QA blocker for the UE5-only production goal.
- Resolved blocker: Niagara direct particle frames were initially too dark under the strict actual-visual gate. The current bright Niagara asset now passes with reviewable PNG frames and quantified motion.

## Remaining limitations
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.
- Direct Niagara asset-editor visual proof is not used in the visible-bootstrap tool because it crashed UE 5.7 during final validation. The supported visual proof is now native non-empty Niagara evidence in `ue5-editor-inspect`, plus the dedicated Niagara observation bundle for review.

## Next actions
- No remaining visual QA workflow action for this UE5-only goal closeout.
