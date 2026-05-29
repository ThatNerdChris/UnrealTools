# UE 5.7 Material Function Runtime Boundary

Status: live-editor authoring, live-editor reload validation, and direct host export into the configured UEFN Content directory are production-capable. Commandlet material-function graph validation is unavailable/blocked in UE 5.7 and remains a diagnostic blind spot. UEFN verification now uses the tiered boundary in `docs/uefn-publish-validation-boundary.md`: host staging integrity is separate from platform-aligned UEFN visibility, and Python `load_asset` remains unclaimed unless a current optional remote report proves it.

## Capability

The live UE editor runtime can create and inspect real `UMaterialFunction`, `UMaterialFunctionMaterialLayer`, and `UMaterialFunctionMaterialLayerBlend` assets with graph nodes, function inputs, function outputs, and parameters. A separate live `UnrealEditor.exe` validation process can reload the generated source asset and see the same non-empty graph.

The earlier production gate incorrectly required a separate `UnrealEditor-Cmd.exe` validation process to inspect the material-function graph. That gate is invalid for UE 5.7 material functions: the commandlet reports an empty graph even for Epic's stock `/Engine/ArtTools/RenderToTexture/MaterialFunctions/CheckerPattern.CheckerPattern` asset. The CLI now requires `author-material-function --runtime editor` and follows it with separate live-editor validation. Commandlet validation is retained only as a negative diagnostic proving the runtime blind spot, with `unknown_is_pass = false`.

## Latest Reproduction

Command:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyMaterialFunctionGate
```

The focused regression builds the CLI, runs the real UE capability commandlet, launches the live UE editor material-function authoring path, validates the saved function in a separate live editor process, validates a stock engine material function through the commandlet to prove the commandlet blind spot, and writes a crash audit.

Live authoring evidence:

- Report: `.codexuefn/reports/LiveEditorAuthor-20260524193129-58f729a48.json`
- Runtime: `live_unreal_editor_cpp_bridge`
- Saved package: `/Game/CodexAutomationAuthoring/MaterialFunctionReloadGate_20260524153128/MF_CodexTint_20260524153128`
- Graph after authoring: `node_count = 6`, `edge_count = 5`, `function_input_count = 1`, `function_output_count = 1`, `parameter_count = 2`, `inner_object_count = 10`

Live editor validation evidence:

- Report: `.codexuefn/reports/LiveEditorValidate-20260524193141-d49e370f3.json`
- Runtime: `live_unreal_editor_python`
- Status: `passed`
- `unknown_is_pass = false`
- Graph: `node_count = 6`, `edge_count = 5`, `function_input_count = 1`, `function_output_count = 1`

Commandlet blind-spot evidence:

- Asset: `/Engine/ArtTools/RenderToTexture/MaterialFunctions/CheckerPattern.CheckerPattern`
- Report: `.codexuefn/reports/Validate-20260524193153-d2f1b849c.json`
- Log: `.codexuefn/logs/UnrealEditor-Cmd-20260524193153-1ae6d7e33944432ab4a56a7e1d2f9a33.log`
- Engine: `5.7.4-51494982+++UE5+Release-5.7`
- Status: `failed`
- `unknown_is_pass = false`
- Issues: `material_function.validation_status`, `material_function.graph_empty`, `material_function.output_missing`
- Commandlet graph: `node_count = 0`, `edge_count = 0`, `function_input_count = 0`, `function_output_count = 0`, `inner_object_count = 4`

The commandlet itself did not crash; the log ended cleanly and wrote the failed validation report. Because the failing asset is a stock engine material function, the failure is evidence that commandlet graph extraction is the wrong runtime gate for this domain, not proof that the generated function failed to persist for live editor workflows.

Direct UEFN host-export evidence:

- Authored asset: `/Game/CodexAutomationAuthoring/MaterialFunctionExport_20260524153945/MF_CodexTint_20260524153945`
- Live author report: `.codexuefn/reports/LiveEditorAuthor-20260524193946-3e20384ee.json`
- Fresh live validation reports: `.codexuefn/reports/LiveEditorValidate-20260524193958-40ffb4d89.json` and `.codexuefn/reports/LiveEditorValidate-20260524194024-6511e9f44.json`
- Plan packet: `.codexuefn/packets/20260524194016-d47d3f49a.json`
- Plan status: `ready_for_approval`
- Live override accepted commandlet issue codes: `material_function.validation_status`, `material_function.graph_empty`, `material_function.output_missing`
- Export report: `.codexuefn/reports/ExecuteExport-20260524194016-d47d3f49a.json`
- UEFN destination: `C:/Users/user/Documents/Fortnite Projects/UEFN_Test_Here/Content/CodexAutomationAuthoring/MaterialFunctionExport_20260524153945/MF_CodexTint_20260524153945.uasset`
- Post-export host evidence: `exists=true`, `inside_uefn_content=true`, size `6242`, SHA-256 `10992d1d3b6aebbd78bce8aef32fb7fc9fcfc871809f3c5c602cc61adfd14ee7`
- UEFN verifier report: `.codexuefn/reports/VerifyUefn-20260524194115-b677488aa.json`
- Host preflight in verifier: size and SHA-256 matched the export report.
- Historical pending/status reports: `.codexuefn/reports/VerifyUefnPendingStatus-20260524194303-bacc2a35e.json`, `.codexuefn/reports/PrepareUefnBridge-20260525005548-bc8bf587f.json`, `.codexuefn/reports/UefnReadiness-20260525005549-50cb90f6a.json`, `.codexuefn/reports/RealSmokeCrashAudit-20260524205540.json`, and `.codexuefn/reports/VerifyUefnPendingStatus-20260525005550-695f4575f.json`

The older bridge verifier remains failed, correctly, and is retained only as diagnostic history. The current claim is Tier 1 host staging integrity: the `.uasset` exists under the configured UEFN Content directory and matches recorded size/SHA-256 evidence. Any stronger UEFN visibility claim requires a current Tier 2 reflection, Asset Registry, or CmdLink Asset Registry report.

Capability evidence after this gate:

- Capability report: `.codexuefn/reports/Capability-20260524194657-0248df976.json`
- Top-level `material_function_authoring = true`
- Top-level `material_function_authoring_commandlet = false`
- Top-level `material_function_authoring_live_editor = true`
- Older capability reports may still show `material_function_export_ready = false` because they were written against the former UEFN-ingestion gate.
- Current production interpretation: direct host export to UEFN Content is Tier 1 staging-ready after live-editor validation and `uefn-export-audit` evidence; UEFN visibility is a separate Tier 2 `verify-uefn` reflection, Asset Registry, or CmdLink Asset Registry gate.
- Nested `live_editor_material_function_authoring = true`
- Nested `live_editor_material_function_fresh_reload_validation = true`
- Nested `commandlet_material_function_graph_validation = false`
- Nested `material_function_fresh_commandlet_reload_persistence = false`

Crash-safety evidence for the focused regression:

- Crash audit: `.codexuefn/reports/RealSmokeCrashAudit-20260524153121.json`
- Crash status before the run: `.codexuefn/reports/CrashStatus-20260524192046-0b6dc0f67.json`
- Result: baseline/current real crash dump counts remained `25`, with zero new or changed real UE/UEFN crash dump directories.

## What Was Attempted

- Created material functions through `UMaterialFunctionFactoryNew`, `UMaterialFunctionMaterialLayerFactory`, and `UMaterialFunctionMaterialLayerBlendFactory`.
- Created graph expressions with public UE editor APIs and function expression collections.
- Added `UMaterialExpressionFunctionInput`, `UMaterialExpressionFunctionOutput`, parameter expressions, multiply expressions, and material-attributes layer/blend graphs.
- Called material-function update/layout/editor lifecycle APIs, marked assets/packages dirty, and saved through the regular package path.
- Investigated UE 5.7 source for `UMaterialFunction`, `UMaterialFunctionEditorOnlyData`, optional editor-only data, deprecated expression-array migration, `SAVE_Optional`, and cook/package-writer optional realms.
- Checked whether the deprecated expression arrays could be mirrored. In UE 5.7 they are private/non-reflected, so this is not available through a safe plugin path.
- Studied open-source UE AI-agent/MCP projects. The closest concrete implementation was `ChiR24/Unreal_mcp`, which uses a live editor bridge, `UMaterialFunctionFactoryNew`, editor-only expression collections, and an editor-safe package save sequence.
- Adapted that editor-safe save sequence here: `UPackageTools::SavePackagesForObjects`, `FEditorFileUtils::PromptForCheckoutAndSave`, `UEditorLoadingAndSavingUtils::SavePackages`, `GEditor->SavePackage`, then raw `UPackage::SavePackage` fallback.
- Rebuilt and installed the plugin, authored a fresh material function in the live editor, validated it in a separate live editor process, then tested stock Epic material-function commandlet extraction to determine whether the commandlet was a valid gate.

## Current Reason

UE 5.7 material function graphs are stored in optional/editor-only data under `UMaterialFunctionEditorOnlyData` and material-expression objects. The live editor runtime sees generated and stock material-function graphs and can validate generated functions after a fresh live editor launch. The commandlet runtime does not expose that graph data reliably; it returns empty graph data for the stock `CheckerPattern` engine function.

`SAVE_Optional` appears tied to cook/package-writer optional realms rather than ordinary source `.uasset` saves, but the current evidence no longer supports treating commandlet optional-data visibility as the production persistence gate for material functions. The supported gate is live editor authoring plus separate live editor validation.

## Safe Behavior

- `material_function_authoring`, `material_layer_function_authoring`, and `material_layer_blend_function_authoring` are reported as supported through the live editor runtime.
- `material_function_authoring_commandlet` and `commandlet_material_function_graph_validation` are reported as `false`.
- `live_editor_material_function_authoring` and `live_editor_material_function_fresh_reload_validation` are reported as `true`.
- Older `material_function_export_ready` fields can be `false` when they include the retired Python-ingestion requirement. Host export readiness means Tier 1 staging integrity after live-editor validation plus `uefn-export-audit` evidence.
- Commandlet validators fail `material_function.graph_empty` and `material_function.output_missing`; unknown does not become pass.
- `plan --runtime editor` uses live-editor validation for generated material functions and records the commandlet blind spot as explicit override evidence. Post-export staging integrity is proven with `uefn-export-audit`; registered/visible UEFN evidence requires a separate Tier 2 verifier.

## Manual Or Future Work

- Run `verify-uefn --runtime reflection`, `asset-registry`, or `cmdlink-asset-registry` when the claim needs UEFN-visible package evidence. Optional Python remote load evidence is only valid when an already-open UEFN editor advertises a remote-execution node.
- Test whether a fully interactive Material Function Editor UI save changes commandlet visibility; this is diagnostic only and should not replace the live-editor gate unless it changes stock-engine behavior too.
- Investigate an engine-side, source-package equivalent of optional realm serialization if Epic exposes one for non-cook editor saves in a future UE version.
- Keep using manually authored material functions as dependencies only after they pass live-editor validation, with commandlet material-function graph failures documented as runtime blind spots rather than silent passes.
- Prefer production base material and material-instance workflows for generated materials; those are separately tested with live-editor validation, commandlet baselines, export packets, and UEFN host preflight.
