# Public Release Privacy Audit

Date: 2026-06-01

Scope: working tree and Git history checks before any public visibility change.

## Current Working Tree

Current-tree checks exclude `.git/`, `.codexuefn/`, `.Codex/`, build outputs, editor intermediates, and generated local outputs.

Results:

- No matches for high-signal private key, GitHub token, OpenAI-style key, Slack token, AWS access key, or assignment-shaped secret patterns.
- No tracked `.codexuefn/` files.
- No tracked `.Codex/` files.
- No tracked `.env`, private key, credential, or obvious secret files found by path scan.
- Known maintainer-machine absolute path patterns and account-specific shell prompts were sanitized out of the current working tree.
- Public-facing setup docs use placeholders such as `<UE_PROJECT_PATH>` and `<EXPORT_TARGET_PROJECT_PATH>`.

`gitleaks` was not installed on this machine, so the current scan used fallback `rg` and `git grep` patterns.

## Git History

Git history is not safe to publish as-is.

The history scan found 45,406 maintainer-path hits across previous revisions, including older README content, historical evidence docs, skill docs, and Unreal plugin source history. These are not credential hits, but they expose local Windows username and maintainer-machine project paths.

Decision:

- Do not flip the existing private repository to public while old history is reachable.
- Use a clean-history public import, or perform an intentional history rewrite and verify the rewritten remote before changing visibility.

## Generated And Runtime Artifacts

- `.codexuefn/` remains ignored and untracked.
- `.Codex/` is ignored.
- `generated/` remains ignored.
- Tracked `generated/vehicle_showcase_audio/*.wav` files were removed from the public-prep tree.

## Required Before Public Visibility

- Run `gitleaks detect --source .` if `gitleaks` is available.
- Repeat the fallback working-tree and history scans after any history rewrite or clean import.
- Verify `git ls-files .codexuefn .Codex generated` returns no tracked runtime/local files in the public branch.
- Verify unauthenticated GitHub access only after the clean-history release path is in place.
