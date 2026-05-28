# UE5 Production Goal - Niagara Workflows

## Requirements covered
- Tracks UE5 Niagara workflows for the production-grade goal.
- Covers emitters, renderers, materials, bounds, timing, scalability, visual validation, and editor/runtime evidence.

## Current status
- Current status is complete for the UE5-only production goal.
- The strict direct actual-visual Niagara gate now passes repeatedly in the real UE5 project on `/Game/CodexAutomationAuthoring/NiagaraBrightParticle_20260528015130/NS_BrightParticle_20260528015130`.
- Three consecutive `ue5-editor-inspect` runs passed with 3 rendered frames, 3 useful frames, 2 motion pairs, nonzero particle counts, and direct `FAdvancedPreviewScene + transient UNiagaraComponent + USceneCaptureComponent2D` evidence.
- A final visible UE5 inspection loaded 9/9 representative assets, included the bright Niagara system, wrote a viewport screenshot, and recorded fresh native C++ Niagara actual-visual evidence.
- Current live Niagara stateless sprite workflow passed in the real UE5 project.
- Evidence includes live-editor authoring, live validation, commandlet fail-closed validation, live visual observation, plan/export readiness check, and clean crash audit.
- Latest supervised broad real-project suite also passed the Niagara smoke path with wrapper exit `0` and a clean smoke crash audit.
- Follow-up visible-bootstrap work is implemented and validated. Visible UE5 inspection now attaches native C++ Niagara visual evidence directly to the inspection report and fails closed unless the summary proves a non-empty emitter, renderer, material, spawn-rate, valid-bounds setup.
- The empty broad smoke asset `/Game/CodexAutomationAuthoring/NS_CodexSmoke` now fails visible inspection with `ue5.inspect.niagara_native_visual_evidence_empty`, while the live-authored non-empty stateless Niagara system passes visible inspection without using the crash-prone Niagara actor assignment or asset-editor opening path.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Source changed: `C:\Users\user\Desktop\UnrealTools\scripts\run-real-smoke.ps1`.
- Source changed: `C:\Users\user\Desktop\UnrealTools\unreal\CodexAssetAutomation\Source\CodexAssetAutomation\CodexAssetAutomation.Build.cs`.
- Source changed: `C:\Users\user\Desktop\UnrealTools\unreal\CodexAssetAutomation\Source\CodexAssetAutomation\Private\CodexAssetAutomationBPLibrary.cpp`.
- Authored Niagara system: `/Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260527125941/NS_LiveStateless_20260527125941`.
- Latest broad Niagara system: `/Game/CodexAutomationAuthoring/NS_CodexSmoke`.
- Current strict actual-visual Niagara system: `/Game/CodexAutomationAuthoring/NiagaraActualVisual_20260527200359/NS_ActualVisual_20260527200359`.
- Final strict actual-visual Niagara system: `/Game/CodexAutomationAuthoring/NiagaraBrightParticle_20260528015130/NS_BrightParticle_20260528015130`.

## Tests or commands run
- `rg --files`
- `rg -n "author-niagara|Niagara|emitter|renderer|bounds|scalability|LiveEditorValidate|LiveEditorObserve" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `rg -n "register_slate_post_tick_callback|main editor thread|work queue|Startup|Remote Execution|background CPU" .codexuefn\research\open-source-uefn-bridges-20260526\uefn-python-bridge .codexuefn\research\open-source-bridges\unreal-remote-execution .codexuefn\research\open-source-uefn-bridges-20260526\unreal-mcp`
- `rg -n "NiagaraEditorLibrary|FNiagaraEditorUtilities|AddEmitterToSystem|close asset editor|Niagara systems|renderers|compile" .codexuefn\research\open-source-bridges .codexuefn\research\open-source-uefn-bridges-20260526`
- `rg -n "FNiagaraEditorUtilities|AddEmitterToSystem|NiagaraEditorLibrary|MaterialEditingLibrary|register_slate_post_tick_callback|Remote Execution|execute_python|Niagara authoring|material" .codexuefn\research -g "*.md" -g "*.py" -g "*.cpp" -g "*.h"`
- `rg -n "RunStartupScripts|StartupScripts|ExecutePythonScript|bKeepPythonScriptAlive|SetKeepPythonScriptAlive" "C:\Program Files\Epic Games\UE_5.7\Engine\Plugins\Experimental\PythonScriptPlugin\Source" -g "*.cpp" -g "*.h"`
- `rg -n "SetAsset\(|SetAsset\s*\(" "C:\Program Files\Epic Games\UE_5.7\Engine\Plugins\FX\Niagara\Source\Niagara" -g "*.cpp" -g "*.h"`
- `rg -n "FNiagaraEditorUtilities::AddEmitterToSystem|AddEmitterToSystem" "C:\Program Files\Epic Games\UE_5.7\Engine\Plugins\FX\Niagara\Source\NiagaraEditor" -g "*.cpp" -g "*.h"`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NS_CodexSmoke --restart-editor --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260527125941/NS_LiveStateless_20260527125941 --restart-editor --timeout-seconds 900 --json`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised by `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet build C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- install-plugin`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- build-plugin`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- observe --asset /Game/CodexAutomationAuthoring/NiagaraActualVisual_20260527200359/NS_ActualVisual_20260527200359 --runtime editor --timeout-seconds 900 --json`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- author-niagara-system --path /Game/CodexAutomationAuthoring/NiagaraBrightParticle_20260528015130/NS_BrightParticle_20260528015130 --emitter-mode stateless-sprite --emitter-name CodexBrightSprite --renderer-material /Engine/EngineMaterials/DefaultParticle.DefaultParticle --replace-existing --runtime editor --json`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NiagaraBrightParticle_20260528015130/NS_BrightParticle_20260528015130 --restart-editor --timeout-seconds 900 --json`
- Repeated `ue5-editor-inspect` for the same bright Niagara asset three times; all three reports passed.
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`

## Screenshots/reports/evidence paths
- Live author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527165941-04f768642.json` (`status: completed`).
- Live validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527165953-efe16f152.json` (`status: passed`, `ready: true`).
- Commandlet validation boundary report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527170007-8abc8c13d.json` (`status: failed`, expected fail-closed commandlet boundary for this live-authored path).
- Live observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527170017-a043d4464.json` (`status: observation_bundle_ready`, `visual_status: rendered`, `visual_rendered_count: 1`).
- Visual evidence directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170017-5badaad8f`.
- Plan packet/report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260527170029-7a189dd76.json`.
- Clean crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527125934.json` (`status: passed`).
- Latest broad Niagara author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527194050-42b9c8e07.json` (`status: completed`).
- Latest broad Niagara validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527194058-68665caa5.json` (`status: passed`, `ready: true`).
- Latest broad Niagara observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527194125-5ce105b51.json` (`status: observation_bundle_ready`, `visual_rendered_count: 1`).
- Latest supervised broad suite crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, baseline/current crash dump count `0`).
- Negative empty visible-inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527212449-d15423b39.json` (`status: failed`, issue `ue5.inspect.niagara_native_visual_evidence_empty`, emitter/renderer/material/spawn counts all `0`, no crash).
- Positive non-empty visible-inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527212525-b7d6d31c5.json` (`status: passed`, native evidence rendered with emitter `1`, renderer `1`, material `1`, spawn parameter `1`, aggregate spawn rate `60`, valid fixed bounds, no mismatch).
- Positive visible native Niagara evidence image: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527212525-b7d6d31c5\_Game_CodexAutomationAuthoring_NiagaraLiveStateless_20260527125941_NS_LiveStateless_20260527125941_niagara_system_summary.png`.
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527212602-72563b098.json` (`status: passed`, `ue5_niagara_vfx` and `ue5_visual_observation` both require `niagara_non_empty_visual` evidence).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527212602-05e290037.json` (`status: passed`).
- Superseding strict actual-visual observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260528004320-9da0f7b75.json` (`status: failed`, issue `niagara.actual_visual_failed`).
- Superseding strict actual-visual observation directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528004320-77ea3a9a8`.
- Non-gating static-mesh scene-capture diagnostic: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528004320-77ea3a9a8\_Game_CodexAutomationAuthoring_NiagaraActualVisual_20260527200359_NS_ActualVisual_20260527200359_niagara_scene_capture_static_mesh_control.png` (`bright_pixel_count: 14749`, `max_luma: 174`, `visible: true`).
- Failing Niagara actual-visual frames: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528004320-77ea3a9a8\_Game_CodexAutomationAuthoring_NiagaraActualVisual_20260527200359_NS_ActualVisual_20260527200359_niagara_lit_preview_scene_frame_00.png`, `_01.png`, `_02.png` (`total_particle_count: 15/15/19`, `bright_pixel_count: 0`, `max_luma: 12`, `motion_pair_count: 2`, `useful_frame: false`).
- Bright Niagara author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260528015137-49f9b343e.json` (`status: completed`).
- Bright Niagara live validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260528015149-37a0bdc30.json` (`status: passed`, domain `niagara_vfx`).
- Repeated actual-visual inspection reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015207-8574dfc52.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015259-f8282bb43.json`, and `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015330-47297f60a.json` (`status: passed`, `actual_visual.status: checked`, 3 useful frames, 2 motion pairs).
- Live observe report with actual visual frames: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260528015412-758bc0718.json` (`status: observation_bundle_ready`).
- Final visible inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`, 9/9 assets loaded, native Niagara actual visual rendered).
- Final visible viewport screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.
- Final Niagara frame viewed in Codex: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\_Game_CodexAutomationAuthoring_NiagaraBrightParticle_20260528015130_NS_BrightParticle_20260528015130_niagara_lit_preview_scene_frame_01.png` (`bright_pixel_count: 653`, `max_luma: 251`, `motion_from_previous_passed: true`).
- Final release production audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`, `production_ready: true`, material selectors tightened to domain filters, latest Niagara visual evidence resolved to `Ue5EditorInspect-20260528020114-b0db75778.json`).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current Niagara blocker for the UE5-only production goal.
- Resolved blocker: strict Niagara actual visual evidence was initially not production-ready because particles were too dark. The production-visible stateless sprite system now uses an explicit renderer material and passes the bright-pixel, useful-frame, and 24fps motion gates repeatedly.
- Resolved crash regression: an intermediate LDR render-target readback attempted float16 pixel readback and crashed D3D11. The renderer now only calls float16 readback for `PF_FloatRGBA`; the following bright Niagara inspections and crash-status checks passed.
- Commandlet validation for non-empty/live-authored Niagara remains intentionally fail-closed; live editor runtime is the supported production path.
- Resolved visible-bootstrap blocker: direct Niagara preview actor assignment and direct Niagara asset-editor opening were the crash sources. The supported visible-bootstrap path is now native Niagara summary/image evidence within visible inspection, using the existing C++ bridge that reads emitter handles, renderers, materials, spawn rate, and bounds.

## Remaining limitations
- Niagara direct actual-visual proof is complete for the supported stateless sprite production path and is backed by repeated reports.
- UE 5.7 live-editor runtime requirements for non-empty Niagara authoring are tracked in `00-overall-audit-and-plan.md`.
- UE 5.7 visible-bootstrap native limitation: direct `NiagaraActor.SetAsset` preview and Niagara asset-editor opening are avoided because they produced access violations during final validation. This is no longer a proof gap because visible inspection now records non-empty native Niagara evidence and the dedicated observation bundle remains available for review.

## Next actions
- No remaining Niagara workflow action for this UE5-only goal closeout.
