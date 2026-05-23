# observation_bundles

## Scope
Produce visual and numeric observation bundles for asset review, especially meshes and animated assets.

## Non-goals
Do not rely on a single screenshot. Do not use vision to prove topology, UVs, collision, weights, skeleton validity, or platform readiness.

## Required tools
Use commandlet measurement bundles for deterministic data. Use commandlet-generated mesh projections, UV layouts, and texture source previews for reproducible first-pass visuals. Use editor viewport or render harness screenshots when lit materials, collision overlays, normals/tangents, skeleton weights, animation poses, LOD swaps, or before/after framing are needed.

## Required observations
For 3D assets capture front, back, left, right, top, bottom, three-quarter, wireframe, collision, normals/tangents, UV, material, LOD, skeleton/weights, and before/after views as applicable.

## Required measurements
Bounds, center, pivot proxy, triangle and vertex counts, material slots, UV channels, collision, LOD deltas, skeleton/weight summaries, texture/material/audio/widget data as relevant.

## Validators
A visual bundle is qualitative evidence only. Pair every visual concern with a validator or mark it unknown/waiver-required.

## Repair loop
Use visuals to identify likely problems, use measurements to confirm, repair in sandbox, and regenerate comparable before/after views.

## UEFN compatibility notes
Observation should highlight UEFN risk: oversized meshes/textures, missing collision, bad LODs, unsupported asset classes, and dependency surprises.

## Switch/current-gen practices
Review silhouette, readability, texture density, and collision practicality with Switch budgets in mind.

## LLM strengths and weaknesses
GPT can notice visual anomalies and prioritize follow-up. It cannot accurately infer hidden geometry, backfaces, UV overlap, or exact scale from a single frame.

## Failure modes
Clipped screenshots, bad framing, noisy lighting, missing scale reference, stale before/after pairs, or visual-only signoff.

## Approval requirements
Export packet should cite observation reports when visual quality is part of approval.

## Logs and regression tests
Store images and JSON together with stable asset paths and timestamps. Regression means recreating the bundle after repair or engine changes.

## Stop rules
Stop if visual framing is misleading or deterministic measurements are unavailable for the claim being made.
