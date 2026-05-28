# UE5 Production Goal - Control Rig Workflows

## Requirements covered
- Tracks UE5 Control Rig workflows for the production-grade goal.
- Covers controls, hierarchy, naming, solve behavior, graph organization, pose tests, frame inspection, debug/data analysis, and runtime validation.

## Current status
- Current Control Rig focused gates passed in the real UE5 project.
- Evidence covers custom solve, target-bone solve, authored controls, modular rig metadata, validation, rendered observation, and clean crash audits.
- Latest supervised broad real-project suite also passed the Control Rig smoke path with wrapper exit `0` and a clean smoke crash audit.
- Final refreshed cross-workflow audit and visible UE5 inspection passed after the latest broad suite.
- Latest final visible inspection passed again with `/Game/CodexAutomationAuthoring/ControlRigModular_20260527130445/CR_ModularSource_20260527130445` loaded and safely opened.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Authored Control Rig assets:
- `/Game/CodexAutomationAuthoring/ControlRigSolve_20260527130119/CR_CustomSolve_20260527130119`
- `/Game/CodexAutomationAuthoring/ControlRigSolve_20260527130119/CR_CustomBoneSolve_20260527130119`
- `/Game/CodexAutomationAuthoring/ControlRigControls_20260527130315/CR_SourceFkControl_20260527130315`
- `/Game/CodexAutomationAuthoring/ControlRigModular_20260527130445/CR_ModularSource_20260527130445`
- Latest broad Control Rig asset: `/Game/CodexAutomationAuthoring/CR_CodexSmoke`.

## Tests or commands run
- `rg --files`
- `rg -n "author-control-rig|Control Rig|control rig|rig graph|pose|debug|runtime|Observe|Validate" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigCustomSolve`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigControls`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigModular`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised by `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`

## Screenshots/reports/evidence paths
- Custom root solve author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527170127-c9df8ed73.json` (`status: completed`).
- Custom bone solve author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527170145-ea1001d4a.json` (`status: completed`).
- Custom solve validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527170203-04547ee34.json` (`status: passed`, `ready: true`).
- Custom solve observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170213-bb6eea83c.json` (`status: observation_bundle_ready`, `visual_rendered_count: 8`).
- Controls author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527170323-b8dae6abf.json` (`status: completed`).
- Controls validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527170332-e8b794467.json` (`status: passed`, `ready: true`).
- Controls observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170342-ecd788d52.json` (`status: observation_bundle_ready`, `visual_rendered_count: 4`).
- Modular author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527170453-b21b4c8ff.json` (`status: completed`).
- Modular validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527170502-b3ce46d10.json` (`status: passed`, `ready: true`).
- Modular observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527170512-9c9539b5b.json` (`status: observation_bundle_ready`, `visual_rendered_count: 4`).
- Visual evidence directories:
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170213-3695078e4`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170342-fa9ba5fa8`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527170512-8033cea30`
- Clean crash audits:
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130113.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130308.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130437.json`
- Latest broad Control Rig author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527194107-a014b3089.json` (`status: completed`).
- Latest broad Control Rig validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527194116-e167b2bca.json` (`status: passed`, `ready: true`).
- Latest broad Control Rig observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527194219-16040917d.json` (`status: observation_bundle_ready`, `visual_rendered_count: 4`).
- Latest supervised broad suite crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, baseline/current crash dump count `0`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203326-841edfaaf.json` (`status: passed`; `CR_CodexSmoke` loaded and safe asset editor opened).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527203326-841edfaaf\ue5-editor-viewport.png`.
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527203430-a6cd821ca.json` (`status: passed`, `ue5_control_rig` passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203435-a720c7ec6.json` (`status: passed`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`; Control Rig asset loaded and opened safely).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.
- Final release production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`, `ue5_control_rig` passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current Control Rig workflow blocker.

## Remaining limitations
- No workflow-specific blocker remains.
- Final refreshed audit and visible UE5 inspection include this latest broad-suite evidence.
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- No remaining Control Rig workflow action for this UE5-only goal closeout.
