# control_rig

## Scope
Inspect, repair, validate, and export Control Rig Blueprint assets.

## Non-goals
Do not assume graph validity from asset existence. Do not author broad animation systems outside the asset task.

## Required tools
Use blueprint graph inventory, compile status, generated class checks, hierarchy smoke tests, dependencies, and UE logs.

## Required observations
Inspect graph structure, hierarchy, controls, representative poses, and before/after solves when available.

## Required measurements
Graph count, node counts, generated class path, blueprint status, hierarchy availability, skeleton/mesh dependencies, pose test status.

## Validators
Block on blueprint compile error, missing generated class, missing hierarchy, failed load, or unknown solve behavior without waiver.

## Repair loop
Fix graph/compile issues in sandbox, compile, instantiate generated class, run hierarchy/pose checks, rerun validation.

## UEFN compatibility notes
Control Rig support can vary by UEFN version. Treat UEFN validation as required evidence.

## Switch/current-gen practices
Keep rigs efficient and avoid unnecessary runtime cost for Switch while preserving needed control fidelity.

## LLM strengths and weaknesses
GPT can diagnose graph intent and likely compile issues. It cannot prove rig solve correctness without running checks.

## Failure modes
Broken generated class, missing hierarchy, stale skeleton, graph compile errors, expensive rigs, and unsupported UEFN features.

## Approval requirements
Export needs compile/hierarchy evidence, dependencies, and any waivers.

## Logs and regression tests
Keep blueprint compile logs and validation JSON. Regression test after rig graph changes.

## Stop rules
Stop if generated class or hierarchy cannot be created and no waiver is approved.
