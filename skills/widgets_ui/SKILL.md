# widgets_ui

## Scope
Inspect, repair, validate, and export widget/UI assets.

## Non-goals
Do not judge UI readiness from designer view alone. Do not add explanatory in-app text about tooling.

## Required tools
Use widget tree extraction, anchors, resolution static checks, clipping, text readability scan, controller navigation rules, UMG animation/MovieScene inspection, dependencies, UE logs, live-editor UMG rendering when pixel evidence is required, live-editor UMG animation state sampling when animated menu states must be proven, live-editor Slate virtual-window traversal when controller navigation must be proven, and live-editor raw gamepad D-pad `FKeyEvent` routing when input-path evidence is required. Treat the isolated in-process PIE gameplay-viewport probe as quarantined/manual-opt-in only because it produced real UE crash evidence.

## Required observations
Render or preview target screens at common resolutions, including controller navigation, animated menu states, and before/after states when repaired. Use `observe --runtime editor` for Widget Blueprint rendered PNGs, live UMG animation start/mid/end state PNGs, live controller-origin focus traversal, and raw gamepad D-pad key-event routing because commandlet runtime does not initialize Slate. The PIE gameplay-viewport player-screen probe is not part of default approval.

## Required measurements
Widget count, root widget, anchors, clipping modes, visible text count, empty visible text, focusable widget count, explicit navigation rule count, menu animation count, RenderOpacity track count, animation float key count, generated class, dependencies, runtime animation start/mid/end opacity samples, runtime navigation attempted/checked/failed transition counts, raw input-event navigation attempted/checked/failed/skipped counts, quarantined PIE gameplay-viewport status when present, key-event origin/processor/key, physical-device polling claim, and each reached target widget.

## Validators
Block on missing widget tree/generated class, compile errors, invalid anchors, empty required visible text, multi-focus layouts with missing explicit navigation, malformed requested menu animation tracks, failed runtime animation state sampling, or unknown rendered layout without waiver.

## Repair loop
Fix layout anchors, clipping, text, focus/navigation, dependencies, save, rerun static validation, then rendered preview.

## UEFN compatibility notes
UEFN UI support and device integration are version-sensitive. Do not author Verse devices as part of this workflow.

## Switch/current-gen practices
Ensure readability on 720p and common TV distances while preserving current-gen polish.

## LLM strengths
GPT can evaluate layout quality from screenshots.

## LLM weaknesses
It cannot prove controller navigation or clipping without static, rendered, live Slate traversal, and raw key-event routing. PIE player-screen checks require explicit manual opt-in and are not default-safe.

## Failure modes
Text overflow, bad anchors, unreadable contrast, clipped controls, missing focus rules, unsupported widgets, and stale generated classes.

## Approval requirements
Widget export needs static validation, rendered preview when user-facing, and dependency closure.

## Logs and regression tests
Store widget report and screenshots at target resolutions. Regression test after layout changes.

## Current tested automation
`author-widget --path /Game/CodexAutomationAuthoring/WBP_CodexSmoke --text "Codex Ready" --with-controller-buttons --with-menu-animation --primary-label Accept --secondary-label Back --replace-existing` creates a real Widget Blueprint with a Canvas root, visible status text, two focusable controller buttons, and a `UWidgetAnimation`/`UMovieScene` RenderOpacity menu-state pulse on the primary button. Latest targeted animated-state smoke authoring `.codexuefn/reports/AuthorAssets-20260525182821-83db585ec.json` and validation `.codexuefn/reports/Validate-20260525182829-618deb66d.json` passed static widget tree, anchors, clipping, readability, controller-navigation extraction, and menu animation inspection with `unknown_is_pass=false`, `menu_animations.status=checked`, `animation_count=1`, `render_opacity_track_count=1`, and `float_key_count=3`. Commandlet observation still records the exact rendered-preview blocker, `Slate application is not initialized in commandlet runtime`, instead of crashing or passing; evidence `.codexuefn/reports/Observe-20260524025937-6d68a92ca.json`. Live editor observation `.codexuefn/reports/LiveEditorObserve-20260525182839-e327b9ee8.json` renders real 1280x720 and 1920x1080 UMG PNGs through `FWidgetRenderer`, samples the generated UMG animation through live `UnrealEditor.exe`, renders three `widget_animation_state_render` PNGs for start/mid/end, and reports `animation_state.status=checked`, `rendered_state_count=3`, start opacity `1.0`, mid opacity `0.35`, end opacity `1.0`, and `opacity_changed_at_mid=true`. Earlier runtime-input observation `.codexuefn/reports/LiveEditorObserve-20260525042358-363684b36.json` performs real Slate controller-origin traversal through a registered `SVirtualWindow`; its runtime navigation report uses `slate_virtual_window_controller_navigation`, calls `FSlateApplication::ProcessReply(FReply::SetNavigation, ENavigationGenesis::Controller)`, and checked four Right/Next/Left/Previous transitions with `checked_transition_count=4`, `failed_transition_count=0`, and each focus change reaching the expected cached Slate target widget. The same observation reports `input_event_navigation.status=checked`, `method=slate_gamepad_key_event_navigation`, `processor=FSlateApplication::ProcessKeyDownEvent(FKeyEvent(EKeys::Gamepad_DPad_*))`, `attempted_transition_count=2`, `checked_transition_count=2`, `failed_transition_count=0`, `physical_device_polled=false`, and raw Right/Left D-pad key-event focus changes reaching the expected targets. The later UE crash `UECC-Windows-5C75298F4415E036B4D316A8F03188A9_0000` records an `Optional.h:445` assert from `RenderWidgetPreviewImagesJson` after the PIE player-screen probe, so current normal observation reports `gameplay_viewport_input.status=quarantined` and keeps the PIE probe manual-opt-in only. This proves explicit UMG navigation metadata, live Slate focus routing, synthesized gamepad key-event routing, and generated UMG animated menu-state playback/rendering; physical/platform controller polling and default-safe PIE player-screen routing are outside the current automation.

Current quarantine regression evidence: `.codexuefn/reports/LiveEditorObserve-20260526051445-a3b20b4df.json` reports checked live `SVirtualWindow` navigation and checked raw D-pad `FKeyEvent` routing, plus `gameplay_viewport_input.status=quarantined`, `pie_requested=false`, `pie_play_world_started=false`, and `widget_added_to_player_screen=false`. `.codexuefn/reports/RealSmokeCrashAudit-20260526011415.json` passed with no new or changed real crash dumps.

## Edge cases
Commandlet runtime cannot render UMG because Slate is not initialized. Static navigation metadata and synthesized gamepad `FKeyEvent` routing are not the same as physical controller polling. The PIE player-screen probe is quarantined/manual-opt-in because of real crash evidence. Dynamic text, localization, non-RenderOpacity animation tracks, and platform-specific controller hardware require additional targeted checks when relevant.

## Examples
Author a smoke widget with `author-widget --with-controller-buttons --with-menu-animation`, run `validate`, then run `observe --runtime editor`. Require 1280x720 and 1920x1080 `FWidgetRenderer` PNGs, checked start/mid/end `widget_animation_state_render` PNGs with a changed mid-state opacity, four checked controller-origin focus transitions, and checked raw D-pad `FKeyEvent` directional transitions before approval. Treat `gameplay_viewport_input.status=quarantined` as an explicit documented limit, not as a pass for PIE player-screen input.

## Stop rules
Stop if generated class or layout evidence is unavailable for user-facing UI.
