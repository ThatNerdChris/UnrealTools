# animations

## Scope
Inspect, repair, validate, and export animation assets.

## Non-goals
Do not judge animation readiness from a still frame. Do not modify skeleton compatibility blindly.

## Required tools
Use animation reports for duration, sampled keys, curves, notifies, root motion settings, sampled root transforms, and skeleton dependencies.

## Required observations
Capture playback at start, midpoint, end, and key poses. Include before/after when repaired.

## Required measurements
Duration, frame/sample count, curve counts, notify count, root motion settings, sampled transform validity, dependency skeleton, compression status where available.

## Validators
Block on load failure, missing skeleton dependency, invalid sampled transforms, corrupt data, or unknown critical compatibility.

## Repair loop
Fix import/compression/root motion/notify issues in sandbox, resave, sample frames, validate, and compare against intended motion.

## UEFN compatibility notes
UEFN compatibility depends on skeleton, mesh, animation asset class, and publish validation. Keep it separate from UE playback.

## Switch/current-gen practices
Keep animation data efficient but preserve timing, contacts, and gameplay readability.

## LLM strengths and weaknesses
GPT can reason about motion quality from sampled clips. It cannot prove per-bone correctness without sampled data.

## Failure modes
Wrong skeleton, broken root motion, missing notifies, compressed artifacts, invalid transforms, and mismatched mesh deformation.

## Approval requirements
Animation export needs skeleton dependency closure and sampled validation.

## Logs and regression tests
Store animation report and sample observations. Regression test animation with target skeletal mesh.

## Stop rules
Stop if skeleton compatibility or sampled transforms cannot be verified.
