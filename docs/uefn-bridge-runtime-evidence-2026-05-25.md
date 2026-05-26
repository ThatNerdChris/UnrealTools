# UEFN Bridge Runtime Evidence - 2026-05-25

This note records the current production boundary for UEFN project-ingestion verification. It is not a completion claim for the BuildDoc goal.

## Result

The safe default runtime is now:

- `verify-uefn --runtime auto` uses live UEFN Python remote execution only when an already-open UEFN editor advertises a matching Python node.
- If a running UEFN editor predates the latest bridge/config writes, `auto` now queues pending/manual verification immediately instead of spending time on known-stale remote discovery.
- If no live node is available, `auto` queues `Content/Python/codex_uefn_verify_pending.json` and returns a failed report until UEFN Python completes that request.
- Host runtime diagnostics include live `UnrealEditorFortnite.log` evidence when available, read with shared access while the editor is running, so reports distinguish "Python enabled but Codex bridge not loaded" from missing log evidence.
- Host runtime diagnostics now also read the running UEFN process command line on Windows and live `LogUdpMessaging` lines from the editor log. A missing visible `-messaging` argument is no longer treated as the only signal; if the log proves bridge initialization and socket binding, reports mark `remote_execution_message_bus_status=present` with `remote_execution_message_bus_ready_source=editor_log_udpmessaging`.
- `pending-status` distinguishes "startup/remote bridge requires restart" from "manual bridge can run in the currently open editor." It reports `manual_bridge_activation.status=available_current_session` only when the live log proves Python is initialized/enabled and `UEFN_Test_Here` is loaded. When the live log proves only settings-level Python plus the loaded target project but no interpreter initialization or bridge marker, it must remain `not_proven_python_interpreter_not_initialized`; that is not an operator activation path by itself.
- The operator starts the small verification-only bridge with either `manualBridgePythonConsoleCommand` in UEFN's Python console or `manualBridgeUnrealConsoleCommand` in UE's console command box. Both execute the generated `Content/Python/codex_uefn_verify_manual.py` launcher emitted and syntax-checked by `uefn-bridge-command`, `prepare-uefn-bridge`, `uefn-readiness`, and `pending-status`. The older inline `manualBridgeStartCommand` remains as a fallback for already captured reports.
- UEFN `StartupScripts` config is written as executable Python command text, `+StartupScripts=import codex_uefn_verify_startup`, not as a `.py` file path. Local UE 5.7 PythonScriptPlugin source shows `StartupScripts` are passed to `ExecPythonCommand`; file-path startup belongs to `init_unreal.py` discovery through Python paths.
- Project and user Python config are both verified. Both must use the loopback remote-execution bind address `127.0.0.1`, matching Epic's bundled `remote_execution.py` default, so a user-level `0.0.0.0` override cannot silently break live remote-node discovery.
- The bridge schedules work with a supported UEFN tick callback, preferring `unreal.register_slate_pre_tick_callback`; local UEFN type hints expose Slate pre/post tick callbacks and do not expose `register_ticker_callback`.
- `verify-uefn --runtime pending-status --wait-seconds <n> --poll-seconds <n>` is the host-side audit for that queued bridge result.
- `verify-uefn --runtime reflection` is a safe supplemental UEFN evidence path. It reads UEFN's generated Verse asset reflection digest and snapshot for the currently running configured project and fails closed unless current-session reflection output proves every requested package at either the expected digest module/symbol or the exact snapshot `MakeAsset(...)` project object path. This proves only the asset classes UEFN exposes through Verse reflection; it does not replace Python `load_asset` verification for all package types.

`startup` and `commandlet` remain explicit diagnostic runtimes. They are not the default production path, and the CLI now requires `--allow-unstable-uefn-launch` before either mode can start a closed UEFN process.

## Evidence

- Bridge prep writes `Content/Python/codex_uefn_verify_bridge.py`, `Content/Python/codex_uefn_verify_startup.py`, `Content/Python/init_unreal.py`, project/user Python config, and the manual console bootstrap command.
- Startup bridge attempts opened `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\UEFN_Test_Here.uefnproject`, mounted `/UEFN_Test_Here/`, and logged successful project open, but did not create `Content/Python/codex_uefn_verify_bridge_status.json` and did not write the first `init_unreal.py` or `StartupScripts` markers.
- The latest startup-attempt report is `.codexuefn/reports/VerifyUefn-20260525020025-47c67b1ce.json`; it failed with `uefn.startup_bridge_report_missing` after host preflight confirmed the expected audio `.uasset` files existed under UEFN Content with matching SHA-256/size.
- A direct `-ExecutePythonScript` probe against `UnrealEditorFortnite-Win64-Shipping.exe` exited with code `3`, wrote no probe report, and created crash dump `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Crashes\UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000`.
- That crash context records `CrashType=Crash`, `GameName=UE-FortniteGame`, `ExecutableName=UnrealEditorFortnite-Win64-Shipping`, `EngineVersion=5.8.0-53683214+++Fortnite+Release-40.40`, and `Unhandled Exception: EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`.
- After the runtime correction, `.codexuefn/reports/PrepareUefnBridge-20260525021629-57ab9d11f.json` completed and emitted `manualBridgeStartCommand`.
- Earlier post-correction readiness `.codexuefn/reports/UefnReadiness-20260525021635-e0571e26a.json` passed the host-side bridge readiness checks; the latest callback-policy readiness evidence is `.codexuefn/reports/UefnReadiness-20260525024305-9b8e954b0.json`.
- `.codexuefn/reports/VerifyUefn-20260525021648-ade6d992c.json` proves `verify-uefn --runtime auto` now selected `effective_runtime=pending` with `selection=auto_no_live_uefn_pending_manual_bridge`, did not launch UEFN, confirmed all three audio-settings staged `.uasset` files matched expected SHA-256/size, and remained failed with `uefn.pending_startup_verification_queued`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525021701-6f8e34ef6.json` read the real pending request, reported `startup_bridge_status_exists=false`, returned failed with `uefn.pending_startup_verification_not_completed`, and listed the manual bridge command as the next action.
- `.codexuefn/reports/CrashStatus-20260525025029-63a2831e7.json` and `.codexuefn/reports/CrashStatus-20260525032940-816e1c257.json` captured the temporary post-crash failing state before a later safe audit superseded it.
- `.codexuefn/reports/VerifyUefn-20260525022150-51eba1a58.json` proves a closed-editor `verify-uefn --runtime commandlet` request now fails before launching UEFN with `uefn.unsafe_launch_runtime_requires_opt_in`, while still confirming the staged audio-settings files match expected SHA-256/size.
- `.codexuefn/reports/UefnBridgeCommand-20260525033042-807669411.json` and `.codexuefn/reports/UefnReadiness-20260525024305-9b8e954b0.json` prove the bridge command/readiness reports now include `bridgeCallbackPolicy`: preferred runtime API `unreal.register_slate_pre_tick_callback`, terminal-state unregister behavior, and local installed UEFN type-hint evidence with Slate pre/post callbacks present and `register_ticker_callback=false`. The latest bridge-command report was generated while UEFN PID `18800` was running and responding; it reports the manual command, pending request path, heartbeat path, and syntax checks without launching UEFN.
- `.codexuefn/reports/VerifyUefn-20260525024426-a8039e714.json` and `.codexuefn/reports/VerifyUefnPendingStatus-20260525024433-d31221603.json` prove the safe pending/manual bridge path still queues without launching UEFN, preserves host SHA-256/size preflight for the three staged audio-settings files, carries the same callback policy into the pending request/status report, and remains non-passing until UEFN Python runs the bridge.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525030804-f52a45a85.json` proves `pending-status` now refreshes host diagnostics after waiting and reads the live UEFN editor log. It found Python enabled, `UEFN_Test_Here` loaded, no Codex startup/init bridge marker, no Python remote-execution log entry, `user_remote_execution_config_exists=true`, and a restart gate because PID `18800` started at `2026-05-25T02:59:13.7473621Z` before the user bridge config last write at `2026-05-25T03:01:22.6244244Z`.
- `.codexuefn/reports/VerifyUefn-20260525030904-8f71a0fb6.json` proves `verify-uefn --runtime auto` no longer probes or launches UEFN when the running editor predates current bridge/config writes. It selected pending/manual verification with `bridge.reason=auto_running_uefn_precedes_bridge_config_pending_manual_bridge`, preserved host preflight SHA-256/size matches for all three audio-settings staged `.uasset` files, and carried the same live-log evidence showing Python enabled but no Codex bridge or remote-execution marker.
- `.codexuefn/reports/VerifyUefn-20260525031836-6d43d8d04.json` confirms the normal `auto` verifier still queues pending/manual verification without launching UEFN, preserves host preflight for the three audio-settings staged `.uasset` files, and now records `manual_bridge_activation.status=available_current_session` with `can_run_in_current_editor=true`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525033544-b1a301164.json` confirms `pending-status --wait-seconds 1 --poll-seconds 1` no longer returns `blocked_restart_required` when the current editor can run the manual bridge. It times out waiting for the manual operator action, keeps the queued request non-passing with `uefn.pending_startup_verification_not_completed` and `uefn.pending_manual_bridge_required_current_editor`, reports `manual_bridge_activation.status=available_current_session`, and keeps linked-report provenance failed because the linked report status is still `failed`.
- `.codexuefn/reports/VerifyUefn-20260525033043-d3f800333.json` confirms an explicit existing-editor `--runtime remote` probe remains safe but non-passing: remote discovery tried `127.0.0.1` and `0.0.0.0`, found zero Python nodes, queued the pending/manual bridge request, and recorded `manual_bridge_activation.status=available_current_session`. A process/crash check immediately after the probe showed UEFN PID `18800` still responding and no newer UEFN crash dump than the 2026-05-24 22:07:14 access-violation dump.
- `.codexuefn/reports/UefnReadiness-20260525035400-3b5c531dc.json` and `.codexuefn/reports/UefnReadiness-20260525035547-d90444552.json` passed with the warning `uefn.readiness_manual_bridge_available_current_editor` and `verificationRuntimePath.status=manual_current_editor_available`, meaning the currently open editor can run the verification-only bridge from its Python console.
- `.codexuefn/reports/VerifyUefn-20260525035513-069c276a8.json` queues the same pending verifier with `bridge.mode=project_startup_pending_json_init_unreal`, preserves host hash/size preflight for the staged audio-settings packages, and records that the manual current-editor bridge is available.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525035514-fa0283a00.json` and `.codexuefn/reports/VerifyUefnPendingStatus-20260525035548-5cde2e7d8.json` time out waiting for the operator-run manual bridge, keep the pending request non-passing, and record `uefn.pending_manual_bridge_required_current_editor`.
- `.codexuefn/reports/UefnBridgeCommand-20260525041346-1f5c6039c.json` regenerated the installed bridge files after activation-source hardening. The emitted `manualBridgeStartCommand` now sets `CODEX_UEFN_VERIFY_BRIDGE_ACTIVATION_SOURCE=manual_console` and calls `bootstrap("manual_console")`; startup paths set `startup_script` or `init_unreal`, and generated verifier reports carry `bridge.activation_source`.
- `.codexuefn/reports/VerifyUefn-20260525041351-88c7a0dcd.json` and `.codexuefn/reports/VerifyUefnPendingStatus-20260525041357-92931fb63.json` prove short pending/manual requests no longer hardcode a 30-second minimum wait. A 20-second pending request recorded `min_wait_seconds=5` with policy `clamped_to_5_seconds_for_20_second_timeout`, preserved the same host SHA-256/size preflight, and still failed correctly until UEFN Python runs the manual bridge.
- `.codexuefn/reports/UefnReadiness-20260525041600-3dcb7ef70.json` passed after the same installed bridge update and reports `verificationRuntimePath.status=manual_current_editor_available` with `manual_bridge_can_run_in_current_editor=true` while the linked pending report remains non-passing.
- `.codexuefn/reports/RealSmokeCrashAudit-20260524235515.json` recorded zero new or changed real crash dump directories after the safe readiness smoke, and `.codexuefn/reports/CrashStatus-20260525040200-96f5f3524.json` passed under the older regression-window-only interpretation. Later crash-status behavior is stricter and treats the historical dump backlog as `attention`.
- `.codexuefn/reports/CrashStatus-20260525041409-65f256969.json` passed after the activation-source/min-wait bridge changes and still reports no newer real UEFN crash than `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-25T02:07:14Z`.
- `.codexuefn/reports/UefnBridgeCommand-20260525043730-8e26c8391.json` proves the corrected startup config was regenerated with both `configVerification.status=passed` and `userConfigVerification.status=passed`; both config files read back `+StartupScripts=import codex_uefn_verify_startup`, `+AdditionalPaths=(Path="C:/Users/user/Documents/Fortnite Projects/UEFN_Test_Here/Content/Python")`, `bRemoteExecution=True`, and `RemoteExecutionMulticastBindAddress=127.0.0.1`. The report still marks PID `18800` as predating the latest config, so restart is required only for startup/remote auto activation.
- `.codexuefn/reports/UefnReadiness-20260525043730-ef26c1b80.json` intentionally failed while the user config still contained the old `RemoteExecutionMulticastBindAddress=0.0.0.0`, proving user-config drift no longer silently passes. After regeneration, `.codexuefn/reports/UefnReadiness-20260525043741-2779587c6.json` and `.codexuefn/reports/UefnReadiness-20260525044112-5ff691121.json` passed with project and user config verification both passing.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525043750-27edddbe8.json` and `.codexuefn/reports/CrashStatus-20260525043750-de8f8213c.json` confirm the guarded pending/manual path remains non-passing until the current UEFN Python console runs the bridge, and the safe host-side checks did not create a newer real UEFN crash dump than the 2026-05-25T02:07:14Z access-violation dump.
- `.codexuefn/reports/UefnBridgeCommand-20260525045002-67fc34501.json` proves the bridge command now generates and reports `Content/Python/codex_uefn_verify_manual.py`, `manualBridgePythonConsoleCommand`, and `manualBridgeUnrealConsoleCommand` without launching UEFN. The report passed UEFN-bundled `py_compile` for the startup bridge module, startup script, `init_unreal.py`, and the new manual launcher script while UEFN PID `18800` remained running and responding.
- `.codexuefn/reports/UefnReadiness-20260525045101-a66bedbb7.json` passed host readiness with both project and user config verification passing, `manual_bridge_script` present, and the current-editor manual bridge path available. It still warns that startup/remote auto activation requires restart because PID `18800` predates the latest bridge/config writes.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525045105-0fc398402.json` read the real queued pending request and refreshed live-log diagnostics. It remains failed with `uefn.pending_startup_verification_not_completed` and `uefn.pending_manual_bridge_required_current_editor`, records the new manual script and both short commands in the `bridge` block, and confirms no Codex bridge marker has appeared in the running UEFN log yet.
- `.codexuefn/reports/CrashStatus-20260525060202-aea077c9d.json` is the current crash-status interpretation. It reports `status=attention`, `crash_dump_count=30`, `historical_crash_dump_backlog=true`, and `clean_regression_window_since_latest_smoke_audit=true`: the newest real UEFN crash is still `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-25T02:07:14Z`, but the backlog is no longer normalized to pass.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525054218-0faee2a0e.json` refreshed the pending/manual status with process command-line diagnostics and showed PID `18800` lacking a visible `-messaging` flag. Newer reports now combine that command-line check with live editor log evidence.
- `.codexuefn/reports/VerifyUefn-20260525055816-ec1e54de0.json` and `.codexuefn/reports/VerifyUefnPendingStatus-20260525055832-0932262ed.json` prove the live UEFN log has `LogUdpMessaging` bridge initialization and socket-bind lines, so diagnostics now record `remote_execution_message_bus_status=present`, `remote_execution_message_bus_ready=true`, and `remote_execution_message_bus_ready_source=editor_log_udpmessaging`. The same reports still fail correctly because the current editor predates the latest bridge/config and has not run the Codex manual bridge.
- `.codexuefn/reports/UefnBridgeCommand-20260525064603-*.json` regenerated the bridge config after adding content stamps. The generated `Content/Python/codex_uefn_verify_config_stamp.json` records SHA-256 and last-write evidence for project config, transient user config, legacy user config, startup bridge files, and the manual launcher. Runtime diagnostics now use matching content stamps to avoid treating UEFN's own unchanged user-config rewrites as a required restart.
- UEFN was then closed through the normal window close path and relaunched manually with `-messaging` as PID `5364` at `2026-05-25 02:47:07 -04:00`. `.codexuefn/reports/UefnReadiness-20260525064914-c9017e3d7.json` passed with `restart_required_for_running_processes=false`, `startup_reload_cutoff_source=content_stamp_effective_mtime`, `remote_execution_message_bus_status=present`, and `remote_execution_message_bus_ready=true`. The report warns `uefn.readiness_transient_user_engine_config_removed` because UEFN removed the transient user `Engine.ini` bridge file during startup; durable project config and legacy user `DefaultEngine.ini` still read back with the required settings.
- `.codexuefn/reports/VerifyUefn-20260525064927-c22c9a273.json` retested explicit existing-editor remote discovery after the clean restart with `-messaging`. UEFN stayed alive and responding, but Epic `remote_execution.py` still discovered zero Python remote nodes and the verifier failed with `uefn.remote_node_not_found` plus `uefn.pending_startup_verification_queued`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525065013-ad4a79f3a.json` confirmed the queued request still did not complete because no startup/init/manual bridge marker appeared in UEFN. `.codexuefn/reports/CrashStatus-20260525065006-65e1a3dab.json` still reports `attention` with the latest real crash unchanged at the older `2026-05-25T02:07:14Z` access violation; process check confirmed PID `5364` was responding after the remote probe.
- `.codexuefn/reports/UefnReadiness-20260525070301-e41c1a9b6.json` passed with UEFN PID `5364` still open/responding, project/user/legacy Python config read-back passing, startup/manual bridge files present, and `bridge_config_stamp.status=matched`. The generated diagnostics now also include `missing_allowed_current_file_count`, so future runs can distinguish a UEFN-removed transient user `Engine.ini` from a real bridge content mismatch.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525070301-c6d27d52f.json` still failed correctly because `Content/Python/codex_uefn_verify_pending.json` has not been completed by UEFN Python. It reports `manual_bridge_activation.status=available_current_session`, `can_run_in_current_editor=true`, Python enabled, UdpMessaging active, and `UEFN_Test_Here` loaded, while also recording no startup/init/Codex bridge marker and no Python remote-execution marker.
- `.codexuefn/reports/CrashStatus-20260525070301-7196b0be2.json` is the current crash answer: `status=attention`, `historical_crash_dump_backlog=true`, `clean_regression_window_since_latest_smoke_audit=true`, latest real UEFN crash unchanged at `2026-05-25T02:07:14Z`, and running UEFN PID `5364` responding. This means the project still has real historical crash evidence, but the current failure is not an active UEFN crash loop.
- `.codexuefn/reports/UefnBridgeCommand-20260525070417-1d2ef8a13.json` regenerated the operator command packet without launching UEFN, passed UEFN-bundled `py_compile` for the startup bridge, startup script, `init_unreal.py`, and manual launcher, and printed both the Python-console `exec(open(...codex_uefn_verify_manual.py...))` command and the UE-console `py "..."` command.
- `.codexuefn/reports/UefnBridgeCommand-20260525083505-e7d920bf7.json` regenerated the installed bridge files after the HTTP bridge parity update. It reports `httpBridgePythonConsoleCommand`, `httpBridgeUnrealConsoleCommand`, `httpBridgeScriptPath`, `httpBridgeStatusPath`, the startup/manual bridge paths, project/user/legacy config read-back, and UEFN-bundled `py_compile` passing for `codex_uefn_verify_http_bridge.py`. The generated HTTP bridge now follows the documented callback preference by trying `unreal.register_slate_pre_tick_callback` before Slate post-tick and ticker fallbacks.
- `.codexuefn/reports/UefnReadiness-20260525083519-81015ce38.json` proves `uefn-readiness` now exposes the HTTP bridge script/status/probe and includes the HTTP bridge in syntax checks. With no UEFN process running, it reports `httpBridgeProbe.status=not_running`, `remote_execution_message_bus_status=no_running_editor`, and `remote_execution_message_bus_ready=false` instead of treating stale log UdpMessaging lines as a current live message bus.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525083538-e6e2b5e5d.json` proves `pending-status` now reports the same HTTP bridge fields. With no running UEFN editor and no HTTP listener, it fails with `uefn.pending_bridge_requires_open_uefn_editor` rather than incorrectly saying a live UEFN session failed to load the startup bridge from stale log evidence.
- `.codexuefn/reports/VerifyUefn-20260525083603-06b37ea55.json` proves explicit `verify-uefn --packet .\.codexuefn\packets\20260525001133-8c8f9a9ca.json --runtime http-bridge --timeout-seconds 5` fails closed with `uefn.http_bridge_not_running` when the UEFN-side HTTP listener has not been started. The same report still preserves host preflight for all three audio-settings staged `.uasset` files, with expected size and SHA-256 matches for every file.
- `.codexuefn/reports/CrashStatus-20260525083631-d57205193.json` still reports `status=attention` because historical real crash dumps exist. No newer UEFN crash dump was created by the HTTP bridge command/readiness/pending-status/http-bridge-not-running checks; the latest real UEFN crash remains `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-25T02:07:14Z`.
- `.codexuefn/reports/UefnReadiness-20260525084208-a814f6f6b.json` passed host readiness for the current manually opened UEFN PID `9172`, with Python enabled, `UEFN_Test_Here` loaded, and UdpMessaging ready. It still recorded no startup/init/Codex bridge marker and no Python remote-execution marker.
- `.codexuefn/reports/VerifyUefn-20260525085052-0b74fe60e.json` retested explicit existing-editor remote discovery against PID `9172`. UEFN stayed alive and responding, but Epic `remote_execution.py` still discovered zero Python nodes on both `127.0.0.1` and `0.0.0.0`; the report failed with `uefn.remote_node_not_found` while host preflight kept the audio settings file hashes intact.
- `.codexuefn/reports/VerifyUefn-20260525090921-6e694b286.json` is the first passing UEFN-generated reflection report for the repaired FBX static mesh. UEFN generated `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\VerseProject\UEFN_Test_Here\UEFN_Test_Here-Assets\Assets.digest.verse` after the current editor process start, the report found `/Game/CodexAutomationImportRegression/FbxImportSettings_20260524193425/Static/BlenderCube` reflected as a mesh component/mesh asset at the expected module path, and host preflight matched the staged `.uasset` size and SHA-256.
- `.codexuefn/reports/VerifyUefn-20260525090921-30b69d2fe.json` is the corresponding audio-settings reflection check. The same current-session digest reflected `SW_CodexSmokeTone` as `:sound_wave`, but did not reflect the `SoundAttenuation` or `SoundConcurrency` packages, so the report failed closed while host preflight still proved all three staged files matched expected hashes.
- `.codexuefn/reports/VerifyUefn-20260525091017-8fb3fa32d.json` shows the Control Rig packet boundary. UEFN reflection proved the skeletal mesh dependency, but did not reflect the `ControlRigBlueprint` package or `Skeleton` package, so the report failed closed. `.codexuefn/reports/VerifyUefn-20260525091017-e7d42ad39.json` and `.codexuefn/reports/VerifyUefn-20260525091017-b4f7d26db.json` similarly fail closed for `NiagaraSystem` and `MaterialFunction` packets that UEFN's Verse digest did not expose.
- `.codexuefn/reports/CrashStatus-20260525091036-b57752570.json` remains `attention` because of the historical crash backlog. It confirms the latest real crash is still the earlier `2026-05-25T02:07:14Z` access violation, and a process check after the reflection runs still showed UEFN PID `9172` responding.
- UEFN was restarted normally with `-messaging` as PID `7088` at `2026-05-25T09:50:32Z`. `.codexuefn/reports/UefnReadiness-20260525095825-1716f1a83.json` passed host readiness for that session: Python is enabled, `UEFN_Test_Here` opened successfully, the current digest was generated, and the process is responding. The same report still records no `init_unreal.py`, startup-script, Codex bridge, manual command, or Python remote-execution marker in the live UEFN log, and `httpBridgeProbe.status=not_running`.
- `.codexuefn/reports/VerifyUefn-20260525095831-ddff1ac6e.json` re-ran `--runtime reflection` against PID `7088` and passed for the repaired FBX static mesh. The report proves the current-session UEFN digest reflected `BlenderCube` as a mesh component/mesh asset and that host preflight still matched the exported `.uasset` size and SHA-256.
- `.codexuefn/reports/VerifyUefn-20260525095831-61d766f43.json` re-ran `--runtime http-bridge` for the audio-settings packet against the same live UEFN session. It preserved matching SHA-256/size host preflight for the SoundWave, SoundAttenuation, and SoundConcurrency files, but failed closed with `uefn.http_bridge_not_running` because no HTTP listener was active on `127.0.0.1:8876-8886`.
- `.codexuefn/reports/VerifyUefn-20260525095911-8955a2b55.json` re-ran explicit existing-editor remote discovery against PID `7088`. UEFN remained alive/responding, but Epic `remote_execution.py` again discovered zero Python nodes for both `127.0.0.1` and `0.0.0.0`, so the verifier failed with `uefn.remote_node_not_found` and queued the pending/manual bridge request.
- `.codexuefn/reports/CrashStatus-20260525100112-e875d415c.json` adds an explicit `current_session` section. The top-level status remains `attention` because historical real crash dumps still exist, but `current_session.status=running_uefn_responding_no_newer_crash`, `running_uefn_process_count=1`, `responding_uefn_process_count=1`, latest running UEFN start is `2026-05-25T09:50:32Z`, and `latest_real_uefn_crash_after_latest_running_process_start=false`. This is current evidence that UEFN is not actively crash-looping; the current blocker is bridge activation.
- `.codexuefn/reports/UefnReadiness-20260525102049-41cf7d81e.json` was generated after adding explicit HTTP bridge runtime-state diagnostics. It reports `httpBridgeRuntimeState.state=not_running`, `running_uefn_process_count=1`, PID `7088`, `status_file.exists=false`, and the live UEFN log still proves Python enabled, `UEFN_Test_Here` loaded, and UdpMessaging ready. Because the running editor started before the latest user bridge config, `verificationRuntimePath.status=manual_current_editor_available`: the current editor can run the HTTP/manual Python-console bridge, while startup/remote automation would need a restart.
- `.codexuefn/reports/VerifyUefn-20260525102110-c7b553f9c.json` re-ran explicit `--runtime http-bridge` for the audio-settings packet after the runtime-state patch. The report fails closed with `uefn.http_bridge_not_running`, preserves matching post-export SHA-256/size checks for the staged SoundWave, SoundAttenuation, and SoundConcurrency files, and records `bridge.http_bridge_runtime_state.state=not_running`, `running_uefn_process_count=1`, `status_file.exists=false`, and the responsive UEFN PID `7088`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525102129-baaaed93c.json` confirms the same state from the queued-verifier audit path. It remains failed with `uefn.pending_startup_verification_not_completed` and `uefn.pending_manual_bridge_required_current_editor`, while `bridge.http_bridge_runtime_state.state=not_running` and `startup_restart_gate.status=manual_bridge_available` make the required operator action explicit instead of ambiguous.
- `.codexuefn/reports/CrashStatus-20260525102049-649de8ec7.json` keeps `status=attention` for the historical crash backlog, but its current-session summary says UEFN is running/responding and no UEFN crash dump is newer than the current process start. This supersedes the earlier short-name process check that missed `UnrealEditorFortnite-Win64-Shipping`.

## Conclusion

Open-source UE/UEFN agent projects that work around editor-only limits use a live editor bridge, message-bus remote execution, HTTP/IPC, or Python console activation. Local experiments match that runtime model: live/manual UEFN Python is the practical full verification path, while automated fresh UEFN launches are not reliable enough to be a production gate on this install. The preferred current full-load path is to open the configured UEFN project normally, run `httpBridgePythonConsoleCommand` in UEFN's Python console, then run `verify-uefn --packet <packet-id-or-path> --runtime http-bridge`. The older pending/manual JSON bridge remains as a fallback and as the status path for already queued requests. A `-messaging` UEFN launch may be useful for remote-discovery diagnostics, but it is not required for the HTTP bridge path. When Python activation is unavailable, `--runtime reflection` can produce safe partial UEFN evidence for asset classes visible in the generated Verse asset digest, such as the tested static mesh and SoundWave cases, and it fails closed for package classes the digest does not expose.

## Current Activation Findings

Open-source UEFN MCP-style projects that claim live UEFN control use the same basic runtime shape as this project: place Python under `Content/Python`, start a local HTTP/socket listener inside the editor, dispatch Unreal API work on editor ticks, and ask the user to run the listener with an editor Python entry point such as `Tools > Execute Python Script` or `init_unreal.py` auto-start. This is not a fundamentally different UEFN publishing/runtime path; it is an in-editor Python bridge. Epic's Unreal Python documentation describes `init_unreal.py` startup discovery and menu execution for Unreal Editor, and the local open-source examples mirror that pattern. The local UEFN 5.8 / Fortnite Release-40.40 runtime does not currently expose the same activation surface in the visible menus tested here.

Evidence from this machine:
- `.codexuefn/reports/UefnBridgeCommand-20260525102754-d2d5f414c.json` and `.codexuefn/reports/UefnReadiness-20260525102754-8c4918e16.json` prove the bridge files and config pass host readiness after the CLI was hardened to avoid `__pycache__` write races during syntax checks.
- `.codexuefn/logs/UefnToolsMenu-20260525103300.png`, `.codexuefn/logs/UefnToolsMenuPythonSearch2-20260525103430.png`, and `.codexuefn/logs/UefnFileMenu-20260525103600.png` show this UEFN UI exposes `Tools > Enable Python`, but not the `Execute Python Script` menu entry assumed by some MCP bridge instructions.
- `.codexuefn/logs/UefnConsoleAttempt-20260525102832.png`, `.codexuefn/logs/UefnOutputLogOpenAttempt-20260525103000.png`, and `.codexuefn/logs/UefnCtrlBacktickAttempt-20260525103100.png` show safe attempts to activate the emitted `httpBridgeUnrealConsoleCommand` through the visible Output Log/console paths did not start the listener or create `codex_uefn_verify_http_bridge_status.json`.
- `.codexuefn/reports/UefnReadiness-20260525104137-a451fbc1f.json` was produced after a clean normal restart of the saved test project with `-messaging`. It proves the fresh UEFN process loaded `UEFN_Test_Here`, had Python enabled and UdpMessaging active, and no longer required a restart for current bridge files, but still did not run `init_unreal.py`, `StartupScripts`, the Codex bridge, or a Python remote-execution node.
- `.codexuefn/reports/VerifyUefn-20260525104229-f4bdece50.json` and `.codexuefn/logs/VerifyUefnRemoteExisting-20260525104229-f4bdece50.json` prove explicit remote discovery in the fresh editor session found zero Python nodes on both `127.0.0.1` and `0.0.0.0`.
- `.codexuefn/reports/CrashStatus-20260525104606-f39dd90f8.json` proves the current UEFN session is running/responding with no newer crash dump; the latest real UEFN crash remains the older access violation from `2026-05-25T02:07:14Z`.

Conclusion: others who have this working appear to be using the same live in-editor Python bridge model, but on an editor/runtime surface where `Execute Python Script`, `init_unreal.py`, or remote execution actually activates. On this local UEFN install, project load and message bus work, but none of the tested Python activation mechanisms has executed bridge code inside UEFN. Until that activation surface is found or enabled, the system must continue to fail closed for full package-load ingestion and use `--runtime reflection` only as partial UEFN-generated evidence.

The project still performs authoring and export from UE. The UEFN bridge remains verification-only: target project identity, expected file hashes, root asset loads, and migrated dependency/package loads.

## UEFN Verse MCP Follow-Up

Follow-up research of [quangdang46/uefn-verse-mcp](https://github.com/quangdang46/uefn-verse-mcp) found a concrete open-source UEFN bridge pattern:

- external agent/server traffic enters UEFN through a loopback HTTP bridge;
- UEFN Python code lives under the project `Content/Python` tree;
- incoming requests are queued and executed from an editor Slate tick callback, so Unreal API calls run on the live editor thread;
- activation still depends on a UEFN Python entry point such as `init_unreal.py`, an execute-script menu, a Python console command, or equivalent manual console execution.

The same project documents UEFN path and stability constraints that apply here:

- user project assets are mounted as `/<ProjectName>/...`, not `/Game/...`;
- `Content/Foo.uasset` maps to `/<ProjectName>/Foo`, not `/<ProjectName>/Content/Foo`;
- broad project-mount Asset Registry scans and root directory probes can freeze or crash UEFN projects, so tools should prefer disk/status-file evidence and targeted known-package checks.

The local verifier now incorporates those findings. `BuildUefnVerificationPython` no longer performs broad UEFN mount scans or `EditorAssetLibrary` root probes for project identity. It records `mount_probe_policy=no_broad_mount_asset_registry_scans`, refuses root-level scans with `refusing_broad_mount_root_scan`, restricts scan attempts to targeted non-root directories under expected project mounts, and can prove project identity from the HTTP bridge status script path under the configured UEFN `Content/Python` directory when the bridge is running.

Evidence:

- `.codexuefn/reports/UefnBridgeCommand-20260525111204-81cabdab4.json` regenerated the HTTP bridge/operator commands without launching UEFN.
- `.codexuefn/reports/UefnReadiness-20260525111204-e518eadb0.json` preserved the current live-editor diagnosis: UEFN is open/responding with Python enabled but no active bridge marker/listener.
- `.codexuefn/requests/VerifyUefn-20260525111404-747e6464e.json` records `generated_verifier_syntax_check.status=passed`, `requested_runtime=pending`, `effective_runtime=pending`, `http_bridge_probe.status=not_running`, one root asset, and three exported package files from the audio-settings packet.
- `.codexuefn/scripts/VerifyUefn-20260525111404-747e6464e.py` contains `safe_scan_directory`, `refusing_broad_mount_root_scan`, `http_bridge_script_under_expected_content`, and `mount_probe_policy = no_broad_mount_asset_registry_scans`.
- `.codexuefn/reports/VerifyUefn-20260525111404-747e6464e.json` queued the verifier for the UEFN bridge, passed pending Python syntax checks, kept `manual_bridge_activation.status=available_current_session`, and remained failed with `uefn.pending_startup_verification_queued`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525111433-dad0c0cd8.json` read the real queued `Content/Python/codex_uefn_verify_pending.json` and stayed failed with `uefn.pending_startup_verification_not_completed` plus `uefn.pending_manual_bridge_required_current_editor`.
- `.codexuefn/reports/CrashStatus-20260525111452-66a309b61.json` remains `attention` because of historical crash dumps, but confirms the current UEFN session is running/responding and no UEFN crash dump is newer than the current process start.
- `.codexuefn/reports/UefnBridgeCommand-20260525111848-2e11331f2.json` regenerated the installed bridge after removing the same broad/root probe from the startup pending bridge. The installed `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\Python\codex_uefn_verify_bridge.py` now records `project_root_probe_policy = no_broad_mount_unreal_api_probes` instead of calling `EditorAssetLibrary.does_directory_exist(root)` or `does_asset_exist(root/...)`.
- `.codexuefn/reports/UefnReadiness-20260525111854-2cbf61bff.json`, `.codexuefn/reports/VerifyUefn-20260525111900-fba9427e9.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525111914-c127dc450.json`, and `.codexuefn/reports/CrashStatus-20260525111914-1c3ee61cb.json` supersede the earlier safe-scan evidence with the installed startup bridge fix included. The verifier syntax passed, pending Python syntax passed, the request remains queued until UEFN runs the bridge, and crash status still says the current UEFN process is responding with no newer crash dump.

Current conclusion: the runtime is not wrong for the whole project. UE commandlets and the live UE editor remain the correct production authoring/export runtimes. The wrong runtime is direct/fresh UEFN script execution for ingestion verification. Working UEFN bridge projects use live in-editor Python plus HTTP/IPC/tick dispatch. This project now follows that model for verification and avoids the UEFN mount-probe pattern that could plausibly contribute to instability.

## Activation Surface Diagnostics

The CLI now writes a structured `pythonActivationSurface` / `python_activation_surface` section in bridge command, readiness, HTTP-bridge failure, pending queue, and pending-status reports. This section records installed UEFN Python plugin files, UE reference PythonScriptPlugin source checks, live UEFN log markers, HTTP listener state, and captured UI probe screenshots. It distinguishes "Python enabled and project loaded" from "Codex bridge actually ran" and keeps full package-load verification unavailable until an in-UEFN bridge is observed.

Evidence:

- Build verification passed with `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` and skill contract verification passed with `scripts/check-skill-contract.ps1`.
- `.codexuefn/reports/UefnBridgeCommand-20260525113042-87d5aa6a9.json` and `.codexuefn/reports/UefnReadiness-20260525113053-bf8f350fe.json` both report `pythonActivationSurface.status=python_available_activation_not_observed`. The installed UEFN Python plugin exists at `C:\Program Files\Epic Games\Fortnite\Engine\Plugins\Experimental\PythonScriptPlugin` with `remote_execution.py`, `test_type_hints.py`, `unreal_core.py`, and `debugpy_unreal.py`; the installed UEFN plugin has no local source directory or `.uplugin` file. The UE 5.7 reference source checks prove console command executors, the Execute Python Script menu, `StartupScripts`, `init_unreal.py`, commandlet `-Script`, and the `bRemoteExecution` config gate exist in the normal UE plugin source.
- `.codexuefn/reports/VerifyUefn-20260525113109-0254795e6.json` re-ran explicit `--runtime http-bridge` for the audio-settings packet and failed closed with `uefn.http_bridge_not_running`. Its activation section reports the live UEFN editor has Python enabled, `UEFN_Test_Here` loaded, and UdpMessaging ready, but no Codex startup/init/manual bridge marker, no Python remote-execution marker, and no HTTP listener.
- `.codexuefn/reports/VerifyUefn-20260525113138-7c4ca49da.json` queued the same packet through `--runtime pending` with the same activation-surface diagnosis instead of treating the queued request as a pass.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525113159-64177f67b.json` read the real pending JSON, timed out after a short wait, and reports `uefn.pending_manual_bridge_required_current_editor` plus `python_activation_surface.status=python_available_activation_not_observed`.
- `.codexuefn/reports/UefnReadiness-20260525113915-c22b5fb13.json` adds the explicit warning `uefn.readiness_python_activation_not_observed` so a passing readiness/prep state cannot be mistaken for completed UEFN package-load verification.
- `.codexuefn/reports/UefnBridgeCommand-20260525114438-7e8596e60.json` is the regenerated operator-facing bridge command after the console hardening. It reports top-level `pythonActivationStatus=python_available_activation_not_observed`, `fullPackageLoadVerificationAvailable=false`, and status-specific `nextActions` that distinguish Python/project load from Codex bridge execution and point to the UE console `py` fallback when this UEFN build exposes no visible Python menu.
- `.codexuefn/reports/UefnReadiness-20260525114438-d6ad22cf4.json` keeps host readiness at `passed` with warnings, while `pythonActivationSurface.full_package_load_verification_available=false` and `httpBridgeRuntimeState.state=not_running`.
- `.codexuefn/reports/CrashStatus-20260525114438-1cdf7a00a.json` remains `attention` because of historical crash dumps, but confirms the current UEFN process started at `2026-05-25T10:40:39.5170770Z`, is responding, and has no UEFN crash dump newer than the process start. The latest real UEFN crash remains `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` at `2026-05-25T02:07:14.4510657Z` with `EXCEPTION_ACCESS_VIOLATION`.

Current conclusion after this diagnostic patch: the remaining UEFN ingestion blocker is not ambiguous. This install has the Python runtime pieces and the project has Python enabled, but no tested activation surface has executed the verification bridge inside UEFN. Reports now carry that evidence directly so host staging, reflection, pending JSON, and Python availability cannot be mistaken for full `load_asset` package verification.

## Python Remote-Execution Socket Diagnostic Update

The host diagnostics now distinguish Unreal's generic UdpMessaging bus from Epic Python remote execution's own multicast socket. `remote_execution.py` uses multicast endpoint `239.0.0.1:6766` with loopback bind address `127.0.0.1`; seeing UEFN bind UdpMessaging on port `6666` is not enough to prove a Python remote node exists.

Evidence from the current UEFN session:

- `.codexuefn/reports/UefnReadiness-20260525115403-e5072bd24.json` reports `remote_execution_message_bus_status=present` and `remote_execution_message_bus_ready=true`, but also `python_remote_execution_socket_status=not_bound_by_uefn` and `python_remote_execution_socket_bound_by_uefn=false`.
- The same readiness report records UEFN PID `18608` UDP endpoints `:::5353`, `0.0.0.0:5353`, `0.0.0.0:6666`, `0.0.0.0:55132`, and `0.0.0.0:59887`; none is the configured Python remote-execution port `6766`.
- `.codexuefn/reports/VerifyUefn-20260525115427-138c98272.json` and request `.codexuefn/requests/VerifyUefn-20260525115427-138c98272.json` prove `verify-uefn --runtime auto` no longer selects the existing-editor remote path in this state. It selected `effective_runtime=pending`, preserved host preflight for the audio-settings packet, and stayed failed until an in-UEFN bridge runs.
- `.codexuefn/reports/UefnBridgeCommand-20260525115453-b8d9e4b27.json` prints `Python remote-execution socket: not_bound_by_uefn (bound by UEFN: False)` in the operator-facing command output.
- `.codexuefn/reports/CrashStatus-20260525115503-72eb58e6d.json` still reports `status=attention` because historical real crash dumps exist, but its current-session summary says UEFN is running/responding and no UEFN crash dump is newer than the current process start.

Current conclusion: the editor is not actively crash-looping right now. The current failure is that Python remote execution is not bound/advertising in the live UEFN process, and the HTTP/manual bridge has not been activated inside UEFN. Full package-load verification remains non-pass.

## Crash-Loop Diagnostic Refresh

`crash-status` now separates historical UEFN crash backlog from current-session crash-loop detection. The top-level report can remain `attention` while the current editor is healthy, because historical crash dumps are real evidence and should not be normalized into pass.

Evidence from `.codexuefn/reports/CrashStatus-20260525120634-f274d035a.json`:

- top-level `status=attention` because real historical crash dumps still exist;
- `current_crash_loop_assessment.status=not_currently_crash_looping`;
- `current_session_crash_loop_detected=false`;
- `historical_repeated_uefn_crashes_detected=true`;
- `historical_real_uefn_crash_count=8`;
- `recent_real_uefn_crash_count=1` in the 24-hour window;
- latest running UEFN process start is `2026-05-25T10:40:39.5170770Z`;
- latest real UEFN crash remains `2026-05-25T02:07:14.4510657Z`, before the current process start;
- `latest_real_uefn_crash_after_latest_running_process_start=false`.

Current conclusion: yes, UEFN has crashed repeatedly in the historical evidence, including the direct `-ExecutePythonScript` access violation. No, the current live UEFN session is not presently crash-looping by the available process and crash-dump evidence. The active blocker remains Python bridge activation inside UEFN, not a current crash loop.

## Transient Config Timestamp Diagnostic

`uefn-readiness` and `uefn-bridge-command` now avoid treating identical-content rewrites of UEFN's transient user `Engine.ini` as a reason to restart an already running editor when the durable project and legacy user configs already contain the matching bridge settings. The bridge config stamp preserves the prior effective mtime for same-SHA tracked files and records the current file mtime separately for audit. Runtime diagnostics also mark `user_remote_execution_config` as `ignored_for_restart_cutoff` when both `project_remote_execution_config` and `legacy_user_remote_execution_config` match the stamped content.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the diagnostic changes.
- `.codexuefn/reports/UefnReadiness-20260525121846-f1709f53c.json` reports `status=passed`, `runtimeDiagnostics.restart_required_for_running_processes=false`, `transient_user_remote_config_ignored_for_restart_cutoff=true`, and `startup_reload_cutoff_utc=2026-05-25T11:18:48.3304646Z`. The transient user config file had current mtime `2026-05-25T12:17:47.5179011Z`, but it was ignored for restart cutoff because the durable project and legacy configs matched.
- `.codexuefn/reports/UefnBridgeCommand-20260525121906-724389551.json` reports the same corrected restart state while still printing `UEFN Python activation status: python_available_activation_not_observed`, `Full package-load verification available: False`, and `Python remote-execution socket: not_bound_by_uefn`.
- `.codexuefn/reports/CrashStatus-20260525121916-af00f022b.json` still reports top-level `attention` for historical crash dumps, but `current_crash_loop_assessment.status=not_currently_crash_looping`: the running UEFN editor is responding and no UEFN crash dump is newer than the process start.

Current conclusion: the latest readiness failure mode is no longer ambiguous restart/config churn. The live UEFN editor has Python enabled, project loaded, and durable bridge config in place, but no tested activation surface has executed the Codex bridge or bound Python remote execution. Full package-load verification remains unavailable until the HTTP/manual bridge actually runs inside UEFN.

## ExecCmds Runtime Evidence

The command-line `-ExecCmds=py ...` path is now documented as the wrong runtime for the UEFN verification bridge. Local UE 5.7 reference source shows `ExecCmds` are parsed from the process command line and queued into `GEngine->DeferredCommands`, while the Python plugin's editor script path explicitly waits for Python/editor initialization and says it cannot be replaced with `ExecCmds`.

Evidence:

- UE source `C:\Program Files\Epic Games\UE_5.7\Engine\Plugins\Experimental\PythonScriptPlugin\Source\PythonScriptPlugin\Private\EditorUtilities\EditorPythonExecuter.h` says the editor Python executor must wait for editor functionality to be fully loaded and "could not be replaced with `ExecCmds=`".
- UE source `EditorPythonExecuter.cpp` registers callbacks through `RegisterOnPythonConfigured` and `RegisterOnPythonInitialized` before creating the script runner, which is the delayed editor-ready runtime that open-source live bridges rely on.
- UE source `UnrealEngine.cpp` and `ParseExecCommands.cpp` show `ExecCmds` are only command-line-deferred console commands, not a Python/editor-ready activation bridge.
- `.codexuefn/reports/UefnReadiness-20260525122757-5342805ba.json` reports `pythonActivationSurface.reference_unreal_python_plugin_source.execute_python_script_not_replaceable_by_exec_cmds.present=true`, `execute_python_script_deferred_until_python_initialized.present=true`, `engine_queues_exec_cmds_from_command_line.present=true`, `exec_cmds_queue_deferred_commands.present=true`, and `command_line_python_runtime_assessment.status=exec_cmds_not_a_safe_python_bridge_activation_surface`.
- `.codexuefn/reports/UefnBridgeCommand-20260525122757-179e37744.json` reports the same source checks while keeping `pythonActivationStatus=python_available_activation_not_observed` and `fullPackageLoadVerificationAvailable=false`.
- `.codexuefn/reports/CrashStatus-20260525122813-504d3c42e.json` still reports `current_crash_loop_assessment.status=not_currently_crash_looping`; the current editor is responding and no UEFN crash dump is newer than the running process start.

Current conclusion: yes, the runtime choice matters. The production verification path should remain a live, loaded UEFN editor bridge activated from an actual in-editor Python surface, with HTTP/manual pending verification as the supported workflow. `ExecCmds` should remain diagnostic evidence only unless a future UEFN build proves a delayed editor-ready Python command surface is actually available.

## Python Remote Runtime Source and Socket Evidence Refresh

The activation diagnostics now fail closed on Python remote-execution error logs instead of counting any remote-execution log line as activation. Full package-load availability also requires a running HTTP bridge or a Codex bridge marker, not a generic manual Python command line.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the diagnostic change.
- `.codexuefn/reports/UefnReadiness-20260525124109-b13c26471.json` reports `pythonActivationSurface.status=python_available_activation_not_observed`, `full_package_load_verification_available=false`, and `python_runtime_activation_diagnosis.status=python_remote_execution_socket_not_bound_by_uefn`. The runtime issue says UEFN is running with Python/project evidence, but none of its UDP sockets owns Python remote-execution port `6766`; UdpMessaging on `6666` is only the Unreal message bus.
- `.codexuefn/reports/UefnBridgeCommand-20260525124134-0bb0bf965.json` reports the same operator-facing activation state and adds source-backed checks: `remote_execution_created_after_initialize.present=true`, `remote_execution_tick_requires_plugin_tick.present=true`, `remote_execution_enabled_setting_gate.present=true`, `remote_execution_bound_to_configured_port.present=true`, and `remote_execution_joined_to_configured_group.present=true`. The recorded source assessment is `remote_execution_requires_initialized_python_plugin_bremoteexecution_and_bound_multicast_socket`.
- `.codexuefn/reports/VerifyUefn-20260525124205-ccf979816.json` proves `verify-uefn --runtime auto` now selects the pending/manual bridge with reason `auto_running_uefn_python_remote_execution_socket_unbound_pending_manual_bridge`, preserves host file preflight for the audio-settings packet, and remains failed until UEFN runs the bridge.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525124234-535640fde.json` reads the queued pending request, reports `manual_bridge_activation.status=available_current_session`, keeps `pending.status=queued`, times out after the short wait, and keeps `python_runtime_activation_diagnosis.status=python_remote_execution_socket_not_bound_by_uefn`.
- `.codexuefn/reports/CrashStatus-20260525124305-c47a11c6a.json` remains `attention` because historical crash dumps exist, but `current_crash_loop_assessment.status=not_currently_crash_looping`: the current UEFN editor is responding and no crash dump is newer than its process start.

Current conclusion: the current failure is exact. UEFN is not actively crash-looping, and the wrong thing would be to equate UdpMessaging or a generic Python command attempt with a working bridge. The missing runtime surface is an initialized in-UEFN Python bridge or Python remote-execution socket bound by UEFN on the configured `239.0.0.1:6766` endpoint.

## Settings-Only Python Evidence Refresh

The live UEFN log evidence is now interpreted more strictly. `LogPython: Python enabled via PythonScriptPluginUserSettings` proves only that the project/user setting enabled Python. It does not prove `FPythonScriptPlugin::InitializePython()` completed, because the live log still lacks the expected `Using Python ...` initialization line, startup-script runner lines, `init_unreal.py` markers, Codex bridge markers, HTTP listener status, and Python remote-execution socket ownership.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the stricter diagnostic change.
- `.codexuefn/reports/UefnBridgeCommand-20260525130022-66e241d47.json` reports `pythonActivationStatus=python_enabled_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, live `python_enabled=true`, live `python_interpreter_initialized=false`, live `python_startup_scripts_runner_logged=false`, and `python_remote_execution_socket_status=not_bound_by_uefn`.
- `.codexuefn/reports/UefnReadiness-20260525130022-a2202a1c2.json` reports `pythonActivationSurface.status=python_enabled_interpreter_not_initialized` and warns with `uefn.readiness_python_interpreter_not_initialized`, while keeping readiness as host/prep diagnostics rather than package-load proof.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525130022-7c07cdc85.json` fails with `uefn.pending_startup_verification_not_completed` and `uefn.pending_python_interpreter_not_initialized`; its bridge data records `manual_bridge_activation.status=not_proven_python_interpreter_not_initialized` and `full_package_load_verification_available=false`.
- `.codexuefn/reports/VerifyUefn-20260525130041-cbf1c70d7.json` proves the normal `verify-uefn --runtime auto` path also fails closed with `uefn.pending_python_interpreter_not_initialized` instead of presenting a generic queued/manual state.

Current conclusion: the current live UEFN session is responding, but it is not bridge-ready. Treat a settings-only Python enable line as non-pass. Full UEFN package-load verification requires an initialized in-editor Python surface with a running HTTP/manual bridge, a completed matching pending bridge report, or an actual UEFN-owned Python remote-execution socket.

## Fresh Crash/Bridge Status Refresh

- `.codexuefn/reports/UefnBridgeCommand-20260525130803-4191cb075.json` now includes top-level `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized` and `manualBridgeActivation.can_run_in_current_editor=false` alongside `pythonActivationStatus=python_enabled_interpreter_not_initialized`.
- `.codexuefn/reports/UefnReadiness-20260525130815-7d4961ea9.json` keeps readiness as host/prep diagnostics, reports `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, and carries the same manual bridge non-proof status.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525130827-0015d62dc.json` and `.codexuefn/reports/VerifyUefn-20260525130856-3204b7f65.json` fail closed with `uefn.pending_python_interpreter_not_initialized`; at that point the auto run used explicit packet `.codexuefn/packets/20260525001133-8c8f9a9ca.json` because the CLI had not yet gained the verification-only `--packet latest` alias.
- `.codexuefn/reports/CrashStatus-20260525130815-380673945.json` answers the crash-loop question directly: top-level `status=attention` because historical real UEFN crash dumps remain, but `current_crash_loop_assessment.status=not_currently_crash_looping`. UEFN PID `4488` is responding, and no UEFN crash dump is newer than its `2026-05-25T12:12:40Z` process start. The latest real UEFN crash is still `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-25T02:07:14Z`, with `EXCEPTION_ACCESS_VIOLATION`.

Current conclusion: UEFN has crashed repeatedly in the historical evidence, but the current live session is not crash-looping. The active blocker remains lack of an initialized in-editor Python bridge surface.

## Reflection Packet Alias And Type Mapping Refresh

`verify-uefn` now accepts `--packet latest` only for verification. The alias resolves to the newest packet that records a successful export report; approval and export still require an explicit packet id or path. The reflection verifier also recovers missing package-file `asset_class` values from packet validation records, reports `asset_class_provided`, `type_mapping_known`, and `type_mapping_status`, and fails closed when a provided class has no known Verse reflection type mapping.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the verifier changes.
- `.codexuefn/reports/VerifyUefn-20260525132354-e1a7d8653.json` proves `verify-uefn --packet latest --runtime reflection` resolves to the latest exported audio-settings packet, reflects the `SoundWave`, and fails closed for `SoundAttenuation` and `SoundConcurrency` with `type_mapping_known=false` / `unknown_asset_class_fail_closed` instead of treating unknown type mappings as passes.
- `.codexuefn/reports/VerifyUefn-20260525132416-347e2dd34.json` re-passed the repaired FBX static mesh through current-session UEFN Verse reflection with `type_mapping_known=true`, `type_reflected=true`, and `passed=true`.
- `.codexuefn/reports/VerifyUefn-20260525132354-4f83f5adc.json` proves legacy packet class recovery: `NiagaraSystem` now carries known Verse needles (`:particle_system`, `particle_system_component`) and passes when reflected, `WidgetBlueprint` carries the `widget` type needle and remains failed when its package name is not reflected, and `ControlRigBlueprint` fails closed as an unknown reflection mapping rather than silently passing.
- `.codexuefn/reports/VerifyUefn-20260525132354-6cf4883b6.json` proves a newer unexported Niagara stateless packet keeps known Niagara type mapping but remains non-passing when the generated digest does not reflect that specific package and host preflight has no exported destination file.

Current conclusion: reflection is still partial UEFN-generated visibility evidence, not full `load_asset` ingestion. The improvement is that unknown or missing type evidence is now explicit and non-passing.

## Reflection Fail-Closed Classification Refresh

The reflection verifier now treats missing asset-class metadata as a non-pass and records it as `asset_class_missing_fail_closed`. It also separates classes known to this verifier but not exposed by the current UEFN-generated Verse digest from truly unknown classes. Known-but-unreflected classes report `type_mapping_known=true`, `type_mapping_can_prove_reflection=false`, and `type_mapping_status=known_class_not_reflected_by_current_digest_fail_closed`; reflected classes report `known_reflected_type`.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the stricter classifier change.
- `.codexuefn/reports/VerifyUefn-20260525133007-0be918908.json` proves `--packet latest --runtime reflection` still reflects the staged `SoundWave`, but `SoundAttenuation` and `SoundConcurrency` fail closed as known classes that the current digest does not expose.
- `.codexuefn/reports/VerifyUefn-20260525133019-38f574ad7.json` re-passed the repaired FBX static mesh with `type_mapping_status=known_reflected_type`.
- `.codexuefn/reports/VerifyUefn-20260525133030-ad873a864.json` proves `ControlRigBlueprint` is classified as known-but-unreflected, `NiagaraSystem` still passes when reflected, `WidgetBlueprint` remains failed when its package name is not reflected, and blank dependency asset classes fail closed as `asset_class_missing_fail_closed`.
- `.codexuefn/reports/VerifyUefn-20260525133044-813f10ae0.json` keeps the newer Niagara stateless packet failed because that specific package is not present in the current digest.
- `.codexuefn/reports/CrashStatus-20260525133053-01e8f51af.json` keeps historical crashes as `attention` while confirming the current UEFN process is responding and not currently crash-looping.

Current conclusion: the project has stronger UEFN-generated visibility evidence and no silent unknown type passes. Full package-load ingestion remains incomplete until a real in-UEFN Python bridge or equivalent `load_asset` path is activated.

## Settings-Only Runtime Guidance Refresh

`uefn-readiness` and `uefn-bridge-command` now let settings-only Python evidence drive the reported runtime path and next actions. When the live UEFN log proves only `LogPython: Python enabled via PythonScriptPluginUserSettings`, readiness reports `verificationRuntimePath.status=python_interpreter_not_initialized` instead of a generic pending/auto availability state. Operator-facing next actions now say not to run bridge commands as if the editor is bridge-ready until a real in-editor Python activation surface initializes the interpreter.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the readiness/bridge-command guidance change.
- `.codexuefn/reports/UefnReadiness-20260525133453-d7cbf8329.json` reports `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, `manualBridgeActivation.status=not_proven_python_interpreter_not_initialized`, `verificationRuntimePath.status=python_interpreter_not_initialized`, `httpBridgeRuntimeState.state=not_running`, and `runtimeDiagnostics.python_remote_execution_socket_status=not_bound_by_uefn`.
- `.codexuefn/reports/UefnBridgeCommand-20260525133545-ce531585d.json` prints the generated commands for later use but its `nextActions` warn not to run them as if this editor is bridge-ready.
- `.codexuefn/reports/VerifyUefn-20260525133608-9a21bca4b.json` proves `verify-uefn --packet latest --runtime auto --timeout-seconds 20` remains failed with `uefn.pending_python_interpreter_not_initialized` while preserving the normal post-export verifier path.

Current conclusion: the current live UEFN editor is responding but remains settings-only from the host evidence. Full package-load verification must stay non-pass until UEFN actually initializes Python and runs the HTTP/manual bridge or exposes a usable Python remote-execution socket.

## Readiness Attention Status Refresh

`uefn-readiness` now separates host preflight from package-load verification runtime availability. A report can have `hostPreflightStatus=passed` while top-level `status=attention` exits nonzero because no full package-load runtime is currently usable. This prevents host bridge/config success from being mistaken for UEFN package ingestion.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the readiness status split and reflection traceability changes.
- `.codexuefn/reports/UefnReadiness-20260525134822-979e0ce87.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `packageLoadVerificationReadiness.runtime_available_now=false`, `pythonActivationSurface.live_editor_evidence.python_script_plugin_mounted=true`, and `pythonActivationSurface.live_editor_evidence.python_interpreter_initialized=false`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525134829-c7c549c7e.json` keeps the queued request failed with `uefn.pending_startup_verification_not_completed` and `uefn.pending_python_interpreter_not_initialized`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed its assertions and wrote `.codexuefn/reports/RealSmokeCrashAudit-20260525094751.json`, proving the stricter readiness state is expected by regression coverage and did not create a new real crash dump.
- `.codexuefn/reports/CrashStatus-20260525135020-996b1a611.json` still reports top-level `attention` for historical dumps, but the current UEFN session is running/responding with `current_crash_loop_assessment.status=not_currently_crash_looping`.

Current conclusion: readiness `attention` is now the correct production state for this local UEFN runtime when bridge/config preflight passes but Python has not initialized inside UEFN. It is not a completed ingestion gate and not a reason to claim the exported assets failed staging.

## Live UI Activation Surface And Crash Refresh

The current live UEFN process is PID `4488`, started at `2026-05-25T12:12:40Z`. Current diagnostics preserve the historical crash backlog while separating it from active crash-loop state.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260525135327-ef6cea079.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `packageLoadVerificationReadiness.runtime_available_now=false`, `manual_bridge_can_run_in_current_editor=false`, `python_script_plugin_mounted=true`, and `python_interpreter_initialized=false`.
- `.codexuefn/reports/UefnBridgeCommand-20260525135522-e1c4725ee.json` prints the manual and HTTP bridge commands, but also reports `UEFN Python activation status: python_enabled_interpreter_not_initialized`, `Manual bridge activation: not_proven_python_interpreter_not_initialized`, and `Full package-load verification available: False`.
- Screenshots `.codexuefn/logs/UefnToolsMenuLive-202605251355.png` and `.codexuefn/logs/UefnToolsMenuSearchPythonLive-202605251356.png` show this UEFN UI exposes a checked `Tools > Enable Python` item, but no visible `Execute Python Script` or Python console entry. This proves menu enablement is settings-level only in the current evidence.
- Screenshots `.codexuefn/logs/UefnOutputLogAfterClick-202605251357.png`, `.codexuefn/logs/UefnConsoleHttpBridgeAttempt-202605251358.png`, and `.codexuefn/logs/UefnOutputLogSecondClick-202605251359.png` document a safe attempt to reach an in-editor console/Output Log command path. That route did not start the HTTP bridge listener and did not create the HTTP bridge status file; it does not prove the `py` command itself is impossible, only that this keyboard/UI route did not execute the bridge.
- `.codexuefn/reports/UefnReadiness-20260525135702-7af1ace72.json` still reports `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `httpBridgeRuntimeState.state=not_running`, and `runtime_available_now=false` after the UI attempt.
- `.codexuefn/reports/CrashStatus-20260525135702-c32a34ff1.json` and `.codexuefn/reports/CrashStatus-20260525135920-77a05b1b7.json` report top-level `attention` because historical UEFN crashes are real, but `current_crash_loop_assessment.status=not_currently_crash_looping`; UEFN is running/responding and no crash dump is newer than PID `4488`'s process start. The latest real UEFN crash remains `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` at `2026-05-25T02:07:14Z` with `EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`.

Current conclusion: yes, UEFN has crashed repeatedly in the historical record, and those crashes must remain visible. No, the current live UEFN session is not presently crashing over and over by process/crash-dump evidence. The current BuildDoc blocker is still an unavailable initialized in-editor Python activation surface for full UEFN package-load verification.

## Post-Refresh Readiness Evidence

The current post-refresh reports keep the same conclusion while proving the readiness report now captures the latest manual UI probe artifacts.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260525140827-bc535ed48.json` exits nonzero with `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `packageLoadVerificationReadiness.runtime_available_now=false`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, and `http_bridge_probe.status=not_running`.
- The same readiness report includes the latest UI artifacts under `pythonActivationSurface.manual_ui_probe_artifacts`: `.codexuefn/logs/UefnToolsMenuLive-202605251355.png`, `.codexuefn/logs/UefnToolsMenuSearchPythonLive-202605251356.png`, `.codexuefn/logs/UefnOutputLogAfterClick-202605251357.png`, `.codexuefn/logs/UefnConsoleHttpBridgeAttempt-202605251358.png`, and `.codexuefn/logs/UefnOutputLogSecondClick-202605251359.png`.
- `.codexuefn/reports/UefnBridgeCommand-20260525140827-56585c331.json` reports `pythonActivationStatus=python_enabled_interpreter_not_initialized`, `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`, and `pythonRemoteExecutionSocketBoundByUefn=false`.
- `.codexuefn/reports/CrashStatus-20260525140849-8bb5d1e59.json` remains `attention` because the historical crash backlog is real, but reports current PID `4488` running/responding, `current_crash_loop_assessment.status=not_currently_crash_looping`, `current_session.status=running_uefn_responding_no_newer_crash`, and no UEFN crash newer than the current process start.

Current conclusion: the current UEFN session is alive but not bridge-capable. The remaining BuildDoc ingestion gap is still Python activation for a live in-UEFN package-load verifier, not UE-side export, not host bridge preparation, and not an active UEFN crash loop.

## Current Crash And Bridge Check - 2026-05-25 14:20 UTC

The current live UEFN process is PID `4488`, `UnrealEditorFortnite-Win64-Shipping`, started at `2026-05-25T12:12:40Z`, and is responding. This supersedes older PID-specific notes in this evidence file.

Evidence:

- `.codexuefn/reports/CrashStatus-20260525142048-6eb7388b6.json` remains top-level `attention` because historical real UEFN crash dumps exist, but reports `current_crash_loop_assessment.status=not_currently_crash_looping`, `current_session.status=running_uefn_responding_no_newer_crash`, and no UEFN crash newer than PID `4488`'s process start. The latest real UEFN crash is still `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Crashes\UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000`, timestamped `2026-05-25T02:07:14.4510657Z`, with `EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`.
- `.codexuefn/reports/UefnReadiness-20260525142018-e7fb97277.json` exits nonzero with `status=attention`, while `hostPreflightStatus=passed`. The package-load gate is unavailable with `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, no startup/init/Codex bridge marker, no HTTP bridge listener, and `python_remote_execution_socket_status=not_bound_by_uefn` for port `6766`.
- `.codexuefn/reports/VerifyUefn-20260525142024-f62f31241.json` preserves host SHA-256/size matches for the latest audio-settings export, then fails with `uefn.pending_python_interpreter_not_initialized`. The generated pending file exists, but `codex_uefn_verify_bridge_status.json` and `codex_uefn_verify_http_bridge_status.json` do not.
- The live UEFN log tail had no crash/fatal signatures in the latest 120 lines during this check.

Current conclusion: yes, UEFN has repeatedly crashed in the historical record. No, the current live UEFN session is not presently crash-looping by process, log-tail, and crash-dump evidence. The active blocker remains the missing initialized UEFN Python bridge for package-load verification.

## Verse Snapshot Reflection Update - 2026-05-25 14:44 UTC

`verify-uefn --runtime reflection` now consumes both UEFN-generated Verse reflection outputs for the configured project:

- digest: `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\VerseProject\UEFN_Test_Here\UEFN_Test_Here-Assets\Assets.digest.verse`
- snapshot: `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\VerseSnapshot\UEFN_Test_Here\UEFN_Test_Here-Assets\UEFN_Test_Here.assets.verse`

The verifier requires at least one reflection output to be current-session evidence from the running `UEFN_Test_Here` editor. It still fails closed for unreflected classes, but it can now use exact `MakeAsset(...)` object paths from the snapshot and can infer a missing packet asset class only when the exact snapshot line proves a known Verse type. This avoids silent unknown passes while reducing false unknowns for materials, textures, skeletal meshes, and animations reflected by UEFN.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the implementation.
- `.codexuefn/reports/VerifyUefn-20260525144319-32c32b897.json` passed for the repaired FBX static mesh with runtime `uefn_generated_verse_asset_reflection`, current-session digest and snapshot evidence, exact staged-file SHA-256/size preflight, and `digest_passed=true` plus `snapshot_passed=true`.
- `.codexuefn/reports/VerifyUefn-20260525144342-6ffc1f730.json` proves snapshot-backed class inference for material/texture packages. Its `uefn_asset_reflection.status=passed` with three of three packages reflected, including `Material` and `Texture2D` values sourced from `uefn_reflection_snapshot_type`; the top-level report correctly remains failed because that older packet lacks expected post-export hashes.
- `.codexuefn/reports/VerifyUefn-20260525144400-acef1dc73.json` proves the fail-closed boundary is preserved for the audio-settings export: `SW_CodexSmokeTone` reflects as `SoundWave`, while `SoundAttenuation` and `SoundConcurrency` remain non-passing as known classes not exposed by the current UEFN Verse reflection outputs.
- `.codexuefn/reports/VerifyUefn-20260525144109-67078a05e.json` proves skeletal mesh and animation reflection from the current snapshot/digest while keeping `Skeleton` non-passing.

Current conclusion: reflection evidence is materially stronger than digest-only matching and now covers exact UEFN project object paths for reflected classes. It is still not full `load_asset` ingestion verification for every migrated package type; that remains blocked on an initialized in-editor UEFN Python bridge or another real UEFN package-load path.

## Reflection Issue Classification Refresh - 2026-05-25 15:31 UTC

The reflection verifier now carries the fail-closed class boundary into top-level issues and summary fields. A failed reflected package no longer collapses to a generic missing-asset message when the verifier knows the asset class is present but not exposed by current UEFN Verse reflection.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the change.
- `.codexuefn/reports/VerifyUefn-20260525153109-42517c5d0.json` was produced by `verify-uefn --packet latest --runtime reflection --json`.
- The report keeps top-level `status=failed`, `unknown_is_pass=false`, and `checked_package_count=3`.
- `type_mapping_summary.known_reflected_type_count=1`, `known_unreflected_type_count=2`, `unknown_or_missing_type_count=0`, and `full_package_load_required_count=2`.
- The reflected package is `SW_CodexSmokeTone` as `SoundWave` with `reflection_limit=uefn_generated_reflection_proved_current_session_asset_visibility`.
- The non-passing packages are `SoundAttenuation` and `SoundConcurrency` with issue code `uefn.reflection_asset_class_not_exposed` and `reflection_limit=asset_class_not_exposed_by_current_uefn_verse_reflection_outputs`.
- `.codexuefn/reports/CrashStatus-20260525153252-b283b3479.json` was generated after the build and reflection verifier run; it remains `attention` because historical dumps exist, but reports the live UEFN PID `4488` responding with no UEFN crash dump newer than its process start.

Current conclusion: the latest failure is not ambiguous asset staging and not an unknown class pass. UEFN's generated Verse reflection does not expose the two audio settings package classes in this session, so full package-load ingestion still requires the in-UEFN HTTP/manual Python bridge or an equivalent real UEFN `load_asset` path.

## Dynamic Python Lifecycle Evidence - 2026-05-25 14:58 UTC

The current UEFN session has Python enabled only as a settings/dynamic-lifecycle state. The running process command line includes both `-EnablePython` and `-ForceEnablePython`, but the live UEFN log does not contain the normal command-line enable/force-enable Python log, does not contain `Using Python`, and does not show the startup-script runner. The report now records this distinction instead of treating Python flags or a checked menu item as bridge readiness.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding dynamic lifecycle and command-line Python flag diagnostics.
- `scripts/check-skill-contract.ps1` passed with 20 SKILL files checked.
- `.codexuefn/reports/UefnReadiness-20260525145812-780a486c3.json` exits nonzero with `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, and `runtime_available_now=false`.
- The same readiness report records `pythonActivationSurface.live_editor_evidence.python_lifecycle_dynamic_config_logged=true`, `running_uefn_processes_with_enable_python_arg_count=1`, `running_uefn_processes_with_force_enable_python_arg_count=1`, `python_enabled_via_enable_command_line_log=false`, `python_enabled_via_force_command_line_log=false`, `python_interpreter_initialized=false`, `http_bridge_running=false`, and `python_remote_execution_socket_status=not_bound_by_uefn`.
- `python_runtime_activation_diagnosis.status=python_enabled_interpreter_not_initialized` and its issue text states that the log records `Engine.Python.IsPythonLifeCycleDynamic:1` plus a Python-enabled setting, but no interpreter initialization or startup-script runner.
- `command_line_python_flags_assessment.status=force_enable_arg_present_without_force_enable_log`, so the concrete issue is not merely "we forgot Python flags." The local UEFN build accepted the process flags in the command line, but this session still did not initialize a bridge-capable Python runtime.
- `.codexuefn/reports/CrashStatus-20260525145848-49ef68236.json` remains top-level `attention` for historical dumps, but reports `current_crash_loop_assessment.status=not_currently_crash_looping`; the live UEFN process is responding and no UEFN crash dump is newer than its process start.

Current conclusion: the project is not using the wrong runtime for UE authoring/export. The wrong runtime remains direct/fresh UEFN script activation. For UEFN verification, the required runtime is still a live, loaded in-editor Python bridge, but this local UEFN session has not exposed or initialized that bridge-capable Python surface despite Python flags and settings being present. Full package-load verification must stay non-pass.

## Current Crash Refresh - 2026-05-25 15:12 UTC

The current UEFN crash answer remains split: historical crashes are real and visible, but the live editor is not currently crash-looping.

Evidence:

- `.codexuefn/reports/CrashStatus-20260525151201-8c4dfe93d.json` remains top-level `attention` because historical real crash dumps exist, while `current_crash_loop_assessment.status=not_currently_crash_looping`.
- The running process is `UnrealEditorFortnite-Win64-Shipping` PID `4488`, responding, with no UEFN crash dump newer than its process start.
- The latest real UEFN crash remains `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Crashes\UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-25T02:07:14.4510657Z`, with `EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`.
- The current live log `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Logs\UnrealEditorFortnite.log` still only shows settings/dynamic-lifecycle Python evidence: `Engine.Python.IsPythonLifeCycleDynamic:1` and `LogPython: Python enabled via PythonScriptPluginUserSettings`. It does not show `Using Python`, a startup-script runner, a Codex bridge marker, a running HTTP listener, or Python remote-execution activation.

Current conclusion: yes, UEFN has crashed repeatedly in the historical record. No, the current live UEFN session is not presently crashing over and over by process, log, and crash-dump evidence. The active blocker remains missing initialized in-editor Python bridge activation for full package-load verification.

## Crash Folder Runtime Evidence - 2026-05-25 15:20 UTC

`crash-status` now scans bounded evidence from the latest real crash folder instead of relying only on external run correlation. The current report `.codexuefn/reports/CrashStatus-20260525152029-f343c7ea3.json` keeps top-level `attention` for historical crashes, but reports `currently_crash_looping=false`, `current_crash_loop_status=not_currently_crash_looping`, and no UEFN crash newer than PID `4488`'s `2026-05-25T12:12:40Z` process start.

Evidence:

- latest real UEFN crash: `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Crashes\UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000`;
- crash time: `2026-05-25T02:07:14.4510657Z`;
- error: `EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`;
- classification: `uefn_python_enabled_without_interpreter_initialization_evidence`;
- `python_enabled_log=true`, but `python_interpreter_initialized_log=false`;
- `direct_script_cause_proven_by_this_crash_folder=false`;
- `bridge_activation_proven_by_this_crash_folder=false`.

Current conclusion: historical run notes still correlate this dump with the direct-script probe, but the crash folder itself has an empty command line and does not prove `-ExecutePythonScript` or Codex bridge activation. The active local failure remains settings-level UEFN Python without a proven initialized bridge runtime, not a current crash loop.

## Valkyrie Local Python Gate Fix - 2026-05-25 15:49 UTC

The UEFN project-level Python flag was already enabled, but UEFN also stores a local per-project Valkyrie toggle in `EditorPerProjectUserSettings.ini`. That local gate was set to `False` for project id `266d46a4-45e9-6bd9-1dfc-3e8f3818ae08`, which explains why UEFN could log settings-level Python while never initializing a usable interpreter or remote-execution socket for this project.

Evidence:

- `.codexuefn/reports/PrepareUefnBridge-20260525154623-43ccca5d5.json` changed `EnablePythonLocallyPerProject=(("266d46a4-45e9-6bd9-1dfc-3e8f3818ae08", False))` to `True` in `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Config\WindowsEditor\EditorPerProjectUserSettings.ini`.
- The same report records packaged UEFN binary-string evidence for `EnablePythonLocallyPerProject`, `Enable Python`, `Python Editor Scripting is enabled for the project, enable it locally?`, `Engine.Python.IsPythonInRestrictiveMode`, and `ValkyrieExperimentalPythonSetting.cpp`.
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding restart/reload diagnostics for this local setting.
- `.codexuefn/reports/UefnReadiness-20260525154857-4254fb418.json` now fails closed with `uefn.readiness_requires_editor_restart`, while proving `local_project_python_enabled=true`, `local_project_python_user_setting_reload_required=true`, `running_uefn_processes_started_before_local_project_python_user_setting_count=1`, and `restart_required_for_running_processes=true`.
- `.codexuefn/reports/UefnBridgeCommand-20260525154857-502bfe5ba.json` preserves the same runtime evidence: current UEFN PID `4488` started at `2026-05-25T12:12:40Z`, before the local gate was written at `2026-05-25T15:46:23Z`; Python remains `python_enabled_interpreter_not_initialized`, HTTP bridge is not running, and UEFN owns no Python remote-execution socket on port `6766`.

Current conclusion: the local Python permission blocker is fixed in the user settings file, but the currently open UEFN process cannot be expected to reload that local setting without a restart/reopen. This is not a current crash loop and not a UE-side export failure. Full package-load verification remains non-pass until the configured UEFN project is reopened and then proves either an initialized HTTP/manual Python bridge or an equivalent real in-UEFN `load_asset` path.

## Historical Post-Local-Gate Relaunch Evidence - 2026-05-25 16:26 UTC

The configured UEFN project was then closed through the normal window path, `prepare-uefn-bridge` was run while no UEFN process was active, and UEFN was relaunched with `-messaging -EnablePython -ForceEnablePython` as PID `16504`.

Evidence:

- `.codexuefn/reports/PrepareUefnBridge-20260525162347-a595b50b4.json` refreshed the bridge while UEFN was closed.
- `.codexuefn/reports/UefnReadiness-20260525162449-b83ef6446.json` reports `restart_required_for_running_processes=false`, `local_project_python_user_setting_reload_required=false`, `local_project_python_user_setting_effective_last_write_source=stamp_matching_normalized_entry`, and `local_project_python_user_setting_rewrite_ignored_for_restart_cutoff=true`.
- `.codexuefn/reports/UefnBridgeCommand-20260525162520-5b2a86dc0.json` reports `pythonActivationStatus=python_enabled_interpreter_not_initialized`, `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`, `bValkyrieRestrictiveMode=True`, `bSaveValkyrieRestrictiveMode=False`, and `EnablePythonOverride=Enable`.
- `.codexuefn/reports/CrashStatus-20260525162651-405030644.json` still reports top-level `attention` because historical UEFN crashes are real, but the current session is PID `16504`, responding, and has no UEFN crash dump newer than its process start.

Historical conclusion at the time: this briefly appeared to resolve the stale local-setting/restart diagnosis while leaving `python_enabled_interpreter_not_initialized` as the remaining blocker. This is superseded by the 16:43 local Python setting correction below; do not use the 16:26 reports as current restart-cutoff evidence.

## Local Python Setting Reversion / Restart-Cutoff Correction - 2026-05-25 16:43 UTC

The 16:26 relaunch conclusion above is superseded. A later readiness run found the UEFN local per-project Python entry had reverted to `False` while PID `16504` was already open. `.codexuefn/reports/UefnReadiness-20260525163954-be31d9fdb.json` failed host preflight with `localEnabled=false`. `uefn-bridge-command` then rewrote the entry to `True`, but that rewrite happened after PID `16504` started. The CLI now uses the current local permission file mtime, not the older normalized-content stamp, for this local Valkyrie Python gate.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the stricter restart cutoff change.
- `.codexuefn/reports/UefnReadiness-20260525164233-d245bdd65.json` reports `status=failed`, `hostPreflightStatus=failed`, `packageLoadVerificationReadiness.status=blocked_by_host_preflight`, `local_project_python_user_setting_reload_required=true`, `restart_required_for_running_processes=true`, and `running_uefn_processes_started_before_local_project_python_user_setting_count=1`.
- `.codexuefn/reports/UefnBridgeCommand-20260525164257-074bea361.json` reports `local_project_python_user_setting_effective_last_write_source=current_file_mtime`, `local_project_python_user_setting_rewrite_ignored_for_restart_cutoff=false`, `local_project_python_user_setting_last_write_utc=2026-05-25T16:40:18.1839954Z`, `pythonActivationStatus=python_enabled_interpreter_not_initialized`, and `fullPackageLoadVerificationAvailable=false`.
- `.codexuefn/reports/CrashStatus-20260525164320-402b61cbb.json` remains `attention` for historical dumps but reports `current_crash_loop_assessment.status=not_currently_crash_looping`.

Historical conclusion for this point in the investigation: the editor had to be reopened before evaluating Python initialization. Full package-load verification remained non-pass. The 17:22 relaunch/cutoff correction below supersedes this restart-required state.

## Historical Local Permission Reporting Refresh - 2026-05-25 17:02 UTC

At this point in the investigation, the CLI reported the local Valkyrie per-project Python permission reload as the primary gate. This avoided telling an operator to run the manual bridge in an editor that had not reloaded the local permission. The 17:22 relaunch/cutoff correction below supersedes this as the current state.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the reporting change.
- `.codexuefn/reports/VerifyUefn-20260525165819-c9a5bd9a8.json` fails closed with `bridge.reason=auto_running_uefn_precedes_local_project_python_permission_pending_reopen`, `requires_uefn_reopen_before_bridge_activation=true`, `uefn.pending_local_project_python_permission_reload_required`, and `uefn.running_editor_precedes_local_project_python_permission`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525170012-45ad797f5.json` exposes top-level `startup_restart_gate.local_project_python_permission_reload_required=true`, `manual_bridge_can_run_without_restart=false`, and `manual_bridge_status=not_available_local_project_python_reload_required`.
- `.codexuefn/reports/UefnBridgeCommand-20260525170039-76e581e13.json` reports `manualBridgeActivationStatus=not_available_local_project_python_reload_required`, `local_project_python_user_setting_reload_required=true`, and no UEFN-owned Python remote-execution socket.
- `.codexuefn/reports/UefnReadiness-20260525170109-396b67e1d.json` fails host preflight with `uefn.readiness_requires_editor_restart` and `packageLoadVerificationReadiness.status=blocked_by_host_preflight`.
- `.codexuefn/reports/CrashStatus-20260525170244-fe37aa627.json` remains `attention` because historical real UEFN crash dumps exist, but the current UEFN process is PID `16504`, responding, and has no crash dump newer than process start.

Historical conclusion for this point in the investigation: UEFN had crashed repeatedly in the historical evidence, the then-live session was not crash-looping, and the immediate gate was to reopen the configured UEFN project. The 17:22 relaunch/cutoff correction below is the current state.

## Relaunch And Same-Content Local Permission Cutoff - 2026-05-25 17:22 UTC

UEFN was closed through the normal window path, `prepare-uefn-bridge` ran while no UEFN process was active, and the configured project was relaunched as PID `20332` with `-messaging -EnablePython -ForceEnablePython`. The relaunch proved the previous restart gate needed one more correction: UEFN rewrites `EditorPerProjectUserSettings.ini` during project load even when the normalized `EnablePythonLocallyPerProject=True` entry is unchanged. Treating that same-content rewrite as a new permission write creates an endless restart requirement.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260525171516-eb678fc45.json` captured the false positive after relaunch: the project was loaded and the local permission was true, but diagnostics used the raw `current_file_mtime` from a same-content UEFN rewrite and reported `restart_required_for_running_processes=true`.
- The CLI now uses the stamped normalized-entry timestamp for same-content local-permission rewrites while still using the current write time for real content changes.
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the fix.
- `.codexuefn/reports/UefnReadiness-20260525172028-55d79cb0f.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `restart_required_for_running_processes=false`, `local_project_python_user_setting_reload_required=false`, `local_project_python_user_setting_effective_last_write_source=stamp_matching_normalized_entry`, and `local_project_python_user_setting_rewrite_ignored_for_restart_cutoff=true`.
- `.codexuefn/reports/UefnBridgeCommand-20260525171701-4d6e474bf.json` reports `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, and `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`.
- `.codexuefn/reports/VerifyUefn-20260525171739-5db5de3ae.json` fails `auto` with `uefn.pending_python_interpreter_not_initialized` and reason `auto_running_uefn_python_remote_execution_socket_unbound_pending_manual_bridge`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525172151-03ff55525.json` reports `startup_restart_gate.status=clear`, `local_project_python_permission_reload_required=false`, `manual_bridge_status=not_proven_python_interpreter_not_initialized`, and fails with `uefn.pending_python_interpreter_not_initialized`.
- `.codexuefn/reports/CrashStatus-20260525171847-5a391a26d.json` reports historical crash `attention`, but the current UEFN process is responding and no UEFN crash dump is newer than PID `20332` start. Focused smoke crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260525131855.json` passed.

Current conclusion: the restart loop is fixed. Historical UEFN crashes are still real, but the current session is not crash-looping. This paragraph is superseded by later activation-surface evidence: settings-level Python plus the loaded target project is not enough to treat manual/package Python-console activation as available. Do not run bridge commands as a completion claim until a real initialized Python-mode surface, running HTTP bridge, UEFN-owned Python remote node, or completed matching pending report is proven.

## Guarded Valkyrie Restrictive-Mode Experiment Tool - 2026-05-25 17:43 UTC

`uefn-python-mode` now records the local UEFN editor Python mode gates from `EditorPerProjectUserSettings.ini` and can safely prepare a reversible `bValkyrieRestrictiveMode` experiment. It is diagnostic only: a settings change is not accepted as evidence of UEFN package-load verification, and any real mutation requires a UEFN reopen plus `uefn-readiness` proof of interpreter initialization, a running HTTP/manual bridge, or a completed pending bridge report.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding the command and fixing dry-run/running-editor output behavior.
- `.codexuefn/reports/UefnPythonMode-20260525174012-5da20fa07.json` proves `uefn-python-mode --dry-run --set-restrictive-mode false` returns `status=dry_run`, does not change settings, records `bValkyrieRestrictiveMode=True`, `bSaveValkyrieRestrictiveMode=False`, `EnablePythonOverride=Enable`, and sets `settingsChangeCanProvePythonInitialization=false`.
- `.codexuefn/reports/UefnPythonMode-20260525174014-2c0487e99.json` proves `--backup-only` wrote `.codexuefn/backups/uefn-python-mode/20260525174014-2c0487e99/EditorPerProjectUserSettings.ini`; the focused smoke compared the backup SHA-256 with the live settings file.
- `.codexuefn/reports/UefnPythonMode-20260525174015-9f25ee815.json` proves a real `--set-restrictive-mode false` mutation is refused while UEFN PID `20332` is running, with `status=blocked_running_editor`, `changed=false`, and issue `uefn.python_mode_running_editor_write_refused`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` now regression-covers dry-run, backup, running-editor refusal, readiness, pending-status, and crash auditing. It wrote `.codexuefn/reports/UefnReadiness-20260525174017-a0ceba891.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525174140-57f7eb219.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260525133837.json`.
- `.codexuefn/reports/CrashStatus-20260525174632-4046d7a66.json` still reports top-level `attention` for historical dumps, but the current UEFN process is running/responding and no UEFN crash dump is newer than PID `20332` start.

Interim conclusion at this point: the tool gave a safe, reversible way to test the remaining Valkyrie restrictive-mode hypothesis later, but the experiment had not yet been applied because UEFN was open. The 17:59 experiment below supersedes that untested state.

## Restrictive-Mode Reopen Experiment - 2026-05-25 17:59 UTC

The restrictive-mode hypothesis was then tested through the safe path: back up the local settings, close UEFN normally, mutate `bValkyrieRestrictiveMode=False` while UEFN was closed, refresh the bridge files, and reopen the configured UEFN project with `-messaging -EnablePython -ForceEnablePython`.

Evidence:

- `.codexuefn/reports/UefnPythonMode-20260525175041-d2831140a.json` created a pre-experiment backup while PID `20332` was still running.
- UEFN was closed through the normal window path; no force-kill was used.
- `.codexuefn/reports/UefnPythonMode-20260525175105-ab72d0c53.json` changed `bValkyrieRestrictiveMode` from `True` to `False` while UEFN was closed, backed up the settings file under `.codexuefn/backups/uefn-python-mode/20260525175105-ab72d0c53/EditorPerProjectUserSettings.ini`, and still recorded `settingsChangeCanProvePythonInitialization=false`.
- `.codexuefn/reports/PrepareUefnBridge-20260525175110-0f16f7383.json` refreshed the bridge files before relaunch.
- UEFN reopened as PID `20348`. `.codexuefn/reports/UefnPythonMode-20260525175300-89a402795.json` proved the live settings had already returned to `bValkyrieRestrictiveMode=True`.
- The CLI now reports that comparison directly. `.codexuefn/reports/UefnPythonMode-20260525175751-fe06229f8.json` and `.codexuefn/reports/UefnReadiness-20260525175800-0319870c4.json` both include `recentRestrictiveModeExperiment.status=requested_false_reverted_to_true_after_reopen` and point back to `.codexuefn/reports/UefnPythonMode-20260525175105-ab72d0c53.json`.
- `.codexuefn/reports/UefnReadiness-20260525175800-0319870c4.json` remains `status=attention`, with `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, no HTTP listener, and no UEFN-owned Python remote-execution socket.
- `.codexuefn/reports/VerifyUefn-20260525175834-2069686c1.json` fails `auto` with `uefn.pending_python_interpreter_not_initialized`, while preserving the current bridge reason `auto_running_uefn_python_remote_execution_socket_unbound_pending_manual_bridge`.
- `.codexuefn/reports/CrashStatus-20260525175905-f16e40a69.json` keeps historical crash status at `attention`, but reports the current live UEFN process is running/responding and `current_crash_loop_assessment.status=not_currently_crash_looping`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after the diagnostic update. It wrote `.codexuefn/reports/UefnPythonMode-20260525180244-0d57a8b4a.json`, `.codexuefn/reports/UefnPythonMode-20260525180245-490b2a7b3.json`, `.codexuefn/reports/UefnPythonMode-20260525180247-601c23cb0.json`, `.codexuefn/reports/UefnReadiness-20260525180248-dd9d9435e.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525180412-543661e61.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260525140109.json`.

Current conclusion: this install does not support treating `bValkyrieRestrictiveMode=False` as a persistent user unlock. UEFN restored the flag to `True` on reopen, and the reopened session still needs explicit package/manual Python-console bridge activation. Full package-load verification remains blocked on a real in-UEFN bridge result or another actual UEFN `load_asset` path.

## Package-Load Readiness Blocking Diagnostics - 2026-05-25 18:49 UTC

`uefn-readiness` now attaches the runtime blocker evidence directly to `packageLoadVerificationReadiness`. This avoids a misleading split where the top-level report had warnings but the package-load gate only had a status string and reason. The report still separates host preflight from package-load runtime availability: host preflight can pass while the package-load gate is non-passing.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding `blocking_diagnostic_count`, `blocking_diagnostic_codes`, and `blocking_diagnostics`.
- `.codexuefn/reports/UefnReadiness-20260525184745-34ada5ffa.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, and `blocking_diagnostic_count=3`.
- The same readiness report attaches package-level blocking codes `uefn.readiness_pending_not_passed`, `uefn.readiness_python_remote_execution_socket_not_bound`, and `uefn.readiness_python_interpreter_not_initialized`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525184908-62c088dd7.json` remains failed with `uefn.pending_startup_verification_not_completed` and `uefn.pending_python_interpreter_not_initialized`; the pending request is still queued and the startup gate is `clear`, so the failure is interpreter/bridge activation rather than a restart gate.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` now asserts the package-level blocking codes and passed. It wrote `.codexuefn/reports/PrepareUefnBridge-20260525184617-d7274f955.json`, `.codexuefn/reports/UefnReadiness-20260525184745-34ada5ffa.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525184908-62c088dd7.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260525144609.json`.
- The crash audit recorded baseline/current crash dump counts of `30` and zero new or changed real crash dump directories.

Current conclusion: the verifier is more explicit and regression-covered, but this is still not a UEFN package-load pass. A passing BuildDoc ingestion result still requires the HTTP/manual bridge, or another real in-UEFN `load_asset` path, to run inside UEFN and verify the exported packages.

## UEFN Bridge Revision-Control Ignore Alignment - 2026-05-25 19:03 UTC

Follow-up open-source bridge research reinforced that the `Content/Python` bridge files are editor-side verification machinery, not user-authored UEFN content that should be published, reviewed as gameplay assets, or accidentally submitted through UEFN revision control. The CLI now treats this as production hygiene for the verification bridge.

Evidence:

- `prepare-uefn-bridge` now backs up and aligns the configured UEFN project's `.urcignore` so `Content/Python` and `Content/Python/**` are ignored.
- `.codexuefn/reports/PrepareUefnBridge-20260525185752-2f788bc5d.json` changed `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\.urcignore`, with a backup at `.codexuefn/backups/uefn-urcignore/20260525185752-e33ca171b/.urcignore`, and reports `revisionControlIgnore.status=updated`, `changed=true`, and `covers_content_python=true`.
- `.codexuefn/reports/UefnReadiness-20260525185823-05f5571fd.json` reports `revisionControlIgnore.status=passed` and `covers_content_python=true` while still keeping package-load readiness non-passing with `python_interpreter_not_initialized`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` now asserts the `.urcignore` coverage after bridge prep and passed, producing `.codexuefn/reports/PrepareUefnBridge-20260525185901-b8787aa92.json`, `.codexuefn/reports/UefnReadiness-20260525190029-c302eabe7.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525190152-2e40be8b3.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260525145850.json`.
- `.codexuefn/reports/CrashStatus-20260525190335-45b7a56d9.json` still reports historical crash `attention`, but the live UEFN process is responding, no newer crash dump exists after process start, and `current_crash_loop_assessment.status=not_currently_crash_looping`.

Current conclusion: bridge revision-control ignore alignment is now implemented and regression-covered. It reduces the chance that verification-only bridge files are treated as UEFN content or revision-control noise. It is not a package-load pass; the current full-ingestion blocker remains UEFN Python interpreter/bridge activation.

## Verifier Bridge Hygiene Propagation - 2026-05-25 19:12 UTC

The actual verifier paths now carry the same UEFN `.urcignore` evidence as bridge preparation/readiness. This closes a reporting gap where bridge prep could prove `Content/Python` was ignored, but a later verifier or pending-status report did not show that safety precondition.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the verifier change.
- `verify-uefn --runtime pending-status --wait-seconds 1 --poll-seconds 1 --json` wrote `.codexuefn/reports/VerifyUefnPendingStatus-20260525191102-002b976dd.json`. It still fails, correctly, because the queued bridge request has not completed and the live UEFN session is only settings-level Python, but `bridge.revision_control_ignore.status=passed` and `covers_content_python=true`.
- `verify-uefn --packet latest --runtime pending --timeout-seconds 20 --json` wrote `.codexuefn/reports/VerifyUefn-20260525191134-8cb9def7b.json`. It queued the same pending bridge without launching UEFN, failed with `uefn.pending_python_interpreter_not_initialized`, and now records `bridge.revision_control_ignore.status=passed`.
- The real pending request at `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\Python\codex_uefn_verify_pending.json` now also carries `revision_control_ignore.status=passed`, `covers_content_python=true`, and `python_syntax_status=passed`.
- `scripts/check-skill-contract.ps1` passed with 20 checked skills, and `.codexuefn/reports/CrashStatus-20260525191215-999c3686a.json` still reports historical crash `attention` while confirming the current UEFN PID `20348` is responding and no UEFN crash dump is newer than process start.

Current conclusion: the verifier, queued pending JSON, pending-status report, and HTTP bridge runtime path now fail closed or report explicit `.urcignore` coverage for verification-only `Content/Python` bridge files. This is production hygiene for bridge operation, not a package-load pass; full UEFN ingestion still requires an initialized in-editor Python bridge or equivalent real `load_asset` path.

## Open-Source Bridge Runtime Comparison - 2026-05-25 19:19 UTC

Follow-up research of open-source Unreal AI-agent bridges found no evidence that they bypass the remaining UEFN blocker. `runreal/unreal-mcp` and `nils-soderman/unreal-remote-execution` use Epic's built-in Python remote execution protocol, which requires the Python Editor Script Plugin to initialize and expose the Python remote-execution socket. `appleweed/UnrealMCPBridge` uses a normal Unreal Editor C++ plugin, a toolbar button, `IPythonScriptPlugin::ExecPythonCommandEx`, and a local TCP socket server. Those are valid normal-UE editor patterns, but they still require either initialized Python remote execution or an installable editor plugin host.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding `pythonActivationSurface.researched_open_source_agent_bridge_modes`.
- `.codexuefn/reports/UefnReadiness-20260525191901-91cb8eb3e.json` records the researched runtime modes and keeps `status=attention`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, `live_editor_evidence.running_uefn_process_count=1`, and `python_interpreter_initialized=false`.
- The same report records `manual_py_console_command_source_backed.present=true` and `exec_runtime_py_console_command_supported.present=true` from local UE 5.7 source, but classifies that command as `source_backed_but_not_an_initializer`: `py "file.py"` is real, but it does not prove or cause UEFN Python interpreter initialization by itself.
- The report records `runreal/unreal-mcp` and `nils-soderman/unreal-remote-execution` as remote-execution clients that are applicable only after UEFN exposes an initialized Python remote node, and records `appleweed/UnrealMCPBridge` as a custom editor-plugin/socket bridge that is not directly applicable to a `.uefnproject` verification bridge.

Current conclusion: we are not using the wrong UE-side export runtime. The wrong approach would be treating another project's normal UE editor remote/plugin bridge success as proof that this UEFN shipping editor has initialized Python. The project should continue to use UE-side exports plus fail-closed UEFN verification, and only pass full ingestion when UEFN itself exposes an initialized Python bridge, HTTP verifier, current-session reflection for reflected classes, or another real package-load path.

## Package Activation Bridge Addendum - 2026-05-25 19:49 UTC

The verifier now includes the concrete UEFN package-style activation pattern found in `quangdang46/uefn-verse-mcp`: a project `Content/Python` package, localhost HTTP bridge, queued Unreal API work, and Slate tick dispatch. That pattern is useful, but it still requires a loaded UEFN editor with a working Python import/console surface. It is not a headless UEFN runtime and does not bypass interpreter initialization.

Implementation changes:

- `prepare-uefn-bridge` now writes `Content/Python/codex_uefn_verify/__init__.py`.
- `uefn-bridge-command`, `prepare-uefn-bridge`, `uefn-readiness`, pending JSON, pending-status, and bridge failure reports now include `packageBridgePythonConsoleCommand` / `package_bridge_python_console_command`.
- The package console command is `import sys; p=r"<UEFN Content>/Python"; sys.path.insert(0,p) if p not in sys.path else None; import codex_uefn_verify as cv; cv.register()`.
- The generated package starts the HTTP verifier, writes the bridge status file, imports the normal pending bridge, and calls `bootstrap("package_register")`.
- `pythonActivationSurface.researched_open_source_agent_bridge_modes` now records `quangdang46/uefn-verse-mcp` as `uefn_content_python_package_http_bridge` and explicitly states that it still requires an initialized UEFN Python surface.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the package bridge changes.
- `.codexuefn/reports/PrepareUefnBridge-20260525194723-573f7fe77.json` completed and reports `packageBridgeInitPath=C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\Python\codex_uefn_verify\__init__.py`.
- `.codexuefn/reports/UefnBridgeCommand-20260525194746-0f062654e.json` passed, printed the package Python console command, and reports `Full package-load verification available: False`.
- `.codexuefn/reports/UefnReadiness-20260525194811-d056a86f4.json` keeps readiness non-passing with `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`; all generated bridge syntax checks passed, including `package_bridge_init`.
- `.codexuefn/reports/BuildDocAudit-20260525195120-8b2340e67.json` remains `attention` with two completion-blocking rows: UEFN package-load ingestion and full regression smoke coverage, both blocked by current UEFN Python interpreter/bridge activation.
- `.codexuefn/reports/CrashStatus-20260525195120-5f7c0ec09.json` remains `attention` for historical real UEFN crash dumps, but reports `current_crash_loop_assessment.status=not_currently_crash_looping`; UEFN PID `20348` is responding and no UEFN crash dump is newer than that running process start.

Historical conclusion later superseded: the package bridge added the same package/import shape used by the working open-source UEFN HTTP-bridge pattern, but the follow-up UI probes below showed that this local UEFN build still lacked a proven in-editor Python activation surface. Full UEFN package-load verification must remain failed closed until the package, manual script, HTTP bridge, remote node, or another real in-UEFN `load_asset` path actually runs inside UEFN and writes a matching result.

## Historical Manual Package-Bridge Activation Gate - 2026-05-25 20:01 UTC

This section records a short-lived intermediate diagnosis and is superseded by the activation-surface correction below. At this point, readiness distinguished a failed host preflight from a current-editor manual activation requirement, but later evidence showed that settings-level Python plus a loaded project was still not enough to prove that the package/manual Python-console bridge could be activated in this local UEFN build.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding `can_activate_in_current_editor`, `manual_bridge_can_activate_in_current_editor`, and the precise pending-status `uefn.pending_manual_bridge_activation_required` diagnostic.
- `.codexuefn/reports/UefnReadiness-20260525202102-ea4f7e4fd.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=manual_bridge_activation_required`, `runtime_available_now=false`, `manual_bridge_can_run_in_current_editor=false`, and `manual_bridge_can_activate_in_current_editor=true`.
- The same readiness report keeps package-load diagnostics non-passing with `uefn.readiness_pending_not_passed`, `uefn.readiness_python_remote_execution_socket_not_bound`, `uefn.readiness_python_interpreter_not_initialized`, and `uefn.readiness_manual_bridge_activation_required`.
- `.codexuefn/reports/UefnBridgeCommand-20260525202102-f682206e5.json` reports `Manual bridge activation status: activation_required_current_session` and prints `packageBridgePythonConsoleCommand` plus `httpBridgePythonConsoleCommand` as the next activation steps.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525202250-7f604853e.json` confirms pending-status now reports `uefn.pending_manual_bridge_activation_required` and `startup_restart_gate.status=manual_bridge_activation_available` instead of treating this as a restart-only block; `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` completed successfully with crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260525161623.json`.
- `.codexuefn/reports/CrashStatus-20260525202102-b6398ab33.json` still reports historical UEFN crash `attention`, but confirms the current UEFN process is responding and `current_crash_loop_assessment.status=not_currently_crash_looping`.
- `.codexuefn/reports/BuildDocAudit-20260525202102-006c1f6c6.json` remains non-passing with two completion-blocking rows because no in-UEFN bridge result has loaded the exported packages yet.

## 2026-05-25 20:56 UTC Current Activation-Surface Correction

The later manual UI probes and direct editor-script diagnostic supersede the `activation_required_current_session` conclusion above. Settings-level Python plus a loaded project is not enough to say the package/manual bridge can be activated in this local UEFN build.

Evidence:

- `.codexuefn/logs/uefn-manual-bridge-activation-20260525163005.json` and `.codexuefn/logs/uefn-outputlog-console-cycle-activation-20260525163238.json` record safe focused-window attempts to paste/run the bridge command; no bridge status file was produced.
- `.codexuefn/logs/uefn-tools-menu-20260525163639.png` shows UEFN's Tools menu exposing `Python > Enable Python` only, not the stock `Execute Python Script...` route.
- `.codexuefn/logs/uefn-output-log-open-20260525163110.png`, `.codexuefn/logs/uefn-compact-console-open-20260525163516.png`, and `.codexuefn/logs/uefn-scan-console-open-20260525163547.png` show the tested Output Log/console routes did not expose or run the bridge.
- `.codexuefn/reports/VerifyUefn-20260525204006-aef43ee03.json` ran the guarded full-editor `-ExecutePythonScript` diagnostic for 900 seconds. It wrote no wrapper status or verification report and recorded `new_or_changed_crash_dump_count=0`.

Current conclusion: the project is not using the wrong UE authoring/export runtime, and UEFN is not currently crash-looping. The wrong production gate is treating UEFN settings-level Python as a usable bridge runtime. Full package-load verification remains blocked until UEFN proves interpreter initialization, a real Python console/execute-script activation surface, a running HTTP bridge, a Python remote node, or another actual in-UEFN `load_asset` path.

Superseded operator guidance: do not treat this as a manual/package Python-console activation gate unless UEFN first exposes a real initialized Python console, execute-script surface, running HTTP bridge, Python remote node, or matching pending bridge report. Reflection remains useful partial UEFN-generated evidence for reflected classes, but it is not a substitute for package-load verification.

## 2026-05-25 21:06 UTC Post-Correction Verification

Fresh verification after the activation-surface correction confirms the CLI no longer reports a bridge-ready or activation-ready UEFN runtime from settings-level Python alone.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed.
- `.codexuefn/reports/UefnBridgeCommand-20260525210454-8625f4a60.json` reports `pythonActivationStatus=needs_open_uefn_editor`, `manualBridgeActivationStatus=not_available_no_running_editor`, `manualBridgeActivation.can_activate_in_current_editor=false`, `fullPackageLoadVerificationAvailable=false`, and `pythonRemoteExecutionSocketStatus=no_running_editor`.
- `.codexuefn/reports/UefnReadiness-20260525210535-a7135b1a9.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=needs_open_uefn_editor`, `runtime_available_now=false`, `manual_bridge_can_run_in_current_editor=false`, and `manual_bridge_can_activate_in_current_editor=false`.
- `.codexuefn/reports/BuildDocAudit-20260525210454-c30a305a0.json` keeps `completion_ready=false` with the two completion-blocking rows `uefn_project_ingestion_package_load` and `real_regression_smoke`, both now classified as `blocked_by_unproven_uefn_python_activation_surface`.
- `scripts/check-skill-contract.ps1` passed for all 20 required skill domains.

Current conclusion: this is not an active UEFN crash loop and not evidence that the UE-side export runtime is wrong. The remaining production blocker is narrower: UEFN package-load verification needs a real in-UEFN Python activation/runtime surface, and settings-level Python or a loaded UEFN project cannot be promoted to a pass.

## 2026-05-25 21:14 UTC Live UEFN Crash And Reflection Refresh

The current UEFN process check found `UnrealEditorFortnite-Win64-Shipping` PID `19816` running/responding, started at `2026-05-25 17:09:48 EDT`. The latest crash-status report remains top-level `attention` because historical UEFN crash dumps are real, but it does not show an active current-session crash loop.

Evidence:

- `.codexuefn/reports/CrashStatus-20260525211441-9ae47b3fd.json` reports `current_crash_loop_assessment.status=not_currently_crash_looping`, no UEFN crash dump newer than PID `19816`'s process start, and latest real UEFN crash `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Crashes\UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` at `2026-05-25T02:07:14.4510657Z` with `EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`.
- `.codexuefn/reports/UefnReadiness-20260525211124-aabe02446.json` reports `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, `manual_bridge_can_run_in_current_editor=false`, `manual_bridge_can_activate_in_current_editor=false`, no startup/init/Codex bridge marker, no HTTP listener, and no UEFN-owned Python remote-execution socket.
- `.codexuefn/reports/UefnBridgeCommand-20260525211201-f1f45cbfe.json` keeps the bridge commands and host files ready, but reports `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, and `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`.
- `.codexuefn/reports/VerifyUefn-20260525211232-fc1798d9c.json` passed `--runtime reflection` for `/Game/CodexAutomationImportRegression/FbxImportSettings_20260524193425/Static/BlenderCube` using current-session UEFN-generated `Assets.digest.verse` and `VerseSnapshot` evidence plus matching host SHA-256/size for the staged `.uasset`.
- `.codexuefn/reports/VerifyUefn-20260525211255-f24dc911d.json` failed full `--runtime auto` verification with `uefn.pending_python_interpreter_not_initialized` after host preflight matched the same staged static mesh file.

Current conclusion: yes, historical UEFN crashes happened repeatedly and remain visible. No, the current live UEFN process is not presently crash-looping by process/crash-dump evidence. The active BuildDoc blocker remains full UEFN package-load verification through a real initialized in-UEFN Python bridge or equivalent `load_asset` runtime, not UE-side export and not the current crash state.

## 2026-05-25 21:24 UTC Exported-Surface Reflection Coverage

`verify-uefn` now accepts repeated `--packet` values and the verification-only selector `--packet all-exported`. The selector aggregates successful exported packets in execution order, uses the latest current destination record when duplicate package files appear, and keeps approval/export packet selection unchanged.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the verifier change.
- `.codexuefn/reports/VerifyUefn-20260525212410-602c25ecc.json` was produced by `verify-uefn --packet all-exported --runtime reflection`.
- The report records `packet_count=40`, 67 package checks, current-session UEFN reflection output, 46 passed package checks, and 21 failed package checks.
- `type_mapping_summary` records 50 known reflected type entries, 16 known classes that current UEFN Verse reflection does not expose, one missing asset-class metadata row, and 21 packages still requiring full package-load verification.
- The fail-closed rows include ControlRigBlueprint, Skeleton, SoundAttenuation, SoundConcurrency, MaterialFunction, unproven Widget reflection, and a legacy skeleton dependency without class metadata.

Current conclusion: this improves coverage over the exported asset surface and gives a current-session UEFN-generated answer for every successful exported packet the verifier can map. It still does not complete UEFN ingestion, because Verse reflection is not a full package-load API and does not expose every relevant package class. Full completion still requires an initialized in-UEFN `load_asset` bridge or another real package-load path.

## 2026-05-25 21:32 UTC All-Exported Reflection Smoke

`scripts/run-real-smoke.ps1` now includes `-OnlyUefnReflectionAllExported`. The gate runs `verify-uefn --packet all-exported --runtime reflection`, accepts either a passing or failing verifier exit code only when it matches report status, and asserts the report keeps `unknown_is_pass=false`, has current-session UEFN-generated reflection output, checks exported packet files, preserves host runtime diagnostics, and fails only through explicit `uefn.reflection_*` or `uefn.host_preflight_*` issue codes.

Evidence:

- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReflectionAllExported` passed.
- `.codexuefn/reports/VerifyUefn-20260525213513-ae2f57ae4.json` records `status=failed`, `runtime=uefn_generated_verse_asset_reflection`, `packet_count=40`, 67 package checks, 46 passed package checks, 21 failed package checks, and `reflection_output_generated_for_current_session=true`.
- The same report records per-file host preflight status under `file_checks` plus summary counts under `bridge.host_file_preflight`: 67 checked files, 32 passed file checks, 35 failed file checks, and issue-code counts for 34 missing expected hashes, 11 missing files, and 2 paths outside the configured UEFN Content root.
- The same report records explicit issue-code counts: 34 `uefn.host_preflight_expected_hash_missing`, 11 `uefn.host_preflight_file_missing`, 2 `uefn.host_preflight_path_outside_content`, 16 `uefn.reflection_asset_class_not_exposed`, 4 `uefn.reflection_asset_missing`, and 1 `uefn.reflection_asset_class_missing`.
- `.codexuefn/reports/RealSmokeCrashAudit-20260525173457.json` records `status=passed`, context `uefn_all_exported_reflection_gate_completed`, baseline/current crash dump counts both 30, and zero new or changed crash dump directories.

Current conclusion: this is a real UEFN-backed regression smoke for broad exported-surface visibility and fail-closed classification. It is intentionally not a completion pass because the verifier still exposes historical host-preflight failures and current UEFN reflection limits; full BuildDoc completion still requires a real initialized in-UEFN package-load runtime.

## 2026-05-25 21:41 UTC Current-Content Reflection Selector

`verify-uefn` now supports `--packet all-exported-current-content` for verification-only current-target audits. It resolves the same successful export history as `all-exported`, but filters package files to destinations that currently exist under the configured UEFN Content directory. The request/report keep selection accounting so historical/outside/missing rows are visible instead of silently ignored.

Evidence:

- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReflectionCurrentContent` passed.
- `.codexuefn/reports/VerifyUefn-20260525214116-34392a6de.json` records `packet_selection.mode=all_exported_current_uefn_content_files`, 100 candidate package-file rows, 56 selected current UEFN Content files, 19 skipped rows, and 25 deduplicated or superseded rows.
- The skipped rows are explicit: 13 `destination_missing_from_configured_uefn_content` and 6 `destination_outside_configured_uefn_content`.
- The report checked 56 current files, passed 32 host preflight rows, failed 24 host preflight rows for missing legacy expected hashes, checked 56 packages against current-session UEFN Verse reflection, reflected 43 packages, and failed 13 package reflection checks.
- No current-content file check points outside UEFN Content or to a missing file. The remaining top-level issue codes are 24 `uefn.host_preflight_expected_hash_missing`, 12 `uefn.reflection_asset_class_not_exposed`, and 1 `uefn.reflection_asset_class_missing`.
- `.codexuefn/reports/RealSmokeCrashAudit-20260525174058.json` records `status=passed`, context `uefn_current_content_reflection_gate_completed`, baseline/current crash dump counts both 30, and zero new or changed crash dump directories.

Current conclusion: this selector gives a cleaner answer for the configured UEFN project's current content surface without weakening the historical `all-exported` audit. It still does not complete BuildDoc ingestion because legacy rows need hash-backed export evidence and several current package classes still need a real in-UEFN `load_asset` runtime.

## 2026-05-25 21:46 UTC Current Hash-Backed Reflection Selector

`verify-uefn` now supports `--packet all-exported-current-hash-backed` for verification-only current-target audits that require post-export hash evidence. It resolves the same successful export history as `all-exported`, filters to package files that currently exist under the configured UEFN Content directory, and further requires expected destination SHA-256 plus size evidence before selecting a file. Skipped rows remain visible in `packet_selection`.

Evidence:

- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReflectionCurrentHashBacked` passed.
- `.codexuefn/reports/VerifyUefn-20260525214658-193cf6f3d.json` records `packet_selection.mode=all_exported_current_hash_backed_uefn_content_files`, 100 candidate package-file rows, 32 selected current hash-backed files, and 68 skipped rows.
- The skipped rows include 67 rows missing expected destination SHA-256/size evidence. This keeps legacy evidence gaps explicit instead of converting them into selected-file host preflight failures.
- The report checked 32 selected files and all 32 host preflight rows passed with matching current SHA-256 and size. It checked 32 packages against current-session UEFN Verse reflection, reflected 20 packages, and failed closed on 12 packages with `uefn.reflection_asset_class_not_exposed`.
- `.codexuefn/reports/RealSmokeCrashAudit-20260525174641.json` records `status=passed`, context `uefn_current_hash_backed_reflection_gate_completed`, baseline/current crash dump counts both 30, and zero new or changed crash dump directories.

Current conclusion: this selector gives the strongest current UEFN Content reflection subset available without the full Python bridge: selected files are current, inside the configured target, and backed by post-export hash/size evidence. It remains partial because UEFN Verse reflection cannot prove package load for every migrated class.

## 2026-05-25 22:04 UTC Activation Blocker Classification

The latest UEFN readiness path now answers the runtime question directly. The UE-side authoring/export runtime is not the wrong runtime for the project; UE commandlets and the live UE editor remain the correct places to create, validate, approve, migrate, and roll back `.uasset` packages. The wrong runtime is treating a fresh/direct UEFN script launch, command-line Python flags, settings-level Python, UdpMessaging, or Verse reflection as a production package-load verifier.

Additional open-source research found `undergroundrap/UEFN-TOOLBELT`, another UEFN Python/tooling project that uses project `Content/Python`, `init_unreal.py`, launcher/dashboard commands, and in-editor Python activation. Together with `quangdang46/uefn-verse-mcp`, `runreal/unreal-mcp`, `nils-soderman/unreal-remote-execution`, and `appleweed/UnrealMCPBridge`, the pattern is consistent: working projects run inside a live initialized editor Python/bridge surface. None of the inspected projects proves that UEFN settings-level Python alone can load packages.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the classifier change.
- `.codexuefn/reports/UefnReadiness-20260525220405-be617cc1e.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, and `packageLoadVerificationReadiness.runtime_available_now=false`.
- The same report records `pythonActivationSurface.activation_blocker_classification.status=settings_level_python_without_interpreter_initialization`, `runtime_mode_others_use=live_loaded_editor_python_bridge`, and `ue_authoring_export_runtime_is_wrong=false`.
- The classifier keeps `settings_level_python_is_sufficient=false`, `udp_messaging_is_sufficient=false`, `command_line_python_flags_are_sufficient=false`, and `reflection_is_full_package_load_proof=false`.
- Missing runtime evidence is explicit: `python_interpreter_initialized`, `startup_scripts_runner_logged`, `init_unreal_logged`, `codex_bridge_marker`, `manual_or_package_bridge_command_observed`, `http_bridge_listener`, and `uefn_owned_python_remote_execution_socket`.
- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed and now asserts those classifier fields. The smoke also produced `.codexuefn/reports/VerifyUefnPendingStatus-20260525220528-1810dc992.json` and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260525180224.json`.

Current conclusion: the current UEFN process is not failing because UE exported assets with the wrong runtime. It is failing the full ingestion gate because the live UEFN session has only settings-level Python evidence and has not initialized a Python bridge that can execute `load_asset` checks. The correct next proof remains a real in-UEFN HTTP/package/manual/remote bridge result, or an equivalent UEFN-owned package-load runtime.

## 2026-05-25 22:23 UTC Toolbelt Loader Parity and Restart Gate

The generated UEFN `Content/Python/init_unreal.py` now includes the open-source Toolbelt-style package discovery loop: it scans `Content/Python` subdirectories with `__init__.py`, imports packages, and calls `register()` when present. The Codex verifier package is intentionally skipped by that generic loop and bootstrapped explicitly afterward so its final bridge status/pending-verifier events are not overwritten by a loader summary.

The readiness report also carries `cold_boot_activation_evidence`. That field separates two different cases:

- stale session: UEFN started before the latest generated bridge/init files and must be reopened before startup behavior can be judged;
- cold boot with missing Python startup: UEFN started after the bridge/init files, but still produced no interpreter, `init_unreal.py`, bridge, HTTP listener, or Python remote-execution evidence.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding the loader and cold-boot evidence.
- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after the wrapper was given enough time to finish.
- `.codexuefn/reports/PrepareUefnBridge-20260525222011-4e666f4f8.json` regenerated the bridge files.
- `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\Python\init_unreal.py` now contains `_codex_load_registered_packages(...)`, skips `codex_uefn_verify` as `reserved_for_explicit_codex_bootstrap`, then starts the HTTP bridge and calls `codex_uefn_verify_bridge.bootstrap("init_unreal")`.
- `.codexuefn/reports/UefnReadiness-20260525222139-324906b0b.json` reports `status=failed`, `hostPreflightStatus=failed`, issue `uefn.readiness_requires_editor_restart`, `restart_required_for_running_processes=true`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, and classifier `settings_level_python_without_interpreter_initialization`.
- In that report, UEFN PID `19816` started at `2026-05-25T21:09:48.4468866Z`, while the regenerated `init_unreal.py` was written at `2026-05-25T22:16:38.0643802Z`; therefore the current session is correctly classified as stale for startup testing, not as a fresh proof that the new loader failed.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525222302-a080871c1.json` reports `wait.outcome=blocked_restart_required` and keeps pending package-load verification failed closed.
- `.codexuefn/reports/RealSmokeCrashAudit-20260525182003.json` reports `status=passed`, baseline/current crash dump counts both 30, and zero new or changed crash dump directories.
- `.codexuefn/reports/BuildDocAudit-20260525222503-1d76fed2e.json` still reports `completion_ready=false`, 14 passed rows, 3 passed-with-limits rows, and 2 completion blockers: UEFN package-load ingestion and the smoke gate that depends on it.

Current conclusion: the Toolbelt loader pattern has been applied to the generated bridge, but the already-running UEFN process must be reopened before startup execution of that new `init_unreal.py` can be judged. The latest smoke did not produce a new crash; it produced the expected restart-required non-pass.

## 2026-05-25 22:37 UTC Parsed UI Probe Evidence

`pythonActivationSurface` now parses the safe UI activation probe JSON files instead of only listing their paths. This keeps the activation-surface blocker concrete in readiness, bridge-command, and BuildDoc audit reports.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the report-shape change.
- `.codexuefn/reports/UefnReadiness-20260525223635-a82391952.json` reports `status=failed`, `hostPreflightStatus=failed`, `packageLoadVerificationReadiness.status=blocked_by_host_preflight`, and `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`.
- The same readiness report records `pythonActivationSurface.manual_ui_probe_evidence.status=command_sent_no_bridge_status_editor_responding`, `json_probe_count=2`, `command_sent_probe_count=2`, `no_bridge_status_while_editor_responding_count=2`, `bridge_status_observed=false`, `http_status_observed=false`, and `new_crash_observed=false`.
- The latest parsed probe is `.codexuefn/logs/uefn-outputlog-console-cycle-activation-20260525163238.json`; it sent `py "C:/Users/user/Documents/Fortnite Projects/UEFN_Test_Here/Content/Python/codex_uefn_verify_manual.py"`, kept the UEFN process alive/responding through 30 polls, and observed no bridge or HTTP status file.
- `.codexuefn/reports/UefnBridgeCommand-20260525223710-b710c58cc.json` carries the same parsed activation evidence while reporting `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, and `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`.
- `.codexuefn/reports/CrashStatus-20260525223710-c292164f3.json` remains `attention` for historical crash dumps, but reports current UEFN PID `19816` running/responding and `current_crash_loop_assessment.status=not_currently_crash_looping`; no UEFN crash dump is newer than the current process start.
- `.codexuefn/reports/BuildDocAudit-20260525223710-4559ca721.json` still reports `completion_ready=false`, with completion blockers only for `uefn_project_ingestion_package_load` and `real_regression_smoke`.

Current conclusion: the current local failure is not an active crash loop and not a UE-side export/runtime mismatch. It is a missing UEFN Python package-load activation proof: settings-level Python is present, but no interpreter initialization, bridge marker, HTTP listener, Python remote node, or completed pending/manual `load_asset` result exists.

Follow-up focused smoke:

- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after the parsed probe report change.
- The smoke produced `.codexuefn/reports/UefnReadiness-20260525224041-4aafc0311.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525224204-7cdb7cf1a.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260525183901.json`.
- The readiness report remains non-passing with `hostPreflightStatus=failed`, `packageLoadVerificationReadiness.status=blocked_by_host_preflight`, `runtimeDiagnostics.restart_required_for_running_processes=true`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, and `manual_ui_probe_evidence.status=command_sent_no_bridge_status_editor_responding`.
- The crash audit reports `status=passed`, context `uefn_readiness_gate_completed`, baseline/current crash dump counts both `30`, and zero new or changed crash dump directories.
- `.codexuefn/reports/BuildDocAudit-20260525224338-e93109f25.json` still reports `completion_ready=false`, 14 passed rows, 3 passed-with-limits rows, and the same 2 completion-blocking rows.

## 2026-05-25 22:53 UTC Settings-Only Bridge Guidance Hardening

The readiness, pending-status, and auto verifier paths now avoid presenting manual/package bridge commands as runnable when UEFN only proves settings-level Python. In this state, the reports require a reopen/recheck first when the running editor predates generated bridge files, and they warn not to run bridge commands unless the report proves interpreter initialization, an HTTP bridge, a Python remote node, or another real in-editor activation surface.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the guidance hardening.
- `.codexuefn/reports/UefnReadiness-20260525225140-b5e4c33ea.json` reports `status=failed`, `hostPreflightStatus=failed`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, and `activation_blocker_classification.status=settings_level_python_without_interpreter_initialization`.
- The same readiness report lists next actions that require reopening/rerunning readiness and explicitly say not to run bridge commands unless the next report proves interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525225210-5dcb56c06.json` reports `bridge.python_activation_surface.status=python_enabled_interpreter_not_initialized` and now uses the same fail-closed next-action wording instead of stale manual/package bridge instructions.
- `.codexuefn/reports/VerifyUefn-20260525225308-d88e072d0.json` fails with issues `uefn.pending_python_interpreter_not_initialized` and `uefn.running_editor_precedes_bridge_config`; `bridge.reason=auto_running_uefn_precedes_startup_remote_config_pending_python_interpreter_not_initialized`, replacing the older ambiguous `pending_manual_bridge` wording for this settings-only state.
- `.codexuefn/reports/CrashStatus-20260525225353-f189cba4f.json` remains `attention` for historical UEFN crash dumps but reports current PID `19816` running/responding, no crash dump newer than process start, and `current_crash_loop_assessment.status=not_currently_crash_looping`.
- `.codexuefn/reports/BuildDocAudit-20260525225358-be048ff5e.json` still reports `completion_ready=false`, 14 passed rows, 3 passed-with-limits rows, and the same 2 completion blockers: UEFN package-load ingestion and the smoke gate that depends on it.

Current conclusion: the current UEFN failure is still a real package-load verification blocker, but the CLI now describes it more accurately. This is not an active crash loop and not evidence that UE-side export uses the wrong runtime; it is a missing initialized UEFN Python activation surface for the verification-only package-load bridge.

Follow-up focused smoke:

- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after the guidance hardening.
- The smoke produced `.codexuefn/reports/UefnReadiness-20260525230038-2364113b4.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525230202-6f389f2be.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260525185842.json`.
- The readiness report remains non-passing with `hostPreflightStatus=failed`, `packageLoadVerificationReadiness.status=blocked_by_host_preflight`, `packageLoadVerificationReadiness.runtime_available_now=false`, and `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`.
- Readiness next actions still say not to run bridge commands unless a later report proves interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.
- The pending-status report remains failed with `bridge.python_activation_surface.status=python_enabled_interpreter_not_initialized` and the same fail-closed command guidance.
- The crash audit reports `status=passed`, context `uefn_readiness_gate_completed`, baseline/current real crash dump counts both `30`, and no new or changed real crash dump directories.

## 2026-05-25 23:15 UTC Fresh Reopen and Prepare Guidance Correction

UEFN was closed through the normal window path and exited cleanly in six seconds. `prepare-uefn-bridge` then ran with no active UEFN editor, and the configured project was relaunched with `-messaging -EnablePython -ForceEnablePython` as PID `19960`. The fresh session reached the normal UEFN window state and responded, but it still did not initialize the UEFN Python interpreter or run `init_unreal.py`.

`prepare-uefn-bridge` also now reports the same fail-closed activation guidance as readiness. It no longer prints the stale instruction to run package/manual/HTTP bridge commands merely because UEFN is already running.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the prepare guidance correction.
- `.codexuefn/reports/PrepareUefnBridge-20260525231236-a45379689.json` reports `pythonActivationStatus=python_enabled_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`, and `pythonRemoteExecutionSocketBoundByUefn=false`.
- The same prepare report now lists next actions that forbid package/manual/HTTP bridge commands until `uefn-readiness` proves interpreter initialization, a running HTTP bridge, a Python remote node, or another real in-editor activation surface.
- `.codexuefn/reports/UefnReadiness-20260525231404-68ae70403.json` reports `status=attention`, `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, and `runtime_available_now=false`.
- That readiness report records `cold_boot_activation_evidence.status=cold_boot_without_python_init_or_init_unreal_execution`, `cold_boot_after_generated_bridge_files=true`, and `init_unreal_not_executed_after_cold_boot=true`. PID `19960` started after the generated bridge files, so this is no longer a stale-editor reload explanation.
- Missing runtime evidence remains explicit: `python_interpreter_initialized`, `startup_scripts_runner_logged`, `init_unreal_logged`, `codex_bridge_marker`, `manual_or_package_bridge_command_observed`, `http_bridge_listener`, and `uefn_owned_python_remote_execution_socket`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260525231527-865b08c57.json` fails with `bridge.python_activation_surface.status=python_enabled_interpreter_not_initialized` and the same fail-closed guidance.
- `.codexuefn/reports/CrashStatus-20260525231201-26f85895e.json` remains `attention` for historical crash dumps but reports the current UEFN session running/responding, no UEFN crash dump newer than process start, and `not_currently_crash_looping`.
- `.codexuefn/reports/RealSmokeCrashAudit-20260525191225.json` reports `status=passed`, context `uefn_readiness_gate_completed`, baseline/current real crash dump counts both `30`, and zero new or changed real crash dump directories.

Current conclusion: the live issue is not a current UEFN crash loop. It is a proven fresh-session UEFN Python activation failure: the editor starts after the bridge files, loads the project, logs settings-level Python, but does not initialize the interpreter, run startup scripts, expose a Python remote node, or start the verification HTTP/package bridge.

## Latest HTTP Bridge Queue/Backpressure Parity

Follow-up inspection of `quangdang46/uefn-verse-mcp` found two concrete runtime hardening gaps in the local HTTP bridge: the open-source bridge caps pending command backlog, drains one command per editor tick by default, rejects saturated queues instead of accepting unbounded concurrent work, and queues Unreal API work from `register_slate_post_tick_callback`. The local bridge now applies those parts of the pattern.

Implemented behavior:

- `Content/Python/codex_uefn_verify_http_bridge.py` defines `CODEX_UEFN_HTTP_TICK_BATCH_LIMIT` and `CODEX_UEFN_HTTP_MAX_QUEUE_DEPTH` environment knobs.
- Its tick registration now prefers `register_slate_post_tick_callback`, then falls back to `register_slate_pre_tick_callback`, then `register_ticker_callback`.
- The default tick batch is one verification job per Slate tick.
- Bridge status reports `queue_depth`, `active_job_count`, `effective_queue_depth`, `max_queue_depth`, `tick_batch_limit`, and `backpressure_policy`.
- The HTTP verifier returns status 503 with code `uefn.http_bridge_queue_saturated` when active plus queued jobs reaches the configured queue limit.
- This is verification-only bridge hardening. It does not change the UE commandlet/live-editor authoring/export runtime and does not bypass the need for UEFN to initialize Python.

Evidence:

- Release build passed after the queue/backpressure change, and again after the post-tick preference refresh.
- `.codexuefn/reports/UefnBridgeCommand-20260526015354-f1fec2347.json` regenerated the installed bridge and syntax-checked `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\Python\codex_uefn_verify_http_bridge.py`.
- The installed bridge contains `TICK_BATCH_LIMIT`, `MAX_QUEUE_DEPTH`, `uefn.http_bridge_queue_saturated`, and the new status fields.
- `.codexuefn/reports/UefnBridgeCommand-20260526041401-07129c918.json` regenerated the installed bridge after the post-tick preference refresh; local inspection confirmed `register_slate_post_tick_callback` is now tried before pre-tick.
- `.codexuefn/reports/UefnReadiness-20260526015443-f6a779a30.json` correctly remains failed with `hostPreflightStatus=failed`, `packageLoadVerificationReadiness.status=blocked_by_host_preflight`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, `activation_blocker_classification.status=settings_level_python_without_interpreter_initialization`, and `httpBridgeRuntimeState.state=not_running` because the live UEFN process predates the regenerated bridge and no HTTP listener is running.
- `.codexuefn/reports/VerifyUefn-20260526015545-268843a7a.json` fails closed with `uefn.http_bridge_not_running` and `uefn.running_editor_precedes_bridge_config`.
- `.codexuefn/reports/CrashStatus-20260526015525-efcfa4904.json` remains top-level `attention` because historical crashes exist, but reports the current UEFN session as running/responding with no newer crash dump than the running process start.
- `.codexuefn/reports/BuildDocAudit-20260526015620-c384cb465.json` keeps the same two completion-blocking rows: full UEFN package-load ingestion and the real smoke gate that depends on it.
- Focused readiness smoke passed after the change: `.codexuefn/reports/PrepareUefnBridge-20260526015831-b2c9d9db6.json`, `.codexuefn/reports/UefnPythonMode-20260526015955-3109aacfa.json`, `.codexuefn/reports/UefnPythonMode-20260526015957-b8a00323a.json`, `.codexuefn/reports/UefnPythonMode-20260526015959-38721f1cd.json`, `.codexuefn/reports/UefnReadiness-20260526020000-668d40cbe.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526020124-a7f188239.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260525215821.json`.

Current conclusion: working open-source projects are using a stricter version of the same live-editor bridge runtime, not a different headless UEFN runtime. This project now mirrors the post-tick dispatch plus queue/backpressure parts of that runtime. The remaining failure is still local UEFN Python activation: settings-level Python is present, but no interpreter initialization, HTTP listener, Python remote node, Codex bridge marker, or completed matching `load_asset` report exists.

## Latest Restrictive-Mode Save-Flag Experiment Result

The paired restrictive-mode save-flag diagnostic has now been tested safely. It did not unlock UEFN Python package-load verification in this install.

Evidence:

- `.codexuefn/reports/UefnPythonMode-20260526020804-269d8ad0e.json` first proved the paired `--set-restrictive-mode false --set-save-restrictive-mode true` path was still dry-run only while PID `19960` was running.
- After UEFN was closed normally, `.codexuefn/reports/UefnPythonMode-20260526023246-1d7019694.json` changed `bValkyrieRestrictiveMode=False` and `bSaveValkyrieRestrictiveMode=True` while preserving a backup at `.codexuefn/backups/uefn-python-mode/20260526023246-1d7019694/EditorPerProjectUserSettings.ini`.
- UEFN reopened as PID `2816` with `-messaging -EnablePython -ForceEnablePython`; `.codexuefn/reports/UefnPythonMode-20260526023338-2ef4d0a80.json` shows `bValkyrieRestrictiveMode=True` again while `bSaveValkyrieRestrictiveMode=True` remained set.
- The post-reopen report records `recentRestrictiveModeExperiment.status=requested_false_reverted_to_true_after_reopen`, `saveRestrictiveModeVariantTested=true`, and `untestedDurableRestrictiveModeVariant=false`.
- `.codexuefn/reports/UefnReadiness-20260526023338-6771c3ea3.json` still reports `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, no HTTP bridge, and no UEFN-owned Python remote-execution socket.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260526023339-536501be3.json` keeps the pending verifier failed closed with `uefn.pending_python_interpreter_not_initialized`.
- `.codexuefn/reports/CrashStatus-20260526023338-b19344873.json` reports historical crash backlog, but the current UEFN PID `2816` is running/responding and no real UEFN crash dump is newer than process start.

Current conclusion: the durable-save restrictive-mode variant is no longer an untested diagnostic. It was exercised through the guarded close/reopen flow and rejected as a reliable unlock because UEFN restored restrictive mode and still did not initialize a usable Python interpreter/bridge. BuildDoc ingestion still requires interpreter initialization plus a running HTTP/manual bridge, Python remote node, or completed matching `load_asset` report.

## 2026-05-26 00:16 UTC Current Hash-Backed Asset Registry Project-Session Gate

`verify-uefn --packet all-exported-current-hash-backed --runtime asset-registry` now reads the current-session UEFN generated Asset Registry cache as a supplemental verifier and requires current-session log evidence that the configured project was mounted and opened. It is intentionally scoped to scan/index visibility plus project-session evidence: a pass proves the package path is present in the current UEFN Asset Registry cache, the selected cache belongs to a session that opened `UEFN_Test_Here`, and either nearby cache metadata or the hash-backed target `.uasset` bytes expose the expected class. It does not claim Python `load_asset`, package execution, publishing, memory calculation, or moderation.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the verifier and smoke-gate changes.
- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnAssetRegistryCurrentHashBacked` passed.
- The smoke wrote `.codexuefn/reports/VerifyUefn-20260526001632-e78099197.json` and `.codexuefn/reports/RealSmokeCrashAudit-20260525201458.json`.
- The verifier report has `status=passed`, `runtime=uefn_generated_asset_registry_cache`, `unknown_is_pass=false`, and `packet_selection.mode=all_exported_current_hash_backed_uefn_content_files`.
- It selected 32 current hash-backed UEFN Content files and passed all 32 package checks with 0 failures and 0 issues.
- The selected current-session Asset Registry cache is `C:\Users\user\AppData\Local\UnrealEditorFortnite\Intermediate\CachedAssetRegistry_0.bin`; the report records current-session cache generation, UEFN project identity evidence, project mount/open evidence, and live editor log evidence for cache write/gather/load/uncontrolled discovery.
- Project-session evidence includes `project_mount_logged=true`, `project_open_success_logged=true`, `verse_asset_reflection_logged=true`, `verse_assets_type_generation_logged=true`, `verse_assets_generated_types_logged=true`, `native_fort_validator_load_registered=true`, and 6 native validator registrations.
- Class evidence split: 29 checks matched near-cache Asset Registry class metadata; 3 `MaterialInstanceConstant` checks used the hash-backed target package bytes as stricter fallback class metadata.
- The checked classes are `ControlRigBlueprint`, `MaterialFunction`, `MaterialInstanceConstant`, `SkeletalMesh`, `Skeleton`, `SoundAttenuation`, `SoundConcurrency`, `SoundWave`, `StaticMesh`, and `WidgetBlueprint`.
- The crash audit stayed at 30 real crash dump directories before and after the gate and recorded no new or changed real UE/UEFN crash dump directory.

Current conclusion: this closes a useful UEFN-generated visibility and project-session evidence gap for the current exported hash-backed package set, and it does so without converting unknowns into passes. It still does not close the BuildDoc package-load ingestion row because UEFN Python has not provided a real `load_asset` bridge result.

## 2026-05-26 00:37 UTC Operator Activation Mode Guidance

The bridge/readiness commands now emit an explicit `operatorActivationGuidance` object so operator actions distinguish Python-console input mode from the default Cmd/UE console mode. This closes a documentation and reporting gap from earlier UI probes: a `py "..."` paste into the default compact console is Cmd-mode evidence and is not proof that a Python-mode Output Log command failed.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the operator-guidance wording refinements.
- `.codexuefn/reports/UefnBridgeCommand-20260526004644-e71bc4782.json` reports `operatorActivationGuidance` with `python_console_input_mode_required=true`, `settings_level_python_is_sufficient=false`, `visible_output_log_is_sufficient=false`, and `cmd_console_input_mode` guidance that only `*UnrealConsoleCommand` values belong in the default Cmd/UE console.
- The same report keeps `pythonActivationStatus=python_enabled_interpreter_not_initialized`, `manualBridgeActivationStatus=not_proven_python_interpreter_not_initialized`, `fullPackageLoadVerificationAvailable=false`, and `pythonRemoteExecutionSocketStatus=not_bound_by_uefn`.
- `.codexuefn/reports/UefnReadiness-20260526004505-4bcbae707.json` keeps host preflight passed but package-load runtime unavailable with `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`.
- `scripts/check-skill-contract.ps1` passed after the documentation/skill updates, and `.codexuefn/reports/BuildDocAudit-20260526005812-9c4647864.json` keeps `completion_ready=false` with the same two completion-blocking rows.
- UEFN PID `19960` is running/responding, but the live evidence still has no Python interpreter initialization, `init_unreal.py` execution, Codex bridge marker, HTTP listener, UEFN-owned Python remote-execution socket, or completed pending bridge result.

Current conclusion: this improves the operator-facing bridge instructions and makes prior Cmd-mode UI probes easier to interpret. It is not a package-load pass; the UEFN ingestion blocker remains a missing real in-UEFN Python runtime surface.

## 2026-05-26 00:55 UTC Operator Guidance Smoke Assertion

`scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` now asserts the `operatorActivationGuidance` contract in addition to the package-load runtime gate. The focused smoke passed after adding that assertion.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260526005359-4d8499d66.json` reports `status=attention`, `hostPreflightStatus=passed`, `operatorActivationGuidance.python_console_input_mode_required=true`, `settings_level_python_is_sufficient=false`, `visible_output_log_is_sufficient=false`, and `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260526005522-03e2a330e.json` remains failed because no matching in-UEFN bridge report completed.
- `.codexuefn/reports/RealSmokeCrashAudit-20260525205223.json` passed after the smoke and recorded no new or changed real UE/UEFN crash dump directory.
- `.codexuefn/reports/BuildDocAudit-20260526005812-9c4647864.json` was refreshed after the smoke and keeps the project non-complete only on UEFN package-load ingestion and the full smoke gate that depends on it.

Current conclusion: the report guidance is now covered by a real readiness smoke and still fails closed for UEFN package-load verification until UEFN proves an initialized Python runtime or equivalent package-load surface.

## 2026-05-26 01:31 UTC Minimal Python Activation Probe

The bridge generator now writes a narrow activation probe at `Content/Python/codex_uefn_python_probe.py`. The probe writes `Content/Python/codex_uefn_python_probe_status.json` only if UEFN actually executes the script. It records Python process details, `sys.path`, optional `unreal` module import success, and safe `unreal.Paths` values. It is deliberately marked `is_full_package_load_verification=false`; it cannot prove exported package ingestion, target package loads, publishing, moderation, or memory calculation.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding the probe wiring.
- `.codexuefn/reports/UefnBridgeCommand-20260526013052-2e1f56767.json` reports `status=passed`, writes `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\Python\codex_uefn_python_probe.py`, and reports both `pythonActivationProbePythonConsoleCommand` and `pythonActivationProbeUnrealConsoleCommand`.
- The same bridge-command report passed UEFN-bundled syntax checks for `startup_bridge_module`, `startup_script`, `startup_init_unreal`, `package_bridge_init`, `python_activation_probe_script`, `manual_bridge_script`, and `http_verification_bridge_script`.
- `.codexuefn/reports/UefnReadiness-20260526013121-2896be399.json` reports `status=failed`, `hostPreflightStatus=failed`, and `packageLoadVerificationReadiness.status=blocked_by_host_preflight` because the current UEFN PID `19960` started before the regenerated startup/init/probe files.
- The readiness report keeps `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, `packageLoadVerificationReadiness.runtime_available_now=false`, no full package-load bridge, no HTTP bridge, and no `codex_uefn_python_probe_status.json`.
- A live process check after the report found UEFN PID `19960` and `CrashReportClientEditor.exe` both started `2026-05-25 19:08:26 -04:00` and responding; the latest real UEFN crash folder remains `UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-24 22:07:14 -04:00`. The current `UnrealEditorFortnite.log` tail has normal EOS status lines and no fresh fatal/assert/unhandled-exception marker.
- `.codexuefn/reports/CrashStatus-20260526013621-ada48c52c.json` reports `status=attention` for the historical crash backlog, but `current_session` says UEFN is running/responding and `current_crash_loop_assessment.status=not_currently_crash_looping`.
- `.codexuefn/reports/BuildDocAudit-20260526013615-c1d7a8c23.json` remains `attention` with `completion_ready=false`; the two completion-blocking rows are still `uefn_project_ingestion_package_load` and `real_regression_smoke`.

Current conclusion: this closes a diagnostic ambiguity, not the BuildDoc ingestion blocker. If a future report observes a current-session probe status, the next gate is to start the package/HTTP/manual bridge from that same proven Python surface and run `verify-uefn --runtime http-bridge` or wait for a matching pending report. If the probe status remains missing, command input has not reached UEFN Python or the wrong console/input mode is being used.

## 2026-05-26 02:20 UTC Verse Message Server Classification

`uefn-readiness` now identifies UEFN's Verse live-edit message server and keeps it separate from Python activation and package-load verification. This closes another false-positive path: a live UEFN TCP listener can prove the editor session is alive and handling Verse live-edit messages, but it is not the missing Python bridge.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after the diagnostic was added.
- `.codexuefn/reports/UefnReadiness-20260526022027-2f9d47c7e.json` reports `verseMessageServer.status=verse_message_server_active`, `classification=uefn_verse_live_edit_message_server`, `logged_ports=[1962]`, `matching_endpoint_count=1`, and `identified_probe_count=1`.
- The same report shows UEFN PID `19960` owns `127.0.0.1:1962`, and the raw TCP probe observed Content-Length framed JSON commands `updateBuildState` and `canPushVerseChanges`.
- The diagnostic explicitly records `python_activation_surface=false`, `package_load_verification_runtime=false`, `proves_live_uefn_session=true`, and `proves_package_load_ingestion=false`.
- The editor log evidence now says UEFN has settings-level Python, UdpMessaging, and the Verse message server active, but no Python interpreter initialization, startup runner, Codex bridge marker, or Python remote-execution log entry.
- `.codexuefn/reports/CrashStatus-20260526022159-d4a4901c7.json` remains `attention` for historical real crash dumps, but reports the current UEFN session running/responding with no UEFN crash dump newer than the process start.

Current conclusion: no, the current live UEFN session is not crash-looping by process and crash-dump evidence. Yes, the historical crash record is real. The newly identified Verse message server is useful live-session evidence, but it does not solve package-load ingestion; the remaining blocker is still a real initialized in-UEFN Python bridge, Python remote node, HTTP verifier, completed pending bridge report, or other actual `load_asset` runtime.

## 2026-05-26 03:06 UTC Current Crash and Asset Registry Refresh

The latest local evidence keeps the same split: historical UEFN crashes are real, but the current editor process is not crash-looping. The remaining BuildDoc blocker is still the missing initialized UEFN Python/package-load bridge.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260526030342-6ec525845.json` reports `status=attention`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, and `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`.
- `.codexuefn/reports/VerifyUefn-20260526030403-fd9741d3f.json` passed the safe current hash-backed Asset Registry verifier with `runtime=uefn_generated_asset_registry_cache`, 32 file checks, and 0 issues.
- `.codexuefn/reports/BuildDocAudit-20260526031045-d7f8221d2.json` remains non-complete: 19 requirements, 14 passed, 3 passed with documented limits, 2 completion-blocking rows, 0 missing-evidence rows.
- `.codexuefn/reports/CrashStatus-20260526030600-eb60ce8b9.json` reports historical crash `attention`, latest real crash `2026-05-25T02:07:14.4510657Z`, current UEFN running/responding, and `current_crash_loop_assessment.status=not_currently_crash_looping`.

Current conclusion: UEFN has crashed in the historical record, so the user's concern is valid. The current failing gate is not an active crash loop; it is that UEFN has settings-level Python but no proven interpreter initialization, HTTP bridge, Python remote node, or completed `load_asset` bridge report.

## 2026-05-26 03:39 UTC Current Pending Bridge and Crash-Loop Refresh

The latest non-invasive checks keep the same conclusion: UEFN has real historical crash dumps, but the current editor process is not crash-looping. The pending verification bridge has still not executed inside UEFN Python.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260526033816-49fe3af18.json` reports `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, no activation-probe status file, no HTTP bridge status/listener, and `python_remote_execution_socket_status=not_bound_by_uefn`.
- The same readiness report carries parsed manual UI evidence `command_sent_no_bridge_status_editor_responding` and cold-boot evidence `cold_boot_without_python_init_or_init_unreal_execution`.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260526033847-587c95a1e.json` reports `pending.status=queued`, `wait.outcome=timeout`, `manual_bridge_activation.status=not_proven_python_interpreter_not_initialized`, and issue codes `uefn.pending_startup_verification_not_completed` plus `uefn.pending_python_interpreter_not_initialized`.
- `.codexuefn/reports/CrashStatus-20260526033930-5a23706d7.json` reports the latest real UEFN crash as the historical `2026-05-25T02:07:14.4510657Z` access violation, while the current UEFN session is running/responding with no crash dump newer than process start and `current_crash_loop_assessment.status=not_currently_crash_looping`.
- `.codexuefn/reports/BuildDocAudit-20260526033951-00eb84988.json` remains non-complete with the same completion-blocking rows: `uefn_project_ingestion_package_load` and `real_regression_smoke`.

Current conclusion: repeating the same UI paste path is not useful without a new Python-mode surface because the previous route already produced no bridge/probe status while keeping UEFN alive. The next valid completion evidence must be a current-session activation probe followed by HTTP/manual bridge startup, an advertised UEFN Python remote node, a running HTTP bridge, or a completed matching pending bridge report.

## 2026-05-26 04:34 UTC Lifecycle Cvar Diagnostic and Crash-Loop Refresh

The current UEFN process is still not crash-looping, but it is also still not initializing Python. The new guarded lifecycle-cvar diagnostic gives a reversible way to test whether UEFN's logged `Engine.Python.IsPythonLifeCycleDynamic:1` is the remaining Python startup gate, without editing live config while the editor is open.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after extending `uefn-python-mode`.
- `.codexuefn/reports/UefnPythonMode-20260526043328-8b6177092.json` dry-ran `--set-lifecycle-dynamic false`; it made no changes, reported `pythonLifecycleDynamicConfigBefore.status=not_configured`, and listed the three engine-config targets that would receive `Engine.Python.IsPythonLifeCycleDynamic=0`.
- `.codexuefn/reports/UefnPythonMode-20260526043418-16feb3416.json` ran backup-only and captured `EditorPerProjectUserSettings.ini`, the target project `Config\DefaultEngine.ini`, UEFN user `Engine.ini`, and UEFN user `DefaultEngine.ini` under `.codexuefn/backups/uefn-python-mode/20260526043418-16feb3416`.
- `.codexuefn/reports/UefnPythonMode-20260526043449-08f49ff1e.json` dry-ran restore from that report and marked all four backed-up files as `would_restore`.
- `.codexuefn/reports/UefnPythonMode-20260526043429-4899d6a3f.json` attempted the real lifecycle-cvar write while PID `2816` was running; it failed safely with `status=blocked_running_editor`, issue `uefn.python_mode_running_editor_write_refused`, and `changed=false`.
- `.codexuefn/reports/UefnReadiness-20260526043339-1074d332f.json` reports `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `pythonActivationSurface.status=python_enabled_interpreter_not_initialized`, live-log `python_lifecycle_dynamic_config_logged=true`, tracked lifecycle config `status=not_configured`, and `python_interpreter_initialized=false`.
- `.codexuefn/reports/CrashStatus-20260526042936-795a5fd3b.json` keeps historical crash `attention`, latest real UEFN crash `2026-05-25T02:07:14.4510657Z`, current PID `2816` running/responding, and `current_crash_loop_assessment.status=not_currently_crash_looping`.
- `scripts/check-skill-contract.ps1` passed after the documentation/skill refresh.

Current conclusion: the crash pattern is historical, not a live crash loop in the current process. This section staged the next closed-editor lifecycle test; the follow-up section records that the test was run, restored, and did not unlock Python interpreter initialization.

## 2026-05-26 04:50 UTC Lifecycle Cvar Closed-Editor Experiment Result

The guarded lifecycle-cvar experiment was exercised with UEFN closed, then reverted. It did not unlock UEFN Python startup. The important detail is that UEFN accepted the tracked config value first, then later reset the same cvar back to dynamic lifecycle during startup.

Evidence:

- UEFN PID `2816` was closed normally before mutation; no force-kill was used.
- `.codexuefn/reports/UefnPythonMode-20260526043812-a3bcb36a2.json` changed the tracked project/user engine configs to `Engine.Python.IsPythonLifeCycleDynamic=0` with backups under `.codexuefn/backups/uefn-python-mode/20260526043812-a3bcb36a2`.
- UEFN reopened as PID `16948`; `.codexuefn/reports/UefnReadiness-20260526044508-cdecebf7e.json` reported `LifecycleConfig=static_override_configured`, `LifecycleEffective=dynamic`, `LifecycleLast=1`, and `StaticOverridden=true`.
- The live log sequence contained both `Engine.Python.IsPythonLifeCycleDynamic:0` and a later `Engine.Python.IsPythonLifeCycleDynamic:1`. The later dynamic value is the effective state for this install.
- The same readiness report still reported `python_enabled_interpreter_not_initialized`, no `Using Python` interpreter initialization evidence, no startup runner, no Codex bridge marker, no HTTP listener, and no UEFN-owned Python remote-execution socket.
- `.codexuefn/reports/VerifyUefnPendingStatus-20260526044035-d2340910e.json` timed out with `uefn.pending_startup_verification_not_completed` and `uefn.pending_python_interpreter_not_initialized`.
- `.codexuefn/reports/UefnPythonMode-20260526044601-ce1cb4d24.json` restored the lifecycle experiment. After bridge prep and a normal reopen as PID `8492`, `.codexuefn/reports/UefnReadiness-20260526044855-6a85ca08f.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526044855-1713934be.json`, and `.codexuefn/reports/CrashStatus-20260526045031-de43f2a8d.json` confirmed restored config, a running/responding UEFN process, no current crash loop, and the same `python_interpreter_not_initialized` blocker.

Current conclusion: `Engine.Python.IsPythonLifeCycleDynamic=0` in the tracked config files is not a reliable UEFN Python unlock on this install. UEFN overrides it back to dynamic during startup, and package-load verification remains blocked until a real initialized in-editor Python bridge, Python remote node, HTTP bridge, activation probe plus bridge startup, or completed matching pending report exists.

## 2026-05-26 05:51 UTC Current Crash and UI Automation Evidence

The live UEFN process is still responding, and the latest crash classifier does not show a current-session crash loop. Historical crashes remain real evidence, including the 2026-05-25 access violation, but the active BuildDoc blocker is still UEFN Python/package-load activation.

Evidence:

- Current process check found `UnrealEditorFortnite-Win64-Shipping` PID `8492` responding with window title `Unreal Editor for Fortnite`.
- `.codexuefn/reports/CrashStatus-20260526054857-1bc114cc8.json` reports `status=attention` for historical crash dumps, latest real crash `2026-05-25T02:07:14.4510657Z`, and `not_currently_crash_looping` for the current session.
- `.codexuefn/logs/uefn-ui-automation-discovery-20260526014623.json` is a non-invasive Windows UI Automation scan of the UEFN window; it found `match_count=0` for accessible controls matching Python/console/script/tool activation terms.
- `.codexuefn/reports/UefnReadiness-20260526055135-d5cea6b4a.json` now parses that UI Automation artifact under `pythonActivationSurface.manual_ui_probe_evidence`: `json_probe_count=3`, `ui_automation_probe_count=1`, `ui_automation_activation_control_match_count=0`, and `ui_automation_no_activation_controls_count=1`.
- The same readiness report keeps `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `packageLoadVerificationReadiness.current_crash_loop_status=not_currently_crash_looping`, and `runtime_available_now=false`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after adding the UI Automation summary assertion. It produced `.codexuefn/reports/UefnReadiness-20260526055507-d2e8554fe.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526055632-ed9f8a03e.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260526015322.json`; the crash audit recorded baseline/current crash dump counts of 30 and zero new or changed real crash dump directories.
- `.codexuefn/reports/BuildDocAudit-20260526055811-bd1b46612.json` remains `attention` with `completion_ready=false`, 19 requirements, 2 completion-blocking rows, and 0 missing evidence rows.

Current conclusion: yes, UEFN has crashed repeatedly in the historical record. No, the current live editor is not presently crash-looping by process and crash-dump evidence. The additional UI Automation scan strengthens the activation-surface blocker by showing that Windows accessibility cannot see a Python/console execution control in this UEFN Slate UI, but it does not prove such a surface is impossible.

## 2026-05-26 06:30 UTC Packaged Runtime-Surface Classification

`uefn-readiness` now records a single fail-closed surface summary for the packaged UEFN install and the live UEFN-owned sockets. This answers the current "are we missing another runtime?" question without treating binary strings, UdpMessaging, Verse live edit, or unknown local listeners as package-load verification.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding the diagnostics and optimizing binary string search.
- `.codexuefn/reports/UefnReadiness-20260526063013-5493e78e0.json` reports `pythonActivationSurface.packaged_uefn_automation_surface.status=verse_live_edit_only_python_remote_missing`, `package_load_verification_runtime_proven=false`, `unknown_surfaces_are_pass=false`, and `runtime_mode_others_use=live_loaded_editor_python_bridge`.
- The same readiness report records binary evidence for installed packaged surfaces including `PythonScriptPlugin`, `ForceEnablePythonAtRuntime`, `IsPythonInitialized`, `PythonRemoteExecutionBroadcastSocket`, `CmdLinkServer`, `FortniteExternalRpcHooks`, `RemoteSession`, `BackChannel`, `TcpMessaging`, `UdpMessaging`, `SecureTraceTransport`, `FNTraceBasedDebuggers`, and `LiveTrace`. These are now evidence targets only, not pass conditions.
- The live endpoint classifier records `127.0.0.1:1962` as `verse_message_server_live_edit_not_package_load_verifier`, `127.0.0.1:1963` and other local/bound TCP sockets as `unknown_local_tcp_listener_not_package_load_proof`, UDP `6666` as `unreal_udp_message_bus_not_python_remote_execution`, and no UEFN-owned UDP `6766` Python remote-execution socket.
- `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after the new diagnostics, producing `.codexuefn/reports/UefnReadiness-20260526063013-5493e78e0.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526063026-d3cac51c7.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260526022931.json` with no new or changed real crash dump directories.

Current conclusion: this install has many UEFN automation and IPC surfaces packaged, but the current live session still does not expose an initialized Python verifier runtime. The correct project runtime split remains UE-side authoring/export plus a small verification-only UEFN Python bridge when UEFN actually initializes Python; until then, package-load verification remains non-pass.

## 2026-05-26 06:42 UTC Local Listener Protocol Classification

The live UEFN endpoint classifier now probes actual local TCP listeners and excludes Windows `Bound` TCP rows that are not accepting connections. This removes the last ambiguous localhost listener from the current UEFN runtime evidence.

Evidence:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding per-listener protocol probes and tightening the listener filter.
- `.codexuefn/reports/UefnReadiness-20260526064015-b13912d09.json` records two UEFN-owned local TCP listeners, two protocol probes, one connection reset, and `unknown_local_listeners_are_pass=false`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed afterward, producing `.codexuefn/reports/UefnReadiness-20260526064207-72762e6c2.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526064221-f89de7347.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260526024104.json`.
- The smoke readiness report keeps `hostPreflightStatus=passed`, `packageLoadVerificationReadiness.status=python_interpreter_not_initialized`, `runtime_available_now=false`, `current_crash_loop_status=not_currently_crash_looping`, and `live_uefn_endpoint_surface.status=verse_live_edit_only_python_remote_missing`.
- The same report classifies `127.0.0.1:1962` as `verse_message_server_live_edit_not_package_load_verifier` with a probe response containing `updateBuildState` and `canPushVerseChanges`.
- The same report classifies `127.0.0.1:1963` as `tcp_listener_resets_protocol_probe_not_package_load_proof`, with `protocol_probe.status=connection_reset` and `socket_error=ConnectionReset`.

Current conclusion: the live UEFN process is not currently crash-looping, and the extra UEFN-owned `1963` listener is not a hidden package-load verifier. The unresolved BuildDoc blocker remains an initialized in-UEFN Python/HTTP/remote/pending bridge or equivalent real `load_asset` runtime.

## 2026-05-26 07:31 UTC CmdLink Named-Pipe Probe

The packaged UEFN install exposes the default CmdLink named pipe, but the probe confirms it is a UE console command surface, not a Python initialization or package-load surface by itself. This closes another possible false-positive path: a successful CmdLink response, or a `py` command echo in the UEFN log, must not be treated as proof that UEFN Python executed.

Evidence:

- Local UE 5.7 reference source shows `CmdLinkServer` uses pipe `\\.\pipe\UnrealEngine-CLI`, forwards commands to `IConsoleCommandExecutor`, and returns `Command failed or unrecognized` for unknown commands. The normal console executor then calls editor/engine `Exec`.
- `.codexuefn/reports/UefnReadiness-20260526073110-1578b324c.json` records CmdLink probes for an unknown baseline command, `console.CmdLink.enable`, `console.CmdLink.key`, `Engine.Python.IsEnabledByDefault`, and the generated Unreal-console `py "C:/Users/user/Documents/Fortnite Projects/UEFN_Test_Here/Content/Python/codex_uefn_python_probe.py"` activation probe.
- The same readiness report records `cmdlink_activation_probe.status=connected_python_not_observed`, `classification=cmdlink_unreal_console_only_python_deferred_or_uninitialized`, `cmd_executor_proven=true`, `python_probe_command_handled_by_unreal_console=true`, `python_input_reached_uefn=false`, and `package_load_verification_runtime_proven=false`.
- No current-session `Content/Python/codex_uefn_python_probe_status.json` exists after the CmdLink `py` probe, and the UEFN log only contains `Cmd:` console echoes for the probe commands.
- The readiness parser was tightened so `Cmd: py "...codex_uefn..."` log echoes no longer count as `python_interpreter_initialized`, `startup_script_logged`, or `codex_bridge_logged`; bridge/interpreter evidence now requires non-echo startup, init, Codex bridge, HTTP, remote-node, activation-probe status, or completed pending-report markers.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed after asserting the CmdLink fail-closed contract, producing `.codexuefn/reports/UefnReadiness-20260526073110-1578b324c.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526073131-c6da69280.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260526033015.json`.
- The crash audit reports `status=passed`, context `uefn_readiness_gate_completed`, baseline/current real crash dump counts both `30`, and zero new or changed real crash dump directories.

Current conclusion: CmdLink is useful live-editor evidence and a safe way to test the default UE console surface. It does not solve the BuildDoc package-load blocker on this install because Python still has not initialized, the activation probe did not execute, no HTTP/manual bridge is running, no UEFN-owned Python remote node exists, and no completed pending `load_asset` report exists. Historical UEFN crashes remain real, but the latest focused smoke created no new UEFN crash dump and the current process remains classified as not currently crash-looping.

## 2026-05-26 07:40 UTC Crash-Loop Question Refresh

The current crash answer remains split: historical UEFN crashes are real, but the live editor is not currently crash-looping by process and crash-dump evidence.

Evidence:

- A live process check found `UnrealEditorFortnite-Win64-Shipping` PID `8492`, started `2026-05-26 00:47:07 EDT`, still responding with the `Unreal Editor for Fortnite` window.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status` wrote `.codexuefn/reports/CrashStatus-20260526074018-a3835b070.json`.
- The report keeps `status=attention` because historical real crash dump directories exist and should not be normalized into a clean pass.
- The report states `current_crash_loop_status=not_currently_crash_looping`: UEFN is running/responding, and no UEFN crash dump is newer than the running process start.
- The latest real UEFN crash remains `C:\Users\user\AppData\Local\UnrealEditorFortnite\Saved\Crashes\UECC-Windows-DBC3A491442C0C81B917EEB6DA14030F_0000` from `2026-05-25T02:07:14.4510657Z`, with `EXCEPTION_ACCESS_VIOLATION reading address 0xffffffffffffffff`.
- The crash-folder classifier is `uefn_python_enabled_without_interpreter_initialization_evidence`: it proves an access violation plus settings-level Python evidence, but not Python interpreter initialization, Codex bridge startup, HTTP bridge activation, or a full in-UEFN package-load verifier.

Current conclusion: yes, Unreal/UEFN crashed repeatedly during prior experiments. No, the current live UEFN process is not currently crash-looping. The active blocker remains UEFN Python interpreter/bridge activation, not UE-side export and not current process death.

## 2026-05-26 07:48 UTC Force-Enable Reachability Check

`uefn-readiness` now records a source-backed force-enable reachability section so `ForceEnablePythonAtRuntime` is not mistaken for a proven live UEFN bridge path.

Evidence:

- Refreshed crash check `.codexuefn/reports/CrashStatus-20260526074614-169de96a4.json` still reports `current_crash_loop_status=not_currently_crash_looping`; UEFN PID `8492` is running/responding and no crash dump is newer than process start.
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding the reachability diagnostics.
- `.codexuefn/reports/UefnReadiness-20260526074758-8d43d8345.json` records `runtime_force_enable_reachability_assessment.status=force_enable_entrypoints_exist_but_no_live_uefn_cmdlink_bootstrap_surface_proven`.
- The same report records `cmdlink_can_call_force_enable_without_python=false`, `py_console_command_initializes_python=false`, and `no_autoconsole_command_in_python_plugin_source.status=absent`.
- The evidence table distinguishes five paths: `-ExecutePythonScript`, Output Log `Enable Python`, `PythonScriptCommandlet`, `UPythonScriptLibrary::ForceEnablePythonAtRuntime`, and the `PY` console command. Only `PY` is CmdLink-reachable in the current analysis, and UE source shows it defers commands when `IsPythonInitialized()` is false.
- `.codexuefn/reports/BuildDocAudit-20260526074758-e90426581.json` remains `attention` with the same two completion blockers: `uefn_project_ingestion_package_load` and `real_regression_smoke`.

Current conclusion: other projects' working runtime mode is still a live loaded editor Python bridge. This project is not using the wrong UE-side export runtime; the missing piece is a proven UEFN-side activation surface that initializes Python and then runs the verification-only package-load bridge. CmdLink proves a UE console executor, not a Python bootstrap by itself.

## 2026-05-26 08:12 UTC Live CmdLink Asset Registry Verification

The project now has a production UEFN project-presence verifier that does not depend on the unstable Python activation route. It uses CmdLink as a native Unreal console surface and calls the source-backed `AssetRegistry.GetByName` command against mounted UEFN project package paths such as `/UEFN_Test_Here/...`.

Evidence:

- Local UE 5.7 source `AssetRegistryConsoleCommands.h` registers `AssetRegistry.GetByName` and routes it to `IAssetRegistry::GetChecked().GetAssetsByPackageName(...)`, then prints `FAssetData`.
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed after adding `verify-uefn --runtime cmdlink-asset-registry`.
- `.codexuefn/reports/VerifyUefn-20260526081209-daa4035db.json` passed for `--packet all-exported-current-hash-backed --runtime cmdlink-asset-registry`.
- The report selected 32 current hash-backed UEFN Content packages, verified 32/32 through the running UEFN editor, and recorded 0 issues and 0 host preflight failures.
- The live verifier records `runtime=uefn_live_cmdlink_asset_registry`, `unknown_is_pass=false`, `project_context.identity_verified=true`, `project_mount_logged=true`, `project_open_success_logged=true`, `cmdlink_cmd_executor_proven=true`, and source diagnostics `source_backed_native_live_asset_registry_console_query`.
- 31 packages returned class identity directly in the CmdLink pipe response as `live_uefn_asset_registry_fassetdata`. One `SoundAttenuation` package returned `FAssetData` in the pipe but the class line arrived through the immediate UEFN log echo; the report records that explicitly as `live_uefn_log_asset_registry_echo_after_cmdlink`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnCmdLinkAssetRegistryCurrentHashBacked` passed and wrote `.codexuefn/reports/RealSmokeCrashAudit-20260526041142.json` with no new or changed real crash dump directories.
- `.codexuefn/reports/CrashStatus-20260526081045-10b64b298.json` still reports historical crash `attention`, but the current UEFN process is running/responding with no crash dump newer than process start.

Current conclusion: the UE-side export runtime was not wrong. The wrong assumption was that CmdLink `PY` could initialize UEFN Python. For the current requirement of verifying that exported packages made it into the open UEFN project, the stable runtime is now native live UEFN Asset Registry over CmdLink. This proves live project registry presence and class identity; it intentionally does not claim Python `load_asset`, loaded UObject pointers, memory calculation, moderation, or publishing.

Follow-up completion audit:

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` passed with 0 warnings/errors before the audit refresh.
- `.codexuefn/reports/BuildDocAudit-20260526081551-9b0b5678c.json` passed with `completion_ready=true`, 19 requirements, 0 completion-blocking rows, and 0 missing-evidence rows.
- The UEFN ingestion row is `passed_with_documented_limits` on the same boundary as the verifier: project presence/class identity in a live open UEFN editor is proven; Python `load_asset`, memory calculation, moderation, and publishing are not claimed.
