# collision

## Scope
Inspect, create, repair, and validate collision for meshes.

## Non-goals
Do not assume visual mesh collision is acceptable. Do not use complex-as-simple blindly for UEFN assets.

## Required tools
Use BodySetup aggregate geometry reports, simple primitive counts, commandlet simple-collision projections, collision complexity, and sweep tests.

## Required observations
Show collision overlay or commandlet simple-collision projection from multiple angles and compare it to render mesh silhouette and intended gameplay interactions.

## Required measurements
Box/sphere/capsule/convex counts, collision bounds, trace/sweep results, complexity flag, mesh bounds, and gap/coverage notes.

## Validators
Block when required collision is missing, invalid, or unverifiable. Warn when collision is too coarse, too complex, or uses risky complexity settings.

## Repair loop
Generate or edit simple collision in sandbox, run sweeps, inspect overlay, save mesh, rerun validation.

## UEFN compatibility notes
Collision affects gameplay and publish readiness. Use simple, deterministic collision unless a justified exception exists.

## Switch/current-gen practices
Prefer simple primitives and convex hulls that fit gameplay needs with low runtime cost.

## LLM strengths
GPT can reason about intended collision behavior.

## LLM weaknesses
It cannot prove collision coverage from render mesh screenshots.

## Failure modes
No collision, oversized blockers, holes, misaligned hulls, excessive convex pieces, wrong trace complexity, and hidden LOD collision mismatch.

## Approval requirements
Collision-sensitive assets require collision report and overlay evidence in the approval packet.

## Logs and regression tests
Keep collision report and before/after overlay or projection. Regression test sweeps after repair.

## Current tested automation
Static mesh collision repair and validation were exercised on `/Game/CodexAutomationImportRegression/Obj/GeneratedGrid`. `.codexuefn/reports/RepairAssets-20260523161345-1abc6221a.json` proves missing simple collision fails validation instead of passing. Latest smoke evidence `.codexuefn/reports/RepairAssets-20260524141353-3fd420257.json` and `.codexuefn/reports/Validate-20260524141402-e78f5c556.json` proves simple box collision creation, `CTF_UseSimpleAndComplex` collision complexity persistence, one aggregate-geometry shape AABB, and three passing BodySetup axis sweep traces. Observation report `.codexuefn/reports/Observe-20260524141411-26a0cadf1.json` rendered front and three-quarter simple-collision projections from `UStaticMesh.BodySetup.AggGeom`, reporting 1 box shape, 0 spheres/capsules/convex hulls, 12 wire lines, and no failed visual entries. Crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524101126.json` records no new or changed real UE/UEFN crash dump directories during that smoke.

## Edge cases
Complex-as-simple may be valid for inspection but risky for runtime gameplay. Simple box collision can be too coarse for concave meshes or small holes. UEFN may hold exported collision assets locked, so rollback must record pending files instead of forcing removal.

## Examples
Run `validate --asset /Game/Path/SM_Asset` to catch missing collision, then `repair-static-mesh --asset /Game/Path/SM_Asset --clear-simple-collision --add-box-collision --collision-complexity simple-and-complex`. Follow with `observe` and inspect the simple-collision projections before export.

## Stop rules
Stop if gameplay collision intent is unknown or deterministic collision data is unavailable.
