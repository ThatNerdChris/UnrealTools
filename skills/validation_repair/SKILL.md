# validation_repair

## Scope
Validate assets deterministically, plan repairs, apply scoped sandbox fixes, and prove readiness before export.

## Non-goals
Do not mark an asset ready from visual review alone. Do not hide unknowns or waive them implicitly.

## Required tools
Use commandlet validation reports, UE logs, asset registry dependency data, and domain-specific inspectors. Use editor repair APIs only inside the sandbox.

## Required observations
Pair visual observations with numeric measurements. Record before/after state for asset class, package path, dependencies, geometry, materials, textures, collision, LODs, and relevant domain data.

## Required measurements
Bounds, pivots, scale, triangles, vertices, UV channels, lightmap channel, collision primitives, LOD count, texture dimensions, material compile status, skeleton/weight status, audio/widget domain metrics.

## Validators
Errors block export. Warnings require review. Unknowns require waiver or further tooling. UE validity and UEFN validity are separate gates.

## Repair loop
Identify failure, make one scoped change, save asset, rerun validation, compare metrics, and repeat until pass, waiver-required, or blocked.

## UEFN compatibility notes
Check UEFN-facing constraints first: supported classes, dependency closure, package paths, editor-only dependencies, and platform budget risks.

## Switch/current-gen practices
Prefer efficient assets with explicit budgets. Do not degrade high-value visuals unless measurements justify the change.

## LLM strengths and weaknesses
GPT is useful for diagnosis and prioritizing repairs. It is weak at exact geometry, hidden dependencies, and long-horizon checklist memory without tool outputs.

## Failure modes
Repair damages small features, changes material slots, breaks skeletons, drops dependencies, changes path identity, or passes UE but fails UEFN.

## Approval requirements
Repairs that affect export candidates require a fresh validation report and fresh export packet.

## Logs and regression tests
Keep before/after reports. Regression test the same asset after engine/plugin/tool updates.

## Stop rules
Stop if the required API is absent, a repair would be destructive without snapshot, or validation cannot prove the affected domain.
