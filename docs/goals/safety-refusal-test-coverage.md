Close the safety-refusal test coverage gap in the CodexUefnTools CLI at C:\Users\user\Desktop\UnrealTools so that a green test run actually proves the safety model works, not just that the happy path is stable. This is a TEST-ONLY task: do not change production safety logic.

## Why this is needed (proven, not theoretical)

The golden/characterization suite only exercises happy-path fixtures. `CreateApprovalPacket` hardcodes a matching packet hash, `expiresUtc=2099`, and `conflictCount=0`, so the CLI's refusal branches are never entered by any test. This was confirmed by mutation testing: disabling BOTH the stale-approval-hash gate and the expiry gate in `Program.PlanApprovalExport.cs` left all 8 tests green. A control mutation (breaking `IsGameAssetPath`) correctly turned a test red, so the suite has teeth on what it covers — it simply does not cover the safety refusals, which are the entire point of the tool.

## Outcome

Every safety refusal in the safety-relevant commands is exercised by an adversarial test that drives the CLI into the unsafe condition and asserts it refuses. "Tests green" comes to mean "the safety model fires when it should," and each refusal test is proven to fail if its gate is removed.

## Investigate first (report before writing any tests)

Enumerate every safety refusal — every place the CLI fails, blocks, exits non-zero, or emits a blocking issue specifically to PROTECT the user — across `approve`, `export`, `plan`, import/provenance, `quarantine`, and `rollback`. Known examples to confirm and extend:

- stale approved packet hash (`Program.PlanApprovalExport.cs:808`)
- expired approval (`Program.PlanApprovalExport.cs:812`)
- approve-time packet content hash mismatch (`Program.PlanApprovalExport.cs:737`)
- overwrite-conflict with no `--overwrite` decision (the `overwrite_decision_required` gate)
- conflict-policy mismatches (approving `YES` on a `--conflict skip` plan; `NO` on a `--conflict overwrite` plan)
- provenance `source_hash_mismatch` / `source_file_changed` (`Program.ImportProvenance.cs`)
- quarantine/rollback hash-mismatch gates (`Program.QuarantineRollback.cs`)

Post the full inventory before proceeding.

## Then add adversarial coverage

For each enumerated refusal, add an adversarial fixture + test that puts the CLI into the unsafe condition and asserts it REFUSES: the correct non-zero exit code AND the specific error code/message. Add this coverage additively — do not modify the existing happy-path fixtures.

## Verification surface (audit against these — completion is mutation-verified, not "tests added and green")

A test that passes whether or not its gate exists is worthless and is explicitly disallowed. For every new refusal test, prove it has teeth: temporarily disable ONLY that one production gate, confirm the new test goes RED, then restore the gate exactly. Deliver a mapping table — gate -> test -> "gate disabled => this test failed" evidence. Revert every mutation; at the end the production code must be byte-identical to its committed state and the tree clean.

- every enumerated safety refusal has at least one adversarial test asserting refusal
- each is mutation-verified with recorded red-on-disable evidence
- all previously-passing tests still pass
- the happy-path golden hash for every existing command is byte-identical (new coverage is purely additive)
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` stays 0 warnings / 0 errors
- `dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release` is green
- `git diff --check` is clean

## Constraints (must not regress)

- Do NOT weaken, delete, relax, or "fix" any production safety gate to reach green — this task only adds tests.
- Do not modify existing happy-path fixtures or any existing golden hash.
- New tests must be deterministic and offline, using the existing fake-external-tool fixture; do not require a real engine.
- Do not touch `.codexuefn/` or the real UE/UEFN projects.
- Work in small, separately-labeled commits; never weaken or skip a test to pass.

## Blocked stop condition

- If an adversarial test reveals that the CLI does NOT actually refuse when it should — i.e., you found a real safety bug, not just a missing test — STOP, leave production code unchanged, and report it prominently as a discovered defect for my decision. Do not silently change the gate.
- If a particular refusal genuinely cannot be triggered deterministically without a real engine, do not fake it — record it as out-of-reach-for-fast-tests and flag it for the real-engine smoke layer.
- End with a report: the full gate inventory, tests added, per-gate mutation red/green evidence, anything found to be a real bug, and anything punted to the real-engine layer.
