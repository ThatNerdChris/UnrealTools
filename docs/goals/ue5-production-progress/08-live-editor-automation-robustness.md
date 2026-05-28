# UE5 Production Goal - Live Editor Automation Robustness

## Requirements covered
- Tracks live editor automation robustness for the production-grade goal.
- Covers visible editor operation, timeouts, crash detection, cancellation, recovery reports, clean relaunch, modal handling, and false-positive avoidance for long work.

## Current status
- Current status is complete for the UE5-only production goal.
- The strict Niagara actual-visual path now passes repeatedly and still fails closed for insufficient visual evidence.
- The latest final visible UE5 inspection loaded 9/9 representative assets, wrote viewport and native Niagara visual evidence, closed opened asset editors, forced GC, exited cleanly, and was followed by a clean `crash-status`.
- Focused live-editor robustness regression is fixed and has current clean crash-audited smoke evidence.
- Broad and focused smoke coverage now has clean crash-audited evidence.
- Final visible UE5 inspection passed through remote dispatch into the already open real project editor.
- Historical crash dump folders have been archived out of the active crash roots with manifest-backed restore evidence; the current `crash-status` report is clean.
- Fixed a smoke-wrapper plumbing bug where expected negative tests captured a nonzero native process exit but left `$LASTEXITCODE` dirty after the PowerShell script completed successfully.
- Focused material-function reload validation now exercises the expected commandlet failure path and returns wrapper exit `0` with `power_shell_success=True` and `last_exit_code=0`.
- The post-exit-fix broad rerun exposed a second plumbing defect: fresh validation for a successfully authored widget produced no validation report during one commandlet launch. The authored asset itself passed immediate manual validation, and the fresh-validation path now retries exactly once when the validation commandlet exits without writing a report.
- Focused widget animated-state validation now passes with wrapper exit `0`, five rendered live-editor widget/animation images, runtime controller navigation checked, and a clean crash audit.
- The first broad post-retry rerun later stopped after a successful USDZ observation commandlet without writing its wrapper exit file or smoke crash-audit report. No UE crash was found, and direct retry of the last command passed; the next broad run will use a nested process supervisor to capture child exit status independently.
- The supervised broad rerun captured a transient Windows native process initialization failure (`-1073741502`, `0xC0000142`) while launching `dotnet run` for a quarantine metadata step. Direct retry passed and no Unreal crash was detected. The smoke runner now retries that specific process-initialization exit once, without retrying real failed reports.
- Focused widget validation passed again after the transient retry helper change, proving normal command/report handling still works.
- Latest supervised broad real-project suite passed after all runner fixes with wrapper exit `0`, empty stderr, and a clean smoke crash audit.
- Final refreshed visible UE5 inspection, production audit, and crash-status gates passed after the latest broad suite.
- Follow-up Niagara visible-bootstrap robustness work is now validated. The bridge no longer treats rendered-but-empty Niagara evidence as success, and the visible inspection path proves non-empty Niagara content through native C++ evidence without calling the crash-prone bootstrap-time `NiagaraComponent.SetAsset` or Niagara asset-editor path.
- Official UE 5.7 docs/source and open-source bridge patterns support keeping editor automation inside the initialized editor, using startup/remote/tick delivery, native editor/plugin wrappers, and avoiding direct bootstrap-time Niagara component/editor calls that previously produced native crashes.
- The newest native crash regression in this pass was diagnosed as unsafe float16 readback on an LDR render target; the readback path now checks the pixel format before choosing float16 readback.
- The crash archive blocker from locked minidumps was traced to a stale `CrashReportClientEditor.exe`, stopped, archived with manifest evidence, and followed by clean crash-status reports.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Source changed: `C:\Users\user\Desktop\UnrealTools\scripts\run-real-smoke.ps1`.
- Installed UE5 bridge refreshed at `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Content\Python\codex_ue5_editor_bridge.py`.

## Tests or commands run
- `rg --files`
- `rg -n "crash-status|CrashStatus|RealSmokeCrashAudit|timeout|modal|relaunch|cancel|crash|LiveEditor" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `Get-Content C:\Users\user\Desktop\UnrealTools\docs\goals\ue5-production-grade-full-spec.md`
- `rg -n "RunStartupScripts|StartupScripts|ExecutePythonScript|bKeepPythonScriptAlive|SetKeepPythonScriptAlive" "C:\Program Files\Epic Games\UE_5.7\Engine\Plugins\Experimental\PythonScriptPlugin\Source" -g "*.cpp" -g "*.h"`
- `rg -n "register_slate_post_tick_callback|main editor thread|work queue|Startup|Remote Execution|background CPU" C:\Users\user\Desktop\UnrealTools\.codexuefn\research\open-source-uefn-bridges-20260526\uefn-python-bridge C:\Users\user\Desktop\UnrealTools\.codexuefn\research\open-source-bridges\unreal-remote-execution C:\Users\user\Desktop\UnrealTools\.codexuefn\research\open-source-uefn-bridges-20260526\unreal-mcp`
- `rg -n "FNiagaraEditorUtilities|AddEmitterToSystem|NiagaraEditorLibrary|MaterialEditingLibrary|register_slate_post_tick_callback|Remote Execution|execute_python|Niagara authoring|material" .codexuefn\research -g "*.md" -g "*.py" -g "*.cpp" -g "*.h"`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NS_CodexSmoke --restart-editor --timeout-seconds 900 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset /Game/CodexAutomationAuthoring/NiagaraLiveStateless_20260527125941/NS_LiveStateless_20260527125941 --restart-editor --timeout-seconds 900 --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release --no-build -- capability --json`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` logged to `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmoke-20260527140901.log`; content crash audit passed but wrapper exit file was `1` from stale `$LASTEXITCODE`.
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyMaterialFunctionGate` logged to `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\MaterialFunctionExitFix-20260527143730.log`; wrapper exit file was `0`.
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` logged to `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokePostFix-20260527143932.log`; run reached widget authoring and failed closed when fresh validation produced no report.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- validate --asset /Game/CodexAutomationAuthoring/WBP_CodexSmoke --timeout-seconds 900`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyWidgetAnimatedState` logged to `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\WidgetAnimatedFreshValidationRetry-20260527145843.log`; wrapper exit file was `0`.
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` logged to `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokePostRetry-20260527150253.log`; background runner stopped without writing its exit file or smoke crash audit.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- observe --asset /Game/CodexAutomationImportRegression/UsdSmoke_20260527150301/Zip/CodexTriangle/StaticMeshes/CodexTriangle --timeout-seconds 900`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised log `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervised-20260527151757.out.log`, stderr `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervised-20260527151757.err.log`, exit file `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervised-20260527151757.exit` (`1` from transient `dotnet run` init failure).
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- quarantine add --file .\test-assets\CodexFormatSmokeJpeg.jpg --source-url local-fixture --license internal-test`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyWidgetAnimatedState` logged to `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\WidgetTransientRetryHelperValidation-20260527152241.log`; wrapper exit file was `0`.
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring -IncludeMaterialFunctionGate` supervised log `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`, stderr `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.err.log`, exit file `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.exit` (`0`).
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `Start-Sleep -Seconds 20; Get-Process | Where-Object { $_.ProcessName -like '*Unreal*' -or $_.ProcessName -like '*Crash*' -or $_.ProcessName -like '*dotnet*' } | Select-Object ProcessName,Id,Path`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `Get-CimInstance Win32_Process -Filter "name='CrashReportClientEditor.exe'" | Select-Object ProcessId,CommandLine`
- `Stop-Process -Id 20792 -Force`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- archive-crashes --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --restart-editor --timeout-seconds 900 --json`
- `dotnet build C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`

## Screenshots/reports/evidence paths
- Current audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527161328-79369d1ce.json`
- Dynamic-selector audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527161844-259d421e4.json`
- Current crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527161336-23be07bf4.json`
- Failed smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527121859.json`
- Failed stale-pending crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122537.json`
- Clean focused smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122924.json` (`status: passed`, baseline/current crash dump count both 36).
- Latest crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527163306-911afd23b.json` (`status: attention`).
- Latest production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527163306-94a1878e7.json` (`status: passed`).
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527171347-d01559a16.json` (`status: passed`, 9/9 requirements passed).
- Final crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527171347-404bf976e.json` (`status: attention` due historical crash backlog).
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527171356-ab2da1c3e.json` (`status: passed`, remote dispatch `command_sent`, 7/7 assets opened).
- Final visible UE5 screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527171356-ab2da1c3e\ue5-editor-viewport.png`.
- Broad and focused clean crash audits include `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527123412.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527125934.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130437.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130639.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130817.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527130903.json`, and `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json`.
- Capability report after bridge refresh: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Capability-20260527162928-3013662c0.json`.
- Live material author report in clean smoke: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527162935-5d5c4e4b6.json` (`status: completed`).
- Live material validation report in clean smoke: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527162948-4b195cd4b.json` (`status: passed`).
- Skeleton observation report in clean smoke: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163004-c67cf5df5.json` (`status: observation_bundle_ready`).
- Candidate historical crash report references found under `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports`.
- Historical-crash archive report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527180709-6adfe4a6b.json` (`status: passed`, 36 moved).
- Current clean crash-status report after archive: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527183515-12b26acf4.json` (`status: passed`).
- Broad post-archive smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527140901.json` (`status: passed`, baseline/current crash dump count `0`).
- Focused exit-fix log and exit file: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\MaterialFunctionExitFix-20260527143730.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\MaterialFunctionExitFix-20260527143730.exit` (`0`).
- Focused material function live author/validate reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527183737-bcff61400.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527183750-1ef9d0918.json` (`status: passed`, `ready: true`).
- Focused expected commandlet boundary report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527183803-2eabc105d.json` (`status: failed` as expected with `material_function.graph_empty` and `material_function.output_missing`).
- Focused exit-fix crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527143730.json` (`status: passed`, baseline/current crash dump count `0`).
- Post-exit-fix broad rerun log and exit file: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokePostFix-20260527143932.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokePostFix-20260527143932.exit` (`1` from no-report fresh validation).
- Post-exit-fix broad crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527143932.json` (`status: failed`, context `Fresh validation failed for authored asset: /Game/CodexAutomationAuthoring/WBP_CodexSmoke`, baseline/current crash dump count `0`).
- Widget authoring report from failed broad run: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527185552-c838da1a3.json` (`status: completed`, `error_count: 0`).
- Manual validation after failed broad run: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527185750-5043b8347.json` (`status: passed`, `ready: true`, `error_count: 0`).
- Clean crash-status report after failed broad run: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527185652-0a2c529b4.json` (`status: passed`).
- Focused widget retry log and exit file: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\WidgetAnimatedFreshValidationRetry-20260527145843.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\WidgetAnimatedFreshValidationRetry-20260527145843.exit` (`0`, `power_shell_success=True`, `last_exit_code=0`).
- Focused widget author/validate reports after retry fix: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260527185855-b70a49e0c.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527185903-210e506d5.json` (`status: passed`, `ready: true`, `error_count: 0`).
- Focused widget live-editor observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527185913-9e24dd39f.json` (`status: observation_bundle_ready`, `visual_status: rendered`, 5 rendered images, runtime navigation checked, animation opacity sampled at start/mid/end).
- Focused widget crash audit after retry fix: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527145843.json` (`status: passed`, baseline/current crash dump count `0`).
- Abnormal broad post-retry runner log: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokePostRetry-20260527150253.log`; no matching exit file or smoke crash audit was written.
- Last report before abnormal runner stop: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527191303-b5440591c.json` (`status: observation_bundle_ready`, `ready: true`, 13 rendered images).
- Direct retry of the last commandlet: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527191553-466bb4a0d.json` (`exit 0`).
- Crash-status after abnormal runner stop: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527191441-2ff30a750.json` (`status: passed`).
- Supervised broad transient-failure logs: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervised-20260527151757.out.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervised-20260527151757.err.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervised-20260527151757.exit` (`1`).
- Supervised broad transient-failure crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527151758.json` (`status: failed`, context `exit code -1073741502`, baseline/current crash dump count `0`).
- Direct retry of the failed quarantine command wrote `C:\Users\user\Desktop\UnrealTools\.codexuefn\quarantine\44f0c25c7c5db48dd923ce587aac26f95f6597b304b7c83ca652008f8b3c3f69\metadata.json`.
- Crash-status after transient process-init failure: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527192056-8c9f5dcfb.json` (`status: passed`).
- Official reference checked: Microsoft Learn/Q&A identifies `0xC0000142` as `STATUS_DLL_INIT_FAILED` / DLL initialization failure: `https://learn.microsoft.com/en-us/answers/questions/2818743/error-0xc0000142`.
- Focused retry-helper validation log and exit file: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\WidgetTransientRetryHelperValidation-20260527152241.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\WidgetTransientRetryHelperValidation-20260527152241.exit` (`0`).
- Focused retry-helper validation reports: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260527192256-f9c5b6a06.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260527192305-2e41b182d.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152241.json` (`status: passed`).
- Latest supervised broad retry logs: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.out.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.err.log`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\AaaBroadSmokeSupervisedRetry-20260527152424.exit` (`0`; stderr empty).
- Latest supervised broad retry crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527152424.json` (`status: passed`, context `completed`, baseline/current crash dump count `0`).
- Negative empty visible-inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527212449-d15423b39.json` (`status: failed`, issue `ue5.inspect.niagara_native_visual_evidence_empty`, no editor crash).
- Positive non-empty visible-inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527212525-b7d6d31c5.json` (`status: passed`, native evidence rendered with emitter `1`, renderer `1`, material `1`, spawn rate `60`, valid fixed bounds).
- Positive visible native Niagara evidence image: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527212525-b7d6d31c5\_Game_CodexAutomationAuthoring_NiagaraLiveStateless_20260527125941_NS_LiveStateless_20260527125941_niagara_system_summary.png`.
- Final post-inspection crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527212602-05e290037.json` (`status: passed`).
- Final production audit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527212602-72563b098.json` (`status: passed`, `ue5_crash_hygiene_real_smoke`, `ue5_niagara_vfx`, and `ue5_visual_observation` passed).
- Superseding strict live-editor actual-visual report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260528004320-9da0f7b75.json` (`status: failed`, fail-closed actual visual gate).
- Bridge build log after strict actual-visual scene-capture updates: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\Build-20260528004251-4281bde138344e24bb578afd1cac0b2f.log`.
- Crash archive after D3D11 readback regression: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260528015739-8cd5fc35a.json` and manifest `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260528015739-8cd5fc35a\manifest.json` (`status: passed`, 2 real crash dumps moved).
- Clean crash-status after archive: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528015743-71da4c335.json` (`status: passed`).
- Repeated passing strict Niagara inspections after the readback fix: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015207-8574dfc52.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015259-f8282bb43.json`, `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528015330-47297f60a.json`.
- Final visible UE5 inspection report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528020114-b0db75778.json` (`status: passed`, 9/9 loaded, zero warnings, zero errors).
- Final release production audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528020833-b77e32f4c.json` (`status: passed`, `production_ready: true`).
- Final clean crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json` (`status: passed`).

## Failures/blockers
- No current live-editor automation blocker for the UE5-only production goal.
- Resolved strict-goal blocker: live-editor automation initially rejected the Niagara actual-visual capture because the particles were not visibly bright enough. The bright stateless sprite system now passes repeated direct visual checks.
- Resolved crash regression: the D3D11 `Unsupported surface format!` crash was caused by a bad float16 readback path against an LDR render target. The fixed path gates float readback on `PF_FloatRGBA`, and repeated post-fix inspections plus crash-status passed.
- No current blocker for the focused live-editor/skeleton smoke after `RealSmokeCrashAudit-20260527122924.json`.
- Resolved blocker: broad post-archive smoke content passed, but the calling wrapper observed exit `1` because an expected negative test left `$LASTEXITCODE` dirty; shared process helpers now clear the native exit code after successful command capture and validated expected-failure capture.
- Resolved blocker: one broad rerun failed closed because fresh validation launched after widget authoring exited without writing a validation report; manual validation proved the widget asset was valid, and the fresh-validation helper now retries one no-report validation launch while preserving real failed validation reports as failures.
- Resolved runner-supervision issue: one background broad rerun stopped without a wrapper exit file or smoke crash audit after a successful commandlet. The latest nested-supervised broad run captured child stdout, stderr, exit file, and smoke crash audit successfully.
- Resolved transient-launch issue: one supervised broad run caught `dotnet run` exit `-1073741502` before the CLI could start; direct retry passed, Microsoft documents `0xC0000142` as DLL initialization failure, and the smoke helpers now retry that specific no-side-effect process initialization failure once.
- Resolved final visible-inspection crash paths: direct Niagara actor assignment crashed in `NiagaraComponent.SetAsset`, direct Niagara asset-editor opening crashed in `UnrealEditor_NiagaraEditor`, and leaving asset editor windows for implicit `-ExecutePythonScript` shutdown crashed in `UnrealEditor_StaticMeshEditor`; the bridge now uses native non-empty Niagara evidence for visible proof and closes editors plus forces GC before shutdown.
- Resolved follow-up gate: rendered-but-empty Niagara evidence now fails visible inspection and the production audit selector requires `niagara_non_empty_visual`.
- Earlier crash-status failure detected real UE5 crash folder `C:\Users\user\Documents\Unreal Projects\Unreal_5_Test_Here\Saved\Crashes\UECC-Windows-A97298F449686FC3CE9486B2AABB9264_0000` at `2026-05-27T13:12:38.1708167Z`.
- Earlier focused smoke crash: commandlet startup bridge called `EditorAssetLibrary.SyncBrowserToObjects` without Slate and crashed on `CurrentApplication.IsValid()`.
- Earlier stale-pending crash: direct material authoring inherited an old skeleton pending request, opened Persona, then crashed on editor shutdown with `Unhandled Exception: EXCEPTION_ACCESS_VIOLATION` and `UnrealEditor_Persona` at the top of the call stack.
- Current post-archive crash caveat: config-only CrashReportClient UECC folders are still produced by editor runs, but `crash-status` and smoke crash audits classify them as diagnostic-only when they contain no crash context, minidump, or log.

## Remaining limitations
- No current live-editor automation blocker remains for the UE5-only goal.
- UE 5.7 Niagara asset-editor opening remains excluded from visible-bootstrap inspection because it is the native crash path. This is an accepted implementation boundary, not a current proof blocker; visible inspection now uses native non-empty Niagara evidence and dedicated Niagara observation remains an additional review artifact.

## Next actions
- No remaining live-editor automation robustness action for this UE5-only goal closeout.
