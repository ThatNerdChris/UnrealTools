# animations

## Scope
Inspect, repair, validate, and export animation assets.

## Non-goals
Do not judge animation readiness from a still frame. Do not modify skeleton compatibility blindly.

## Required tools
Use animation reports for duration, sampled keys, curves, notifies, root motion settings, sampled root transforms, per-bone local transform samples, pose skeleton projection images, filled material-slot CPU-skinned mesh projection images, live editor preview-scene frames, and skeleton/skeletal mesh/material dependencies.

## Required observations
Capture playback or deterministic pose evidence at start, midpoint, end, and key poses. Use live editor start/mid/end preview-scene frames when rendered appearance matters. Include before/after when repaired.

## Required measurements
Duration, frame/sample count, curve counts, notify count, root motion settings, root transform validity, per-bone sampled transform validity, dependency skeleton, bone-track coverage, compression status where available.

## Validators
Block on load failure, missing skeleton dependency, invalid sampled transforms, corrupt data, or unknown critical compatibility.

## Repair loop
Fix import/compression/root motion/notify issues in sandbox, resave, sample frames, validate, and compare against intended motion.

## UEFN compatibility notes
UEFN compatibility depends on skeleton, mesh, animation asset class, and post-export UEFN project verification. Keep it separate from UE playback. Publishing is out of scope.

## Switch/current-gen practices
Keep animation data efficient but preserve timing, contacts, and gameplay readability.

## LLM strengths
GPT can reason about motion quality from sampled clips.

## LLM weaknesses
It cannot prove rendered deformation quality from numeric transform samples alone.

## Failure modes
Wrong skeleton, broken root motion, missing notifies, compressed artifacts, invalid transforms, and mismatched mesh deformation.

## Approval requirements
Animation export needs skeleton dependency closure, root-track sampled validation, per-bone local transform validation, and post-export UEFN project verification.

## Logs and regression tests
Store animation report and sample observations. Regression test animation with target skeletal mesh.

## Current tested automation
FBX animation-only import with an explicit skeleton is exercised in the default smoke workflow. Latest report `.codexuefn/reports/ImportAssets-20260524141649-5b49aec9d.json` imported `AnimatedCharacter.fbx` into `/Game/CodexAutomationImportRegression/FbxSmoke_20260524101134/Animation` using the freshly imported skeleton `/Game/CodexAutomationImportRegression/FbxSmoke_20260524101134/AnimatedCharacter/AnimatedCharacter_Skeleton`, saved a real `AnimSequence`, and the smoke assertion required domain `animations`. Earlier explicit-skeleton import evidence is `.codexuefn/reports/ImportAssets-20260523142211-990678f64.json`. A negative animation-only import against an unsuitable source failed with diagnostic evidence in `.codexuefn/reports/ImportAssets-20260523142134-7d34e6135.json`. Asset-level animation validation reports loop state as not applicable because playback assets, montages, or gameplay policy control looping.

Fresh per-bone validation was exercised in latest full-smoke animation observation `.codexuefn/reports/Observe-20260524152546-e72244b49.json` against `/Game/CodexAutomationImportRegression/FbxSmoke_20260524111828/Animation/AnimatedCharacter`. The commandlet sampled start/mid/end root transforms and every skeleton bone through `UAnimSequence.GetBoneTransform` with `FSkeletonPoseBoneIndex`, reporting 18 bones, 18 bone tracks, 54 sampled transforms, 0 reference-pose fallback samples, and 0 invalid transforms. The same report rendered 12 PNGs from real UE data: 6 start/mid/end pose skeleton projections plus 6 filled material-slot CPU-skinned LOD0 projections with wire overlays. The skinned projection path resolved the mesh through the freshly imported skeleton/preview mesh dependencies, skinned 787 vertices over 904 triangles with 18 mapped bones, filled 904 triangles, drew 2712 overlay edges per view, resolved 11 skeletal material slots through `USkeletalMesh.GetMaterials` and `FSkeletalMeshModel.LODModels[0].Sections.MaterialIndex`, reported 0 unresolved material triangles and 11 distinct section material colors, and reported 0 invalid indices, 0 invalid influences, 0 zero-weight vertices, and 0 invalid local transforms. The approved export packet `.codexuefn/packets/20260524010443-18a578bed.json` and export report `.codexuefn/reports/ExecuteExport-20260524010443-18a578bed.json` wrote an earlier animation plus skeletal dependencies into `UEFN_Test_Here/Content`. UEFN bridge report `.codexuefn/reports/VerifyUefn-20260524010518-35bdfce3a.json` confirms host files exist but correctly fails ingestion with `uefn.remote_node_not_found` until the running UEFN editor exposes Python remote execution.

Live editor animation observation is also exercised by the focused gate `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -OnlyAnimationLivePreview`. Latest evidence imported the skeletal mesh and animation through `.codexuefn/reports/ImportAssets-20260524224640-a03f35925.json` and `.codexuefn/reports/ImportAssets-20260524224646-34e56551a.json`, then observed the animation through `.codexuefn/reports/LiveEditorObserve-20260524224652-5e4a24981.json` with `unknown_is_pass=false`, `visual_rendered_count=4`, `visual_failed_count=0`, one 768x768 `animation_editor_thumbnail_render`, and three 768x768 `animation_lit_preview_scene_frame` PNGs for `start`, `mid`, and `end`. The live frames are rendered by `FThumbnailPreviewScene + USkeletalMeshComponent single-node animation playback + FSceneViewFamily`, resolve the preview skeletal mesh and 11 material slots, and passed the smoke script's nonblank luma gates. Crash audit `.codexuefn/reports/RealSmokeCrashAudit-20260524184631.json` recorded zero new or changed real UE/UEFN crash dump directories. This proves real editor preview-scene playback frames using the skeleton preview mesh; it does not replace the commandlet transform and CPU-skinned projection evidence, and it is not a claim of interactive Persona viewport controls.

## Edge cases
Animation-only FBX import requires a matching skeleton path. Preview mesh resolution can change skinned visual evidence. Root-motion flags, notifies, curves, additive settings, and retargeting behavior need explicit validation if they matter for the asset.

## Examples
Import animation with `import --file .\test-assets\AnimatedCharacter.fbx --dest /Game/ImportedAnimations --kind animation --skeleton /Game/ImportedCharacters/AnimatedCharacter_Skeleton`, then run `observe --asset /Game/ImportedAnimations/AnimatedCharacter` for deterministic start/mid/end samples and `observe --asset /Game/ImportedAnimations/AnimatedCharacter --runtime editor` for the live editor animation thumbnail plus `animation_lit_preview_scene_frame` start/mid/end renders. Require root/per-bone samples, skinned material-slot projections against the intended preview mesh, and nonblank live editor preview frames before export.

## Stop rules
Stop if skeleton compatibility, root sampled transforms, per-bone sampled transforms, pose evidence, CPU-skinned mesh projection evidence, live preview-scene frames, or skeletal material-slot resolution cannot be verified. Do not claim interactive Persona viewport controls, gameplay playback, or golden-clip visual equivalence until a dedicated viewport/playback comparison harness captures it.
