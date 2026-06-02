# OSS Readiness Notes

Date: 2026-06-01

Target: prepare Unreal Tools for a public MIT-licensed release and for the OpenAI Codex for Open Source application, primarily the six-month ChatGPT Pro with Codex benefit.

Official references:

- OpenAI application form: https://openai.com/form/codex-for-oss/
- OpenAI program terms: https://developers.openai.com/codex/codex-for-oss-terms

The OpenAI program terms describe support for maintainers of important open-source software. They say approved applicants may receive benefits including a limited-duration ChatGPT Pro benefit with Codex access, API credits, or conditional Codex Security access, and that OpenAI may consider repository usage, ecosystem importance, active maintenance, maintainer role or permissions, and program capacity.

## Current Position

- Maintainer: `ThatNerdChris`.
- Role to state in the form: primary maintainer; sole/current maintainer with admin/write access.
- License target: MIT.
- Benefit target: ChatGPT Pro with Codex. API credits are a useful secondary ask for dogfooding agent-facing asset workflows; Codex Security is optional later, not part of this prep.
- Published project name: `Unreal Tools`.
- Repository slug: `ThatNerdChris/UnrealTools`.
- Repository visibility: keep private until all checks below pass, then make public through a history-safe release path.

## Branch Preparation Status

Completed on branch `codex/oss-readiness`:

- Added a root MIT `LICENSE`.
- Added community files: `CONTRIBUTING.md`, `SECURITY.md`, `SUPPORT.md`, `CODE_OF_CONDUCT.md`, and `CHANGELOG.md`.
- Reworked the root README around the LLM-facing asset toolkit purpose, with placeholder paths and conservative proof boundaries.
- Added a GitHub Pages landing page under `docs/` that presents the project value, agent workflow, and proof boundaries for public readers.
- Added .NET package license metadata and Unreal plugin docs/support URLs.
- Kept local runtime out of the public project by ignoring `.codexuefn/`, `.codex/`, `.Codex/`, `ProjectDevAutomation/generated-prompts/`, `ProjectDevAutomation/state/`, `ProjectDevAutomation/worktrees/`, and `generated/`; `ProjectDevAutomation/` source and `ops/` remain branch-local to `codex/project-dev` unless explicitly promoted.
- Added Git LFS attributes for `.tif`, `.tiff`, `.glb`, `.bin`, `.abc`, `.usdc`, `.usdz`, `.ogg`, `.flac`, and `.aiff`.
- Documented fixture provenance in `test-assets/README.md`.
- Removed tracked generated vehicle showcase WAV files from `generated/vehicle_showcase_audio`.
- Sanitized current-tree maintainer-machine absolute paths to placeholders in docs, skills, agent guidance, and one hardcoded C++ quarantine evidence string.

Still manual after merge:

- Do not make the existing GitHub repository history public until the history decision below is resolved.
- Prefer a clean-history public import, or perform an intentional history rewrite, because pre-prep Git history contains maintainer-machine absolute paths.
- Make the sanitized repository public only after the chosen history-safe release path is in place.
- Configure repository description, topics, Issues, optional Discussions, and branch protection.
- Verify GitHub license and community-profile detection after public visibility changes.
- Enable GitHub Pages from `docs/` on `main` after the clean public release path is chosen.
- Submit the OpenAI form with account-only fields entered in the form, not in the repo.

## Evidence To Support The Application

- Active maintenance: current CLI, tests, CI workflow, Unreal plugin, skills, audits, and evidence docs are present in the repo.
- Ecosystem value: the project is an LLM-facing Unreal/UEFN asset toolkit for creating, importing, quarantining, editing, validating, observing, exporting, and testing assets through simple commands and structured evidence.
- Why support matters: GPT Pro with Codex, and possibly API credits, would directly support the core project loop: using AI agents to do real asset work accurately through measurable workflows that reduce guesswork and manual editor steps.
- Safety posture: engine proof, host file evidence, platform visibility, and platform-owned publishing/memory/moderation gates are separated in docs and reports.
- Honesty constraint: do not invent adoption metrics. If public usage is still early, say that clearly and emphasize maintenance activity, reproducible evidence, and ecosystem relevance.

## Application Draft

Why this qualifies, under 500 characters:

```text
Unreal Tools is an active MIT-licensed LLM-facing Unreal/UEFN asset toolkit. It helps agents create, quarantine, edit, validate, export, and test assets through simple commands, structured reports, and measurable quality gates that reduce guesswork. I am the primary maintainer; the repo has CI, tests, and active maintenance.
```

Anything else:

```text
Applying for ChatGPT Pro with Codex, and open to API credits if available, to maintain and dogfood the agent-facing workflows this project is built for: coding, triage, tests, docs, asset-workflow hardening, and measuring whether LLM agents can do real Unreal work with fewer manual steps and less guesswork. Not requesting Codex Security unless requested later.
```

Keep OpenAI organization ID and account email out of the repository. Enter them only in the OpenAI form.

## Public Release Checklist

Before changing repository visibility:

- Confirm no real secrets, tokens, private keys, credentials, private project files, or personal-only config are present in the working tree or git history.
- Confirm the public repository will not expose old private history. If using this private repository as the source, publish from a clean-history import or after an intentional history rewrite.
- Confirm GitHub LFS is enabled and binary fixtures are covered by `.gitattributes`.
- Confirm fixture provenance in `test-assets/README.md`; remove or regenerate any fixture whose public redistribution rights cannot be confirmed.
- Confirm `.codexuefn/`, `.codex/`, `.Codex/`, `ProjectDevAutomation/`, `ops/`, `generated/`, editor caches, build outputs, and local logs are not committed to the public `main` release unless explicitly promoted.
- Confirm README badges point to `ThatNerdChris/UnrealTools`.
- Confirm README setup uses placeholders such as `<UE_PROJECT_PATH>` and not maintainer-machine paths.

Local validation commands:

```powershell
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
git diff --check
git lfs fsck
git lfs ls-files
```

If skill docs or the skill contract change:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check-skill-contract.ps1
```

Secret scan:

```powershell
gitleaks detect --source .
```

If `gitleaks` is not installed, run a repo-local `rg` scan for likely token, private key, password, credential, and secret patterns, and also scan git history with `git grep` over all revisions. If a real secret is found, stop public release until it is rotated and history-handled.

After the repository is public:

- `https://api.github.com/repos/ThatNerdChris/UnrealTools` returns 200 without authentication.
- GitHub detects the MIT license.
- GitHub community profile reports README, license, code of conduct, contributing guide, and security policy.
- GitHub Pages serves `https://thatnerdchris.github.io/UnrealTools/` from the `docs/` directory.
- Repository description: `Unreal Engine asset automation CLI and Unreal Editor plugin for validation, approval packets, export, rollback, and evidence reports. Has ability to export to UEFN.`
- Suggested topics: `unreal-engine`, `ue5`, `asset-pipeline`, `automation`, `dotnet`, `codex`.
- Enable Issues; optionally enable Discussions after the first public release.
- Protect `main` with CI required once public.
