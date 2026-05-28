# UE5 Production Goal - Material Creation Editing

## Requirements covered
- Tracks UE5 material creation and editing workflows for the production-grade goal.
- Covers material graph organization, compile status, preview, visual graph inspection, and production quality evidence.

## Current status
- Current live-editor material workflow passed in the real UE5 project.
- Evidence covers textured material, material instances, translucent/emissive/opacity material, ORM/WPO material, material function reload gate, live validation, rendered graph/preview observations, plan checks, and clean crash audit.
- Current supervised broad retry run passed with exit `0`, empty stderr, and fresh live material/function evidence under `LiveMaterialSmoke_20260527152431`.
- Final visible inspection loaded the ORM/WPO material instance and material function reload gate asset, opened the safe material editors, closed editors before shutdown, and final audit passed the material row.
- Follow-up research confirms the current material/material-function boundary is the correct production path: mature UE automation projects solve complex material graph/function work through the initialized editor, native plugin handlers, or Python remote execution, not by pretending commandlets cover the graph-heavy authoring surface.
- Final audit selectors were tightened to require material JSON domains (`materials`, `material_instances`, `material_functions`) so Niagara renderer-material references cannot satisfy material validation evidence.
- Latest final visible inspection loaded and opened the material, material instance, and material function examples with 0 warnings and 0 errors.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Authored material assets under `/Game/CodexAutomationAuthoring/LiveMaterialSmoke_20260527123419`.
- Authored material function under `/Game/CodexAutomationAuthoring/MaterialFunctionReloadGate_20260527123419`.

## Tests or commands run
- `rg --files`
- `rg -n "author-production-material|author-material|material function|material instance|LiveEditorValidate|LiveEditorObserve|graph layout|compile" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `rg -n "FNiagaraEditorUtilities|AddEmitterToSystem|NiagaraEditorLibrary|MaterialEditingLibrary|register_slate_post_tick_callback|Remote Execution|execute_python|Niagara authoring|material" .codexuefn\research -g "*.md" -g "*.py" -g "*.cpp" -g "*.h"`
- Reviewed Epic UE 5.7 Python editor scripting docs, Niagara editor docs, and local UE 5.7 Niagara/editor source paths used by the current bridge.
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised retry log `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`, exit file `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.exit` (`0`).
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet build C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`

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
- Current supervised broad textured material author/validate/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194407-04ab25f26.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194420-68ef29168.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194433-860b0a86e.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194445-7ac0a8115.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194520-5336ba9d6.json`.
- Current supervised broad translucent/emissive material author/validate/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194533-61216c607.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194545-b9c3ac887.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194559-75b79b80f.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194611-3f39e82a6.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194646-0293d5404.json`.
- Current supervised broad ORM/WPO material author/validate/observe: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194659-0484deda9.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194711-0c053e8e2.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194724-c4e26421a.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194736-8e599cf29.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527194810-705e5c293.json` (`visual_rendered_count: 5`).
- Current supervised broad material function live author/validate and expected commandlet boundary: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527194824-ff92d2da4.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527194836-04057cbc4.json` (`status: passed`), `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527194849-c113cb707.json` (`status: failed` as expected for commandlet boundary).
- Current supervised broad crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, current crash dump count `0`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203326-841edfaaf.json` (`status: passed`; material instance preview actor spawned, material function opened).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527203326-841edfaaf\ue5-editor-viewport.png`.
- Research references checked: local `Unreal_mcp` material authoring handlers support `create_material_function`, `use_material_function`, and `compile_material`; `UnrealMCPBridge` exposes UE Python plus C++ wrapper libraries; Epic docs state Python editor scripting is for editor/pipeline automation and commandlet execution has a separate headless path.
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527212602-72563b098.json` (`status: passed`, `ue5_materials_instances_functions` passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527212602-05e290037.json` (`status: passed`).
- Final release production audit after selector tightening and final visible inspection: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`; material evidence resolves to `LiveEditorValidate-20260527194711-0c053e8e2.json`, `LiveEditorValidate-20260527194757-d632abbae.json`, and `LiveEditorValidate-20260527194836-04057cbc4.json`).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`; loaded `/Game/CodexAutomationAuthoring/LiveMaterialSmoke_20260527152431/M_CodexOrmWpo_20260527152431`, `/Game/CodexAutomationAuthoring/LiveMaterialSmoke_20260527152431/MI_CodexOrmWpo_20260527152431`, and `/Game/CodexAutomationAuthoring/MaterialFunctionReloadGate_20260527152431/MF_CodexTint_20260527152431`).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260528020114-b0db75778\ue5-editor-viewport.png`.

## Failures/blockers
- No current material workflow blocker.
- UE 5.7 commandlet material/function graph limitations remain handled by fail-closed routing to live-editor runtime for complex authoring.

## Remaining limitations
- UE 5.7 live-editor runtime requirements for complex material/function authoring are tracked in `00-overall-audit-and-plan.md`.

## Next actions
- No remaining material workflow action for this UE5-only goal closeout.
