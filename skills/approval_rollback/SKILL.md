# approval_rollback

## Scope
Create, approve, enforce, and roll back export packets for UEFN writes.

## Non-goals
Do not treat chat approval as a substitute for packet approval. Do not overwrite or delete live target files without rollback metadata.

## Required tools
Use `codex-uefn plan`, `approve`, `export`, and `rollback`. Store artifacts under `.codexuefn/packets` and `.codexuefn/rollback`.

## Required observations
Packet must show source assets, dependency closure, conflicts, validation issues, waiver requirements, target files, target hashes, and expiration.

## Required measurements
SHA-256 for every source and existing target file, file timestamps, destination containment under UEFN Content, approval hash, and rollback snapshot hashes.

## Validators
Approval is valid only when packet hash matches, source hashes match, target hashes match, approval is not expired, and destination paths remain inside UEFN Content.

## Repair loop
If stale, regenerate the plan. If rollback fails due to locks, keep a pending rollback report and retry after UEFN releases the file.

## UEFN compatibility notes
UEFN may lock loaded assets. A locked rollback is not a pass or silent failure; it is pending and must be reported.

## Switch/current-gen practices
Rollback must preserve user workflow. Prefer conflict skip for tests and explicit overwrite only when reviewed.

## LLM strengths and weaknesses
GPT can summarize risks and decide whether a waiver is justified. It cannot self-certify approval freshness without hashes.

## Failure modes
Hash drift, partial export, locked files, missing snapshot, path traversal, manual target edits, and expired approval.

## Approval requirements
Validation errors block approval. Waiver-required items need explicit `--allow-waivers` approval.

## Logs and regression tests
Test export and rollback against an unlocked UEFN-shaped target. Test locked-file handling against a live UEFN project only with safe test assets.

## Stop rules
Stop on missing rollback manifest, path outside target content, validation errors, or unresolvable packet drift.
