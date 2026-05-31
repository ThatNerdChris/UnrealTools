# 0001-crash-status-golden-deterministic
Origin report: seed (overseer-identified; foundation for a reliable green-gate)
Intent: make the crash-status golden characterization case deterministic so the suite's
green-gate is reliable for the autonomous loop.
Task: The golden case for `crash-status` hashes a snapshot that contains UNNORMALIZED real
machine state — e.g. the `exists` booleans and crash counts for real crash roots like
<LOCALAPPDATA>\UnrealEditorFortnite\Saved\Crashes. Its hash therefore flips with machine
state (a clean re-run currently FAILS even though Codex's run passed). Make this case
independent of real machine crash state, either by (a) normalizing the machine-dependent
fields (real-crash-root existence/counts) in the golden snapshot normalizer, or (b)
configuring the test fixture's crash roots to fixture-local isolated paths only. Re-baseline
the golden hash deterministically.
Done when:
- The crash-status golden case passes and its hashed snapshot contains no unnormalized
  real-machine crash-directory state.
- Demonstrated determinism: the crash-status snapshot hash is identical across two runs
  taken with deliberately different real-crash-dir state (document the demonstration).
- Full green-gate passes; only test/fixture files change (no crash-status command behavior
  change). If isolation requires a tiny production change, it must be behavior-neutral and
  documented.
Constraints: do not weaken any other test. HALT-ON-AMBIGUITY if making it deterministic
would require changing crash-status behavior. Process this goal FIRST — the gate's
reliability depends on it.
PASS: crash-status and archive-crashes golden fixtures now isolate host crash roots via `CODEX_CRASH_STATUS_LOCALAPPDATA_ROOT`; full green-gate passed and the crash-status hash stayed `d7a9fb1609d8a052be5338ee0797696f58b63880cd0762daf5977f1b39bc7364` before/after a real `%LOCALAPPDATA%\\UnrealEditorFortnite\\Saved\\Crashes\\CodexGoldenProbe-*` toggle.
