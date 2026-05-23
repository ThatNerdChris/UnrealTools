# skeletal_meshes

## Scope
Inspect, repair, validate, and export skeletal mesh assets.

## Non-goals
Do not alter bones, weights, fingers, face, clothing edges, hair cards, sockets, or accessories without evidence.

## Required tools
Use skeletal mesh reports for skeleton, physics asset, LODs, imported bounds, skin weights, influence counts, and bind-pose sanity.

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

## LLM strengths and weaknesses
GPT can identify suspicious deformation areas and plan checks. It cannot prove weights or skeleton correctness from screenshots.

## Failure modes
Broken weights, missing bones, damaged fingers/face, bad sockets, physics asset mismatch, material slot changes, and LOD deformation pops.

## Approval requirements
Skeletal export needs skeleton/dependency closure, weight report, pose evidence, rollback, and any waivers.

## Logs and regression tests
Keep skeletal reports and pose captures. Regression test with animation pose samples.

## Stop rules
Stop if weight or skeleton data cannot be inspected for deformation-critical assets.
