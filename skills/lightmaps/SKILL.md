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

## LLM strengths and weaknesses
GPT can reason about artifact causes. It cannot prove lightmap validity without channel-specific checks.

## Failure modes
Wrong channel, overlapped islands, insufficient padding, excessive resolution, and generated UVs that harm texture UVs.

## Approval requirements
Export needs lightmap metrics for static meshes where lighting matters.

## Logs and regression tests
Store mesh validation JSON and UV captures. Regression test after mesh or UV repair.

## Stop rules
Stop if lightmap channel validity cannot be proven or UEFN lighting requirements are unknown for the asset.
