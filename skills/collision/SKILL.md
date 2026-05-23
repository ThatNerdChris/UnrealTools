# collision

## Scope
Inspect, create, repair, and validate collision for meshes.

## Non-goals
Do not assume visual mesh collision is acceptable. Do not use complex-as-simple blindly for UEFN assets.

## Required tools
Use BodySetup aggregate geometry reports, simple primitive counts, collision complexity, and sweep tests.

## Required observations
Show collision overlay from multiple angles and compare it to render mesh silhouette and intended gameplay interactions.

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

## LLM strengths and weaknesses
GPT can reason about intended collision behavior. It cannot prove collision coverage from render mesh screenshots.

## Failure modes
No collision, oversized blockers, holes, misaligned hulls, excessive convex pieces, wrong trace complexity, and hidden LOD collision mismatch.

## Approval requirements
Collision-sensitive assets require collision report and overlay evidence in the approval packet.

## Logs and regression tests
Keep collision report and before/after overlay. Regression test sweeps after repair.

## Stop rules
Stop if gameplay collision intent is unknown or deterministic collision data is unavailable.
