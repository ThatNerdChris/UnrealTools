# lods

## Scope
Inspect, generate, repair, and validate LODs for mesh assets.

## Non-goals
Do not reduce geometry blindly or accept LODs only because the asset has more than one LOD.

## Required tools
Use static/skeletal mesh LOD reports, triangle deltas, bounds/silhouette proxy, material slots, UV availability, and visual LOD captures.

## Required observations
Capture each LOD from consistent views, including wireframe and material views. Compare silhouette, deformation, and small detail preservation.

## Required measurements
LOD count, triangles per LOD, reduction ratios, bounds delta, UV/material slot consistency, screen-size settings when available.

## Validators
Block on missing required LOD data, broken material slots, invalid geometry, or unacceptable silhouette/deformation changes. Unknowns require waiver.

## Repair loop
Adjust reduction settings in sandbox, regenerate LODs, validate topology/material/UV consistency, and compare before/after.

## UEFN compatibility notes
LODs help memory/performance but must survive UEFN migration and validation.

## Switch/current-gen practices
Use meaningful reductions for Switch while preserving close-range current-gen quality.

## LLM strengths
GPT can judge silhouette tradeoffs from side-by-side views.

## LLM weaknesses
It cannot prove topology or deformation from visuals alone.

## Failure modes
No reduction, severe popping, broken UVs, material slot mismatch, missing collision expectations, and damaged accessories.

## Approval requirements
Export needs LOD metrics and any visual review needed for quality-sensitive meshes.

## Logs and regression tests
Keep LOD metric reports and visual comparisons. Regression test after mesh repairs.

## Current tested automation
Static mesh LOD generation is implemented in `repair-static-mesh` with `--lod-count`, `--lod-percent-triangles`, `--lod-screen-sizes`, and `--auto-compute-lod-screen-size`. The workflow was exercised through real UE 5.7 commandlets on `/Game/CodexAutomationImportRegression/Obj/GeneratedGrid`, imported from `test-assets/GeneratedGrid.obj`. Latest smoke evidence: repair `.codexuefn/reports/RepairAssets-20260524141353-3fd420257.json`, validation `.codexuefn/reports/Validate-20260524141402-e78f5c556.json`, observation `.codexuefn/reports/Observe-20260524141411-26a0cadf1.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524101126.json`. The validation shows LOD0 at 128 triangles, LOD1 at 63 triangles, `triangle_reduction_ratio=0.5078125`, persisted source model settings, manual screen size `0.5`, and no validation errors or waivers. The observation rendered LOD0 and LOD1 projections from `UStaticMesh.GetRenderData().LODResources`: LOD0 has 81 vertices, 384 indices, 128 triangles; LOD1 has 44 vertices, 189 indices, 63 triangles; both report 0 invalid indices. UE's static mesh reducer clamps generated LODs to a 64-triangle floor; validators warn with `lod.reduction_no_effect` or `lod.reduction_below_engine_floor` when requested reduction settings do not produce an actual lower triangle count.

## Edge cases
Very small meshes can hit UE reducer floors and show no meaningful reduction. LODs can preserve triangle counts but still damage silhouette, UVs, material slots, or collision assumptions. Skeletal LOD deformation needs separate skin-weight and pose checks.

## Examples
Generate a second static mesh LOD with `repair-static-mesh --lod-count 2 --lod-percent-triangles 1,0.5 --lod-screen-sizes 1,0.5`, then run `validate` and `observe`. Require triangle deltas and rendered LOD projections before accepting the reduction.

## Stop rules
Stop if LOD generation would risk identity-critical details without adequate evidence.
