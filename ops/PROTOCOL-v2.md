# Protocol v2 — Fast-lane self-dispatch + post-hoc overseer review

Extends `ops/README.md`. When the v2 crons are active, this supersedes the v1 flow where the overseer triaged every report before any fix. Everything in README.md still applies (green-gate, grounded reports, halt-on-ambiguity, convergence bar, blast-radius limits, never weaken gates).

## The change
Codex no longer waits for overseer triage on bounded fixes. It classifies each friction item and either LANDS it immediately (fast lane) or ESCALATES it to the overseer (design lane). The overseer becomes a post-hoc auditor + escalation gate, out of the per-fix hot loop.

## Classifier (Codex applies per item; bias to ESCALATE when in doubt)
FAST LANE — implement + land if green — ALL must hold:
- test-only, OR a bug/correctness/honesty fix restoring intended behavior, OR a small additive change fully specified by its report with NO design fork;
- does NOT change existing command contracts/output schemas (existing golden hashes stay byte-identical), the safety/approval model, or C++ runtime behavior;
- success is OBJECTIVE and fully captured by the green-gate + a regression test built from the blocking repro;
- touches only repo code/tests + disposable /Game/CodexAutomation* assets (git-revertible); no real-project/system/destructive actions;
- isolated, individually-revertible commit.

ESCALATE — do NOT land; write to `ops/escalations/` — ANY of:
- a new authoring surface/capability, or any design/scope choice;
- touches existing behavior/contracts/safety/plugin-runtime, or real projects/system;
- ambiguous root cause, or success not objectively green-gate-capturable;
- when in doubt.

## Backpressure cap
At most 3 auto-landed-but-unreviewed fixes outstanding (count `reviewed: no` entries in `ops/REVIEW-LOG.md`). At the cap, Codex PAUSES the fast lane (keeps escalating + attempting challenges) until the overseer reviews and clears it. Prevents racing ahead of review.

## Files
- `ops/REVIEW-LOG.md` — one entry per auto-landed fast-lane fix: commit hash, report resolved, what changed, green-gate evidence, regression test, and a `reviewed:` field the overseer sets.
- `ops/escalations/` — items awaiting overseer pre-gate; overseer moves handled ones to `ops/escalations/reviewed/`.

## Codex (hands + engine) per run
1. `git pull`.
2. Apply overseer-approved goals in `ops/goals/pending/` (one at a time, full green-gate; pass -> commit + `done/`; fail -> revert + FAILED + report).
3. Fast-lane self-dispatch (only while below the cap): for each open friction item meeting ALL fast-lane criteria, implement + full green-gate + regression-from-repro; if green, commit isolated + append a `REVIEW-LOG.md` entry. Else -> `ops/escalations/`. When in doubt, escalate.
4. Attempt the next not-passed challenge; success -> passed; friction -> classify (fast-lane or escalate).
5. Update STATUS/CHALLENGES; commit ops/ + green code; push.

## Overseer (post-hoc) per run
1. `git pull`.
2. CHEAP GATE: no unreviewed REVIEW-LOG entries AND empty `escalations/` AND loop_state not blocked/converged -> stop.
3. Audit each unreviewed REVIEW-LOG fix against its report + evidence + regression test. Sound -> mark `reviewed: ok`. Wrong/low-quality/over-reach/misclassified -> `git revert` it (or write a corrective goal) and note why in DIGEST.
4. Pre-gate escalations -> bounded, fully-specified goals in `ops/goals/pending/`, or, if it is a genuine owner call you cannot safely make, add a framed entry (question + options + your recommendation + what it unblocks) to `ops/DECISIONS-NEEDED.md` and increment `owner_decisions_pending` in STATUS. `ops/DECISIONS-NEEDED.md` is the SINGLE owner-decision inbox — only the overseer writes there; never route the owner through DIGEST or raw escalations. Move handled escalations to `escalations/reviewed/`.
5. Update STATUS + DIGEST; commit ops/; push.

## Phase-in (recommended)
Start the fast lane with ONLY the safest classes (test-only + objective bug/honesty fixes). Keep capability / new-surface work ESCALATED until several fast-lane fixes have landed AND been confirmed sound in post-hoc review. Widen once trusted. The cap of 3 keeps the overseer from ever falling far behind.
