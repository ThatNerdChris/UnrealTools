# material_instances

## Scope
Inspect, repair, validate, and export material instances.

## Non-goals
Do not treat the instance as independent from its parent material or texture dependencies.

## Required tools
Use material instance report, parent material validation, parameter inspection where available, used texture list, and dependency closure.

## Required observations
Preview on representative mesh, compare against parent, inspect overridden scalar/vector/texture parameters, and check before/after renders.

## Required measurements
Parent path, override count, used textures, compile status of parent/resource, parameter values, dependency closure, and target conflicts.

## Validators
Parent material must load. Parent compile failure blocks export. Unknown compile status requires waiver. Missing texture parameters block export.

## Repair loop
Fix parent first, then instance overrides, then texture settings. Save instance and parent, rerun validation and dependency plan.

## UEFN compatibility notes
Instances migrate with parent and texture dependencies when required. Verify dependency closure and conflicts.

## Switch/current-gen practices
Use instances to reduce duplication. Avoid overrides that pull in oversized textures or unsupported features.

## LLM strengths and weaknesses
GPT can reason about visual variation and parameter intent. It cannot verify inherited shader behavior without tools.

## Failure modes
Missing parent, stale override, wrong texture slot, hidden parent compile issue, duplicate materials, or conflict overwrites.

## Approval requirements
Packet must include instance, parent, texture dependencies, and compile/waiver status.

## Logs and regression tests
Store parent and instance reports together. Regression test export with dependency closure.

## Stop rules
Stop on missing parent, failed compile, or unknown parent compatibility without waiver.
