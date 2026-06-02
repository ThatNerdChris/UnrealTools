# Historical Evidence Index

This repository has accumulated real-engine evidence notes from private development. Those files are useful for audit history, but they are not setup instructions for new users.

Historical evidence may include placeholder paths, local process IDs, report IDs, crash archive names, and local runtime report references. Keep that detail where it is needed to preserve reproducibility, but avoid repeating it in public-facing setup docs.

The current public-prep tree sanitizes maintainer-machine absolute paths to placeholders such as `<REPO_ROOT>`, `<UE_PROJECT_ROOT>`, `<EXPORT_TARGET_PROJECT_ROOT>`, `<UE_LOCAL_APPDATA>`, and `<EXPORT_TARGET_LOCAL_APPDATA>`. Older private Git history may still contain the unsanitized originals; do not make that history public without a clean-history import or history rewrite.

Start here:

- `BuildDoc.md` - broader tool contract and audit surface.
- `docs/goals/evidence/STATE-OF-PROJECT.md` - current finish-line evidence summary.
- `docs/goals/evidence/real-engine-e2e.md` - real-engine end-to-end evidence notes.
- `docs/goals/evidence/audit-honesty.md` - proof-boundary and audit-honesty notes.
- `docs/ue57-real-workflow-evidence-2026-05-23.md` - older UE5 real-workflow evidence.

For new public users, prefer the root `README.md`, `CONTRIBUTING.md`, `SUPPORT.md`, and current command help output.
