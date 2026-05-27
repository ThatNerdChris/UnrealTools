# UE5 Production Goal - Control Rig Workflows

## Requirements covered
- Tracks UE5 Control Rig workflows for the production-grade goal.
- Covers controls, hierarchy, naming, solve behavior, graph organization, pose tests, frame inspection, debug/data analysis, and runtime validation.

## Current status
- Current Control Rig focused gates passed in the real UE5 project.
- Evidence covers custom solve, target-bone solve, authored controls, modular rig metadata, validation, rendered observation, and clean crash audits.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Authored Control Rig assets:
- `/Game/CodexAutomationAuthoring/ControlRigSolve_20260527130119/CR_CustomSolve_20260527130119`
- `/Game/CodexAutomationAuthoring/ControlRigSolve_20260527130119/CR_CustomBoneSolve_20260527130119`
- `/Game/CodexAutomationAuthoring/ControlRigControls_20260527130315/CR_SourceFkControl_20260527130315`
- `/Game/CodexAutomationAuthoring/ControlRigModular_20260527130445/CR_ModularSource_20260527130445`

## Tests or commands run
- `rg --files`
- `rg -n "author-control-rig|Control Rig|control rig|rig graph|pose|debug|runtime|Observe|Validate" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigCustomSolve`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigControls`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigModular`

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

## Failures/blockers
- No current Control Rig workflow blocker.

## Remaining limitations
- No workflow-specific limitation remains after final audit and visible UE5 inspection.
- Historical crash backlog and UE5/UEFN scope boundaries are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- None for this workflow unless the specification changes.
