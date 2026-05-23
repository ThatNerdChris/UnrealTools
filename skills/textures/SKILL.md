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

## UEFN compatibility notes
UEFN acceptance depends on asset class, package path, texture settings, and memory/publish validation. Treat UEFN publish-readiness as a separate gate.

## Switch/current-gen practices
Prefer efficient dimensions, mips enabled for world textures, correct compression, and restrained memory while preserving visual clarity.

## LLM strengths and weaknesses
GPT can reason about compression choices and usage. It cannot prove alpha, color space, or memory from a screenshot.

## Failure modes
Wrong sRGB, missing mips, oversized textures, bad alpha, normal maps imported as color, UI textures compressed poorly, or hidden material dependency issues.

## Approval requirements
Export packet must include texture validation and dependencies, especially materials using the texture.

## Logs and regression tests
Keep import settings and validation reports. Regression test export and target file hashes.

## Stop rules
Stop if source data is missing, license is unknown for downloaded textures, or memory risk cannot be bounded.
