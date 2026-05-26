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
Errors block export. Warnings require review. Unknowns require waiver or further tooling. UE validity and UEFN validity are separate gates. Unknown scans must recurse through nested objects and arrays; an `"unknown"` string inside an array is still waiver-required.

## Repair loop
Identify failure, make one scoped change, save asset, rerun validation, compare metrics, and repeat until pass, waiver-required, or blocked.

## UEFN compatibility notes
Check UEFN-facing constraints first: supported classes, dependency closure, package paths, editor-only dependencies, and platform budget risks.

## Switch/current-gen practices
Prefer efficient assets with explicit budgets. Do not degrade high-value visuals unless measurements justify the change.

## LLM strengths
GPT is useful for diagnosis and prioritizing repairs.

## LLM weaknesses
It is weak at exact geometry, hidden dependencies, and long-horizon checklist memory without tool outputs.

## Failure modes
Repair damages small features, changes material slots, breaks skeletons, drops dependencies, changes path identity, or passes UE but fails UEFN.

## Approval requirements
Repairs that affect export candidates require a fresh validation report and fresh export packet.

## Logs and regression tests
Keep before/after reports. Regression test the same asset after engine/plugin/tool updates. Latest policy evidence: `.codexuefn/reports/Validate-20260524105529-3356c5b2c.json` passed a known-good texture with `unknown_is_pass=false`, while `.codexuefn/reports/Validate-20260524105543-a242ddfd6.json` failed a real unsupported `USkeleton` root asset with `asset.unsupported_class`, `validation.unknown`, and `validation.unknown_fields`. Latest before/after mesh repair evidence: `.codexuefn/reports/Validate-20260524233433-399f5a354.json` failed a real FBX-imported `StaticMesh` with `unknown_is_pass=false` and `static_mesh.lightmap_uv_channel_unavailable`; `.codexuefn/reports/RepairAssets-20260524233442-76d95a54c.json` repaired it; `.codexuefn/reports/Validate-20260524233500-019073401.json` and `.codexuefn/reports/Observe-20260524233509-c4bd41bea.json` passed after the fix; crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524193355.json` found zero new or changed crash dumps. Latest audio settings repair evidence: `.codexuefn/reports/RepairAssets-20260525001005-2fcb4f146.json`, `.codexuefn/reports/Validate-20260525001022-b68643886.json`, and `.codexuefn/reports/Observe-20260525001031-e9429b54b.json` prove loop/virtualization/SoundAttenuation/SoundConcurrency settings on a real imported `SoundWave`; first attempt hit a commandlet `BINKA` decoder ensure through `USoundWave::PostEditChange`, current repair avoids that metadata-unnecessary call, and `.codexuefn/reports/RealSmokeCrashAudit-20260524200950.json` plus `.codexuefn/reports/CrashStatus-20260525002245-ca2dcfbc2.json` prove the fixed rerun created no new/changed crash dump.

Project-level completion checks must include `builddoc-audit`. Latest evidence `.codexuefn/reports/BuildDocAudit-20260526081551-9b0b5678c.json` reports `status=passed`, `completion_ready=true`, 19 requirements, 0 completion-blocking rows, and 0 missing-evidence rows. The accepted UEFN ingestion gate is now live project-presence/class verification, not full Python `load_asset`: `.codexuefn/reports/VerifyUefn-20260526081209-daa4035db.json` passes 32 current hash-backed exported packages through UEFN CmdLink plus native `AssetRegistry.GetByName`, with project mount/open evidence, `FAssetData`, class identity, source-backed console-command evidence, selected-file host hash preflight, and `unknown_is_pass=false`. Current crash evidence `.codexuefn/reports/CrashStatus-20260526081045-10b64b298.json` still reports historical crash `attention` but the live UEFN process is running/responding and not currently crash-looping. Keep future validation fail-closed: settings-level Python, `PY` CmdLink echoes, Verse message-server evidence, reflection, and cache visibility are not enough for full UObject-load claims.

## Edge cases
Warnings can still matter for export quality, especially invalid tangents, missing collision, excessive dependencies, or UEFN-sensitive material features. Unknown fields nested inside arrays are waiver-required. A repair that changes asset identity, material slots, skeleton, or import provenance needs a new plan. If UE import settings request generated lightmap UVs but validation still reports an unavailable lightmap channel, treat that as a real import failure, not a pass; repair and revalidate before approval.

## Examples
Run `validate --asset /Game/Path/Asset`, repair one reported domain issue with a scoped command such as `repair-texture`, `repair-static-mesh`, or `repair-audio`, then rerun `validate` and `observe` before creating a fresh packet. If validation reports `domain=unknown`, do not export unless the asset type is intentionally unsupported and documented.

## Stop rules
Stop if the required API is absent, a repair would be destructive without snapshot, or validation cannot prove the affected domain.
