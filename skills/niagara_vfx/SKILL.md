# niagara_vfx

## Scope
Inspect, repair, validate, and export Niagara/VFX assets.

## Non-goals
Do not assume VFX performance or compatibility from a viewport preview.

## Required tools
Use Niagara reflection reports, emitter/scalability/bounds data where available, dependency closure, renderer/material checks, and UE logs.

## Required observations
Capture representative playback, bounds, material appearance, spawn intensity, and before/after effects.

## Required measurements
Emitter count, fixed bounds, scalability overrides, renderer/material dependencies, spawn-rate evidence where API supports it, CPU/GPU mode, and package dependencies.

## Validators
Block on load failure, missing required dependencies, compile/simulation errors, or unknown emitter graph data unless explicitly waived.

## Repair loop
Fix bounds, materials, emitters, scalability, and dependencies in sandbox, then rerun validation and preview playback.

## UEFN compatibility notes
Niagara support is UEFN/version-sensitive. Unknown emitter graph extraction is waiver-required, not pass.

## Switch/current-gen practices
Use constrained spawn counts, sensible bounds, scalability, and efficient materials for Switch while preserving impact on higher platforms.

## LLM strengths and weaknesses
GPT can judge visual intent and performance risks. It cannot prove particle counts or renderer compatibility without data.

## Failure modes
Missing bounds, excessive spawn, unsupported modules, expensive translucent materials, dependency gaps, and hidden platform issues.

## Approval requirements
Export needs dependency closure, preview evidence, validation, and waivers for unextracted graph details.

## Logs and regression tests
Keep Niagara report, preview captures, and logs. Regression test after emitter/material changes.

## Stop rules
Stop if VFX graph compatibility or performance-critical data is unknown without waiver.
