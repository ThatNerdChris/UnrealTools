# Open-Source AI UE Agent Hard-Limit Research - 2026-05-23

## Scope

This research checked open-source Unreal Engine AI-agent / LLM / MCP projects for solutions to the remaining hard limits in this project:

- commandlet-authored material graphs do not survive a fresh UE 5.7 reload;
- non-empty Niagara systems authored in a commandlet lose emitters after save/reload;
- no verified headless UEFN publish-validation command is available;
- broader asset import and Control Rig workflows should use real UE APIs, not mocks or UEFN Python authoring.

The target architecture remains this repo's UE-side automation pipeline: .NET CLI host, UE plugin/commandlet, live UE editor runtime only for editor-only domains that require it, direct UE-side migration into the configured UEFN `Content` directory, approval packets, validation gates, rollback, quarantine, reports, and logs.

## Projects Inspected

| Project | Relevant implementation | Applicability |
| --- | --- | --- |
| [tumourlove/monolith](https://github.com/tumourlove/monolith) | Native UE 5.7 MCP plugin, no Python dependency. Material authoring uses `UMaterialEditingLibrary`, `PreEditChange`/`PostEditChange`, and `PostEditChangeProperty`. Niagara persistence fix replaced raw `AddEmitterHandle` with `FNiagaraEditorUtilities::AddEmitterToSystem`, then `SavePackage`. FBX skeletal/animation import uses `UFbxImportUI` and `IAssetTools::ImportAssetsAutomated`. | Useful reference, but it runs inside a live editor MCP server. Its Niagara fix was already represented in this project's commandlet attempts and still fails here after save/reload. |
| [ChiR24/Unreal_mcp](https://github.com/ChiR24/Unreal_mcp) and [Flux-Point-Studios/unreal-mcp](https://github.com/Flux-Point-Studios/unreal-mcp) | Native C++ automation bridge. Material graph handlers use editor lifecycle calls and `GetExpressionCollection`. Niagara authoring uses `FNiagaraEditorUtilities::AddEmitterToSystem`. Control Rig creation uses `UControlRigBlueprintFactory` paths and fallbacks. The bridge explicitly skips initialization during commandlets. | Useful live-editor reference, but not a commandlet solution. Its safe-save wrapper is editor-session oriented and did not translate into a successful Niagara commandlet save in this project. |
| [db-lyon/ue-mcp](https://github.com/db-lyon/ue-mcp) | C++ bridge plus TypeScript MCP server. Requires `PythonScriptPlugin` for an escape hatch. Material "simple" creation manually `NewObject`s expressions and adds them to `Material->GetExpressionCollection()`. Niagara uses `FNiagaraEditorUtilities::AddEmitterToSystem` and `UEditorAssetLibrary::SaveLoadedAsset`. | Useful implementation variants were tested below. They did not solve fresh commandlet reload persistence. The Python escape hatch is not compatible with this project's authoring/export path, but it supports the decision to keep a tiny Python bridge for read-only UEFN ingestion verification. |
| [PRQELT/Autonomix](https://github.com/PRQELT/Autonomix) | In-editor autonomous agent plugin. Material creation uses `IAssetTools::CreateAsset`, `UMaterialEditingLibrary::CreateMaterialExpression`, `ConnectMaterialProperty`, `RecompileMaterial`, and `UPackage::SavePackage`. Animation FBX import uses `UFbxFactory`, `UFbxImportUI`, and import tasks. | Confirms standard editor API patterns already used here for import/material experiments. No commandlet fresh-reload solution found. |
| [tumourlove/unreal-material-mcp](https://github.com/tumourlove/unreal-material-mcp), [GenOrca/unreal-mcpython](https://github.com/GenOrca/unreal-mcpython), [gingerol/UnrealEngine-ai-mcp](https://github.com/gingerol/UnrealEngine-ai-mcp) | Python / remote-execution editor bridges. | Not compatible with authoring/export requirements, but their runtime model matches the limited verification-only bridge now implemented for checking an existing UEFN editor session. |
| [flopperam/unreal-engine-mcp](https://github.com/flopperam/unreal-engine-mcp) | README distinguishes a hosted advanced service from the open-source local repo. Open-source local code is a basic Python server / C++ bridge for scene and Blueprint basics; advanced material/VFX tools are not shared as source. | No portable open-source hard-limit solution available. |
| [undergroundrap/UEFN-TOOLBELT](https://github.com/undergroundrap/UEFN-TOOLBELT) | UEFN-side Python toolkit with project `Content/Python`, `init_unreal.py`, launcher/dashboard commands such as `tb.launch_qt()`, and MCP-style/live-tooling integration. Its public docs and forum post describe UEFN 40.20+ toolbar/menu restrictions, a setup launcher, and in-editor Python/dashboard activation rather than a headless UEFN commandlet path. | Directly relevant to the remaining blocker. It is another working UEFN Python-agent style project, but it solves activation by running in a live, initialized UEFN editor Python runtime. It does not provide evidence that settings-level Python, UdpMessaging, `-EnablePython`, or direct/fresh script launch can prove package loads. |
| [quangdang46/uefn-verse-mcp](https://github.com/quangdang46/uefn-verse-mcp) | UEFN-side Python package under `Content/Python`, local HTTP bridge on `127.0.0.1`, queue-based command dispatch, and Unreal API work drained from a Slate tick callback inside the live editor. Its UEFN notes document that project assets are mounted at `/<ProjectName>/...`, not `/Game/...`, and that broad Asset Registry/root scans can freeze or crash UEFN projects. | Directly applicable to this project's verification-only UEFN bridge. It confirms the correct runtime is a live UEFN editor bridge, not commandlet or direct `-ExecutePythonScript`, and that verification must use targeted package checks plus disk/status-file evidence rather than broad mount probes. |

## Applied Experiments

### Material Graph Persistence

External finding tested: `db-lyon/ue-mcp` has a manual material expression path that creates expressions with `NewObject` and adds them through `Material->GetExpressionCollection().AddExpression(...)`, rather than relying on `UMaterialEditingLibrary::CreateMaterialExpression`.

Experiment in this project:

- Temporarily changed `AddVectorParameterExpression` and `AddScalarParameterExpression` to use manual `NewObject` plus `GetExpressionCollection().AddExpression`.
- Built and installed the plugin into the real UE sandbox.
- Ran a real `author-material` commandlet for `/Game/CodexAutomationAuthoring/Research_202605231959/M_ManualExpression`.
- The in-process authoring report showed `node_count = 2`, `edge_count = 2`, and `editor_only_expression_collection_count = 2`.
- The separate fresh validation commandlet reloaded the package with `node_count = 0`, `edge_count = 0`, and `material.graph_empty`.

Evidence:

- Author report: `.codexuefn/reports/AuthorAssets-20260523195912-d17ecd51d.json`
- Fresh validation report: `.codexuefn/reports/Validate-20260523195921-0b3c00690.json`
- Author log: `.codexuefn/logs/UnrealEditor-Cmd-20260523195912-8bf8ba88b472491e9aeca8b57d5d46c3.log`
- Fresh validation log: `.codexuefn/logs/UnrealEditor-Cmd-20260523195921-47a61d1679de4b8aa455f93f520023d8.log`

Result: not applied. The project was restored to the previous safer commandlet implementation, which fails production material authoring instead of exporting a graph that will reload empty.

### Material Function Persistence

External finding tested: `ChiR24/Unreal_mcp` has the closest concrete material-function implementation. It creates `UMaterialFunction` assets through `UMaterialFunctionFactoryNew`, creates function input/output and expression nodes under the function, adds them to `GetEditorOnlyData()->ExpressionCollection.Expressions`, updates the function, and saves through editor-oriented package utilities instead of relying only on raw `UPackage::SavePackage`.

Experiment in this project:

- Implemented real material-function, material-layer-function, and material-layer-blend-function authoring in the UE plugin.
- Adapted the `Unreal_mcp`-style editor save order in `CodexSaveAuthoredAssetPackage`: `UPackageTools::SavePackagesForObjects`, `FEditorFileUtils::PromptForCheckoutAndSave`, `UEditorLoadingAndSavingUtils::SavePackages`, `GEditor->SavePackage`, then raw `UPackage::SavePackage` fallback.
- Built and installed the plugin into the real UE sandbox.
- Ran a real live-editor `author-material-function` command for `/Game/CodexAutomationAuthoring/MaterialFunctionReloadGate_20260524153128/MF_CodexTint_20260524153128`.
- The live editor authoring report showed a saved package with `node_count = 6`, `edge_count = 5`, `function_input_count = 1`, and `function_output_count = 1`.
- The fresh live-editor validation report also passed with the same graph counts.
- A separate commandlet validation of Epic's stock `/Engine/ArtTools/RenderToTexture/MaterialFunctions/CheckerPattern.CheckerPattern` asset also returned `node_count = 0`, `function_input_count = 0`, `function_output_count = 0`, and failed with `material_function.graph_empty` and `material_function.output_missing`.
- The guarded CLI path now treats the commandlet result as a deliberate negative diagnostic, not a production gate for material-function graph persistence.

Evidence:

- Author report: `.codexuefn/reports/LiveEditorAuthor-20260524193129-58f729a48.json`
- Live validation report: `.codexuefn/reports/LiveEditorValidate-20260524193141-d49e370f3.json`
- Stock commandlet blind-spot report: `.codexuefn/reports/Validate-20260524193153-d2f1b849c.json`
- Stock commandlet log: `.codexuefn/logs/UnrealEditor-Cmd-20260524193153-1ae6d7e33944432ab4a56a7e1d2f9a33.log`
- Capability report: `.codexuefn/reports/Capability-20260524194657-0248df976.json`
- Crash-gated regression: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyMaterialFunctionGate`, crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524153121.json`

Result: applied. Open-source projects solved material-function manipulation by running in a live editor, and the local stock-engine diagnostic proves that is the correct UE 5.7 runtime for material-function graph authoring/inspection. The plugin now reports live-editor material-function authoring and separate live-editor reload validation as supported. Direct host export of a generated material-function package into UEFN Content is now proven by `.codexuefn/reports/ExecuteExport-20260524194016-d47d3f49a.json` and `.codexuefn/reports/VerifyUefn-20260524194115-b677488aa.json`; commandlet material-function graph validation remains unavailable and `material_function_export_ready` stays false until in-UEFN Python ingestion verification loads the generated package. See `docs/material-function-authoring-ue57-blocker.md`.

### Niagara Non-Empty Persistence

External findings tested:

- `monolith`, `ChiR24/Unreal_mcp`, and `db-lyon/ue-mcp` initialize new systems with `UNiagaraSystemFactoryNew::InitializeSystem(..., true)`.
- They add emitters through `FNiagaraEditorUtilities::AddEmitterToSystem`.
- `db-lyon/ue-mcp` uses `UEditorAssetLibrary::SaveLoadedAsset`; `ChiR24/Unreal_mcp` uses an editor safe-save wrapper; `monolith` uses `SavePackage`.

Experiments in this project:

- Temporarily changed new Niagara system initialization from `InitializeSystem(..., false)` to `InitializeSystem(..., true)`.
- Built and installed the plugin into the real UE sandbox.
- Ran a real `author-niagara-system --emitter-mode default-sprite` commandlet.
- Result remained `pre_save_emitter_count = 1`, `post_save_emitter_count = 0`.

Evidence:

- Report: `.codexuefn/reports/AuthorAssets-20260523195619-da7365f7a.json`
- Log: `.codexuefn/logs/UnrealEditor-Cmd-20260523195619-1fe108d611ef466bb4144920af3cb071.log`

Second experiment:

- Temporarily allowed the Niagara asset path to save through `UEditorLoadingAndSavingUtils::SavePackages`, mirroring the editor-owned save idea from the MCP projects.
- Built and installed the plugin into the real UE sandbox.
- Ran a real `author-niagara-system --emitter-mode default-sprite` commandlet.
- Result remained `pre_save_emitter_count = 1`, `post_save_emitter_count = 0`.

Evidence:

- Report: `.codexuefn/reports/AuthorAssets-20260523195748-da77d19b3.json`
- Log: `.codexuefn/logs/UnrealEditor-Cmd-20260523195748-35ea3d2e9c844948b7be0d18ea78ec52.log`

Result: not applied. The project was restored to the previous gated implementation: empty Niagara systems are supported, explicit non-empty modes fail if persisted emitter handles are zero.

### UEFN Publish Validation and Project Verification

No inspected open-source UE AI-agent project exposed a documented, verified headless UEFN publish-validation path. This remains consistent with Epic's published flow: UEFN publishing begins in the UEFN editor with session launch and memory calculation, then continues through Creator Portal. Epic's URC CLI documentation covers revision-control commands, not publish validation.

Project ingestion verification is a different and smaller problem than publishing. Historical local UEFN logs showed `UnrealEditorFortnite-Win64-Shipping.exe -run=PythonScript -Script=...` could open the target `.uefnproject`, mount the project, execute Python, and exit successfully when no other UEFN editor instance was running. Later 2026-05-25 evidence superseded that as a production default: automated fresh UEFN startup opened the project but did not run the bridge scripts, and direct script execution crashed UEFN 5.8/Release-40.40. External MCP projects also show the practical runtime model is live-editor Python/remote execution. The project now uses `verify-uefn --runtime auto` for live-editor remote execution only when an open UEFN editor advertises a Python node; otherwise it queues a manual pending bridge request and remains non-passing. `pending-status` reports that the manual Python-console bridge can run in the current editor only when the live UEFN log proves initialized/enabled Python and the configured project; settings-only Python evidence remains `not_proven_python_interpreter_not_initialized`. `startup` and `commandlet` are guarded diagnostics that require `--allow-unstable-uefn-launch` before starting a closed UEFN process. UE still performs authoring/export, and UEFN Python only checks target project identity, expected file hashes, requested root asset loads, and migrated package/dependency loads.

Current local live-editor evidence: the open UEFN process on 2026-05-24 did not advertise a Python remote-execution node, so `verify-uefn --runtime remote` and `--runtime auto` wrote `uefn.remote_node_not_found` reports instead of passing. `prepare-uefn-bridge` then wrote the UEFN project Python remote-execution config and startup bridge files, and reported that startup/remote automation needs the editor to load the new config. A post-prep remote attempt against the same still-running editor failed with the same explicit diagnostic, as expected for remote discovery. Earlier live-log evidence `.codexuefn/reports/VerifyUefn-20260525031836-6d43d8d04.json` and `.codexuefn/reports/VerifyUefnPendingStatus-20260525033544-b1a301164.json` showed a then-current manual bridge path; newer reports `.codexuefn/reports/UefnBridgeCommand-20260525130022-66e241d47.json` and `.codexuefn/reports/VerifyUefn-20260525130041-cbf1c70d7.json` supersede that for the current session by recording `python_enabled_interpreter_not_initialized` and `uefn.pending_python_interpreter_not_initialized`. Current explicit remote evidence `.codexuefn/reports/VerifyUefn-20260525033043-d3f800333.json` still finds zero Python remote nodes on `127.0.0.1` and `0.0.0.0`, queues the pending/manual bridge, and does not create a newer crash. Latest manual-launcher evidence `.codexuefn/reports/UefnBridgeCommand-20260525045002-67fc34501.json`, `.codexuefn/reports/UefnReadiness-20260525045101-a66bedbb7.json`, and `.codexuefn/reports/VerifyUefnPendingStatus-20260525045105-0fc398402.json` adds a generated `codex_uefn_verify_manual.py` launcher and shorter Python/UE console commands, but still correctly remains non-passing until one command runs inside UEFN. Earlier evidence: `.codexuefn/reports/VerifyUefn-20260524003507-e4da7c2c0.json`, `.codexuefn/reports/VerifyUefn-20260524003534-4a8e5ae5a.json`, `.codexuefn/logs/VerifyUefnRemoteExisting-20260524003507-e4da7c2c0.json`, `.codexuefn/reports/PrepareUefnBridge-20260524004119-922d3842a.json`, and `.codexuefn/reports/VerifyUefn-20260524004234-3fc025ade.json`.

References:

- [Publishing Projects in Unreal Editor for Fortnite](https://dev.epicgames.com/documentation/fortnite/publishing-projects-in-unreal-editor-for-fortnite)
- [Importing Assets in Unreal Editor for Fortnite](https://dev.epicgames.com/documentation/fortnite/importing-assets-in-unreal-editor-for-fortnite)
- [Unreal Revision Control CLI](https://dev.epicgames.com/documentation/fortnite/unreal-revision-control-command-line-interface-in-unreal-editor-for-fortnite)

Result: publishing remains out of scope. Export packets should carry `uefn_publish_validation.status = out_of_scope` and `uefn_project_verification.status = required_after_export`. Current approval no longer requires a publishing acknowledgement for new packets; `verify-uefn --runtime auto` provides the post-export project-ingestion check.

### UEFN HTTP Bridge Runtime and Mount-Scan Safety

External finding tested: `quangdang46/uefn-verse-mcp` solves the same UEFN runtime class by loading a small Python package from the project `Content/Python` folder, starting an HTTP server bound to loopback, queueing external requests, and executing Unreal API calls from a live-editor Slate tick callback. Its project notes also document UEFN-specific path behavior that matters here: the user project mount is `/<ProjectName>/...`, not `/Game/...`, project `Content` maps directly to that mount without an extra `/Content` segment, and broad Asset Registry scans or root directory probes can freeze/crash pak-heavy UEFN projects.

Additional 2026-05-25 research: `undergroundrap/UEFN-TOOLBELT` reaches the same practical runtime boundary from a different codebase. It installs Python tooling under a UEFN project, uses `init_unreal.py` and operator/dashboard launch commands, and documents UEFN 40.20+ UI/menu constraints. That finding supports the current package bridge shape but does not remove the local blocker: the target UEFN session must first prove Python interpreter initialization by running the package, HTTP bridge, Python remote node, or equivalent in-editor activation surface.

Experiment and application in this project:

- Kept UE5 commandlets/live UE editor as the authoring/export runtime. No UEFN authoring path was added.
- Kept UEFN Python verification scoped to target identity, exported file hash checks, root asset load checks, and dependency/package load checks.
- Added a machine-readable activation-blocker classification to readiness reports so future audits answer the runtime question explicitly. The classifier records `runtime_mode_others_use = live_loaded_editor_python_bridge`, `ue_authoring_export_runtime_is_wrong = false`, and keeps `settings_level_python_is_sufficient`, `udp_messaging_is_sufficient`, `command_line_python_flags_are_sufficient`, and `reflection_is_full_package_load_proof` as false.
- Hardened the generated UEFN verifier so project identity can be proven from the HTTP bridge status script path under the configured `UEFN_Test_Here/Content/Python` folder when the bridge is active.
- Removed broad UEFN project mount probes from the generated verifier. The verifier now records `mount_probe_policy = no_broad_mount_asset_registry_scans`, refuses root-level mount scans with `refusing_broad_mount_root_scan`, and only scans targeted non-root package directories under configured project mounts.
- Preserved fail-closed behavior: if the HTTP bridge is not active or the queued bridge request has not run inside UEFN, reports remain failed rather than treating host file staging, reflection, or unknown UEFN state as success.

Evidence:

- Generated bridge command/readiness evidence: `.codexuefn/reports/UefnBridgeCommand-20260525111204-81cabdab4.json`, `.codexuefn/reports/UefnReadiness-20260525111204-e518eadb0.json`
- Generated verifier syntax and safe-scan evidence: `.codexuefn/requests/VerifyUefn-20260525111404-747e6464e.json`, `.codexuefn/scripts/VerifyUefn-20260525111404-747e6464e.py`, `.codexuefn/reports/VerifyUefn-20260525111404-747e6464e.json`
- Queued pending-status evidence: `.codexuefn/reports/VerifyUefnPendingStatus-20260525111433-dad0c0cd8.json`
- Crash-status evidence after safe host-side checks: `.codexuefn/reports/CrashStatus-20260525111452-66a309b61.json`
- Regenerated installed startup bridge evidence after removing UEFN root probes from the startup pending path: `.codexuefn/reports/UefnBridgeCommand-20260525111848-2e11331f2.json`, `.codexuefn/reports/UefnReadiness-20260525111854-2cbf61bff.json`, `.codexuefn/requests/VerifyUefn-20260525111900-fba9427e9.json`, `.codexuefn/scripts/VerifyUefn-20260525111900-fba9427e9.py`, `.codexuefn/reports/VerifyUefn-20260525111900-fba9427e9.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260525111914-c127dc450.json`, and `.codexuefn/reports/CrashStatus-20260525111914-1c3ee61cb.json`
- Activation-classifier evidence after adding `undergroundrap/UEFN-TOOLBELT` to the runtime comparison: `.codexuefn/reports/UefnReadiness-20260525220405-be617cc1e.json` reports `activation_blocker_classification.status=settings_level_python_without_interpreter_initialization`, `runtime_mode_others_use=live_loaded_editor_python_bridge`, `ue_authoring_export_runtime_is_wrong=false`, and missing runtime evidence for interpreter initialization, startup/init bridge markers, HTTP listener, and UEFN-owned Python remote-execution socket.
- Focused smoke evidence: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnReadiness` passed and asserted the activation classifier plus fail-closed package-load readiness fields, producing `.codexuefn/reports/RealSmokeCrashAudit-20260525180224.json`.
- Toolbelt loader parity evidence: `Content/Python/init_unreal.py` generation now includes a generic `Content/Python` package discovery loop that imports packages with `__init__.py` and calls `register()` when present, while reserving `codex_uefn_verify` for the explicit Codex bootstrap so final bridge status is not overwritten. `.codexuefn/reports/PrepareUefnBridge-20260525222011-4e666f4f8.json` regenerated the files and `.codexuefn/reports/UefnReadiness-20260525222139-324906b0b.json` correctly reports `uefn.readiness_requires_editor_restart` because the current UEFN PID `19816` started before the regenerated `init_unreal.py`.
- Restart/crash evidence after applying the loader: `.codexuefn/reports/VerifyUefnPendingStatus-20260525222302-a080871c1.json` failed closed with `wait.outcome=blocked_restart_required`, and `.codexuefn/reports/RealSmokeCrashAudit-20260525182003.json` passed with zero new or changed crash dump directories.
- Queue/backpressure and post-tick parity evidence: follow-up inspection of `quangdang46/uefn-verse-mcp` showed its bridge drains one command per Slate tick by default, caps pending backlog, and queues Unreal API work from `register_slate_post_tick_callback`. The generated local HTTP bridge now has `CODEX_UEFN_HTTP_TICK_BATCH_LIMIT`, `CODEX_UEFN_HTTP_MAX_QUEUE_DEPTH`, status fields for queue depth/effective depth/limits, HTTP 503 `uefn.http_bridge_queue_saturated` when the bridge is saturated, and a post-tick callback preference before pre-tick/ticker fallbacks. Build passed, `.codexuefn/reports/UefnBridgeCommand-20260526015354-f1fec2347.json` regenerated the installed bridge with syntax checks passing, `.codexuefn/reports/UefnBridgeCommand-20260526041401-07129c918.json` regenerated the installed bridge with the source-backed post-tick preference, `.codexuefn/reports/UefnReadiness-20260526015443-f6a779a30.json` correctly stayed non-passing on `python_enabled_interpreter_not_initialized` and stale running-process host preflight, `.codexuefn/reports/VerifyUefn-20260526015545-268843a7a.json` failed closed with `uefn.http_bridge_not_running`, `.codexuefn/reports/CrashStatus-20260526015525-efcfa4904.json` reported no active current crash loop, and focused readiness smoke passed with `.codexuefn/reports/UefnReadiness-20260526020000-668d40cbe.json`, `.codexuefn/reports/VerifyUefnPendingStatus-20260526020124-a7f188239.json`, and `.codexuefn/reports/RealSmokeCrashAudit-20260525215821.json`.

Result: applied. The UEFN verifier now follows the same runtime class as working open-source UEFN bridge projects, including post-tick main-thread dispatch and bounded HTTP work queues, and avoids the mount/AssetRegistry behaviors those projects document as unsafe. This still does not prove full in-UEFN package loading on this machine because the local UEFN install has not exposed a working Python activation surface; it narrows the remaining blocker to activation of a live in-editor verification bridge.

### Packaged UEFN Surface Follow-up

Follow-up local inspection found the packaged UEFN install includes directories or binary strings for Python, Valkyrie local Python settings, CmdLinkServer, FortniteExternalRpcHooks, RemoteSession, UnPipe, BackChannel, TcpMessaging, UdpMessaging, SecureTraceTransport, FNTraceBasedDebuggers, LiveTrace, and related runtime surfaces. The CLI now records those under `pythonActivationSurface.packaged_uefn_automation_surface`.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260526064207-72762e6c2.json` reports `packaged_uefn_automation_surface.status=verse_live_edit_only_python_remote_missing`, `package_load_verification_runtime_proven=false`, and `unknown_surfaces_are_pass=false`.
- The same report classifies live UEFN sockets: Verse live edit on `127.0.0.1:1962`, a protocol-resetting local listener on `127.0.0.1:1963` with `socket_error=ConnectionReset`, UdpMessaging on UDP `6666`, and no UEFN-owned Python remote-execution socket on UDP `6766`.
- Focused readiness smoke passed with `.codexuefn/reports/RealSmokeCrashAudit-20260526024104.json`, so the diagnostic is covered without adding a new crash.

Result: applied as evidence classification only. These packaged surfaces are not the missing solution by themselves, and the extra `1963` listener is now probed as a reset/no-package-load surface rather than left ambiguous. The open-source projects that work still use a live loaded editor Python bridge, Epic Python remote execution after Python initialization, or a normal UE editor C++ plugin; none of the inspected evidence shows a headless packaged UEFN bypass that can verify package loads without an initialized UEFN Python/runtime command surface.

## CmdLink Follow-Up

Follow-up source inspection and local probing found that UEFN's packaged CmdLinkServer surface is real, but it is not the runtime used by the working open-source UEFN bridges to bypass Python initialization. Local UE 5.7 source shows CmdLink forwards pipe input to registered console command executors; it does not initialize Python or run a package-load verifier by itself.

Evidence:

- `.codexuefn/reports/UefnReadiness-20260526073110-1578b324c.json` records the default CmdLink pipe accepting commands and proving the UE console executor.
- The same report records `cmdlink_activation_probe.classification=cmdlink_unreal_console_only_python_deferred_or_uninitialized`, `python_probe_command_handled_by_unreal_console=true`, and `python_input_reached_uefn=false` after trying the generated `py` activation probe.
- Focused readiness smoke passed with `.codexuefn/reports/RealSmokeCrashAudit-20260526033015.json`, so the probe was regression-covered without creating a new real UE/UEFN crash dump.

Result: applied as fail-closed diagnostic evidence. CmdLink can help prove that a live UEFN process accepts normal UE console commands, but a `py` command handled through that surface is not enough unless a current-session probe status file, HTTP bridge, Python remote node, or matching pending package-load report proves Python actually executed.

## Live CmdLink Asset Registry Follow-Up

Follow-up local source inspection found a production verification surface that fits the user's narrowed requirement of proving exported packages made it into the open UEFN project without publishing and without relying on UEFN Python initialization. Local UE 5.7 source registers `AssetRegistry.GetByName` as a native console command backed by `IAssetRegistry::GetAssetsByPackageName(...)`, and UEFN's CmdLink can invoke that native UE console command safely for exact mounted package names.

Evidence:

- `.codexuefn/reports/VerifyUefn-20260526081209-daa4035db.json` passed `verify-uefn --packet all-exported-current-hash-backed --runtime cmdlink-asset-registry`.
- The verifier queried mounted `/UEFN_Test_Here/...` paths through live UEFN CmdLink and native `AssetRegistry.GetByName`, not `PY` and not broad root scans.
- It verified 32 current hash-backed exported packages, 32 passed, 0 failed, 0 issues, and 0 host preflight failures.
- The report records live `FAssetData`, class identity, project mount/open evidence, source-backed native console-command evidence, `python_required=false`, `publish_validation_required=false`, and `full_uobject_load_performed=false`.
- Focused smoke `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyUefnCmdLinkAssetRegistryCurrentHashBacked` passed with crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260526041142.json`, which reported no new or changed real crash dump directories.
- `.codexuefn/reports/BuildDocAudit-20260526081551-9b0b5678c.json` then passed with `completion_ready=true`, accepting the UEFN ingestion row with documented limits.

Result: applied. The working runtime split is now UE-side authoring/export plus live native UEFN Asset Registry project-presence verification for the current requirement. Open-source UEFN Python bridges remain useful for future full UObject `load_asset` verification, but this project no longer needs that unstable Python activation surface to prove that exported hash-backed packages are present in the open UEFN project.

## Findings Already Covered By This Project

The inspected projects confirmed that the existing implementation direction is correct for features already proven here:

- FBX static mesh, FBX skeletal mesh, FBX animation, OBJ, image, and audio imports should use UE import factories/import tasks, not mocked file checks.
- Control Rig Blueprint creation and hierarchy import are best handled with UE Control Rig editor APIs/factories and fresh validation.
- Niagara emitter authoring must not use raw handle insertion as a production claim; if emitters do not persist across reload, the validator must fail.
- Material graph and material-function validation must treat empty fresh-reload graphs as errors, not unknown/pass.

No additional production authoring/export code was retained from this research because every candidate hard-limit workaround either required a live editor bridge or failed real commandlet persistence tests in this project. A limited UEFN Python bridge was retained only for post-export project-ingestion verification.

## Restored State

After experiments, the plugin source was reinstalled into the sandbox and rebuilt back on the original guarded implementation.

Evidence:

- Restore build log: `.codexuefn/logs/Build-20260523195947-626723fe0e824ca9b766539cb92e8964.log`
