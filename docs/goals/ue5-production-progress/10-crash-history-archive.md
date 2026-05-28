# Crash History Archive Progress

## Requirements covered
- Clear historical crash backlog without deleting evidence.
- Preserve reversible evidence for every moved crash directory.
- Recheck `crash-status` after the backlog is moved out of active crash roots.

## Current status
- Complete for the historical crash cleanup phase.
- Initial `crash-status` reported `attention` because 36 real crash dump directories remained under active UE/UEFN crash roots.
- CLI-supported archive and restore plumbing has been added and builds successfully.
- Archive dry-run selected 36 real crash dump folders with 0 failed safety checks and 0 hash snapshot issues.
- Real archive moved all 36 selected crash folders with 0 failures and preserved per-file hash snapshots in the manifest.
- Post-archive `crash-status` now passes with no real Unreal crash dump directories under configured active crash roots.
- Restore dry-run against the manifest selected 36 restore items with 0 failures and 0 unsafe path checks.
- A later visible-editor Niagara preview regression created two new UE5 crash folders; those were captured, diagnosed, and archived after the stale UE crash reporter processes released their locks.
- Follow-up archive `20260527201331-d25022fd4` moved the two new real crash dump folders with 0 failures and preserved manifest evidence.
- A second visible-editor Niagara regression crashed while opening the Niagara system asset editor; after stopping the stale crash reporter, archive `20260527203008-125434310` moved that one new real crash folder with 0 failures.
- Post-archive `CrashStatus-20260527203011-b213c472f.json` passes with no real Unreal crash dump directories under active roots.
- A third visible-editor run wrote a passed inspection report and screenshot, then crashed during UE shutdown in `UnrealEditor_StaticMeshEditor`; archive `20260527203259-94c9e2505` moved that one new real crash folder with 0 failures.
- Post-archive `CrashStatus-20260527203303-bfa80f5e1.json` passes with no real Unreal crash dump directories under active roots.
- Final visible-editor inspection passed after the shutdown fix, no `UnrealEditor` or `CrashReportClientEditor` process remained after the settle window, and final crash-status reports stayed passed.
- A later strict Niagara actual-visual implementation regression created two D3D11 crash folders while reading an LDR render target through the float16 readback path. Those folders were diagnosed, preserved, and archived after the stale `CrashReportClientEditor.exe` handle was released.
- Archive `20260528015739-8cd5fc35a` moved both D3D11 crash folders with 0 failures. Post-archive `CrashStatus-20260528015743-71da4c335.json` and final `CrashStatus-20260528020841-9d3a7cdd4.json` passed.
- Final export-only UEFN closeout also has clean crash evidence: `CrashStatus-20260528030113-5fc82c745.json` passed after the selector fix, explicit export audit, and broad current hash-backed export audit.

## Files/assets changed
- `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`
- `C:\Users\user\Desktop\UnrealTools\docs\goals\ue5-production-progress\10-crash-history-archive.md`

## Tests or commands run
- `git status --short`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `rg -n "crash-status|CrashStatus|CrashReportClient|Saved\\\\Crashes|Saved/Crashes|archive.*crash|clear.*crash|Get-UnrealCrashRoots|RealSmokeCrashAudit|crash_dump" src scripts docs`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- archive-crashes --dry-run --json`
- Dry-run report inspection: status `dry_run`, selected `36`, failures `0`, planned `36`, unsafe `0`, hashIssues `0`.
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- archive-crashes --json`
- Real archive report inspection: status `passed`, selected `36`, moved `36`, failures `0`, unsafe `0`, snapshotIssues `0`.
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- restore-crashes --manifest .\codexuefn\crash-archive\20260527180709-6adfe4a6b\manifest.json --dry-run --json` failed before mutation because the path omitted the leading dot in `.codexuefn`.
- `dotnet run --no-build --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- restore-crashes --manifest .\.codexuefn\crash-archive\20260527180709-6adfe4a6b\manifest.json --dry-run --json`
- Restore dry-run report inspection: status `dry_run`, selected `36`, planned `36`, failures `0`, unsafe `0`.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- archive-crashes --include-diagnostics --json`
- Follow-up archive report inspection: status `failed`, selected real crash dumps `2`, selected diagnostic configs `639`, moved diagnostic configs `639`, real crash dump move failures `2`, failed items preserved in place.
- `Get-Process | Where-Object { $_.ProcessName -like '*Unreal*' -or $_.ProcessName -like '*Crash*' -or $_.ProcessName -like '*dotnet*' } | Select-Object ProcessName,Id,Path`
- `Get-CimInstance Win32_Process -Filter "ProcessId=20500 OR ProcessId=21352 OR ProcessId=5048" | Select-Object ProcessId,Name,CommandLine,ExecutablePath`
- `Stop-Process -Id 20500,21352 -Force`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- archive-crashes --json`
- Follow-up archive report inspection: status `passed`, selected `2`, moved `2`, failures `0`.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- Failed visible inspection report inspection: status `failed`, issue `inspection_report_timeout`, latest crash `Unhandled Exception: EXCEPTION_ACCESS_VIOLATION reading address 0x0000000000000080`, crash context callstack includes `UnrealEditor_NiagaraEditor`.
- `Stop-Process -Id 13932 -Force`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- archive-crashes --json`
- Follow-up archive report inspection: status `passed`, selected `1`, moved `1`, failures `0`.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- Post-archive crash status inspection: status `passed`, no real Unreal crash dump directories under active roots.
- `dotnet run --project .\src\CodexUefnTools.Cli -c Release --no-build -- crash-status --json`
- `Get-CimInstance Win32_Process -Filter "name='CrashReportClientEditor.exe'" | Select-Object ProcessId,Name,CommandLine`
- `Stop-Process -Id 20792 -Force`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- archive-crashes --json`
- `dotnet run --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- crash-status --json`
- `dotnet run --no-build --project C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- `Start-Sleep -Seconds 20; Get-Process | Where-Object { $_.ProcessName -like '*Unreal*' -or $_.ProcessName -like '*Crash*' -or $_.ProcessName -like '*dotnet*' } | Select-Object ProcessName,Id,Path`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-production-audit --json`
- Final `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- ue5-editor-inspect --asset ... --timeout-seconds 900 --json`
- Passed visible inspection report inspection: status `passed`, loaded `8/8`, screenshot requested, Niagara editor skipped with explicit native-safety warnings.
- Follow-up `crash-status --json` reported a new crash: `Unhandled Exception: EXCEPTION_ACCESS_VIOLATION reading address 0x0000000000000078`; crash context callstack starts in `UnrealEditor_StaticMeshEditor` during editor shutdown.
- `Stop-Process -Id 16488 -Force`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- archive-crashes --json`
- Follow-up archive report inspection: status `passed`, selected `1`, moved `1`, failures `0`.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
- Post-archive crash status inspection: status `passed`, no real Unreal crash dump directories under active roots.

## Screenshots/reports/evidence paths
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527180238-82894e222.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527180650-8ce20ca2b.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527180709-6adfe4a6b.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260527180709-6adfe4a6b\manifest.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527180724-0eecb4cfb.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchiveRestore-20260527180733-ded8259e1.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527195412-6b8a424b9.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527200942-2052c66f4.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527201041-1414803c8.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260527201041-1414803c8\manifest.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527201331-d25022fd4.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260527201331-d25022fd4\manifest.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527201405-cd1239f6d.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527202928-69049ee07.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527203008-125434310.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260527203008-125434310\manifest.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203011-b213c472f.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203033-576aba56f.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527203033-576aba56f\ue5-editor-viewport.png`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203106-97c93a918.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260527203259-94c9e2505.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260527203259-94c9e2505\manifest.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203303-bfa80f5e1.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260527203326-841edfaaf.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5EditorInspect-20260527203326-841edfaaf\ue5-editor-viewport.png`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203421-6c77f13d0.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260527203430-a6cd821ca.json`
- `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260527203435-a720c7ec6.json`
- Failed archive while crash reporter still held the minidumps: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260528015620-267fa5543.json`.
- Successful D3D11 crash archive: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashArchive-20260528015739-8cd5fc35a.json`.
- D3D11 crash archive manifest: `C:\Users\user\Desktop\UnrealTools\.codexuefn\crash-archive\20260528015739-8cd5fc35a\manifest.json`.
- Clean post-archive crash-status: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528015743-71da4c335.json`.
- Final clean crash-status: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528020841-9d3a7cdd4.json`.
- Final export-only closeout crash-status: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528030113-5fc82c745.json` (`status: passed`).

## Failures/blockers
- Historical crash dump directories are now archived out of active roots, including current UE5 direct `-ExecutePythonScript` crash evidence and older UEFN access violations.
- No pre-existing manifest-backed crash archive command was found.
- One operator typo occurred during restore dry-run (`.\codexuefn\...` instead of `.\.codexuefn\...`); it failed before mutation and was immediately rerun with the correct path.
- The first follow-up archive for the Niagara inspection crash failed to move the two real crash folders because `CrashReportClientEditor.exe` still held them open; this preserved the failed items in place and still archived diagnostic config folders.
- After confirming both crash reporter processes belonged to `UE-Unreal_5_Test_Here`, they were stopped and the narrow archive moved the two real crash dump folders successfully.
- Opening `NS_CodexSmoke` in the visible-editor Niagara asset editor path created a new UE5 crash; the crash evidence was archived and the bridge was changed to skip Niagara asset-editor opening during visible bootstrap.
- Opening asset editor windows can leave native editor toolkit state that crashes during `-ExecutePythonScript` shutdown; the bridge now explicitly closes asset editors and forces garbage collection before writing a final inspection report.
- An intermediate Niagara actual-visual implementation crashed in D3D11 with `Unsupported surface format!` because float16 readback was attempted on an LDR render target. The code now checks the render-target pixel format before float16 readback.
- The first archive attempt for those D3D11 crashes failed because `CrashReportClientEditor.exe` still had the minidumps open. Restart Manager identified process `20792` as the lock holder; after stopping it, the archive passed.

## Remaining limitations
- `restore-crashes` has been exercised only as a dry-run; the archived crash folders remain archived to preserve the clean active crash baseline.
- `crash-status` can return to `attention` if a future UE/UEFN run creates a new real crash dump folder.
- Crash folders cannot be moved while UE crash reporter processes still hold them open; the required operator action is to wait for or stop the stale reporter, then rerun `archive-crashes`.
- No new crash folder was created by the final export-only UEFN audit, BuildDoc audit, or final crash-status pass.

## Next actions
- No remaining crash archive action for this UE5-only goal closeout.
