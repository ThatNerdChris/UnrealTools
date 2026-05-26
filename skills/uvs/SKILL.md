# uvs

## Scope
Inspect, repair, and validate UV channels for meshes.

## Non-goals
Do not rely on material appearance to prove UV correctness. Do not conflate texture UVs and lightmap UVs.

## Required tools
Use UV channel reports, overlap checks, out-of-bounds checks, padding metrics, texel density proxy, and UV visual captures.

## Required observations
Capture UV layouts per relevant channel and material result on the mesh. Review seams and high-risk small features.

## Required measurements
Channel count, triangle count per channel, overlaps, out-of-bounds triangles, island count, minimum normalized gap, texel density proxy, lightmap channel index.

## Validators
Block on missing required channel, invalid UV data, lightmap overlap, or unverified large pair analysis. Texture UV overlap may be allowed only if intentional and documented.

## Repair loop
Identify affected channel, fix unwrap/settings in sandbox, preserve material mapping, rerun validation, and compare UV reports.

## UEFN compatibility notes
Bad UVs can cause material issues, lightmap artifacts, and validation/publish risks.

## Switch/current-gen practices
Use efficient, consistent texel density. Avoid wasteful islands and poor padding on memory-constrained targets.

## LLM strengths
GPT can spot obvious UV layout problems visually.

## LLM weaknesses
It cannot prove overlap/padding without numeric checks.

## Failure modes
Wrong channel, out-of-bounds UVs, overlap, tiny islands, poor padding, destroyed material mapping, or stale lightmap index.

## Approval requirements
UV-sensitive assets require UV metrics and visual evidence when repaired.

## Logs and regression tests
Store UV reports before/after. Regression test material and lightmap channels.

## Current tested automation
The default real smoke workflow now gates deterministic UV readiness for `/Game/CodexAutomationImportRegression/Obj/GeneratedGrid`, imported from `test-assets/GeneratedGrid.obj` and repaired through `repair-static-mesh --generate-lightmap-uvs --lightmap-coordinate-index 1 --lightmap-resolution 64`. Latest evidence: repair `.codexuefn/reports/RepairAssets-20260524141353-3fd420257.json`, validation `.codexuefn/reports/Validate-20260524141402-e78f5c556.json`, observation `.codexuefn/reports/Observe-20260524141411-26a0cadf1.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524101126.json`. The observation report has `uv_analysis.status=checked`, two UV channels, UV0 and UV1 overlap=false, 0 out-of-bounds triangles on both channels, checked padding and texel-density objects, configured lightmap channel 1, lightmap resolution 64, lightmap_overlap=false, checked lightmap padding, and two rendered `static_mesh_uv` PNGs. The smoke script asserts all of those fields and verifies the rendered UV image files exist.

## Edge cases
One-island UVs can report zero inter-island padding pairs and still be valid for a simple mesh. Mirrored or stacked UVs may be acceptable for texture UVs but not lightmap UVs. UV repair can change material appearance if the mesh relies on authored layout.

## Examples
After importing or repairing a static mesh, run `observe --asset /Game/Path/SM_Asset` and inspect `static_mesh_uv` images for UV0 and the configured lightmap channel. If lightmap UVs are missing, run `repair-static-mesh --generate-lightmap-uvs --lightmap-coordinate-index 1`.

## Stop rules
Stop if UV pair analysis exceeds deterministic limits and no waiver is approved.
