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

## LLM strengths and weaknesses
GPT can judge silhouette tradeoffs from side-by-side views. It cannot prove topology or deformation from visuals alone.

## Failure modes
No reduction, severe popping, broken UVs, material slot mismatch, missing collision expectations, and damaged accessories.

## Approval requirements
Export needs LOD metrics and any visual review needed for quality-sensitive meshes.

## Logs and regression tests
Keep LOD metric reports and visual comparisons. Regression test after mesh repairs.

## Stop rules
Stop if LOD generation would risk identity-critical details without adequate evidence.
