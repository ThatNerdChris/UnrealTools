# Finish-Line Verification & Hardening Pass

Run a comprehensive verification-and-hardening pass over `<REPO_ROOT>` to get the project to a **proven** finish line: every supported workflow demonstrably works, every failure gate demonstrably refuses, and all of it is backed by committed, reproducible evidence â€” **without changing the behavior of anything that already works.**

This is a long pass. Take the hours you need (up to ~24h is fine). Quality and honesty matter, not speed.

## Operating principles (apply throughout)

- **Verification-first.** This pass primarily *proves* correctness and writes committed evidence. Change production behavior ONLY to fix a genuine, unambiguous defect, and only with its own isolated commit, a clear rationale, and a mutation-verified regression test. For ANY ambiguous finding (unclear whether it is a bug or intended), STOP and report it for the overseer to decide â€” do not change it.
- **Do not regress what works.** These already work and must stay intact:
  - the safety/approval model (approval hashes, stale detection, overwrite gating, rollback, quarantine);
  - the 67 mutation-verified refusal cases in `tests/CodexUefnTools.Tests/SafetyRefusalTests.cs`;
  - the honest UEFN verification tiers (`staging-integrity` / `reflection` / `asset-registry` / `cmdlink-asset-registry` / optional `remote`);
  - the compiling C++ plugin.
  The full test suite (`dotnet run --project tests/CodexUefnTools.Tests/CodexUefnTools.Tests.csproj -c Release`) must be GREEN at the end of every workstream, and the existing happy-path golden hashes must stay byte-identical unless you are fixing a documented defect (then record oldâ†’new).
- **Evidence or it didn't happen.** Every claim must be backed by a committed evidence artifact containing REAL recorded command output (copied verbatim) plus the exact commands to reproduce it. No summaries in place of real output. Model the format on `docs/goals/safety-refusal-coverage-evidence.md`.
- **Honesty mandate.** Never assert a result you did not produce. Never weaken, skip, or delete a test or gate to reach green. If something cannot be proven, write it down with the reason and the closest evidence achieved.
- **PC-control safety.** Before ANY write to the real UE sandbox project or the real UEFN project, create a restorable backup/snapshot and record its path in the evidence. Use the tool's own `plan â†’ approve â†’ export â†’ rollback` workflow for real UEFN writes; isolate all generated assets under dedicated `/Game/CodexAutomation*` paths. Never enable quarantined/unsafe probes (e.g., the widget PIE viewport probe). Capture any crash as evidence via `crash-status`; never hide a crash; never loop on a crashing operation.
- **Durable progress.** Commit AND push each workstream's evidence as you finish it, so progress survives even if the run stops.

## Real-engine write target (overseer default)

Default: operate against the **configured real UE5 and UEFN projects** (per `AGENTS.md`), but only through the tool's own safety workflow â€” mandatory backup/snapshot first, generated assets isolated under `/Game/CodexAutomation*`, and a rollback manifest for every real write. If the overseer instead instructs a disposable copy, point the config there first and record that in the evidence. Do not perform real writes without a recorded backup.

## Workstream A â€” Full mutation-verified failure coverage (offline, deterministic; do FIRST)

Extend the proven safety-refusal pattern to EVERY command's failure and edge paths, not just safety refusals. For each command (`discover`, `init`, `import`, `validate`, `observe`, all `author-*`, all `repair-*`, `plan`, `approve`, `export`, `verify-uefn`, `rollback`, `quarantine`, the audits), ensure adversarial tests exist that assert correct refusal/handling, and MUTATION-VERIFY each: temporarily disable only that gate, build, run the test, confirm it goes RED, restore exactly.

Commit `docs/goals/evidence/cli-failure-coverage.md` with one row per gate: `file:line` + condition, the one-line mutation, and the recorded RED output verbatim. **Critical:** report every gate that does NOT go red when disabled as an uncovered hole â€” add the missing test and mutation-verify it. All mutations reverted; production byte-identical at the end; tree clean except the new test files + evidence doc.

## Workstream B â€” Audit/claim honesty reconciliation (offline; do SECOND)

For `builddoc-audit`, `ue5-production-audit`, and `uefn-export-audit`, verify that every status/claim they emit maps to real underlying evidence and does not overstate (consistent with the honest-tier work already done). Where a status overclaims, correct the wording only (never fabricate a pass).

Commit `docs/goals/evidence/audit-honesty.md` mapping each audit claim â†’ the evidence that backs it â†’ verdict (`accurate` / `corrected` / `cannot-verify`). Keep the audits green or honestly downgraded; do not weaken a gate to keep it green.

## Workstream C â€” Real-engine end-to-end proof (real UE5 + honest UEFN tiers; do LAST)

Using the real CLI against the REAL UE5 sandbox editor (and the real UEFN project for export/verify), prove every supported workflow actually works in reality, not just against the test fake. Drive: `import` (multiple real formats), `validate`, `repair`, author static mesh / material / material-instance / widget / niagara / control rig / skeleton, `observe` (capture renders), `plan â†’ approve â†’ export` into UEFN Content, and `verify-uefn` at each honest tier. Reuse `scripts/run-real-smoke.ps1` where it fits.

Commit `docs/goals/evidence/real-engine-e2e.md` with a per-workflow row: command run, real report/render/screenshot path, exit code, PASS/FAIL, and reproduce command. Because this exercises the C++ plugin, it also serves as the plugin behavior proof. Be honest about the UEFN ceiling: workflows that cannot be fully proven (e.g., in-UEFN load/publish) are marked NOT-PROVEN with the reason and the closest evidence (staging hash + reflection/asset-registry visibility) â€” do NOT fake a pass.

## Definition of "good" / DONE (audit against these)

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` is 0 warnings / 0 errors; the full test suite is GREEN (all existing tests including the 67 refusal cases, plus any you add); `git diff --check` is clean.
- The four evidence artifacts exist, are committed AND pushed, each with REAL recorded output and exact reproduce commands: `cli-failure-coverage.md`, `audit-honesty.md`, `real-engine-e2e.md`, and a final `STATE-OF-PROJECT.md` (all under `docs/goals/evidence/`).
- `STATE-OF-PROJECT.md` enumerates: what is now proven (with artifact links); what remains genuinely unprovable and why (the UEFN ceiling, anything needing hardware/login you lack); every defect found (fixed-with-test, or reported-for-decision); and the exact commands to reproduce all evidence.
- No production behavior changed except isolated, documented, test-backed bug fixes; happy-path golden hashes byte-identical unless a fix is documented oldâ†’new.

## Blocked stop condition

- If proving something would require changing the behavior of something that already works, DO NOT change it â€” leave it green and report the conflict in `STATE-OF-PROJECT.md`.
- If a real-engine step crashes or hits the UEFN ceiling, capture the evidence, mark it NOT-PROVEN with the reason, and move on â€” never fake a pass, never loop on a crash.
- If you find a real defect that is not unambiguous-and-isolated to fix, STOP that item and report it for overseer decision rather than risking working behavior.
- Do not report "finished" while any of the four evidence artifacts is missing, any existing test is red, or any production change lacks a test and rationale.
