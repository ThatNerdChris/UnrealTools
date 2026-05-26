# skeletal_meshes

## Scope
Inspect, repair, validate, and export skeletal mesh assets.

## Non-goals
Do not alter bones, weights, fingers, face, clothing edges, hair cards, sockets, or accessories without evidence.

## Required tools
Use skeletal mesh reports for skeleton, physics asset, LODs, imported bounds, skin weights, influence counts, bind-pose sanity, material-slot resolution, reference-skeleton projection images, and skin-weight influence histograms.

## Required observations
Capture front/back/side/top, wireframe, skeleton, weight, material, LOD, and representative pose/deformation views.

## Required measurements
Bone count, reference pose validity, weighted/unweighted vertices, max/average influences, vertices over influence thresholds, section summaries, materials, bounds, LOD data.

## Validators
Block on missing skeleton, unweighted vertices, invalid bind pose, failed load, unsupported class, or unknown critical deformation checks without waiver.

## Repair loop
Fix skeleton/weights/materials in sandbox only, validate after each step, and compare deformation-sensitive areas before/after.

## UEFN compatibility notes
UEFN skeletal support is version-sensitive. Treat UEFN validation and publish readiness as hard gates.

## Switch/current-gen practices
Use sensible influences and LODs. Preserve animation-critical silhouette and deformation zones.

## LLM strengths
GPT can identify suspicious deformation areas and plan checks.

## LLM weaknesses
It cannot prove weights or skeleton correctness from screenshots.

## Failure modes
Broken weights, missing bones, damaged fingers/face, bad sockets, physics asset mismatch, material slot changes, and LOD deformation pops.

## Approval requirements
Skeletal export needs skeleton/dependency closure, weight report, pose evidence, rollback, and any waivers.

## Logs and regression tests
Keep skeletal reports, pose captures, and CPU-skinned animation projection captures. Regression test with animation pose samples and the target skeletal mesh.

## Current tested automation
FBX skeletal mesh imports are exercised through real `UAssetImportTask` commandlets, including latest smoke report `.codexuefn/reports/ImportAssets-20260524141642-6346215b6.json` and earlier reports `.codexuefn/reports/ImportAssets-20260523142109-a94551209.json` and `.codexuefn/reports/ImportAssets-20260523142157-5f009d314.json`. The latest smoke import wrote `/Game/CodexAutomationImportRegression/FbxSmoke_20260524101134/AnimatedCharacter/AnimatedCharacter` plus its skeleton, and the smoke assertion required domain `skeletal_meshes` for the SkeletalMesh asset. Latest full-smoke direct skeletal observation report `.codexuefn/reports/Observe-20260524141655-10c70c516.json` produced reference-skeleton projections and a LOD0 skin-weight influence histogram; validation reported `unknown_is_pass=false`, 18 bones, 787 weighted vertices, 0 unweighted vertices, max 2 influences, 0 vertices over 4 or 8 influences, 11 resolved skeletal material slots, 11 LOD0 material sections, 904 section triangles, and 0 unresolved material triangles. The default smoke script asserts this direct skeletal mesh gate on the freshly imported FBX mesh, not only animation preview output. Latest animation observation `.codexuefn/reports/Observe-20260524141748-7776831a6.json` then used the same fresh import's skeleton/mesh dependencies and rendered filled material-slot CPU-skinned LOD0 projections with wire overlays, 787 vertices, 904 filled triangles, 2712 drawn overlay edges, 18 mapped bones, 11 resolved material slots, 11 distinct section material colors, and no invalid indices or influences. Focused live animation preview evidence `.codexuefn/reports/LiveEditorObserve-20260524224652-5e4a24981.json` now also renders start/mid/end `animation_lit_preview_scene_frame` images through a real `USkeletalMeshComponent` in an editor preview scene. Interactive Persona controls and golden-clip visual comparison remain future viewport/playback harness tasks.

## Edge cases
Skeleton assets may be imported beside a valid SkeletalMesh but remain unsupported as standalone export roots. Physics assets, sockets, morph targets, and complex material assignments need explicit evidence before relying on them. Good skin weights on a test pose do not prove every gameplay deformation.

## Examples
Import with `import --file .\test-assets\AnimatedCharacter.fbx --dest /Game/ImportedCharacters --kind skeletal-mesh`, then observe the SkeletalMesh root. Require reference-skeleton projections, skin-weight histogram, material-slot resolution, and no unweighted vertices before planning export.

## Stop rules
Stop if weight or skeleton data cannot be inspected for deformation-critical assets.
