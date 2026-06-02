# Contributing

Thanks for taking the time to contribute to Unreal Tools.

This project automates real Unreal Engine workflows, so changes should be evidence-backed and conservative. Keep edits scoped to the behavior you are changing, and do not commit local runtime state from `.codexuefn/`.

## Setup

```powershell
git clone https://github.com/ThatNerdChris/UnrealTools.git
cd UnrealTools
git lfs install
git lfs pull
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
```

Real-engine workflows also require a local Unreal Engine installation and local project paths configured with:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- init --sandbox "<UE_PROJECT_PATH>" --uefn "<EXPORT_TARGET_PROJECT_PATH>"
```

## Validation

Run the narrowest proof command for your change. Common gates are:

```powershell
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
git diff --check
```

If you change `AGENTS.md`, `skills/README.md`, any `skills/*/SKILL.md`, or the skill contract script, also run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check-skill-contract.ps1
```

For real-engine workflow changes, include the focused smoke or audit command that proves the affected path. Do not claim publishing, moderation, memory calculation, or platform ingestion unless a current report proves that exact gate.

## Pull Requests

- Explain the behavior change and the proof command you ran.
- Keep generated outputs, `.codexuefn/`, editor caches, and machine-local files out of commits.
- Add or update tests when behavior, report schemas, safety checks, or public docs change.
- Keep fixture additions small, documented in `test-assets/README.md`, and covered by Git LFS when binary.
- Do not include secrets, personal tokens, private project files, or unlicensed assets.

## Code Style

Prefer existing project patterns over new abstractions. Keep report schemas explicit, preserve safety gates, and separate staging, visibility, and platform-owned publishability claims.
