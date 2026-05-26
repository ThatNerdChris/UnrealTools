# textures

## Scope
Inspect, normalize, validate, and export texture assets.

## Non-goals
Do not assume a texture is platform-ready from appearance alone. Do not bypass quarantine for downloaded images.

## Required tools
Use quarantined image import when starting from external source files, then texture reports for dimensions, source data, format, compression, mip settings, sRGB, LOD group, virtual texture setting, memory estimate, and source hash.

## Required observations
Inspect the actual texture, alpha channel when relevant, mip behavior, material usage, and before/after compression artifacts.

## Required measurements
Width, height, power-of-two status, source format, pixel format, memory estimate, mip settings, compression type, sRGB, LOD group, dependency users.

## Validators
Block on missing source, unreadable texture, unsupported class, corrupt package, or validation errors. Warn on non-power-of-two or large dimensions unless project policy makes them hard gates.

## Repair loop
Normalize import settings, compression, sRGB, LOD group, and mips in sandbox; rerun validation and material dependency checks.

Use `repair-texture --asset /Game/Path/T_Name --normal-map` for imported normal maps that UE initially treats as color textures. This sets the real `UTexture2D` to `TC_Normalmap`, `sRGB=false`, `TEXTUREGROUP_WorldNormalMap`, saves the package, and reruns fresh commandlet validation.

Use `repair-texture --asset /Game/Path/T_ORM --compression masks --srgb false --lod-group world` for packed ORM/mask textures before wiring them into material mask samplers. This sets the real `UTexture2D` to `TC_Masks`, disables sRGB, saves the package, and reruns fresh commandlet validation.

## UEFN compatibility notes
UEFN acceptance depends on asset class, package path, texture settings, and post-export UEFN project verification. Publishing and memory calculation are out of scope for this project.

## Switch/current-gen practices
Prefer efficient dimensions, mips enabled for world textures, correct compression, and restrained memory while preserving visual clarity.

## LLM strengths
GPT can reason about compression choices and usage.

## LLM weaknesses
It cannot prove alpha, color space, or memory from a screenshot.

## Failure modes
Wrong sRGB, missing mips, oversized textures, bad alpha, normal maps imported as color, UI textures compressed poorly, or hidden material dependency issues.

## Approval requirements
Export packet must include texture validation and dependencies, especially materials using the texture.

## Logs and regression tests
Keep import settings, repair reports, and validation reports. Regression test export and target file hashes.

Tested evidence: `test-assets/CodexBaseColor.png` is part of the default real smoke workflow. Latest PNG import report `.codexuefn/reports/ImportAssets-20260524141136-2e4d199e5.json` saved the real `UTexture2D`; observation report `.codexuefn/reports/Observe-20260524141141-a288a0d9e.json` rendered one `texture_source_preview` PNG and validated `unknown_is_pass=false`, source dimensions 4x4, platform dimensions 32x32, `source_format=BGRA8`, `compression=TC_Default`, `sRGB=true`, and `power_of_two=true`. Packet `.codexuefn/packets/20260524141235-e2689f768.json` proves the imported Texture2D passed the host provenance gate. The default smoke also imports `test-assets/CodexFormatSmokeJpeg.jpg`, `test-assets/CodexFormatSmokeTga.tga`, and `test-assets/CodexFormatSmokeTiff.tif`; report `.codexuefn/reports/ImportAssets-20260524141246-b49ce57a1.json` proves JPG and TGA imported through `FImageUtils::CreateTexture` while TIFF imported through `UAssetImportTask`, and observation `.codexuefn/reports/Observe-20260524141253-de4d0139e.json` rendered three `texture_source_preview` PNGs with source dimensions 8x8 and `source_format=BGRA8`. The smoke script asserts source data availability, positive source dimensions, rendered PNG bytes, expected image import methods, and no new/changed real crash dump directories through `.codexuefn/reports/RealSmokeCrashAudit-20260524101126.json`; host-only crash status `.codexuefn/reports/CrashStatus-20260524142948-7ced994d7.json` currently passes against that audit. `test-assets/CodexFlatNormal.png` was quarantined/imported in the latest live material smoke through `.codexuefn/reports/ImportAssets-20260524074627-5c696cebc.json`, repaired through `.codexuefn/reports/RepairAssets-20260524074638-98c246e51.json`, and passed fresh validation in `.codexuefn/reports/Validate-20260524074646-d2acdc853.json`. The same material smoke path imported a packed ORM fixture through `.codexuefn/reports/ImportAssets-20260524074633-384732d2c.json`, repaired it through `.codexuefn/reports/RepairAssets-20260524074655-9fc10d3d2.json`, and passed fresh validation in `.codexuefn/reports/Validate-20260524074703-203a38439.json` with `TC_Masks` and `sRGB=false`.

## Edge cases
Normal maps imported as color textures can compile-fail downstream materials. ORM or mask textures need non-color settings. Tiny test textures can expand to platform dimensions, so validate both source and platform metadata. Missing source data blocks source-preview evidence.

## Examples
Quarantine and import a PNG/JPG/TGA/TIFF, run `observe --asset /Game/ImportedTextures/T_BaseColor`, and require a `texture_source_preview`. TIFF should go through `UAssetImportTask`; JPG/TGA/PNG can use `FImageUtils::CreateTexture` when source bytes are supported by the bridge. For a normal map, run `repair-texture --asset /Game/ImportedTextures/T_Normal --normal-map`, then validate before using it in a material.

## Stop rules
Stop if source data is missing, license is unknown for downloaded textures, or memory risk cannot be bounded.
