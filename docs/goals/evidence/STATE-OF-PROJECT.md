# State Of Project

This is the final finish-line state artifact for `docs/goals/finish-line-verification.md`. It records what is proven, what remains failed or NOT-PROVEN, and the exact commands used to reproduce the evidence.

## Evidence Artifacts

| Artifact | Commit | Purpose | Status |
| --- | --- | --- | --- |
| `docs/goals/evidence/cli-failure-coverage.md` | `36f36718dd272538355316f35ff60550e27e16e9` | Workstream A mutation-verified CLI failure and edge coverage. | Committed and pushed |
| `docs/goals/evidence/audit-honesty.md` | `2df5256386e9a3428cf6005337eee28f97d67f41` | Workstream B audit-claim honesty reconciliation. | Committed and pushed |
| `docs/goals/evidence/real-engine-e2e.md` | `b8390701c7fc11717b471e4c861f32be81f6e63c` | Workstream C real UE5 and honest UEFN-tier proof. | Committed and pushed |
| `docs/goals/evidence/STATE-OF-PROJECT.md` | This commit | Final project state, defects, limits, and reproduce commands. | To be committed and pushed with this artifact |

## Proven

- Safety refusal coverage remains mutation-verified in `docs/goals/safety-refusal-coverage-evidence.md`: 67 rows, each showing production gate, one-line mutation, and observed RED output.
- Workstream A added deterministic CLI failure coverage in `docs/goals/evidence/cli-failure-coverage.md`: 65 mutation-verified command failure/edge rows, with production files restored after each mutation.
- Workstream B found no audit wording corrections required. `docs/goals/evidence/audit-honesty.md` maps `builddoc-audit`, `ue5-production-audit`, and `uefn-export-audit` claims to backing evidence and explicit UEFN scope limits.
- Workstream C proved broad UE5 real workflows through current report JSON and rendered observation bundles: imports for static mesh formats, textures, USD variants, audio formats, skeletal mesh, animation, widget, control rig, live material, live material instance, static mesh authoring, texture repair, skeleton edit, and crash-status reporting.
- The C++ plugin compiled through the temp-copy `RunUAT BuildPlugin` path, with `BUILD SUCCESSFUL` recorded in `.codexuefn/plugin-builds/finish-line-20260529221810/RunUAT-BuildPlugin-shortpath.log`.
- UEFN Tier 1 host staging integrity was proven for static-only packet `.codexuefn/packets/20260530030125-e50f8e148.json` through `VerifyUefn-20260530030225-2a37a15bc.json` and `UefnExportAudit-20260530030239-f02097879.json`, then rolled back through `.codexuefn/rollback/20260530030125-e50f8e148/rollback.json`.
- Final deterministic gates are recorded below: Release build, full generic test suite, and `git diff --check`.

## Fixed Or Changed

- Workstream A changed only tests and evidence for CLI failure coverage:
  - `tests/CodexUefnTools.Tests/CliFailureCoverageTests.cs`
  - `tests/CodexUefnTools.Tests/Program.cs`
  - `docs/goals/evidence/cli-failure-coverage.md`
- The earlier safety-refusal work changed only test/support/evidence files and did not change production safety logic:
  - `tests/CodexUefnTools.Tests/FakeExternalTool.cs`
  - `tests/CodexUefnTools.Tests/GoldenCliCharacterization.cs`
  - `tests/CodexUefnTools.Tests/Program.cs`
  - `tests/CodexUefnTools.Tests/SafetyRefusalTests.cs`
  - `docs/goals/safety-refusal-coverage-evidence.md`
- Workstream B and Workstream C changed evidence docs only.
- No production behavior was changed during the finish-line continuation after Workstream A.

## Failed Or Reported For Decision

| Item | Evidence | Current state | Decision needed |
| --- | --- | --- | --- |
| Broad smoke plugin build path | `.codexuefn/logs/FinishLine-RealSmoke-20260529221614.log` | `build-plugin` exited 6 inside the broad smoke. Independent temp-copy `RunUAT BuildPlugin` passed. | Decide whether to harden the `build-plugin` path or keep temp-copy `RunUAT BuildPlugin` as the accepted plugin compile proof. |
| Niagara live actual visual motion gate | `.codexuefn/reports/LiveEditorObserve-20260530024459-da1b4ddcb.json` | Live author and validate passed; actual visual rendered 3 useful frames and max 19 particles, but failed the non-empty motion gate (`max_changed_pixel_fraction=1.35633680555556E-05`, required `5E-05`). | Decide whether this is an authoring defect, visual-threshold defect, or accepted visual limit. The gate was not weakened. |
| Static plus material-instance UEFN dependency export | `.codexuefn/reports/ExecuteExport-20260530025413-d11202575.json`; `.codexuefn/reports/VerifyUefn-20260530025445-c0c62b0d6.json` | Export process returned 0, but report status was `completed_with_warnings`, `existing_after_export_count=0`, and staging verification failed with missing file/hash evidence. | Decide whether to investigate UE migration/dependency behavior for this packet. This was not marked pass. |

## NOT-PROVEN Limits

- UEFN reflection, generated Asset Registry cache, CmdLink Asset Registry, and remote runtime were NOT-PROVEN for static-only packet `.codexuefn/packets/20260530030125-e50f8e148.json` because UEFN was not running and no current project/session identity proof existed. Evidence:
  - `.codexuefn/reports/VerifyUefn-20260530030226-37826190f.json`
  - `.codexuefn/reports/VerifyUefn-20260530030227-32fb74bef.json`
  - `.codexuefn/reports/VerifyUefn-20260530030228-643b52f91.json`
  - `.codexuefn/reports/VerifyUefn-20260530030236-9857d929d.json`
- UEFN Python `load_asset`, loaded UObject pointers, memory calculation, moderation, Creator Portal, and publishing were not attempted and remain outside automated proof unless a current report proves that exact gate.
- Current crash-loop state for UEFN was not classifiable because no UEFN editor was running at the final crash-status check. The report still passed for real crash dump directories: `.codexuefn/reports/CrashStatus-20260530030258-7d239ba26.json`.

## Reproduce Commands

Workstream A:

```powershell
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
$env:CODEX_TEST_FILTER='CLI failure'; $env:CODEX_CLI_FAILURE_FILTER='<case>'; dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
git diff --check
```

Workstream B:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- builddoc-audit
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- uefn-export-audit
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
git diff --check
```

Workstream C:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate -IncludeUefnExportRollback
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate -IncludeUefnExportRollback
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-static-mesh --path /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737 --sides 12 --radius 80 --height 120 --replace-existing
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- observe --asset /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737 --timeout-seconds 900
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- observe --asset /Game/CodexAutomationAuthoring/FinishLine_20260529224737/MI_FinishLine_20260529224737 --runtime editor --timeout-seconds 420
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- verify-uefn --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json --runtime staging-integrity --timeout-seconds 60
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- uefn-export-audit --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json --json
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- rollback --manifest C:\Users\user\Desktop\UnrealTools\.codexuefn\rollback\20260530030125-e50f8e148\rollback.json
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status
```

Final gates:

```powershell
dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release
dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release
git diff --check
```

## Final Gate Output

Final Release build:

```text
  Determining projects to restore...
  All projects are up-to-date for restore.
  CodexUefnTools.Cli -> C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\bin\Release\net9.0\CodexUefnTools.Cli.dll

Build succeeded.
    0 Warning(s)
    0 Error(s)

Time Elapsed 00:00:02.85
```

Final full test suite:

```text
PASS CLI options preserve repeated values, equals values, flags, and positionals
PASS Path containment rejects prefix siblings and traversal while accepting real children
PASS Host path keys normalize slash and case differences
PASS BuildDoc audit accepts only documented completion statuses
PASS UEFN packet selector aliases stay stable
PASS Game asset path rule accepts only /Game package paths
PASS Golden CLI characterization covers the dispatch surface
PASS Safety refusal gates reject adversarial CLI fixtures
PASS CLI failure gates reject adversarial fixtures
PASS Runtime JSON contracts round-trip through typed fixtures
All 10 generic tests passed.
```

Final whitespace gate:

```text
git diff --check
```

Recorded output: no output, exit code 0.

Final audit refresh:

```text
BuildDoc audit: passed
Requirements: 19; completion-blocking: 0; non-passed: 4; missing-evidence rows: 0
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\BuildDocAudit-20260530032214-235095b42.json
```

```text
UE5 production audit: passed
Requirements: 9; completion-blocking: 0; missing-evidence rows: 0; json-status-failure rows: 0
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260530032218-9d833f03e.json
```

Current default UEFN export audit after the static-only rollback:

```text
UEFN export audit: attention
Packets: 1; files: 0/1; issues: 3; warnings: 0; skipped conflicts: 0
- uefn_export.destination_file_missing: Destination package is missing for /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737.
- uefn_export.destination_hash_mismatch: Current destination SHA-256 does not match recorded post-export evidence for /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737.
- uefn_export.destination_size_mismatch: Current destination size does not match recorded post-export evidence for /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737.
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\UefnExportAudit-20260530032222-b12428699.json
```

That `attention` result is expected after the latest packet's rollback removed the staged file. The passing Tier 1 static-only audit before rollback is preserved in `docs/goals/evidence/real-engine-e2e.md` and report `.codexuefn/reports/UefnExportAudit-20260530030239-f02097879.json`; the current default audit honestly reports that the rolled-back file is no longer staged.
