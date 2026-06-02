# Test Assets

This directory contains small fixtures for import, validation, repair, and observation tests. Fixtures should be synthetic, maintainer-owned, or otherwise clearly licensed for public redistribution.

Do not add downloaded marketplace assets, private project content, account-specific files, or third-party assets without a compatible license and a note in this file.

## Current Fixtures

- `GeneratedGrid.obj`, `GeneratedQuad.obj` - simple text OBJ geometry fixtures generated for local import tests.
- `CodexTriangle.gltf`, `CodexTriangle.glb`, `CodexTriangle.bin` - minimal triangle glTF/glb fixtures for format coverage.
- `CodexTriangle.usda`, `CodexTriangle.usdc`, `CodexTriangle.usdz` - minimal USD fixtures for ASCII, crate, and package import paths.
- `CodexTriangle.abc` - minimal Alembic fixture for import-path coverage.
- `CodexBaseColor.png`, `CodexFlatNormal.png`, `CodexFormatSmokeJpeg.jpg`, `CodexFormatSmokeTga.tga`, `CodexFormatSmokeTiff.tif` - synthetic texture fixtures.
- `SW_CodexSmokeTone.wav`, `SW_CodexSmokeTone.ogg`, `SW_CodexSmokeTone.flac`, `SW_CodexSmokeTone.aiff`, `SW_CodexSmokeToneOgg.ogg`, `SW_CodexSmokeToneFlac.flac`, `SW_CodexSmokeToneAiff.aiff` - synthetic tone fixtures.
- `AnimatedCharacter.fbx`, `BlenderCube.fbx` - local test FBX fixtures maintained for import and animation coverage. Replace or regenerate before public release if maintainer ownership cannot be confirmed.
- `CodexBlockedScript.ps1` - inert script fixture used to verify unsafe import rejection.

## Binary Storage

Binary fixture formats are covered by Git LFS through `.gitattributes`. When adding or replacing fixtures, confirm `git check-attr` reports `filter: lfs` for binary formats and use `git lfs ls-files` to verify newly tracked binary fixtures are stored as LFS objects.
