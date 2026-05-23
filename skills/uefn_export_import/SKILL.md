# uefn_export_import

## Scope
Plan and execute approved `.uasset` migration from UE5 sandbox content into the selected UEFN project content folder using UE-side migration.

## Non-goals
Do not use a live UEFN Python bridge, manual copy guessing, Verse authoring, map layout edits, or unapproved writes.

## Required tools
Use `codex-uefn plan`, `approve`, and `export`. The Unreal commandlet must perform export through `IAssetTools::MigratePackages` with `bPrompt=false`, `bIgnoreDependencies=false`, and explicit conflict policy.

## Required observations
Before export, inspect the packet: root packages, dependency packages, external engine dependencies, destination files, conflicts, validation status, hashes, and rollback manifest location.

## Required measurements
Package existence, source file hashes, target file hashes, dependency closure, conflict count, and post-export file existence.

## Validators
All root assets must be loadable and supported. Dependency closure must be known. Validation errors block export. Waiver-required unknowns can export only when approval explicitly allows waivers.

## Repair loop
If export is blocked, repair in sandbox, resave assets, rerun validation and plan. If target changed, discard stale packet and create a new one.

## UEFN compatibility notes
Destination must resolve to the UEFN project `Content` folder or plugin content folder accepted by UE migration. The tool records external dependencies that are not migrated, such as `/Engine` assets.

## Switch/current-gen practices
Prefer low dependency count, reasonable texture sizes, simple collision, sensible LODs, and no hidden editor-only dependencies.

## LLM strengths and weaknesses
GPT should explain conflicts and risk. It must not invent dependency closure, target paths, or compatibility status.

## Failure modes
UEFN locks files, mount point cannot be determined, conflict policy skips needed overwrites, dependencies are excluded, approval is stale, or migration completes with warnings.

## Approval requirements
Approval must name exact files and conflict behavior. Any changed source or target hash invalidates approval.

## Logs and regression tests
Use packet JSON, commandlet export report, and CLI log. Regression test with a real sandbox asset into an unlocked UEFN-shaped target and, when approved, a real UEFN project.

## Stop rules
Stop if destination is not writable, packet is stale, validation has errors, or the migration API reports no migrated/expected files.
