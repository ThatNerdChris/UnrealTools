# Niagara Non-Empty Authoring Blocker - UE 5.7 Commandlets

## Summary

Empty `UNiagaraSystem` package creation is production-supported and passes fresh reload validation. Non-empty emitter authoring is blocked in the UE 5.7 commandlet environment tested here: every practical stateful/template/stateless creation route either fails to load required Niagara content or saves back as a zero-emitter system after reload.

Non-empty stateless sprite authoring is now supported through the live UE editor runtime, matching the runtime used by open-source UE AI-agent/MCP projects for Niagara work. The tool treats commandlet zero-handle reports on live-authored non-empty Niagara systems as a blocking commandlet visibility mismatch, then allows `plan --runtime editor` only when fresh live-editor validation sees the real emitter data and no other blocking issue is present.

## Evidence

- Stateful default-module attempt: `.codexuefn/reports/AuthorAssets-20260523162857-03b702e78.json`
- Stateful default-module log: `.codexuefn/logs/UnrealEditor-Cmd-20260523162857-19332dc173a544bbb219fabb8dc098d3.log`
- Template emitter attempt: `.codexuefn/reports/AuthorAssets-20260523163157-3acba9851.json`
- Typed template emitter attempt: `.codexuefn/reports/AuthorAssets-20260523163229-b8c9a3c21.json`
- Pure/combined stateless persistence gate: `.codexuefn/reports/AuthorAssets-20260523164705-b99a6106e.json`
- Build with stateless commandlet APIs: `.codexuefn/logs/Build-20260523164641-bc282168e6d345c0a8cfc6fd3fb01153.log`
- Live-editor Niagara build: `.codexuefn/logs/Build-20260524012723-6d9b574d93aa4e31a018101a60c8bc0d.log`
- Live-editor stateless sprite authoring: `.codexuefn/reports/LiveEditorAuthor-20260524012246-f18693685.json`
- Fresh live-editor validation: `.codexuefn/reports/LiveEditorValidate-20260524012804-078956a79.json`
- Guarded commandlet validation failure for the same asset: `.codexuefn/reports/Validate-20260524012747-803a15c00.json`
- Niagara observation bridge rebuild with regenerated UHT metadata: `.codexuefn/logs/Build-20260524044115-56f8d84c910e4a3db9c09acce113f913.log`
- Empty Niagara commandlet observation: `.codexuefn/reports/Observe-20260524043642-071189cd5.json`
- Live-editor stateless sprite authoring/validation for observation: `.codexuefn/reports/LiveEditorAuthor-20260524043744-55b7bc410.json`, `.codexuefn/reports/LiveEditorValidate-20260524043756-4105aa27d.json`
- Live-editor non-empty Niagara observation: `.codexuefn/reports/LiveEditorObserve-20260524044236-73923bfef.json`
- Commandlet observation of that live-authored asset: `.codexuefn/reports/Observe-20260524044305-1a4c8266d.json`
- Editor-runtime approval packet with accepted Niagara override: `.codexuefn/packets/20260524012822-705bc57fa.json`
- UE-side export report: `.codexuefn/reports/ExecuteExport-20260524012822-705bc57fa.json`
- UEFN bridge attempt with host file preflight: `.codexuefn/reports/VerifyUefn-20260524012918-cd2be322f.json`
- Rollback manifest with pending locked UEFN file: `.codexuefn/rollback/20260524012822-705bc57fa/rollback.json`
- Focused live stateless regression: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless`
- Latest live-editor stateless sprite authoring: `.codexuefn/reports/LiveEditorAuthor-20260524203426-4e6341082.json`
- Latest fresh live-editor validation: `.codexuefn/reports/LiveEditorValidate-20260524203438-e81cc7f8c.json`
- Latest guarded commandlet validation failure for the same asset: `.codexuefn/reports/Validate-20260524203451-47fb2081e.json`
- Latest live-editor observation: `.codexuefn/reports/LiveEditorObserve-20260524203500-682b9abbd.json`
- Latest editor-runtime approval packet with accepted Niagara override: `.codexuefn/packets/20260524203513-14e69b153.json`
- Latest focused crash audit: `.codexuefn/reports/RealSmokeCrashAudit-20260524163419.json`

## What Was Attempted

- `UNiagaraEmitterFactoryNew::InitializeEmitter(..., true)` for a default stateful sprite emitter.
- `FNiagaraEditorUtilities::AddEmitterToSystem` using `/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain`.
- Typed soft object path loading for `NiagaraEmitter'/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain'`.
- Pure stateless emitter creation using `UNiagaraStatelessEmitter`, `FNiagaraStatelessSpawnInfo`, `UNiagaraSpriteRendererProperties`, and `UNiagaraSystem::AddEmitterHandleDirect`.
- UE editor-source-aligned combined setup: add an empty standard emitter handle, attach a `UNiagaraStatelessEmitter`, then switch the handle to `ENiagaraEmitterMode::Stateless`.
- Direct `UPackage::SavePackage` for Niagara assets to bypass editor save utilities.
- Open-source UE AI-agent/MCP variants from `tumourlove/monolith`, `db-lyon/ue-mcp`, and `ChiR24/Unreal_mcp`.
- `UNiagaraSystemFactoryNew::InitializeSystem(..., true)` instead of this project's normal `false` initialization. Result stayed `pre_save_emitter_count = 1`, `post_save_emitter_count = 0`. Evidence: `.codexuefn/reports/AuthorAssets-20260523195619-da7365f7a.json`.
- Editor-owned save path experiment through `UEditorLoadingAndSavingUtils::SavePackages`, inspired by `db-lyon/ue-mcp`'s `SaveLoadedAsset` and `ChiR24/Unreal_mcp`'s safe-save wrapper. Result stayed `pre_save_emitter_count = 1`, `post_save_emitter_count = 0`. Evidence: `.codexuefn/reports/AuthorAssets-20260523195748-da77d19b3.json`.
- Live UE editor C++ bridge authoring using `UNiagaraSystemFactoryNew`, `UNiagaraStatelessEmitter`, `FNiagaraStatelessSpawnInfo`, `UNiagaraSpriteRendererProperties`, and `FNiagaraEditorUtilities::AddEmitterToSystem`. This persisted one stateless emitter, one sprite renderer, `/Niagara/DefaultAssets/DefaultSpriteMaterial`, and spawn rate 60 when validated in a fresh live editor run.

## What The Logs Show

- Default stateful creation fails because required Niagara module assets such as `/Niagara/Modules/Emitter/SpawnRate.SpawnRate` and related module scripts cannot be resolved by the commandlet.
- Template emitter loading fails even though the engine install contains the template `.uasset` on disk.
- Stateless creation produces `pre_save_emitter_count = 1`, but after saving the same in-memory asset reports `post_save_emitter_count = 0`, and fresh validation also reports `emitters.count = 0`.
- Live editor validation of `/Game/CodexAutomationAuthoring/LiveNiagara_202605240122/NS_LiveNiagara_202605240122` reports `emitters.count = 1`, handle name `CodexLiveSprite`, mode `Stateless`, renderer count `1`, material `/Niagara/DefaultAssets/DefaultSpriteMaterial.DefaultSpriteMaterial`, and `spawn_rate.aggregate_spawn_rate = 60`.
- Commandlet validation of the same live-authored package reports zero `UNiagaraSystem::GetEmitterHandles`, but also finds one inner `NiagaraStatelessEmitter` and one `NiagaraSpriteRendererProperties`. It now fails with `niagara.emitter_handles_empty_with_inner_emitters` and `validation.failed_fields` instead of passing.
- Live editor observation of `/Game/CodexAutomationAuthoring/LiveNiagaraObserve_20260524003743/NS_LiveNiagaraObserve_20260524003743` reports `status=observation_bundle_ready`, `visual_status=rendered`, `unknown_is_pass=false`, one rendered `niagara_system_summary` PNG, `emitter_count=1`, `enabled_emitter_count=1`, `stateless_emitter_count=1`, `renderer_count=1`, `material_count=1`, `spawn_parameter_count=1`, `aggregate_spawn_rate=60`, valid fixed bounds, and no zero-handle mismatch.
- Commandlet observation of the same live-authored observation asset still fails validation with `niagara.emitter_handles_empty_with_inner_emitters`, but renders a `niagara_system_summary` PNG with `status=rendered_with_warnings`, `inner_stateless_emitter_count=1`, `inner_renderer_count=1`, and `zero_handle_inner_emitter_mismatch=true`, so the visibility mismatch remains explicit instead of becoming a visual pass claim.
- The focused 2026-05-24 regression authored `/Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260524163426/NS_LiveStateless_20260524163426`, validated it in a separate live editor process with one enabled stateless emitter, one renderer, one material, spawn rate 60, and `unknown_is_pass=false`, then proved commandlet validation fails with `niagara.emitter_handles_empty_with_inner_emitters` instead of converting the asset into a pass.
- The same focused regression rendered a live `niagara_system_summary` PNG and produced an editor-runtime plan packet with `validation.commandlet_validation_overridden=true`, accepted only the Niagara handle mismatch plus follow-on `validation.failed_fields`, and recorded zero new or changed real UE/UEFN crash dump directories.

## Current Behavior

- `--emitter-mode empty` is supported and validated.
- `--emitter-mode default-sprite` and `stateless-sprite` default to the live UE editor runtime unless `--runtime commandlet` is explicitly requested. The tested live-editor path supports a stateless sprite emitter with spawn rate and material evidence.
- `--emitter-mode template` remains experimental because template loading still needs more live-editor coverage.
- `observe` now renders deterministic `niagara_system_summary` PNGs from real `UNiagaraSystem` data. Empty commandlet-authored systems render zero-emitter/zero-spawn evidence in commandlet runtime. Live-authored non-empty systems should use `observe --runtime editor` to render emitter, renderer, material, spawn-rate, and bounds evidence from the runtime that exposes those handles.
- Commandlet non-empty experiments still fail if the persisted report has no usable emitter handles.
- Export/approval gates cannot silently treat failed non-empty VFX authoring as production-ready content. Editor-runtime plans must include the commandlet baseline, fresh live-editor validation, and an accepted override limited to `niagara.emitter_handles_empty_with_inner_emitters` plus its `validation.failed_fields` follow-on.
- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless` is the focused regression gate for this path. It asserts live authoring evidence, fresh live validation, explicit commandlet failure, live observation output, editor-runtime plan override, and no new real crash dump directories.

## Future Work

Resolve the remaining commandlet-only blocker only with a real UE/UEFN-backed path that persists non-empty emitters across a fresh commandlet reload. Likely options are a deeper Niagara editor toolkit/viewmodel execution path, an Epic-provided commandlet-safe Niagara authoring API, or a fixed engine/plugin content mount issue for Niagara template/module assets.

UEFN project ingestion remains unproven for the latest live-authored Niagara export because the already-running UEFN editor did not expose a Python remote-execution node. Host preflight confirmed the exported `.uasset` exists under UEFN Content, but the bridge correctly failed overall with `uefn.remote_node_not_found`. Current UEFN bridge diagnostics prefer live remote when a node advertises, otherwise the pending/manual bridge; startup/commandlet launch modes are guarded diagnostics. The manual bridge can run in an already-open editor only when `pending-status` reports `manual_bridge_activation.status=available_current_session` after proving Python interpreter initialization; the latest settings-only UEFN state instead reports `not_proven_python_interpreter_not_initialized` and remains non-pass.

See `docs/open-source-ai-ue-agent-hard-limit-research-2026-05-23.md` for external-project research. The currently inspected open-source AI-agent projects solve Niagara emitter persistence only in a live editor bridge context; their patterns did not survive this project's commandlet save/reload gate.
