# Codex Unreal Tools

Production UE5 sandbox tooling for validating assets, creating approval packets, exporting approved `.uasset` packages into a UEFN project, and rolling back target writes.

The export path is UE-side migration, not a live UEFN Python bridge. The Unreal plugin commandlet calls `IAssetTools::MigratePackages`, and the host CLI owns path resolution, approval hashes, stale approval detection, rollback snapshots, and quarantine metadata.

## Layout

- `src/CodexUefnTools.Cli/` - .NET CLI for discovery, config, install/build, validation, approval, export, rollback, and quarantine.
- `unreal/CodexAssetAutomation/` - Unreal Editor plugin with deterministic validators and `CodexAssetAutomation` commandlet.
- UE sandbox project: `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Unreal_5_Test_Here.uproject`.
- UEFN target project: `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\UEFN_Test_Here.uefnproject`.
- `skills/*/SKILL.md` - domain workflow skills for all required asset areas.
- `.codexuefn/` - local runtime state: config, requests, reports, packets, rollback manifests, quarantine records, and logs.

## Main Commands

Run from this workspace:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- discover
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- init --sandbox "C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Unreal_5_Test_Here.uproject" --uefn "C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\UEFN_Test_Here.uefnproject"
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- install-plugin
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- build-plugin
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- validate --asset /Game/CodexAutomationSmoke/SM_CodexSmokeCube
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- observe --asset /Game/CodexAutomationSmoke/SM_CodexSmokeCube --asset /Game/CodexAutomationSmoke/T_CodexSmokeTexture
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- quarantine add --file .\Downloads\Texture.png --source-url <source-url> --license <license>
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- import --file .\Downloads\Texture.png --dest /Game/ImportedTextures
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- plan --asset /Game/CodexAutomationSmoke/SM_CodexSmokeCube --conflict skip
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- approve --packet <packet-id-or-path>
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- export --packet <packet-id-or-path>
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- rollback --manifest <rollback-json>
```

## Safety Rules

- Live UEFN writes only happen through approved packets.
- Approval is stale if source or target hashes change, or if the packet expires.
- Validation errors block approval. Explicit unknowns require `--allow-waivers`.
- Commandlet reports with top-level `"status": "failed"` make the CLI exit nonzero while still leaving the report path for diagnosis.
- Rollback only restores/deletes files under the configured UEFN Content folder.
- If UEFN has a target `.uasset` locked, rollback records a pending rollback instead of forcing or hiding the failure.

## Verified Locally

- UE install: `C:\Program Files\Epic Games\UE_5.7`, UE 5.7.4.
- UEFN install: Fortnite/UEFN 40.40 from Epic manifests.
- Built plugin in `Unreal_5_Test_Here`.
- Ran commandlet capability and validation through UE using `Unreal_5_Test_Here`.
- Generated observation bundles through UE commandlet execution. The tool rejects blank editor thumbnails and writes mesh front/back/left/right/top/bottom/three-quarter projections, UV layouts, and texture source previews from real UE asset data.
- Quarantined and imported a real PNG through the UE commandlet. Import decodes the file with UE image utilities, creates or updates a real `UTexture2D` package in the sandbox, saves it, and validates the resulting `.uasset`.
- Verified unsupported quarantined files fail with a diagnostic report and nonzero CLI exit.
- Exported real `.uasset` files into `UEFN_Test_Here` through `IAssetTools::MigratePackages`.
- Tested rollback against a temporary unlocked UEFN-shaped target before switching the active config to `Unreal_5_Test_Here` and `UEFN_Test_Here`.
- Verified live UEFN locked-file rollback handling records pending rollback.

## Evidence Baseline

The implementation follows Epic's migration workflow and UE API surface:

- Epic UE asset migration documentation: https://dev.epicgames.com/documentation/unreal-engine/migrating-assets-in-unreal-engine
- Epic UEFN migration workflow: https://dev.epicgames.com/documentation/fortnite/migrating-assets-from-unreal-engine-to-unreal-editor-for-fortnite
- UE 5.7 `IAssetTools::MigratePackages` API: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/AssetTools/IAssetTools/MigratePackages
