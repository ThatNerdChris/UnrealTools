<div align="center">

<img src="docs/assets/unreal-tools-agent-pipeline.png" alt="Unreal Tools — an Unreal-style gameplay scene with callouts for Niagara FX, Control Rig NPCs, animated materials, and gun mesh detail" width="100%">

# Unreal Tools

**AI tools for Unreal Engine &amp; UEFN asset work an agent can do, measure, and improve.**

[![CI](https://github.com/ThatNerdChris/UnrealTools/actions/workflows/ci.yml/badge.svg)](https://github.com/ThatNerdChris/UnrealTools/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Project page](https://img.shields.io/badge/Project%20page-thatnerdchris.github.io-0b827c)](https://thatnerdchris.github.io/UnrealTools/)

[Project page](https://thatnerdchris.github.io/UnrealTools/) · [What it does](#what-it-does) · [Quickstart](#quickstart) · [Proof boundaries](#proof-boundaries) · [Docs](#documentation)

</div>

---

Unreal Tools is an AI toolkit for Unreal Engine and UEFN asset work. It gives LLM agents a small, measurable command surface for creating, downloading, editing, validating, observing, exporting, and testing assets with fewer prompt steps, less guesswork, and higher-quality results backed by evidence.

The design complements how an LLM works: the agent can decide intent and read results, while deterministic tools handle exact paths, engine calls, quarantine checks, validation gates, hashes, approval packets, rollback records, and report writing. The repository contains a **.NET CLI** plus an **Unreal Editor plugin**; together they turn broad asset requests into narrow workflows with structured evidence an agent can act on.

> Unreal Tools is not an Epic Games, Unreal Engine, or OpenAI product.

## What It Does

- **Create &amp; edit with fewer prompt steps** — import, validate, repair, observe, and report on Unreal assets through narrow CLI flows and UE-side automation instead of manual editor work.
- **Download with quarantine** — hold external and downloaded files under provenance, license, file-type, and safety checks before they enter real project paths.
- **Validate and test with the engine** — deterministic commandlet flows plus live-editor paths where Unreal itself is the meaningful source of truth.
- **Observe &amp; report for agents** — structured JSON reports, logs, hashes, and rendered observations an agent can read and act on instead of guessing.
- **Approve, then write** — generate approval packets before any write to a target project.
- **Export with evidence** — move `.uasset` package sets with rollback manifests and SHA-256 hashes; UEFN export supported.
- **Separate the claims** — keep file-staging, engine visibility, and publishing as distinct, independently proven gates.
- **Gate the software in CI** — deterministic .NET CLI and report-contract checks for continuous integration and maintainer review, without pretending GitHub Actions proves real Unreal runtime behavior.

## Proof Boundaries

Unreal Tools is intentionally conservative about what each report proves.

- **Engine proof** means the configured Unreal Editor or commandlet workflow produced the reported validation, observation, build, or audit evidence.
- **File-staging proof** means exported package files match recorded size and SHA-256 evidence at the configured destination.
- **CI proof** means the no-engine .NET harness, command dispatch, safety checks, and report contracts behaved deterministically on GitHub Actions or a local machine. It is not a substitute for engine proof.
- **Visibility and publishing are separate gates.** Do not treat a clean process exit or a staged file copy as proof of platform ingestion or publishability.
- **Moderation, memory calculation, review, and platform-owned outcomes** are manual or platform-owned gates unless a current report proves that exact gate.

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

| Path | What's there |
| --- | --- |
| `src/CodexUefnTools.Cli/` | .NET CLI and asset-workflow orchestration. |
| `tests/CodexUefnTools.Tests/` | Deterministic CLI and report-contract tests. |
| `unreal/CodexAssetAutomation/` | Unreal Editor plugin and commandlets. |
| `scripts/` | Validation and smoke-test helpers. |
| `skills/` | Repo-local agent workflow guidance. |
| `test-assets/` | Small fixtures with documented provenance. |
| `docs/` | Current limits, evidence notes, and the project page. |

## Documentation

- [Project page](https://thatnerdchris.github.io/UnrealTools/) — overview of what the toolkit does and how agents use it.
- [Historical evidence index](docs/historical-evidence-index.md) points to older evidence files. Treat those as historical proof notes, not setup instructions.

## Contributing

Contributions are welcome after the project is public. Start with [CONTRIBUTING.md](CONTRIBUTING.md), keep changes scoped, and include the narrowest deterministic proof command for the behavior you changed.

## Security

Please report security issues privately. See [SECURITY.md](SECURITY.md).

## Support

Use GitHub Issues for reproducible Unreal Tools bugs, docs gaps, and focused feature requests. See [SUPPORT.md](SUPPORT.md) for scope and Epic/Unreal support boundaries.

## License

Unreal Tools is licensed under the [MIT License](LICENSE).
