# sandbox_project_safety

## Scope
Operate inside the UE5 sandbox project only. Use the live UEFN project solely as an approved export target. This skill applies before any import, repair, validation, migration, rollback, or generated asset work.

## Non-goals
Do not design full levels, author Verse devices, edit live UEFN maps, or manually type guessed project paths. Do not treat screenshots, chat claims, or unsaved editor state as source of truth.

## Required tools
Use `CodexUefnTools.Cli` for config, discovery, plugin install/build, validation, planning, approval, export, rollback, and quarantine. Use `CodexAssetAutomationCommandlet` through the CLI for UE state, asset registry data, dependencies, and direct migration.

## Required checks
Confirm the sandbox `.uproject`, UE editor executable, UEFN `.uefnproject`, UEFN `Content` path, and plugin install path from config or discovery. Verify paths are absolute, canonical, and inside the intended roots before any write.

## Measurements and validators
Require commandlet reports for assets and dependency closure. Treat missing, stale, or unknown results as blocked or waiver-required. Unknown is never pass.

## Repair loop
Snapshot or record file hashes before side effects. Make scoped sandbox changes, save assets in UE, validate, compare before/after evidence, and only then plan export.

## UEFN and platform notes
The live UEFN project is protected. UE validity is not UEFN validity. Favor Nintendo Switch budgets while preserving current-gen quality; use warnings unless a limit is proven by official docs or policy.

## LLM strengths and weaknesses
Use GPT for diagnosis, tradeoffs, repair planning, and log interpretation. Do not let GPT infer editor state, dependency closure, path safety, geometry validity, or export safety without tool evidence.

## Failure modes
Stale approvals, locked files, unsaved packages, missing dependencies, wrong mount points, path traversal, editor/UEFN version drift, and silent validation gaps.

## Approval requirements
No live UEFN writes without an approved packet showing files, dependencies, conflicts, validation, risks, hashes, and rollback data.

## Logs and regression
Keep CLI reports, commandlet logs, approval packets, and rollback manifests under `.codexuefn/`. Regression means rerunning validation and a packet plan after tool or engine changes.

## Stop rules
Stop before side effects if config is ambiguous, destination is outside UEFN Content, validation has errors, approval is stale, or rollback cannot be prepared.
