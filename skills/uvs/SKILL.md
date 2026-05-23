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

## LLM strengths and weaknesses
GPT can spot obvious UV layout problems visually. It cannot prove overlap/padding without numeric checks.

## Failure modes
Wrong channel, out-of-bounds UVs, overlap, tiny islands, poor padding, destroyed material mapping, or stale lightmap index.

## Approval requirements
UV-sensitive assets require UV metrics and visual evidence when repaired.

## Logs and regression tests
Store UV reports before/after. Regression test material and lightmap channels.

## Stop rules
Stop if UV pair analysis exceeds deterministic limits and no waiver is approved.
