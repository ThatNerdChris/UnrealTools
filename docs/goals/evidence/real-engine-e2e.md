# Real Engine E2E Evidence

Workstream C ran the real CLI against the configured real UE5 sandbox and real UEFN project. The result is mixed: most UE5 import, authoring, validation, repair, and observation workflows produced real reports and rendered evidence; current UEFN Tier 1 host staging was proven for a static mesh packet and rolled back; several gates remain FAIL or NOT-PROVEN and are recorded below without weakening the production gates.

Configured projects under test:

- UE sandbox: `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Unreal_5_Test_Here.uproject`
- UEFN target: `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\UEFN_Test_Here.uefnproject`
- Evidence state: `C:\Users\user\Desktop\UnrealTools\.codexuefn`

Pre-write snapshots:

- `.codexuefn/project-snapshots/finish-line-20260529224401/manifest.json`: `fileCount=965`, `totalBytes=1061439566`.
- `.codexuefn/project-snapshots/finish-line-export-retry-20260529230105/manifest.json`: `fileCount=670`, `totalBytes=30590413`.

## Per-Workflow Evidence

| Workflow | Command run / reproduce command | Report, render, or packet path | Exit code | Verdict |
| --- | --- | --- | ---: | --- |
| C++ plugin package compile | `BuildPlugin -Plugin=C:\Users\user\Desktop\UnrealTools\unreal\CodexAssetAutomation\CodexAssetAutomation.uplugin -Package=C:\Users\user\Desktop\UnrealTools\.codexuefn\p\b20260529221810 -Rocket` | `.codexuefn/plugin-builds/finish-line-20260529221810/RunUAT-BuildPlugin-shortpath.log`; package `.codexuefn/p/b20260529221810` | 0 | PASS with warning |
| Broad real smoke, plugin build path | `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate -IncludeUefnExportRollback` | `.codexuefn/logs/FinishLine-RealSmoke-20260529221614.log`; crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260529221614.json` | 1 | FAIL: `build-plugin` command exited 6 |
| Broad real smoke, skip plugin build | `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate -IncludeUefnExportRollback` | `.codexuefn/logs/FinishLine-RealSmokeSkipPlugin-20260529222124.log`; crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260529222125.json` | 1 | FAIL at Niagara live observation |
| OBJ static import, repair, validate, observe, plan | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530022410-37e627715.json`; repair `.codexuefn/reports/RepairAssets-20260530022416-f5ef1f1fd.json`; validate `.codexuefn/reports/Validate-20260530022425-8c851210a.json`; observe `.codexuefn/reports/Observe-20260530022434-95a420bd0.json`; packet `.codexuefn/packets/20260530022532-b36ec06c4.json` | 0 before later smoke failure | PASS |
| FBX static import | Same broad smoke command as above | `.codexuefn/reports/ImportAssets-20260530022555-35c2a6882.json` | 0 before later smoke failure | PASS |
| GLB static import and observation | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530022602-faa9d02a6.json`; observe `.codexuefn/reports/Observe-20260530022608-229c56d89.json` | 0 before later smoke failure | PASS |
| Sidecar glTF import and observation | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530022704-2bf74b4e7.json`; observe `.codexuefn/reports/Observe-20260530022710-356638fd2.json` | 0 before later smoke failure | PASS |
| Alembic import, repair, validate, observe, plan | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530022806-82c7755e6.json`; repair `.codexuefn/reports/RepairAssets-20260530022812-b4d2fa84c.json`; validate `.codexuefn/reports/Validate-20260530022821-d9240dbc7.json`; observe `.codexuefn/reports/Observe-20260530022830-94feb38d0.json`; packet `.codexuefn/packets/20260530022925-da6bb5005.json` | 0 before later smoke failure | PASS |
| Blocked script import preflight | Same broad smoke command as above | `.codexuefn/reports/ImportAssetsPreflight-20260530022935-2770f0b59.json` | Expected refusal before UE launch | PASS |
| USDA, USDC, USDZ imports and observations | Same broad smoke command as above | USDA `.codexuefn/reports/ImportAssets-20260530022937-fb98a89a4.json`, `.codexuefn/reports/Observe-20260530022944-7a89ff393.json`; USDC `.codexuefn/reports/ImportAssets-20260530023050-e7ae259b7.json`, `.codexuefn/reports/Observe-20260530023057-1a3361549.json`; USDZ `.codexuefn/reports/ImportAssets-20260530023203-ed9da3c64.json`, `.codexuefn/reports/Observe-20260530023209-5b31688a9.json` | 0 before later smoke failure | PASS |
| WAV audio import, observation, plan | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530023315-5f510ecb9.json`; observe `.codexuefn/reports/Observe-20260530023321-e239fed7f.json`; packet `.codexuefn/packets/20260530023416-7f82cedc6.json` | 0 before later smoke failure | PASS |
| OGG, FLAC, AIFF audio import and observation | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530023428-ba6f9f43a.json`; observe `.codexuefn/reports/Observe-20260530023435-fdc939960.json` | 0 before later smoke failure | PASS |
| Duplicate audio destination refusal | Same broad smoke command as above | `.codexuefn/reports/ImportAssets-20260530023533-3b90dfac3.json` | Expected refusal | PASS |
| Skeletal mesh import and observation | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530023540-9dfcba98a.json`; observe `.codexuefn/reports/Observe-20260530023554-3ab3accab.json` | 0 before later smoke failure | PASS |
| Animation import, commandlet observation, live preview | Same broad smoke command as above | Import `.codexuefn/reports/ImportAssets-20260530023547-0c36212d1.json`; commandlet observe `.codexuefn/reports/Observe-20260530023649-8aec307be.json`; live observe `.codexuefn/reports/LiveEditorObserve-20260530023744-6ef309d74.json` | 0 before later smoke failure | PASS |
| Widget author, validate, live observe | Same broad smoke command as above | Author `.codexuefn/reports/AuthorAssets-20260530023759-88745a83d.json`; validate `.codexuefn/reports/Validate-20260530023807-7479a2508.json`; live observe `.codexuefn/reports/LiveEditorObserve-20260530023817-b9e87a84d.json` | 0 before later smoke failure | PASS |
| Control Rig author and validate | Same broad smoke command as above | Author `.codexuefn/reports/AuthorAssets-20260530023856-0c87b65f5.json`; validate `.codexuefn/reports/Validate-20260530023904-fa12e28e4.json` | 0 before later smoke failure | PASS |
| Niagara live stateless author and validate | `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyNiagaraLiveStateless` | Author `.codexuefn/reports/LiveEditorAuthor-20260530024422-8d9284611.json`; live validate `.codexuefn/reports/LiveEditorValidate-20260530024435-31751ebc8.json`; commandlet validate `.codexuefn/reports/Validate-20260530024449-df053cff4.json` | 1 for focused run | PARTIAL: live author/validate PASS; commandlet validation fails closed as expected for live stateless Niagara |
| Niagara live actual visual observation | `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- observe --asset /Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260529224421/NS_LiveStateless_20260529224421 --runtime editor --timeout-seconds 900` | `.codexuefn/reports/LiveEditorObserve-20260530024459-da1b4ddcb.json`; output dir `.codexuefn/observations/20260530024459-882f17f0e` | 1 | FAIL: actual visual did not pass motion gate |
| Finish-line static mesh author, validate, observe | `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-static-mesh --path /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737 --sides 12 --radius 80 --height 120 --replace-existing`; then validate/observe commands in `.codexuefn/logs/FinishLine-ManualProof-20260529224737.log` | Author `.codexuefn/reports/AuthorAssets-20260530024740-aa92c95cf.json`; validate `.codexuefn/reports/Validate-20260530024758-4aeb153de.json`; observe `.codexuefn/reports/Observe-20260530024808-255769f3b.json`; output dir `.codexuefn/observations/20260530024808-6c65443e8` | 0 | PASS |
| Texture import and repair for material proof | Commands in `.codexuefn/logs/FinishLine-ManualProof-20260529224737.log` | Imports `.codexuefn/reports/ImportAssets-20260530024906-32b66d5f9.json`, `.codexuefn/reports/ImportAssets-20260530024912-9d7616bfd.json`, `.codexuefn/reports/ImportAssets-20260530024918-cc25d3f43.json`; repairs `.codexuefn/reports/RepairAssets-20260530024925-dc519092b.json`, `.codexuefn/reports/RepairAssets-20260530024942-e8dc2895e4.json` | 0 | PASS |
| Live material author and validate | `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/CodexAutomationAuthoring/FinishLine_20260529224737/M_FinishLine_20260529224737 ... --runtime editor --timeout-seconds 420` | Author `.codexuefn/reports/LiveEditorAuthor-20260530025000-9c4a7a6dc.json`; validate `.codexuefn/reports/LiveEditorValidate-20260530025015-ae0afcad7.json` | 0 | PASS |
| Live material instance author, validate, observe, plan | Commands in `.codexuefn/logs/FinishLine-ManualProof-20260529224737.log` | Author `.codexuefn/reports/LiveEditorAuthor-20260530025029-7434f008a.json`; validate `.codexuefn/reports/LiveEditorValidate-20260530025040-a907832ea.json`; observe `.codexuefn/reports/LiveEditorObserve-20260530025053-5cecb8fab.json`; output dir `.codexuefn/observations/20260530025053-82c4fb15b`; packet `.codexuefn/packets/20260530025113-41d0f2a7f.json` | 0 | PASS |
| Skeleton edit probe and observation | Commands in `.codexuefn/logs/FinishLine-SkeletonEditProbe-20260529225144.log` and `.codexuefn/logs/FinishLine-SkeletonEditObserve-20260529225144.log` | Edit `.codexuefn/reports/Ue5SkeletonEdit-20260530025145-df10e0744.json`; observe `.codexuefn/reports/Observe-20260530025154-5392f6dca.json`; output dir `.codexuefn/observations/20260530025154-ccbdaff49` | 0 | PASS |
| UEFN static plus material-instance dependency packet | Commands in `.codexuefn/logs/FinishLine-UefnExportRollback-NativeMaterial-20260529225412.log` | Packet `.codexuefn/packets/20260530025413-d11202575.json`; export `.codexuefn/reports/ExecuteExport-20260530025413-d11202575.json`; staging verify `.codexuefn/reports/VerifyUefn-20260530025445-c0c62b0d6.json`; rollback `.codexuefn/rollback/20260530025413-d11202575/rollback.json` | Export 0, verify 1 | FAIL: export report had zero files staged and host staging verification failed |
| UEFN static-only plan, approve, export, staging verify, audit, rollback | Commands in `.codexuefn/logs/FinishLine-UefnExportRollback-StaticOnly-20260529230124.log` and `.codexuefn/logs/FinishLine-UefnVerifyTiers-StaticOnly-20260529230217.log` | Packet `.codexuefn/packets/20260530030125-e50f8e148.json`; export `.codexuefn/reports/ExecuteExport-20260530030125-e50f8e148.json`; staging verify `.codexuefn/reports/VerifyUefn-20260530030225-2a37a15bc.json`; audit `.codexuefn/reports/UefnExportAudit-20260530030239-f02097879.json`; rollback `.codexuefn/rollback/20260530030125-e50f8e148/rollback.json` | 0 through staging/audit/rollback | PASS for Tier 1 host staging integrity only; post-rollback target file currently absent |
| UEFN static-only reflection tier | `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- verify-uefn --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json --runtime reflection --timeout-seconds 60` | `.codexuefn/reports/VerifyUefn-20260530030226-37826190f.json` | 1 | NOT-PROVEN: no running UEFN editor/session-tied reflection output |
| UEFN static-only asset-registry cache tier | Same packet with `--runtime asset-registry` | `.codexuefn/reports/VerifyUefn-20260530030227-32fb74bef.json` | 1 | NOT-PROVEN: no running UEFN editor/session-tied cache output |
| UEFN static-only cmdlink asset-registry tier | Same packet with `--runtime cmdlink-asset-registry` | `.codexuefn/reports/VerifyUefn-20260530030228-643b52f91.json` | 1 | NOT-PROVEN: configured UEFN project was not open in a live editor |
| UEFN static-only remote tier | Same packet with `--runtime remote` | `.codexuefn/reports/VerifyUefn-20260530030236-9857d929d.json`; remote log `.codexuefn/logs/VerifyUefnRemoteExisting-20260530030236-9857d929d.json` | 1 | NOT-PROVEN: project identity unverified |
| Crash status after Workstream C attempts | `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status` | `.codexuefn/reports/CrashStatus-20260530030258-7d239ba26.json` | 0 | PASS: no real crash dump directories found; active UEFN loop unknown because UEFN was not running |

## Recorded Output

Plugin package compile output:

```text
FINISH_LINE_PLUGIN_BUILD_LOG=C:\Users\user\Desktop\UnrealTools\.codexuefn\plugin-builds\finish-line-20260529221810\RunUAT-BuildPlugin-shortpath.log
FINISH_LINE_PLUGIN_BUILD_PACKAGE=C:\Users\user\Desktop\UnrealTools\.codexuefn\p\b20260529221810
Parsing command line: BuildPlugin -Plugin=C:\Users\user\Desktop\UnrealTools\unreal\CodexAssetAutomation\CodexAssetAutomation.uplugin -Package=C:\Users\user\Desktop\UnrealTools\.codexuefn\p\b20260529221810 -Rocket
C:\Users\user\Desktop\UnrealTools\.codexuefn\p\b20260529221810\HostProject\Plugins\CodexAssetAutomation\Source\CodexAssetAutomation\Private\CodexAssetAutomationBPLibrary.WidgetValidation.cpp(187,69): warning C4996: 'FMovieSceneBinding::GetName': GetName is deprecated. Use GetName on FMovieScenePossessable or FMovieSceneSpawnable - Please update your code to the new API before upgrading to the next release, otherwise your project will no longer compile.
BUILD SUCCESSFUL
```

Initial broad smoke failed in the plugin build command; the temp-copy BuildPlugin proof above is the compiling-plugin evidence for this workstream:

```text
>> dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- build-plugin
Log: C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\Build-20260530021619-e277c2fc0ef94ead878056c75849b84f.log
Crash audit report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260529221614.json
powershell.exe : Command failed with exit code 6: dotnet run --project
FINISH_LINE_REAL_SMOKE_EXIT_CODE=1
```

Broad real smoke with plugin build skipped progressed through imports, observations, widget, animation, control rig, and Niagara authoring, then stopped at the Niagara live observation:

```text
>> dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- observe --asset /Game/CodexAutomationAuthoring/Smoke_20260529222144/NS_CodexSmoke_20260529222144 --runtime editor --timeout-seconds 900
Log: C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\UnrealEditor-20260530023913-27540cec2842450389152280bacfb46e.log
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260530023913-b4a516852.json
Crash audit report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260529222125.json
powershell.exe : Command failed with exit code 1: dotnet run --project
FINISH_LINE_REAL_SMOKE_EXIT_CODE=1
```

Focused Niagara rerun confirmed the same failure class without a real crash dump:

```text
>> dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- observe --asset /Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260529224421/NS_LiveStateless_20260529224421 --runtime editor --timeout-seconds 900
Log: C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\UnrealEditor-20260530024459-006b74a37b2447139361fabba97f70eb.log
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260530024459-da1b4ddcb.json
Crash audit report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260529224415.json
powershell.exe : Command failed with exit code 1: dotnet run --project
```

Niagara report fields:

```text
status=failed actual_visual_status=failed rendered_frame_count=3 useful_frame_count=3 max_total_particle_count=19 passed_magenta=True passed_motion=False max_changed_pixel_fraction=1.35633680555556E-05 min_changed_pixel_fraction=5E-05 reason=Niagara preview scene did not produce three useful rendered frames with at least one 24fps motion pair
```

Manual finish-line static/material/material-instance proof output:

```text
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-static-mesh --path /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737 --sides 12 --radius 80 --height 120 --replace-existing
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260530024740-aa92c95cf.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- observe --asset /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737 --timeout-seconds 900
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260530024808-255769f3b.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- observe --asset /Game/CodexAutomationAuthoring/FinishLine_20260529224737/MI_FinishLine_20260529224737 --runtime editor --timeout-seconds 420
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260530025053-5cecb8fab.json
EXIT_CODE=0
FINISH_LINE_STATIC_ASSET=/Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737
FINISH_LINE_MATERIAL_INSTANCE=/Game/CodexAutomationAuthoring/FinishLine_20260529224737/MI_FinishLine_20260529224737
```

Static plus material-instance UEFN export did not stage files, despite the CLI export process returning 0:

```text
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- export --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530025413-d11202575.json
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ExecuteExport-20260530025413-d11202575.json
Rollback manifest: C:\Users\user\Desktop\UnrealTools\.codexuefn\rollback\20260530025413-d11202575\rollback.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- verify-uefn --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530025413-d11202575.json --runtime staging-integrity --timeout-seconds 60
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\VerifyUefn-20260530025445-c0c62b0d6.json
EXIT_CODE=1
```

Static plus material-instance report fields:

```text
status=completed_with_warnings expected_file_count=6 existing_after_export_count=0 migration_events=0
status=failed runtime=uefn_host_staging_integrity issue_count=12
code    : uefn.host_preflight_expected_hash_missing
message : post-export expected file hash is missing before host staging integrity can be proven
code    : uefn.host_preflight_file_missing
message : host staging integrity could not find an expected migrated file
```

Static-only UEFN export, staging verification, audit, and rollback output:

```text
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- plan --asset /Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737 --conflict skip --timeout-seconds 900
C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- approve --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json
Approved C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- export --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ExecuteExport-20260530030125-e50f8e148.json
Rollback manifest: C:\Users\user\Desktop\UnrealTools\.codexuefn\rollback\20260530030125-e50f8e148\rollback.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- verify-uefn --packet C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260530030125-e50f8e148.json --runtime staging-integrity --timeout-seconds 60
C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\VerifyUefn-20260530030225-2a37a15bc.json
EXIT_CODE=0
>> dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- rollback --manifest C:\Users\user\Desktop\UnrealTools\.codexuefn\rollback\20260530030125-e50f8e148\rollback.json
Rolled back C:\Users\user\Desktop\UnrealTools\.codexuefn\rollback\20260530030125-e50f8e148\rollback.json
EXIT_CODE=0
```

Static-only Tier 1 report fields:

```text
status=completed expected_file_count=1 existing_after_export_count=1
status=passed runtime=uefn_host_staging_integrity file_checks=1 proves_uefn_ingestion=False
package                                                                               exists sha256_matches_expected size_matches_expected status
/Game/CodexAutomationAuthoring/FinishLine_20260529224737/SM_FinishLine_20260529224737   True                    True                  True passed
```

Static-only UEFN visibility tiers were not proven because UEFN was not open/runnable for those tiers:

```text
.codexuefn\reports\VerifyUefn-20260530030226-37826190f.json status=failed runtime=uefn_generated_verse_asset_reflection
code    : uefn.reflection_requires_running_editor
message : UEFN asset reflection verification requires the configured UEFN project to be open so generated Verse reflection outputs can be tied to a live editor session.

.codexuefn\reports\VerifyUefn-20260530030227-32fb74bef.json status=failed runtime=uefn_generated_asset_registry_cache
code    : uefn.asset_registry_requires_running_editor
message : UEFN Asset Registry cache verification requires the configured UEFN project to be open so cache output can be tied to a live editor session.

.codexuefn\reports\VerifyUefn-20260530030228-643b52f91.json status=failed runtime=uefn_live_cmdlink_asset_registry
code    : uefn.cmdlink_asset_registry_requires_running_editor
message : UEFN CmdLink Asset Registry verification requires the configured UEFN project to be open in a live editor session.

.codexuefn\reports\VerifyUefn-20260530030236-9857d929d.json status=failed runtime=uefn_editor_python_remote_execution
code    : uefn.project_identity_unverified
message : UEFN Python did not prove that the running project matches the configured UEFN project.
```

Crash status after the Workstream C attempts:

```text
Crash status: passed
Report: C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260530030258-7d239ba26.json
```

Crash-status report fields:

```text
"status": "passed"
"interpretation": "No real Unreal crash dump directories were found under the configured crash roots."
"current_session": {
  "status": "no_running_uefn_editor",
  "summary": "No UEFN editor process is currently running; crash-loop status cannot be inferred from process liveness."
}
```

## Unproven Or Failed Items

- Niagara live stateless authoring and validation passed, but the current actual visual observation failed the non-empty motion gate. I did not weaken the gate because the report shows real particles and useful frames but insufficient motion delta, which is ambiguous between authoring parameters and visual threshold behavior.
- Static plus material-instance dependency export returned an export process exit code of 0, but the export report recorded `completed_with_warnings`, zero migration events, and zero staged files. The staging verifier correctly failed. This is a real Workstream C export gap, not a pass.
- Static-only UEFN Tier 1 host staging integrity passed and was rolled back. Reflection, generated Asset Registry cache, CmdLink Asset Registry, and remote UEFN verification were NOT-PROVEN for the current packet because UEFN was not running and no current project identity/runtime evidence existed.
- UEFN Python `load_asset`, loaded UObject pointers, publishing, moderation, and memory calculation were not attempted and remain out of automated scope unless a current report proves those exact gates.
