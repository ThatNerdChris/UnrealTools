# UnrealTools Agent Guide

## Operating Model

This repository is a production UE5/UEFN automation workspace. Work against the configured real projects unless the user explicitly requests a disposable sandbox:

- UE sandbox project: `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Unreal_5_Test_Here.uproject`.
- UEFN target project: `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\UEFN_Test_Here.uefnproject`.
- Runtime state, evidence, packets, rollback manifests, quarantine records, and logs live under `.codexuefn/`.

Use deterministic CLI reports, UE/UEFN logs, rendered observation bundles, and audit JSON as proof. Do not treat prose, visual intuition, or a clean process exit as proof when the tool report says a validation failed.

## Skill Loading Protocol

Before starting a nontrivial task, classify the request by domain and read only the relevant repo-local skills:

1. Start with `skills/README.md` to select the narrow skill set.
2. Read each selected `skills/<domain>/SKILL.md` before changing assets, docs, validators, or workflow behavior in that domain.
3. Add shared skills only when they apply: safety for real project writes, validation/repair for failing reports, observation bundles for visual proof, approval/rollback and UEFN export/import for target writes, and quarantine for downloaded or external assets.
4. Do not load every skill by default. Keep context focused on the requested domain and the exact proof gate.
5. If a skill points to a blocker doc or evidence file, read that reference only when it affects the current decision.

For example, if the user asks to make a material, read `skills/materials/SKILL.md`. If the request includes material instances, also read `skills/material_instances/SKILL.md`. If the material uses imported textures, read `skills/textures/SKILL.md`. If export is requested, add `skills/uefn_export_import/SKILL.md` and `skills/approval_rollback/SKILL.md`.

## Runtime Boundaries

- Use live UE editor runtime for complex material graphs, material functions, material instances, widgets that need Slate/UMG runtime evidence, and non-empty Niagara authoring when the skill or docs require it.
- Use commandlet paths for deterministic import, validation, repair, observation, packet planning, UE-side migration/export, rollback, and failure reports where supported.
- Do not claim UEFN publishing, moderation, memory calculation, full Python `load_asset` package-load verification, or publishability unless a current report proves that exact gate.
- Direct UE-side migration/export is the normal UEFN content path. `verify-uefn` must distinguish Tier 1 host staging integrity, Tier 2 UEFN platform-aligned visibility through reflection/Asset Registry/CmdLink Asset Registry, optional best-effort remote load checks, and manual Epic-owned publishing/memory/moderation steps.
- Treat host staging as STAGING INTEGRITY ONLY. It proves current files under the configured UEFN Content directory match recorded SHA-256/size evidence; it does not prove UEFN ingestion.
- Use the UEFN Python remote path only when an already-open UEFN editor genuinely advertises a remote-execution node. Retired startup, commandlet, pending/manual, HTTP bridge, and settings-mode transports are historical diagnostics and must not be used to imply a current UEFN outcome.

## Verification

Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check-skill-contract.ps1` after changing `AGENTS.md`, `skills/README.md`, any `skills/*/SKILL.md`, or the skill contract script.

For implementation work, also run the narrowest deterministic gate that proves the change:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` for CLI/plugin-facing code changes.
- `scripts/run-real-smoke.ps1` with the focused switch for real UE/UEFN workflow changes.
- `ue5-production-audit` for UE5-only readiness claims.
- `builddoc-audit` for the broader repo contract and UEFN-facing completion claims.

## Change Discipline

Keep edits scoped to the requested domain. Preserve user or generated changes already present in the worktree. Do not reset, delete, or overwrite unrelated files. For live assets and export tests, prefer isolated generated paths and explicit rollback evidence.
