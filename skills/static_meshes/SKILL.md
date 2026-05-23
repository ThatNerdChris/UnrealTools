# static_meshes

## Scope
Inspect, repair, validate, and export static mesh assets.

## Non-goals
Do not delete geometry blindly, decimate high-risk details without evidence, or use external DCC dependencies.

## Required tools
Use static mesh commandlet reports for triangles, vertices, UVs, material slots, lightmaps, collision, LODs, normals, tangents, and topology.

## Required observations
Capture all sides, three-quarter, wireframe, material, collision, UV, lightmap, LOD, and before/after views when visual quality matters.

## Required measurements
Bounds, vertex count, triangle count, edge count, UV channel count, degenerate triangles, non-manifold edges, flipped normals, material slots, collision primitives, lightmap index/resolution, LOD deltas.

## Validators
Block on load failure, unsupported class, invalid package, degenerate geometry, excessive UEFN policy limits, missing required dependency, or validation error. Mark unproven checks as waiver-required.

## Repair loop
Fix one issue at a time: collision, UVs, lightmaps, material slots, LODs, normals/tangents, then rerun validation and compare metrics.

## UEFN compatibility notes
Respect UEFN static mesh limits and migration behavior. Engine content references may remain external and must be reported.

## Switch/current-gen practices
Keep silhouettes efficient, add simple collision, preserve meaningful details, use LODs, and avoid wasteful UV/lightmap layouts.

## LLM strengths and weaknesses
GPT can diagnose likely mesh issues from combined reports. It must not infer topology, small accessory importance, or collision quality from screenshots alone.

## Failure modes
Lost fingers/accessories, broken pivots, bad scale, overlapping lightmap UVs, missing collision, material slot reorder, and LOD silhouette pops.

## Approval requirements
Static mesh export requires pass or explicit waiver for unknowns, dependency closure, rollback, and conflict review.

## Logs and regression tests
Store validation JSON before and after repair. Regression test actual export with `IAssetTools::MigratePackages`.

## Stop rules
Stop if geometry repair risk exceeds available evidence or if UEFN compatibility cannot be determined.
