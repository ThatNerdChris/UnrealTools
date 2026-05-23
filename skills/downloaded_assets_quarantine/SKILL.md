# downloaded_assets_quarantine

## Scope
Quarantine, identify, record, scan, import, validate, and approve downloaded or external assets before they can enter sandbox production or UEFN export.

## Non-goals
Do not import downloaded assets directly into UEFN. Do not assume license, provenance, or safety from filename or source website.

## Required tools
Use `codex-uefn quarantine add`, `codex-uefn import`, SHA-256 hashing, metadata JSON, file type checks, license/source fields, import settings, and domain validators after sandbox import.

## Required observations
Inspect file type, contents, source URL, license text, creator/owner, dependency files, and suspicious extras before import.

## Required measurements
Hash, byte size, extension, detected type, source URL, license, attribution, import path, imported assets, dependencies, and validation results.

## Validators
Block on unknown or incompatible license, missing provenance, suspicious executable/script content, unsupported type, failed import, or UEFN validation errors.

## Repair loop
Quarantine first, import into the UE sandbox, normalize settings, validate domain data, repair assets, record provenance, then plan export.

## UEFN compatibility notes
No downloaded asset becomes export-eligible until sandbox import, validation, dependency closure, approval, and rollback are complete.

## Switch/current-gen practices
Normalize assets to efficient mesh/texture/audio/material settings suitable for Switch while preserving quality.

## LLM strengths and weaknesses
GPT can summarize licenses and flag risk, but official license text and file hashes are source of truth.

## Failure modes
Bad license, missing attribution, malware-like extras, hidden dependencies, oversized assets, wrong import settings, and unsupported UEFN features.

## Approval requirements
Approval packet must include quarantine metadata, license/provenance, import settings, validation, dependencies, and any waivers.

## Logs and regression tests
Keep quarantine metadata and import validation reports. Regression test by revalidating imported assets before export.

## Stop rules
Stop if license/provenance is unknown, source is suspicious, file type is unsupported, or validation cannot be completed.
