# widgets_ui

## Scope
Inspect, repair, validate, and export widget/UI assets.

## Non-goals
Do not judge UI readiness from designer view alone. Do not add explanatory in-app text about tooling.

## Required tools
Use widget tree extraction, anchors, resolution static checks, clipping, text readability scan, controller navigation rules, dependencies, and UE logs.

## Required observations
Render or preview target screens at common resolutions, including controller navigation and before/after states when repaired.

## Required measurements
Widget count, root widget, anchors, clipping modes, visible text count, empty visible text, navigation rules, generated class, and dependencies.

## Validators
Block on missing widget tree/generated class, compile errors, invalid anchors, empty required visible text, or unknown rendered layout without waiver.

## Repair loop
Fix layout anchors, clipping, text, focus/navigation, dependencies, save, rerun static validation, then rendered preview.

## UEFN compatibility notes
UEFN UI support and device integration are version-sensitive. Do not author Verse devices as part of this workflow.

## Switch/current-gen practices
Ensure readability on 720p and common TV distances while preserving current-gen polish.

## LLM strengths and weaknesses
GPT can evaluate layout quality from screenshots. It cannot prove controller navigation or clipping without static/rendered checks.

## Failure modes
Text overflow, bad anchors, unreadable contrast, clipped controls, missing focus rules, unsupported widgets, and stale generated classes.

## Approval requirements
Widget export needs static validation, rendered preview when user-facing, and dependency closure.

## Logs and regression tests
Store widget report and screenshots at target resolutions. Regression test after layout changes.

## Stop rules
Stop if generated class or layout evidence is unavailable for user-facing UI.
