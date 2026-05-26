# materials

## Scope
Inspect, repair, validate, and export base material assets.

## Non-goals
Do not rely on visual preview alone or assume shader compile success when commandlet APIs report unknown.

## Required tools
Use material graph extraction, used texture lists, material domain, compile status where available, shader analysis, dependency closure, and UE logs.

## Required observations
Preview material on representative mesh, inspect graph, texture inputs, blend mode, shading model, opacity, WPO, and before/after renders. For live-authored UE 5.7 materials, use `observe --runtime editor` to render `material_graph_summary`, `material_preview_thumbnail`, `material_preview_scene_render`, and material-instance comparison evidence from the real editor graph, UE thumbnail renderer, and `FMaterialThumbnailScene + FSceneViewFamily`.

## Required measurements
Graph node/edge counts, connected material inputs, used textures, compile errors, texture sample estimates, material domain, blend/shading settings, dependency packages.

## Validators
Compile errors block export. Unknown compile status is waiver-required unless another deterministic compile proof exists.

## Repair loop
Fix graph errors, reconnect required inputs, normalize texture settings, reduce costly features, save, compile, rerun validation, and compare dependencies.

## Tested authoring runtime
As of 2026-05-24 on UE 5.7.4, base material creation/editing is production-capable only through the live UE editor runtime:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Asset --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Asset --base-color-texture /Game/Path/T_BaseColor --normal-texture /Game/Path/T_Normal --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Translucent --emissive-color 0.2,0.7,1,1 --opacity 0.55 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Masked --emissive-color 0,0.2,0.05,1 --opacity-mask 0.6 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_OrmWpo --orm-texture /Game/Path/T_ORM --world-position-offset 0,0,0.02 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- plan --asset /Game/Path/M_Asset --runtime editor
```

Commandlet-created base material graphs still do not survive a fresh commandlet reload and must fail with `material.graph_empty`. For live-authored materials, require the fresh live-editor validation report to show `status=passed`, `unknown_is_pass=false`, connected inputs, blend mode, and no errors/waivers. Tested graph coverage includes BaseColor/Roughness/Metallic parameters, `BaseColorTexture` sampling multiplied by the BaseColor parameter, `NormalTexture` sampling connected to Normal after the normal texture is repaired to normal-map settings, `OrmTexture` sampling split into AmbientOcclusion/Roughness/Metallic after mask-texture repair, `EmissiveColor`, translucent `Opacity`, masked `OpacityMask`, `WorldPositionOffset`, and persisted blend-mode reporting. Export planning must use `plan --runtime editor` so the packet records the commandlet baseline and the live-editor validation override. Observation of live-authored material graphs must use `observe --runtime editor`; commandlet graph observation is not sufficient for this UE 5.7 runtime split. See `docs/material-authoring-ue57-commandlet-blocker.md`.

Capability reports are runtime-scoped. Latest commandlet capability `.codexuefn/reports/Capability-20260524194657-0248df976.json` reports `material_authoring=true`, `material_authoring_commandlet=false`, `material_authoring_live_editor=true`, `material_function_authoring=true`, and `material_function_export_ready=false`; its material-function status text records that direct host export to UEFN Content is proven and in-UEFN ingestion remains pending.

Material functions, material layer functions, and material layer blend functions are authorable through the live editor runtime and require separate live-editor validation reload. Do not use commandlet graph validation as the production gate for material functions in UE 5.7: commandlet validation reports empty graphs even for Epic's stock `/Engine/ArtTools/RenderToTexture/MaterialFunctions/CheckerPattern.CheckerPattern`. Generated material functions now have direct host export evidence into UEFN Content, but are still not marked export-ready until in-UEFN Python ingestion verification loads that package type. See `docs/material-function-authoring-ue57-blocker.md`.

## UEFN compatibility notes
UEFN may reject unsupported material features even when UE compiles. Treat post-export `verify-uefn --runtime auto` project ingestion as a hard gate; publishing remains out of scope.

## Switch/current-gen practices
Avoid excessive samples, complex translucency, costly WPO, and unnecessary high-res dependencies. Preserve material identity where it matters.

## LLM strengths
GPT can interpret graph intent and suggest simplifications.

## LLM weaknesses
It cannot prove shader status without compiler/log evidence.

## Failure modes
Silent shader failure, missing textures, bad color space, unsupported features, wrong material domain, and hidden expensive paths.

## Approval requirements
Base material export needs live-editor compile/graph evidence or an explicit waiver, texture dependencies, conflict review, and an approved packet.

## Logs and regression tests
Keep compile logs, graph report, live validation JSON, commandlet baseline, packet, export report, and UEFN bridge result. Regression test material and dependent mesh export with `scripts/run-real-smoke.ps1 -IncludeLiveMaterialAuthoring`.

Latest texture-material evidence: `.codexuefn/reports/LiveEditorValidate-20260524085839-d5e9a6a73.json` and `.codexuefn/reports/LiveEditorObserve-20260524085912-60b3ff603.json` passed with BaseColor and Normal texture samples after normal-map repair, and rendered graph, material thumbnail, preview-scene, override, and parent-vs-instance comparison PNGs. Latest advanced-material evidence: `.codexuefn/reports/LiveEditorValidate-20260524090002-e48bdd4b1.json` and `.codexuefn/reports/LiveEditorObserve-20260524090042-8a933d1cc.json` passed with translucent emissive opacity and rendered the same five material visual kinds. Latest ORM/WPO evidence: `.codexuefn/reports/LiveEditorValidate-20260524090135-783b27530.json` and `.codexuefn/reports/LiveEditorObserve-20260524090209-4eda5c9c4.json` passed with `TC_Masks` texture dependency, connected AmbientOcclusion/Roughness/Metallic and WorldPositionOffset, and rendered the same five material visual kinds. Crash-regression evidence `.codexuefn/reports/LiveEditorObserve-20260524115743-80b56b7db.json` re-ran the ORM/WPO observation with 5 rendered visuals, 0 failed visuals, no fatal/assert markers in `.codexuefn/logs/UnrealEditor-20260524115743-f1fcf80f51d0480ba28cd4fc86945af7.log`, and no new UE crash folder after the earlier preview-scene renderer assert. The preview-scene visuals are produced through `FMaterialThumbnailScene + FSceneViewFamily`; the smoke script requires `material_preview_scene_render`, checks its renderer, 768x768 dimensions, preview material path, and nonblank visible pixels, and fails if a UE crash folder changes during regression. Parent material thumbnails use a transient `UMaterialInstanceConstant` proxy because raw `UMaterial` has no direct thumbnail renderer in this UE 5.7 runtime. The self-contained regression path is `scripts/run-real-smoke.ps1 -IncludeLiveMaterialAuthoring`.

Latest material-function runtime evidence comes from the focused real smoke gate `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyMaterialFunctionGate`: `.codexuefn/reports/LiveEditorAuthor-20260524193129-58f729a48.json` and `.codexuefn/reports/LiveEditorValidate-20260524193141-d49e370f3.json` show a real generated live-editor graph with 6 nodes, 5 edges, 1 input, and 1 output after a fresh live editor validation launch; `.codexuefn/reports/Validate-20260524193153-d2f1b849c.json` shows the stock engine `CheckerPattern` material function also returns 0 commandlet nodes and fails `material_function.graph_empty` plus `material_function.output_missing`. Latest direct host export evidence is packet `.codexuefn/packets/20260524194016-d47d3f49a.json`, export report `.codexuefn/reports/ExecuteExport-20260524194016-d47d3f49a.json`, and UEFN verifier `.codexuefn/reports/VerifyUefn-20260524194115-b677488aa.json`, which confirms the generated material-function `.uasset` exists under UEFN Content with size `6242` and SHA-256 `10992d1d3b6aebbd78bce8aef32fb7fc9fcfc871809f3c5c602cc61adfd14ee7`. Crash status `.codexuefn/reports/CrashStatus-20260524194657-3c4724ecd.json` confirms the export/verify/capability run created no newer real UE/UEFN crash dump.
Generated-reflection verifier `.codexuefn/reports/VerifyUefn-20260525144342-6ffc1f730.json` proves UEFN's current-session Verse snapshot can reflect material and texture packages by exact object path, including snapshot-backed class inference when packet dependency metadata is missing. Material-function packages are still not exposed by current Verse reflection, so material-function UEFN ingestion remains non-passing until the Python bridge can run package load checks.

## Edge cases
Commandlet-authored graphs can look valid in memory but reload empty. Raw `UMaterial` thumbnail rendering may require a transient material-instance proxy. Material-function commandlet graph extraction is a documented UE 5.7 runtime blind spot; use live editor authoring plus separate live editor validation. Generated functions may be planned/exported with `--runtime editor` only when the packet records the accepted commandlet blind-spot override; do not call them export-ready until UEFN Python loads them inside the target project.

## Examples
Use `author-material --runtime editor` for a base material, then `validate --runtime editor`, `observe --runtime editor`, and `plan --runtime editor`. For a normal-textured material, repair and validate the normal texture first; for an ORM material, repair the mask texture before authoring the graph.

## Stop rules
Stop if compile status is failed or unknown without waiver, or if UEFN feature support is unverified.
