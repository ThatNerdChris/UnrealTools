# Unreal Tools

[![CI](https://github.com/ThatNerdChris/UnrealTools/actions/workflows/ci.yml/badge.svg)](https://github.com/ThatNerdChris/UnrealTools/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Unreal Tools is an LLM-facing Unreal Engine and UEFN asset toolkit. It gives AI agents and maintainers simple, measurable commands to create, download, edit, validate, observe, export, and test assets with less guesswork and fewer manual editor steps.

The repository contains a .NET CLI plus an Unreal Editor plugin. The CLI exposes agent-friendly workflows for asset authoring, quarantine/provenance checks, deterministic commandlet flows, live-editor flows where the engine requires them, and hash-backed reports under local runtime state. The plugin supplies the UE-side commandlets and editor automation used by those workflows.

Project page: https://thatnerdchris.github.io/UnrealTools/

This is not an Epic Games, Unreal Engine, or OpenAI product.

## What It Does

- Creates, imports, validates, repairs, observes, and reports on Unreal assets.
- Quarantines downloaded or external files with provenance and safety checks before use.
- Gives LLM agents narrow commands and structured JSON reports so they can act on evidence instead of guessing.
- Produces approval packets before writes to target projects.
- Exports `.uasset` package sets with rollback manifests and SHA-256 evidence.
- Has ability to export to UEFN.
- Keeps file-staging, engine visibility, and publishing claims separate.
- Supports deterministic CLI gates for CI and maintainer review.
- Provides an Unreal Editor plugin for real-engine validation paths.

## Proof Boundaries

Unreal Tools is intentionally conservative about what each report proves.

- Engine proof means the configured Unreal Editor or commandlet workflow produced the reported validation, observation, build, or audit evidence.
- File-staging proof means exported package files match recorded size and SHA-256 evidence at the configured destination.
- Visibility and publishing are separate gates. Do not treat a clean process exit or a staged file copy as proof of platform ingestion or publishability.
- Moderation, memory calculation, review, and platform-owned service outcomes are manual or platform-owned gates unless a current report proves that exact gate.

The project favors precise, narrow reports over broad success claims.

## Prerequisites

- Windows with PowerShell.
- [.NET SDK 9.0](https://dotnet.microsoft.com/download).
- Git and Git LFS.
- Unreal Engine 5 for real-engine workflows.

Runtime state, reports, packets, logs, rollback manifests, and observations are written under `.codexuefn/`. That directory is local-only and ignored by Git.

## Quickstart

```powershell
git clone https://github.com/ThatNerdChris/UnrealTools.git
cd UnrealTools
git lfs install
git lfs pull

dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
```

Configure your local project paths:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- init --sandbox "<UE_PROJECT_PATH>" --uefn "<EXPORT_TARGET_PROJECT_PATH>"
```

Install and build the Unreal plugin for the configured project:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- install-plugin --json
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- build-plugin --json
```

Run common evidence commands:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- capability --json
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- builddoc-audit --json
```

Asset-specific commands depend on the domain and runtime. Prefer the narrowest command that proves the behavior you changed, and keep `.codexuefn/` outputs out of commits.

## Repository Layout

- `src/CodexUefnTools.Cli/` - .NET CLI and workflow orchestration.
- `tests/CodexUefnTools.Tests/` - deterministic CLI and report contract tests.
- `unreal/CodexAssetAutomation/` - Unreal Editor plugin and commandlets.
- `scripts/` - validation and smoke-test helpers.
- `skills/` - repo-local agent workflow guidance.
- `test-assets/` - small fixtures with documented provenance.
- `docs/` - current limits, evidence notes, and release-readiness docs.

## Documentation

- [BuildDoc](BuildDoc.md) tracks the broader tool contract and audit surface.
- [OSS readiness](docs/oss-readiness.md) records public-release checks and the OpenAI Codex for OSS application notes.
- [Historical evidence index](docs/historical-evidence-index.md) points to older evidence files. Treat those as historical proof notes, not setup instructions.

## Contributing

Contributions are welcome after the project is public. Start with [CONTRIBUTING.md](CONTRIBUTING.md), keep changes scoped, and include the narrowest deterministic proof command for the behavior you changed.

## Security

Please report security issues privately. See [SECURITY.md](SECURITY.md).

## Support

Use GitHub Issues for reproducible Unreal Tools bugs, docs gaps, and focused feature requests. See [SUPPORT.md](SUPPORT.md) for scope and Epic/Unreal support boundaries.

## License

Unreal Tools is licensed under the [MIT License](LICENSE).
