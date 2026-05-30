# UnrealTools Improvement Loop — Protocol
Goal: evolve the tooling into an instrument an AI artist can use without fighting it.
The ASSET is a disposable probe; the TOOL is the product. Success is measured on the
tool's expressiveness and reliability, never on asset quality.
## Roles
- ENGINE  (nonstop Codex /goal): uses the tool to attempt CHALLENGES; on friction it
  writes a grounded report to ops/reports/pending/. It NEVER edits tools.
- OVERSEER (Codex, scheduled every 6h, read + write-ops only): triages reports, writes
  bounded fix-goals to ops/goals/pending/, maintains ops/DIGEST.md. NEVER edits code.
- HANDS   (hourly Codex cron + fix-worker): applies each fix-goal verbatim through the
  green-gate; commits only if green; else reverts and reports.
## Files & lifecycle
- ops/STATUS.md          single source of loop state (below). Update after acting.
- ops/DIGEST.md          human-facing summary for the project owner.
- ops/CHALLENGES.md      the finish line: the fixed battery + per-challenge status.
- ops/goals/pending/     fix-goals from OVERSEER. HANDS consume -> ops/goals/done/.
- ops/reports/pending/   grounded friction reports from ENGINE. OVERSEER -> reviewed/.
- ops/templates/         GOAL-TEMPLATE.md, REPORT-TEMPLATE.md (use verbatim structure).
Directories are the source of truth; STATUS.md mirrors them for humans.
Everyone runs `git pull` before acting and commits ONLY their lane:
OVERSEER commits ops/ only; HANDS commit ops/ + gated code changes; ENGINE commits ops/
+ disposable test assets. Push after every change.
## Green-gate (a fix lands ONLY if ALL pass)
1. dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release  (0 warn / 0 err)
2. dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release  (all green)
3. git diff --check  (clean)
4. The report's blocking repro now SUCCEEDS, committed as a permanent regression test.
If any fail: revert the change, mark the goal FAILED, write a report. Never commit red.
## Non-negotiable guardrails
- Reports must be GROUNDED: exact commands, the actual blocker/error, a minimal repro.
  No vibes, no "felt cumbersome" without a reproduction.
- HALT-ON-AMBIGUITY: on a red suite you can't fix cleanly, a real behavior-change
  decision, anything destructive, or no progress after 3 cycles -> set loop:blocked,
  write a report, STOP. Never barrel through. Never weaken/skip/delete a test or gate.
- Blast radius: work on tooling code (git-revertible) + disposable /Game/CodexAutomation*
  assets. Back up real UE/UEFN projects before any real write. Never enable the
  quarantined widget PIE probe. Capture crashes via crash-status; never hide them.
- Visuals verify "did it roughly work" and steer iteration; they are NOT an AAA-quality
  judge. Aesthetic quality is the artist's call, not a gate.
## Convergence
When every CHALLENGES item is status:passed (tool did it cleanly, no blocker), set
loop:converged in STATUS.md and STOP; DIGEST.md asks the owner for the next battery.
