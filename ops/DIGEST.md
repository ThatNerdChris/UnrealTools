# Owner Digest

Updated 2026-06-01 (overseer). Glance here anytime.

## Status
- Pilot domain: materials. Loop is RUNNING again. **Nothing needs you right now** (`owner_decisions_pending: 0`).
- The end-goal standard is now durable in `ops/NORTH-STAR.md` and hard-coded into the overseer routine: this is an INSTRUMENT (general, composable), not a recipe book.

## Landed (verified)
- Seed 0001: crash-status golden made deterministic.
- Seed 0002: export migrates dependency packages and fails clearly on incomplete staging.
- 0003: author-material / -function / -instance fail closed on unsupported flags (honesty fix).

## Decided & queued
- **D1–D4 resolved → build the instrument, not four canned features.** You judged the "focused first version" recommendations to be recipe-book shortcuts. Now queued as one goal: **0008 — composable material node-graph authoring** (place any node, wire any connection). The four challenges are acceptance tests it must pass *by composition*, not via bespoke commands/flags/templates. This is the substantive instrument work and the largest item so far; Codex will likely deliver it incrementally and may escalate genuine design forks.

## Challenge progress
- 2/6 passed (reusable material function; iterative wet-asphalt lookdev). Challenges 1–4 will pass once 0008 lands (by composition).

## Open operational item (for you)
- Two Codex agents are sharing one working directory (the loop + an OSS-readiness agent), which is causing git branch/ref collisions. Give each agent its own clone or git worktree before scaling to more domains.
