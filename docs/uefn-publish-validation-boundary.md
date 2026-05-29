# UEFN Publish and Project-Verification Boundary

## Finding

UEFN verification is tiered. The tool may prove host staging integrity and platform-aligned project visibility, but it must not imply UEFN ingestion, UObject loading, memory calculation, moderation, Creator Portal readiness, or publishing unless a current report proves that exact gate.

The current tiers are:

- Tier 1, host staging integrity: exported `.uasset` files exist under the configured UEFN `Content` directory and match post-export SHA-256/size evidence. This is STAGING INTEGRITY ONLY and is explicitly not proof that UEFN ingested or loaded the assets.
- Tier 2, UEFN platform-aligned visibility: `verify-uefn --runtime reflection`, `asset-registry`, or `cmdlink-asset-registry` proves the open or current-session UEFN project can see mounted package paths and class identity through UEFN-generated Verse reflection, generated Asset Registry cache, or live native Asset Registry via CmdLink. This is visibility/registration evidence, not full UObject load.
- Tier 3, optional best-effort remote load: `verify-uefn --runtime remote` may run only when an already-open UEFN editor genuinely advertises a Python remote-execution node. If no node is advertised, the report must remain `not_proven` or failed; it must not queue, launch, or fabricate a load result.

Publishing, memory calculation, moderation, Creator Portal readiness, and island publication are manual Epic-owned steps outside this tool's automated scope.

## Evidence Finding

The `.codexuefn` history reviewed for this redesign did not show a Python `load_asset` proof that uniquely caught a reliable failure or produced a unique reliable pass beyond host staging plus reflection/registry evidence.

The only direct `load_asset`-style failures found were:

- `.codexuefn/reports/VerifyUefn-20260523235755-fe0a464c2.json`: failed under `uefn_editor_python_startup_bridge` / `python_script_commandlet` with host file checks passing, but without verified target project context.
- `.codexuefn/reports/VerifyUefn-20260525011619-0bb900d81.json`: failed under `uefn_python_script_commandlet` while project identity was explicitly unverified and the project path was `../../../FortniteGame/FortniteGame.uproject`.

Those failures are not reliable unique UEFN ingestion findings. They are transport or project-context failures. The successful, platform-aligned evidence came from generated Verse reflection, generated Asset Registry cache, and live CmdLink Asset Registry reports.

## Current Tool Behavior

- `uefn-export-audit` is the Tier 1 host staging-integrity gate. It checks configured real project paths, approval hash, completed export report, rollback manifest, skipped conflicts, current destination containment, and current SHA-256/size evidence. It reports `proves_uefn_ingestion=false`.
- `verify-uefn --runtime staging-integrity` is a verifier-facing Tier 1 report. It labels the result as STAGING INTEGRITY ONLY.
- `verify-uefn --runtime reflection` reads UEFN-generated Verse asset digest/snapshot evidence and fails closed for packages UEFN does not reflect.
- `verify-uefn --runtime asset-registry` reads UEFN's generated Asset Registry cache and requires current-session project mount/open evidence before package checks.
- `verify-uefn --runtime cmdlink-asset-registry` queries the already-open UEFN editor's native Asset Registry through CmdLink and proves `FAssetData` plus class identity for mounted project package paths.
- `verify-uefn --runtime auto` uses live CmdLink Asset Registry when UEFN is already running. If UEFN is not running, it reports host staging integrity only.
- `verify-uefn --runtime remote` is optional best effort and only runs against an existing advertised Python remote-execution node.

## Retired Surfaces

The following Python-activation transports are retired and must not be used as current gates:

- fresh or headless UEFN launch for verification
- startup-script injection
- `-ExecutePythonScript` wrapper
- pending/manual bridge queue
- in-editor HTTP/Slate-tick job server
- readiness and Python-mode setting lattices that only narrated activation failure

The public commands `prepare-uefn-bridge`, `uefn-bridge-command`, `uefn-readiness`, and `uefn-python-mode` now return a retired-command response and point operators to `verify-uefn` with `staging-integrity`, `reflection`, `asset-registry`, `cmdlink-asset-registry`, or optional `remote`.

## Required Gates

Use these gates for current claims:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- uefn-export-audit --packet <packet-id-or-path>
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- verify-uefn --packet <packet-id-or-path> --runtime cmdlink-asset-registry
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- builddoc-audit
```

If only Tier 1 passed, say "staged on disk" or "host staging integrity passed." If Tier 2 passed, say "registered/visible in UEFN by the named platform-aligned runtime." If neither Tier 2 nor Tier 3 passed, say "load not proven." Publishing and validity for Fortnite release remain manual UEFN/Epic-owned steps.
