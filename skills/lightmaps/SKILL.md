# lightmaps

## Scope
Inspect, repair, and validate lightmap UVs and related mesh settings.

## Non-goals
Do not assume UV0 is a valid lightmap channel. Do not accept lighting quality from a single preview.

## Required tools
Use static mesh lightmap coordinate index, resolution, UV channel report, overlap and padding checks, and visual UV captures.

## Required observations
Inspect the configured lightmap channel, not just texture UVs. Review island spacing and high-risk thin geometry.

## Required measurements
Lightmap coordinate index, lightmap resolution, channel availability, overlap, padding, island count, and mesh bounds.

## Validators
Block on missing configured channel, lightmap overlap, invalid UV data, or unknown overlap status. Warn on poor padding or unreasonable resolution.

## Repair loop
Generate/fix lightmap UVs in sandbox, set coordinate index/resolution, save, rerun validation, and compare metrics.

## UEFN compatibility notes
UEFN lighting behavior is version-sensitive; keep lightmap readiness explicit and do not assume UE preview equals UEFN result.

## Switch/current-gen practices
Keep resolutions practical for Switch memory while avoiding visible current-gen artifacts.

## LLM strengths
GPT can reason about artifact causes.

## LLM weaknesses
It cannot prove lightmap validity without channel-specific checks.

## Failure modes
Wrong channel, overlapped islands, insufficient padding, excessive resolution, and generated UVs that harm texture UVs.

## Approval requirements
Export needs lightmap metrics for static meshes where lighting matters.

## Logs and regression tests
Store mesh validation JSON and UV captures. Regression test after mesh or UV repair.

## Current tested automation
Static mesh lightmap repair is exercised in the default real smoke workflow through `repair-static-mesh --generate-lightmap-uvs --lightmap-coordinate-index 1 --lightmap-resolution 64` on `/Game/CodexAutomationImportRegression/Obj/GeneratedGrid`. Latest repair/validation evidence `.codexuefn/reports/RepairAssets-20260524141353-3fd420257.json` and `.codexuefn/reports/Validate-20260524141402-e78f5c556.json` proves the reloaded mesh has lightmap coordinate index 1, resolution 64, two UV channels on LOD0, checked UV overlap/out-of-bounds status, `lightmap_overlap=false`, and checked lightmap padding data. Observation report `.codexuefn/reports/Observe-20260524141411-26a0cadf1.json` renders the configured lightmap UV channel preview as `static_mesh_uv` with `view=uv_lightmap_channel_1`, and the smoke script now asserts that UV1 has overlap=false, 0 out-of-bounds triangles, checked padding, checked texel-density data, and an on-disk rendered PNG. Crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524101126.json` passed in the same run.

## Edge cases
Auto-generated lightmap UVs can be technically valid but inefficient for large or irregular meshes. Resolution changes affect memory budgets. A mesh with one simple island may have no inter-island padding pairs; report that as measured data, not as a missing check.

## Examples
Run `repair-static-mesh --asset /Game/Path/SM_Asset --generate-lightmap-uvs --lightmap-coordinate-index 1 --lightmap-resolution 64`, then validate and observe the mesh. Require `lightmap_overlap=false`, checked padding, and a rendered `uv_lightmap_channel_1` image.

## Stop rules
Stop if lightmap channel validity cannot be proven or UEFN lighting requirements are unknown for the asset.
