# control_rig

## Scope
Inspect, repair, validate, and export Control Rig Blueprint assets.

## Non-goals
Do not assume graph validity from asset existence. Do not author broad animation systems outside the asset task.

## Required tools
Use blueprint graph inventory, compile status, generated class checks, runtime initialization/evaluation tests, no-op golden-pose comparison when a preview skeletal mesh is available, dependencies, and UE logs.

## Required observations
Inspect graph structure, hierarchy, controls, representative poses, and before/after solves when available.

## Required measurements
Graph count, node counts, generated class path, blueprint status, persisted hierarchy element counts, bone/root/control samples, source skeleton path, preview mesh path, dependencies, pose test status, golden-pose compared bone count, missing/mismatched bone counts, and max transform deltas.

## Validators
Block on blueprint compile error, missing generated class, missing hierarchy, failed runtime initialization/evaluation, invalid sampled transforms, failed no-op golden-pose comparison for authored no-op rigs, failed load, or unknown solve behavior without waiver.

## Repair loop
Fix graph/compile issues in sandbox, compile, instantiate generated class, run hierarchy/pose checks, rerun validation.

## UEFN compatibility notes
Control Rig support can vary by UEFN version. Direct UE-side staging into UEFN Content is not enough; keep `verify-uefn --runtime auto` as the project-ingestion gate and treat pending startup verification as non-pass until UEFN Python actually loads the packages.

## Switch/current-gen practices
Keep rigs efficient and avoid unnecessary runtime cost for Switch while preserving needed control fidelity.

## LLM strengths
GPT can diagnose graph intent and likely compile issues.

## LLM weaknesses
It cannot prove rig solve correctness without running checks.

## Failure modes
Broken generated class, missing hierarchy, stale skeleton, graph compile errors, expensive rigs, and unsupported UEFN features.

## Approval requirements
Export needs compile/hierarchy evidence, dependencies, and any waivers.

## Logs and regression tests
Keep blueprint compile logs and validation JSON. Regression test after rig graph changes.

## Current tested automation
`author-control-rig --path /Game/CodexAutomationAuthoring/CR_CodexSmoke --source /Game/CodexAutomationImportRegression/FbxSmoke_20260524101134/AnimatedCharacter/AnimatedCharacter --replace-existing` creates a real Control Rig Blueprint from a freshly imported FBX skeletal mesh. Validation in `.codexuefn/reports/Validate-20260524141935-8f48a3aa3.json` proves the reloaded asset has a generated `UControlRig` class, 18 persisted hierarchy elements, 18 bones, one root, source skeleton path, preview mesh path, successful initialize/request-init/construction/forward-solve evaluation, sampled runtime transforms, and 0 invalid transforms. Observation `.codexuefn/reports/Observe-20260524142038-8484eeec9.json` renders four real PNGs: blueprint initial front/side hierarchy projections and runtime forward-solve front/side pose projections from `URigHierarchy` global transforms. The no-op golden-pose comparison checks all 18 runtime bones against the preview mesh reference pose with 0 missing and 0 mismatched bones.

Custom solve fixtures are now implemented for root and named-bone translations. `author-control-rig --path /Game/CodexAutomationAuthoring/CR_CustomSolve_202605242007 --source /Game/CodexAutomationImportRegression/FbxSmoke_20260524144656/AnimatedCharacter/AnimatedCharacter --replace-existing --solve-mode root-translation --translation 10,0,0` and `author-control-rig --path /Game/CodexAutomationAuthoring/CR_CustomBoneSolve_202605242008 --source /Game/CodexAutomationImportRegression/FbxSmoke_20260524144656/AnimatedCharacter/AnimatedCharacter --replace-existing --solve-mode bone-translation --target-bone HandLeft --translation 0,0,5` author real `FRigUnit_SetTransform` RigVM nodes named `CodexExpectedSetTransform`. Validation `.codexuefn/reports/Validate-20260524201244-b1cff6a1f.json` proves both assets compile, instantiate, evaluate forward solve, contain `BeginExecution` plus `SetTransform` RigVM units, preserve pin defaults/links in the graph report, and match the expected target-bone global transform with `max_translation_delta_cm=0`. Observation `.codexuefn/reports/Observe-20260524201300-93b78692a.json` reloaded the same assets for observation. Packet `.codexuefn/packets/20260524201612-8851e17d9.json` and export report `.codexuefn/reports/ExecuteExport-20260524201612-8851e17d9.json` prove approved direct UE-side migration of the two Control Rig packages plus skeletal mesh/skeleton dependencies into `UEFN_Test_Here` with 4/4 post-export files present and hashed. UEFN verifier `.codexuefn/reports/VerifyUefn-20260524201715-7b2ab45c3.json` confirms host preflight hash/size matches but correctly remains failed/pending because the open UEFN PID predates bridge config.

Repeatable regression: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigCustomSolve` imports `AnimatedCharacter.fbx`, authors both custom solve rigs through real UE commandlets, validates them together, observes them together, and fails on missing expected-solve or RigVM graph evidence. Latest run wrote import `.codexuefn/reports/ImportAssets-20260524202325-634f2a897.json`, validation `.codexuefn/reports/Validate-20260524202406-89263ec1d.json`, observation `.codexuefn/reports/Observe-20260524202415-8ee360bda.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524162300.json`. The validation report passed with `unknown_is_pass=false`, targets `Hips1` and `HandLeft`, `expected_solve.valid=true`, `golden_pose.status=checked`, `max_translation_delta_cm=0`, and RigVM graph checks for `BeginExecution` plus `SetTransform` on both assets. Observation rendered 8 PNGs, 4 hierarchy projections and 4 runtime-pose projections, with 0 failed visuals.

Source-backed modular Blueprint creation is now covered by `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyControlRigModular`. Latest evidence: capability `.codexuefn/reports/Capability-20260524213828-f991b5670.json`, validation `.codexuefn/reports/Validate-20260524213853-e0cd839e1.json`, observation `.codexuefn/reports/Observe-20260524213904-2c12eef4a.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524173826.json`. The validation report passed with `unknown_is_pass=false`, parent class `/Script/ControlRig.ModularRig`, `generated_class_is_modular_rig=true`, 19 hierarchy elements, 18 bones, one connector, two roots, retained preview mesh, construction and forward-solve evaluation, 48 sampled runtime transforms, 0 invalid transforms, and a no-op golden-pose check with 18 compared bones and 0 missing/0 mismatched. Packet `.codexuefn/packets/20260524214433-19d51e4be.json` and export report `.codexuefn/reports/ExecuteExport-20260524214433-19d51e4be.json` prove approved direct UE-side migration of the modular rig, skeletal mesh, and skeleton into `UEFN_Test_Here` with 3/3 post-export files present and hashed. UEFN verifier `.codexuefn/reports/VerifyUefn-20260524214516-11e463beb.json` confirms host preflight hash/size matches but correctly remains failed/pending because the open UEFN PID predates bridge config.

Source-backed FK custom-control fixture creation is now covered by `scripts/run-real-smoke.ps1 -OnlyControlRigControls`. Earlier FK-control evidence: capability `.codexuefn/reports/Capability-20260524220126-ff088b3b1.json`, author report `.codexuefn/reports/AuthorAssets-20260524220139-827ab66e9.json`, validation `.codexuefn/reports/Validate-20260524220147-d89293676.json`, observation `.codexuefn/reports/Observe-20260524220156-3fbe2ff9f.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524180102.json`. The validation report passed with `unknown_is_pass=false`, one persisted control `codex_handleft_control`, `animation_type=AnimationControl`, `control_type=EulerTransform`, visible default shape, shape color metadata, finite initial/current offset and shape transforms, runtime control and `HandLeft` target bone found, forward-solve evaluation, 0 invalid transforms, and a no-op golden-pose check. Packet `.codexuefn/packets/20260524220308-178df40bb.json` and export report `.codexuefn/reports/ExecuteExport-20260524220308-178df40bb.json` prove approved direct UE-side migration of the FK-control rig, skeletal mesh, and skeleton into `UEFN_Test_Here` with 3/3 post-export files present and hashed. UEFN verifier `.codexuefn/reports/VerifyUefn-20260524220337-1ab811720.json` confirms host preflight hash/size matches but correctly remains failed/pending because the open UEFN PID predates bridge config.

Control shape authoring is now strict and includes local shape transform metadata. Current refresh: `scripts/run-real-smoke.ps1 -OnlyControlRigControls` rebuilt/reinstalled the plugin, imported `AnimatedCharacter.fbx`, and authored `/Game/CodexAutomationAuthoring/ControlRigControls_20260524182032/CR_SourceFkControl_20260524182032` with `--control-shape-name Default --control-shape-translation 0,6,0 --control-shape-rotation 0,0,45 --control-shape-scale 1.35,1.35,1.35`. Evidence: build log `.codexuefn/logs/Build-20260524222002-dfb47c94e8af40ca9209422843d77e66.log`, capability `.codexuefn/reports/Capability-20260524222027-245fca208.json`, author `.codexuefn/reports/AuthorAssets-20260524222040-fd24c5c2b.json`, validation `.codexuefn/reports/Validate-20260524222049-538d77448.json`, observation `.codexuefn/reports/Observe-20260524222057-d902943b3.json`, and crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524182000.json`. Validation passed with `unknown_is_pass=false`, `shape_name=Default`, `shape_resolved=true`, `shape_transform_present=true`, metadata translation `0,6,0`, scale `1.35,1.35,1.35`, runtime shape name match, and both initial/current local shape transforms matching metadata. Packet `.codexuefn/packets/20260524222247-40cc67b97.json`, export `.codexuefn/reports/ExecuteExport-20260524222247-40cc67b97.json`, verifier `.codexuefn/reports/VerifyUefn-20260524222314-b5be1727c.json`, pending-status `.codexuefn/reports/VerifyUefnPendingStatus-20260524222426-6da668c58.json`, and crash status `.codexuefn/reports/CrashStatus-20260524223146-e8955e4e4.json` prove approved direct UEFN host staging and hash preflight for the rig, skeletal mesh, and skeleton, while still keeping in-UEFN loading non-pass until UEFN Python runs the queued bridge; current bridge diagnostics allow the manual console bridge only when interpreter initialization is proven, and settings-only Python evidence is `not_proven_python_interpreter_not_initialized`.
Generated-reflection verifier `.codexuefn/reports/VerifyUefn-20260525091017-8fb3fa32d.json` confirms that UEFN's current-session Verse digest reflects the staged skeletal mesh dependency for this packet, but not the `ControlRigBlueprint` package or the `Skeleton` package, so Control Rig project ingestion remains non-passing until the Python bridge can run package load checks.

## Edge cases
Control Rig graph behavior beyond the implemented source-skeleton no-op rig, source-backed modular Blueprint creation, source-backed FK `EulerTransform` control fixture, strict default control-shape name/local-transform fixture, and `FRigUnit_SetTransform` root/named-bone fixtures is not proven by hierarchy metrics alone. Source mesh or skeleton changes invalidate golden-pose comparisons. Empty modular rigs without a source skeleton fail validation with unresolved `Root` connector/no sampled transforms. Arbitrary non-default control shape libraries, expensive rig units, arbitrary control libraries/control-shape UI layouts, module graph assembly, sequencer/gameplay integration, and runtime device interaction need targeted validation before export.

## Examples
Run `author-control-rig --path /Game/Path/CR_Asset --source /Game/Path/SK_Character --replace-existing`, then `validate` and `observe` the rig. For a source-backed modular Blueprint, add `--modular --source /Game/Path/SK_Character`. For a source-backed control fixture, add `--include-controls --control-target-bone HandLeft`; to validate authored shape UI metadata, also add `--control-shape-name Default --control-shape-translation 0,6,0 --control-shape-rotation 0,0,45 --control-shape-scale 1.35,1.35,1.35`. For a solve fixture, add `--solve-mode root-translation --translation 10,0,0` or `--solve-mode bone-translation --target-bone HandLeft --translation 0,0,5`. Require persisted hierarchy counts, runtime evaluator success, RigVM graph inventory, modular class evidence, control fixture evidence, strict shape resolve evidence, local shape transform match evidence, golden/expected-pose comparison, and rendered hierarchy/runtime-pose projections as applicable.

## Stop rules
Stop if generated class or hierarchy cannot be created and no waiver is approved.
