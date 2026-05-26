# approval_rollback

## Scope
Create, approve, enforce, and roll back export packets for UEFN writes.

## Non-goals
Do not treat chat approval as a substitute for packet approval. Do not overwrite or delete live target files without rollback metadata.

## Required tools
Use `codex-uefn plan`, `approve`, `export`, post-export `verify-uefn`, and `rollback`. Store artifacts under `.codexuefn/packets` and `.codexuefn/rollback`.

## Required observations
Packet must show source assets, dependency closure, conflicts, validation issues, waiver requirements, target files, target hashes, and expiration.

## Required measurements
SHA-256 for every source and existing target file, file timestamps, destination containment under UEFN Content, approval hash, post-export destination SHA-256/size evidence, and rollback snapshot hashes.

## Validators
Approval is valid only when packet hash matches, source hashes match, target hashes match, imported-asset provenance evidence is present and unchanged, approval is not expired, destination paths remain inside UEFN Content, validation has no errors, and waiver-required items are explicitly allowed. Legacy manual-required UEFN publish-validation packets also need explicit acknowledgement.

## Repair loop
If stale, regenerate the plan. If rollback fails due to locks, keep a pending rollback report and retry after UEFN releases the file.

## UEFN compatibility notes
UEFN may lock loaded assets. A locked rollback is not a pass or silent failure; it is pending and must be reported.

## Switch/current-gen practices
Rollback must preserve user workflow. Prefer conflict skip for tests and explicit overwrite only when reviewed.

## LLM strengths
GPT can summarize risks and decide whether a waiver is justified.

## LLM weaknesses
It cannot self-certify approval freshness without hashes.

## Failure modes
Hash drift, partial export, locked files, missing snapshot, missing or changed provenance record, path traversal, manual target edits, and expired approval.

## Approval requirements
Validation errors block approval. Waiver-required items need explicit `--allow-waivers` approval. Current packets mark UEFN publishing out of scope and require post-export UEFN project verification instead of a publishing acknowledgement. Legacy manual-required UEFN publish-validation packets still need explicit `--acknowledge-uefn-validation-required`.

## Logs and regression tests
Test export and rollback against an unlocked UEFN-shaped target. Test locked-file handling against a live UEFN project only with safe test assets.

## Current tested automation
Rollback manifest `.codexuefn/rollback/20260523154554-550ef9235/rollback.json` covered 5 newly exported isolated UEFN test files under `Content/CodexAutomationAuthoring` and `Content/CodexAutomationImportRegression`; `rollback --manifest ...` returned success and follow-up file checks showed all 5 exported `.uasset` files absent. Live-UEFN locked-file handling is also proven by `.codexuefn/rollback/20260523165343-ca86a2488/rollback.json` and `.codexuefn/rollback/20260523165439-fabb3c273/rollback.json`, which removed unlocked test files and recorded pending locked Niagara/static-mesh packages instead of hiding the failure. Latest isolated bridge-hash rollback `.codexuefn/rollback/20260524042630-57d3008da/rollback.json` removed the newly exported Widget test file after post-export hash verification preflight; follow-up `Test-Path` returned `False`. Latest provenance-gated static-mesh rollback `.codexuefn/rollback/20260524115013-93c65cdb8/rollback.json` is pending because running UEFN holds `Content/CodexAutomationProvenanceRegression/P_202605241149/GeneratedGrid.uasset` open; the CLI reports the locked destination and keeps `pendingFailures` in the manifest. Latest repaired FBX static mesh export generated `.codexuefn/rollback/20260524234104-01c616b45/rollback.json` with one newly created UEFN Content file and no prior snapshot; it was not executed so the staged asset remains available for UEFN startup verification. Latest stale-approval smoke packet `.codexuefn/packets/20260524141504-896254dd0.json` was approved, then export was run after its provenance record was temporarily moved; the CLI refused export before creating rollback/write work and reported `provenanceRecordExists changed` plus `provenanceRecordSha256 changed`. Crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524101126.json` passed during the same regression. Do not use destructive rollback tests outside isolated paths or without snapshot metadata.

## Edge cases
Locked UEFN files produce pending rollback entries, not forced deletes. Stale approvals can come from changed source packages, changed destination files, changed provenance records, expired packets, or packet hash drift. Rollback must remain scoped to files inside the configured UEFN Content directory.

## Examples
Approve only after reviewing validation, dependency, provenance, conflict, and rollback fields in the packet. To test rollback safely, export an isolated temporary asset path, then run `rollback --manifest .codexuefn/rollback/<packet>/rollback.json` and verify that newly created files were removed or locked files were recorded as pending.

## Stop rules
Stop on missing rollback manifest, path outside target content, validation errors, or unresolvable packet drift.
