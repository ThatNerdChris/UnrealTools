# Owner Digest

Updated 2026-06-01 (overseer manual triage). Glance here anytime.

## Status
- Pilot domain: materials. The loop was BLOCKED for ~1.5 days because the overseer review cron interval was too long, so the 4 blocker reports were never triaged. Now unblocked.

## Landed (verified)
- Seed 0001: crash-status golden made deterministic. The previously-flaky test is fixed — I re-ran the full suite independently: 10/10 green, including the case that used to fail for me.
- Seed 0002: export now migrates dependency packages and fails clearly on incomplete staging (the "exit 0 but staged 0 of 6 files" bug). Regression test added.

## Just queued (5 fix-goals for Codex)
- 0003 fail-closed on unsupported material options — fixes a real honesty bug: author-material silently ignored `--custom-hlsl` and triplanar intent and reported success. (Must-first.)
- 0004 custom-HLSL expression support; 0005 world-space/triplanar; 0006 composable layer-stack; 0007 procedural node-network.

## Watch (the substantive instrument items)
- 0006 (layer-stack) and 0007 (procedural graph) are the big recipe-book -> instrument features. Queued with halt-on-ambiguity: if Codex hits a design fork it will stop and report for your call rather than guess.

## Needs your decision / action (two cadence fixes so this never stalls again)
1. Set the overseer review cron to hourly on your persistent mechanism (the one you used 2 days ago) — my side can only make session-only crons.
2. Make Codex re-attempt challenges after fixes land. The engine stops when blocked and is not auto-restarted, so even with fixes queued it will not retry challenges 1-4 until it is re-launched. Recommended fix: fold the engine into the hourly Codex cron (apply pending fixes, then attempt the next not-passed challenge).

## Challenge progress
- 2/6 passed (reusable material function; iterative wet-asphalt lookdev). 4 attempted-blocked, now with fixes queued.
