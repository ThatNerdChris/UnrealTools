# UE5 Production Goal - Material Creation Editing

## Requirements covered
- Tracks UE5 material creation and editing workflows for the production-grade goal.
- Covers material graph organization, compile status, preview, visual graph inspection, and production quality evidence.

## Current status
- Current live-editor material workflow passed in the real UE5 project.
- Evidence covers textured material, material instances, translucent/emissive/opacity material, ORM/WPO material, material function reload gate, live validation, rendered graph/preview observations, plan checks, and clean crash audit.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Authored material assets under `/Game/CodexAutomationAuthoring/LiveMaterialSmoke_20260527123419`.
- Authored material function under `/Game/CodexAutomationAuthoring/MaterialFunctionReloadGate_20260527123419`.

## Tests or commands run
- `rg --files`
- `rg -n "author-production-material|author-material|material function|material instance|LiveEditorValidate|LiveEditorObserve|graph layout|compile" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate`

## Screenshots/reports/evidence paths
- Live authoring report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527162935-5d5c4e4b6.json` (`status: completed`, runtime `live_unreal_editor_cpp_bridge`).
- Live validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527162948-4b195cd4b.json` (`status: passed`, `ready: true`, `error_count: 0`).
- Clean smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122924.json` (`status: passed`).
- The authoring report records a saved material graph with 6 nodes and 6 edges, including vector/scalar parameters, texture sample parameters, multiply, BaseColor/Metallic/Roughness/Normal connections.
- Current textured material author/validate reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527165345-7b4cb3ddc.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527165357-0eaf0b734.json`.
- Current textured material instance author/validate/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527165411-cd0a478ee.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527165423-f54406605.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165456-3cb92b58d.json` (`visual_rendered_count: 5`).
- Current translucent material author/validate/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527165510-ea2e45d33.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527165522-960b6b3af.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165620-aa2c0c5e3.json` (`visual_rendered_count: 5`).
- Current ORM/WPO material author/validate/observe reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527165633-848b98b28.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527165646-0b2057147.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527165747-b85ee6e79.json` (`visual_rendered_count: 5`).
- Current material function author/validation reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527165759-839b4d043.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527165811-10666b65c.json`.
- Current material visual directories:
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527165456-8622958bf`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527165620-09e176fce`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527165747-3e414754e`
- Broad smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json` (`status: passed`).

## Failures/blockers
- No current material workflow blocker.
- UE 5.7 commandlet material/function graph limitations remain handled by fail-closed routing to live-editor runtime for complex authoring.

## Remaining limitations
- No workflow-specific limitation remains after final audit and visible UE5 inspection.
- UE 5.7 live-editor runtime requirements for complex material/function authoring are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- None for this workflow unless the specification changes.
