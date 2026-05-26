# material_instances

## Scope
Inspect, repair, validate, and export material instances.

## Non-goals
Do not treat the instance as independent from its parent material or texture dependencies.

## Required tools
Use material instance report, parent material validation, parameter inspection where available, used texture list, and dependency closure.

## Required observations
Preview on representative mesh, compare against parent, inspect overridden scalar/vector/texture parameters, and check before/after renders. For live-authored UE 5.7 instances, use `observe --runtime editor` to render parent `material_graph_summary`, `material_preview_thumbnail`, `material_preview_scene_render`, `material_instance_parameter_summary`, and `material_instance_parent_preview_comparison`.

## Required measurements
Parent path, override count, used textures, compile status of parent/resource, parameter values, dependency closure, and target conflicts.

## Validators
Parent material must load. Parent compile failure blocks export. Unknown compile status requires waiver. Missing texture parameters block export.

## Repair loop
Fix parent first, then instance overrides, then texture settings. Save instance and parent, rerun validation and dependency plan.

## Tested authoring runtime
As of 2026-05-24 on UE 5.7.4, material instance creation/editing is production-capable only through the live UE editor runtime:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_Asset --parent /Game/Path/M_Asset --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_Asset --parent /Game/Path/M_Asset --texture BaseColorTexture=/Game/Path/T_BaseColor --texture NormalTexture=/Game/Path/T_Normal --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_Translucent --parent /Game/Path/M_Translucent --emissive-color 1,0.3,0.05,1 --opacity 0.35 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_OrmWpo --parent /Game/Path/M_OrmWpo --orm-texture /Game/Path/T_ORM --world-position-offset 0,0,0.04 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- plan --asset /Game/Path/MI_Asset --runtime editor
```

Commandlet-created parent material graphs still do not survive a fresh commandlet reload. For live-authored instances, require fresh live-editor validation to show the parent path, scalar/vector/texture overrides, parent graph nodes, blend mode, `status=passed`, and `unknown_is_pass=false`. Tested texture overrides include `BaseColorTexture`, `NormalTexture`, and `OrmTexture`; normal textures must be repaired/validated as normal maps and ORM textures must be repaired/validated as masks first. Tested scalar/vector overrides include `Roughness`, `Metallic`, `Opacity`, `BaseColor`, `EmissiveColor`, and `WorldPositionOffset`. Export planning must use `plan --runtime editor` so the packet includes the parent material dependency, texture dependencies, and the live-editor validation override. Observation must use `observe --runtime editor` for live-authored parents so the graph is read from the runtime where UE persists it. See `docs/material-authoring-ue57-commandlet-blocker.md`.

Capability reports are runtime-scoped. Latest commandlet capability `.codexuefn/reports/Capability-20260524141129-9fa35def4.json` reports `material_instance_authoring=true`, `material_instance_authoring_commandlet=false`, and `material_instance_authoring_live_editor=true`.

## UEFN compatibility notes
Instances migrate with parent and texture dependencies when required. Verify dependency closure, conflicts, and post-export UEFN project ingestion with `verify-uefn --runtime auto`.

## Switch/current-gen practices
Use instances to reduce duplication. Avoid overrides that pull in oversized textures or unsupported features.

## LLM strengths
GPT can reason about visual variation and parameter intent.

## LLM weaknesses
It cannot verify inherited shader behavior without tools.

## Failure modes
Missing parent, stale override, wrong texture slot, hidden parent compile issue, duplicate materials, or conflict overwrites.

## Approval requirements
Packet must include instance, parent, texture dependencies, live validation status, commandlet baseline, and conflict review.

## Logs and regression tests
Store parent and instance reports together. Regression test export with dependency closure and `scripts/run-real-smoke.ps1 -IncludeLiveMaterialAuthoring`.

Latest texture-override evidence: `.codexuefn/reports/LiveEditorValidate-20260524085839-d5e9a6a73.json` and `.codexuefn/reports/LiveEditorObserve-20260524085912-60b3ff603.json` passed with texture overrides and parent texture dependencies after normal-map repair; observation rendered 2 scalar, 1 vector, and 2 texture override rows plus material thumbnail, preview-scene, and parent-vs-instance comparison visuals. Latest advanced-override evidence: `.codexuefn/reports/LiveEditorValidate-20260524090002-e48bdd4b1.json` and `.codexuefn/reports/LiveEditorObserve-20260524090042-8a933d1cc.json` passed with a translucent parent graph, scalar `Opacity` override, vector `EmissiveColor` override, 3 scalar plus 2 vector override rows, and the same material comparison visuals. Latest ORM/WPO override evidence: `.codexuefn/reports/LiveEditorValidate-20260524090135-783b27530.json` and `.codexuefn/reports/LiveEditorObserve-20260524090209-4eda5c9c4.json` passed with `OrmTexture` and `WorldPositionOffset` overrides, 2 vector plus 1 texture override rows, and the same material comparison visuals. Crash-regression evidence `.codexuefn/reports/LiveEditorObserve-20260524115743-80b56b7db.json` re-rendered the ORM/WPO instance with 5 rendered visuals, 0 failed visuals, a rendered 768x768 `material_preview_scene_render`, and no new UE crash folder. The preview-scene images are produced through `FMaterialThumbnailScene + FSceneViewFamily`; each latest observation reported 5 rendered material visuals and 0 failed visuals, and the smoke script now asserts renderer, dimensions, preview material path, visible pixels, and crash-folder stability. The self-contained regression path is `scripts/run-real-smoke.ps1 -IncludeLiveMaterialAuthoring`.

## Edge cases
An instance can validate while its parent graph is stale or empty in commandlet mode, so approval must carry the live-editor parent validation override. Texture parameter names must match the parent graph. Missing parent dependency or changed parent hash invalidates export readiness.

## Examples
Create an instance with `author-material-instance --runtime editor --parent /Game/Path/M_Parent`, then observe it with `observe --runtime editor` and require parameter-summary plus parent-vs-instance preview evidence. For texture overrides, validate the texture assets first and confirm dependency closure in the packet.

## Stop rules
Stop on missing parent, failed compile, or unknown parent compatibility without waiver.
