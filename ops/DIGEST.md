# Owner Digest

Updated 2026-06-01 (overseer). Glance here anytime.

## Status
- Pilot domain: materials. Loop is currently BLOCKED — not on plumbing, but on **4 capability design decisions** (see "Needs your decision").
- Protocol v2 (fast-lane self-dispatch + post-hoc review) is now committed (`ops/PROTOCOL-v2.md`). v1 still runs until you swap the cron prompts.

## Landed (verified)
- Seed 0001: crash-status golden made deterministic (the previously-flaky test). Full suite independently re-run: 10/10 green.
- Seed 0002: export now migrates dependency packages and fails clearly on incomplete staging (the "exit 0 but staged 0 of 6" bug). Regression test added.
- 0003: `author-material` / `-function` / `-instance` now FAIL CLOSED on unsupported flags instead of silently ignoring them and reporting success (a real honesty bug the loop caught). Regression-tested, green-gate passed.

## Needs your decision (the loop is blocked on these)
The 4 capability features each correctly halted under halt-on-ambiguity — Codex found the repo has **no existing public contract** for them and they need owner-visible API/scope decisions before implementation. These are the substantive "recipe-book -> instrument" features:
- Custom/HLSL expression node in `author-material` (report: ops/reports/pending/...custom-hlsl)
- World-space / triplanar projection inputs (report: ...triplanar-worldspace-projection)
- Composable material **layer-stack** authoring (report: ...two-layer-material-composition)
- Arbitrary **procedural node-network** authoring (report: ...procedural-node-network)
Decision needed: the CLI surface + scope for each. The overseer can propose concrete designs for your sign-off on request.

## Challenge progress
- 2/6 passed (reusable material function; iterative wet-asphalt lookdev). 4 blocked pending the design decisions above.

## Cadence (being fixed this session)
- Overseer review routine is being set to hourly, Opus 4.8, max thinking, with a self-contained prompt.
- Recommended Codex-side fix so it never stalls: fold the engine into the hourly Codex cron (apply fixes, then attempt the next challenge) so blocked challenges are re-attempted automatically once fixes land.
