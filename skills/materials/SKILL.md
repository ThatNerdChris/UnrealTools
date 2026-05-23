# materials

## Scope
Inspect, repair, validate, and export base material assets.

## Non-goals
Do not rely on visual preview alone or assume shader compile success when commandlet APIs report unknown.

## Required tools
Use material graph extraction, used texture lists, material domain, compile status where available, shader analysis, dependency closure, and UE logs.

## Required observations
Preview material on representative mesh, inspect graph, texture inputs, blend mode, shading model, opacity, WPO, and before/after renders.

## Required measurements
Graph node/edge counts, connected material inputs, used textures, compile errors, texture sample estimates, material domain, blend/shading settings, dependency packages.

## Validators
Compile errors block export. Unknown compile status is waiver-required unless another deterministic compile proof exists.

## Repair loop
Fix graph errors, reconnect required inputs, normalize texture settings, reduce costly features, save, compile, rerun validation, and compare dependencies.

## UEFN compatibility notes
UEFN may reject unsupported material features even when UE compiles. Treat UEFN validation as a hard gate.

## Switch/current-gen practices
Avoid excessive samples, complex translucency, costly WPO, and unnecessary high-res dependencies. Preserve material identity where it matters.

## LLM strengths and weaknesses
GPT can interpret graph intent and suggest simplifications. It cannot prove shader status without compiler/log evidence.

## Failure modes
Silent shader failure, missing textures, bad color space, unsupported features, wrong material domain, and hidden expensive paths.

## Approval requirements
Base material export needs compile evidence or explicit waiver, texture dependencies, and conflict review.

## Logs and regression tests
Keep compile logs, graph report, and material validation JSON. Regression test material and dependent mesh export.

## Stop rules
Stop if compile status is failed or unknown without waiver, or if UEFN feature support is unverified.
