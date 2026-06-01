# North Star — the standard every agent and the overseer MUST enforce

Non-negotiable goal context. Read before triaging, auditing, or building anything.

## What we are building
The AI model is the ARTIST; this project is the TOOLKIT/INSTRUMENT it works through. End goal: an AI toolkit that lets an agent create, download, edit, validate, observe, repair, approve, export, roll back, and test UE5/UEFN assets with high accuracy and quality — through tools that are measurable and easy for an LLM to use correctly. The toolkit enables the work; it does not contain the creativity.

## A capability is GOOD only if it passes ALL of these (the instrument test)
1. MEASURABLE — gives clear, verifiable feedback (deterministic reports/evidence) on what it actually produced. "It worked" must be checkable, not asserted.
2. ERGONOMIC FOR AN LLM — minimizes input steps, removes guesswork, and complements intent-level reasoning instead of fighting it. Forcing the model to guess, or to micromanage many fiddly low-level steps, FAILS this even if technically capable.
3. GENERAL REACH — the agent can accomplish its actual intent, not just pick from a fixed list.
4. HONEST — never silently ignores requested intent or reports success it did not achieve; unsupported intent fails closed with a clear message.

## The design pattern that satisfies all four
Offer INTENT-LEVEL operations at the highest reliable altitude, PLUS structured, composable escape hatches for when the intent cannot be expressed safely at that level. Example: "build a triplanar material from this structured graph spec" (one validated description) beats both a `--triplanar` preset (no reach) and 60 hand-issued node/pin commands (no ergonomics).

## Two failure modes to reject (both equally wrong)
- DEAD-END MENU (no reach): canned presets/styles/templates that silently refuse or ignore off-menu intent. The agent can only make what's on the menu.
- FIDDLY PRIMITIVE PILE (no ergonomics): a maximally-general low-level API that forces the model into many fragile steps and guessing. General, but it RUNS COUNTER to the goal — reject it too.

## Quality is the artist's job, not the tool's
Aesthetic quality of the asset is the model-artist's judgment and improves as models do. The tool's job is to ENABLE high accuracy and quality and make output measurable. Do NOT build a fake "AAA quality" gate or score asset beauty. Judge the TOOL on accuracy, reach, ergonomics, measurability, and reliability.

## Honesty & proof boundaries (the floor — non-negotiable)
Never assert a result not produced; never weaken a gate to reach green; unsupported intent fails closed. Keep proof claims strictly separate and never overstated: host file staging-integrity vs. UEFN reflection / asset-registry visibility vs. full in-UEFN ingestion vs. publishing are DIFFERENT claims — label what is not proven as NOT-PROVEN. The safety invariants (approval packets, content hashes, stale-approval detection, overwrite gating, rollback, quarantine) are non-negotiable.

## How challenges are used
Challenge-battery items are ACCEPTANCE TESTS for general capabilities — not a feature checklist. Satisfying one with a one-off canned feature that doesn't generalize, OR with a low-level pile an LLM can't use in few steps, does NOT count.
