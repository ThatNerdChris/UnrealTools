# niagara_vfx

## Scope
Inspect, repair, validate, and export Niagara/VFX assets.

## Non-goals
Do not assume VFX performance or compatibility from a viewport preview.

## Required tools
Use Niagara reflection reports, emitter/scalability/bounds data where available, dependency closure, renderer/material checks, `niagara_system_summary` observation PNGs, and UE logs.

## Required observations
Capture representative playback where available, deterministic `niagara_system_summary` observations, bounds, material appearance, spawn intensity, and before/after effects.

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

## LLM strengths
GPT can judge visual intent and performance risks.

## LLM weaknesses
It cannot prove particle counts or renderer compatibility without data.

## Failure modes
Missing bounds, excessive spawn, unsupported modules, expensive translucent materials, dependency gaps, and hidden platform issues.

## Approval requirements
Export needs dependency closure, preview evidence, validation, and waivers for unextracted graph details.

## Logs and regression tests
Keep Niagara report, observation PNGs, preview captures, and logs. Regression test after emitter/material changes.

## Current tested automation
`author-niagara-system --path /Game/CodexAutomationAuthoring/NS_CodexSmoke --emitter-mode empty --replace-existing` creates a real empty `UNiagaraSystem` through the Niagara factory. Latest smoke authoring `.codexuefn/reports/AuthorAssets-20260524141911-f2b64d902.json` and validation `.codexuefn/reports/Validate-20260524141919-a8646de38.json` passed with zero emitters, deterministic zero spawn rate, fixed bounds/scalability reflection, `unknown_is_pass=false`, and no waivers.

Observation is tested for both empty commandlet-authored systems and live-editor non-empty systems. Latest empty commandlet observation `.codexuefn/reports/Observe-20260524141944-2dd114981.json` rendered one `niagara_system_summary` PNG in `.codexuefn/observations/20260524141944-8a6110b65` with `emitter_count=0`, `aggregate_spawn_rate=0`, valid fixed bounds, 0 renderer/material/spawn parameters, and no zero-handle mismatch. Latest live-editor evidence `.codexuefn/reports/LiveEditorObserve-20260524203500-682b9abbd.json` rendered one `niagara_system_summary` PNG for a stateless sprite system with `emitter_count=1`, `enabled_emitter_count=1`, `stateless_emitter_count=1`, `renderer_count=1`, `material_count=1`, `spawn_parameter_count=1`, `aggregate_spawn_rate=60`, valid fixed bounds, and `unknown_is_pass=false`.

Non-empty stateless sprite authoring is supported through the live UE editor runtime, not commandlet-only runtime. Use `author-niagara-system --path /Game/.../NS_Name --emitter-mode stateless-sprite --runtime editor --replace-existing`, then validate, observe, and plan with `--runtime editor`. Focused regression command: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless`. Latest tested evidence: `.codexuefn/reports/LiveEditorAuthor-20260524203426-4e6341082.json`, `.codexuefn/reports/LiveEditorValidate-20260524203438-e81cc7f8c.json`, `.codexuefn/reports/Validate-20260524203451-47fb2081e.json`, `.codexuefn/reports/LiveEditorObserve-20260524203500-682b9abbd.json`, `.codexuefn/packets/20260524203513-14e69b153.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260524163419.json`.
Generated-reflection verifier `.codexuefn/reports/VerifyUefn-20260525143750-5a2c19d79.json` proves UEFN Verse reflection can expose some Niagara systems as `particle_system`/`particle_system_component` when the package is present in the current generated outputs. Newer Niagara packets that are absent from the current digest/snapshot still fail closed, so Niagara UEFN ingestion remains partial until the Python bridge can run package load checks.

Capability reports are runtime-scoped. Latest commandlet capability `.codexuefn/reports/Capability-20260524141129-9fa35def4.json` reports `niagara_non_empty_emitter_authoring=true`, `niagara_non_empty_emitter_authoring_commandlet=false`, and `niagara_non_empty_stateless_sprite_authoring_live_editor=true`.

Commandlet validation of live-authored stateless Niagara can see inner emitter objects while `UNiagaraSystem::GetEmitterHandles()` returns zero. That must fail with `niagara.emitter_handles_empty_with_inner_emitters`; latest explicit failure evidence is `.codexuefn/reports/Validate-20260524203451-47fb2081e.json`. Commandlet observation may still render `niagara_system_summary` with `status=rendered_with_warnings` as mismatch evidence, as in `.codexuefn/reports/Observe-20260524044305-1a4c8266d.json`. The asset is only export-eligible when fresh live-editor validation passes and `plan --runtime editor` records the accepted override. Explicit commandlet non-empty modes (`default-sprite`, `stateless-sprite`, and `template` with `--runtime commandlet`) remain blocked in UE 5.7 save/reload tests and must fail instead of silently passing as empty systems; see `docs/niagara-non-empty-authoring-ue57-commandlet-blocker.md`.

## Edge cases
Empty Niagara systems are valid test assets but not proof of visual VFX quality. Live-authored non-empty systems can expose real emitter data in editor runtime while commandlets report zero handles; that mismatch is a blocker unless the packet records a fresh live-editor validation override.

## Examples
For an empty system, run `author-niagara-system --path /Game/Path/NS_Empty --emitter-mode empty --replace-existing`, then validate and observe. For a non-empty stateless sprite system, use `--runtime editor`, then validate, observe, and plan with `--runtime editor` so the packet carries the editor-runtime evidence.

## Stop rules
Stop if VFX graph compatibility or performance-critical data is unknown without waiver.
