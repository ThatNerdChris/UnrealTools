# downloaded_assets_quarantine

## Scope
Quarantine, identify, record, scan, import, validate, and approve downloaded or external assets before they can enter sandbox production or UEFN export.

## Non-goals
Do not import downloaded assets directly into UEFN. Do not assume license, provenance, or safety from filename or source website.

## Required tools
Use `codex-uefn quarantine add`, `codex-uefn import`, SHA-256 hashing, metadata JSON, file type checks, license/source fields, import settings, preflight risk gates, and domain validators after sandbox import.

## Required observations
Inspect file type, contents, source URL, license text, creator/owner, dependency files, and suspicious extras before import.

## Required measurements
Hash, byte size, extension, detected type/family, recommended import method, source URL, license, attribution, file-signature checks, dependency/sidecar scan results, suspicious-content findings, import path/settings, imported assets, dependencies, and validation results.

## Validators
Block on unknown or incompatible license, missing provenance, stale or old-schema quarantine metadata, missing post-import provenance registry records, hash mismatch, suspicious executable/script/archive content, unsupported type, failed import, or UEFN validation errors.

## Repair loop
Quarantine first, import into the UE sandbox, normalize settings, validate domain data, repair assets, record provenance, then plan export.

## UEFN compatibility notes
No downloaded asset becomes export-eligible until sandbox import, validation, dependency closure, approval, and rollback are complete.

## Switch/current-gen practices
Normalize assets to efficient mesh/texture/audio/material settings suitable for Switch while preserving quality.

## LLM strengths
GPT can summarize licenses and flag risk.

## LLM weaknesses
Official license text and file hashes are source of truth.

## Failure modes
Bad license, missing attribution, malware-like extras, hidden dependencies, oversized assets, wrong import settings, and unsupported UEFN features.

## Approval requirements
Approval packet must include quarantine metadata, license/provenance, host import provenance registry evidence, import settings, validation, dependencies, and any waivers.

## Logs and regression tests
Keep quarantine metadata and import validation reports. Regression test by revalidating imported assets before export.

## Current tested automation
The current `.codexuefn/quarantine/` contains real metadata records for PNG, JPG, TGA, TIFF, GLB, sidecar glTF, eligible USDA/USDC/USDZ/Alembic, FBX static mesh, FBX skeletal mesh, FBX animated character, WAV/OGG/FLAC/AIFF smoke audio, OBJ static mesh, and blocked script assets. Current schema `1.1.0` records SHA-256, stored file, source URL text, license text, attribution, byte size, extension, detected type/family, recommended import method, file-signature checks, dependency/sidecar scan results, stored sidecar copies, suspicious-content findings, `importEligible`, and `exportEligible=false`. Real imports were executed through commandlets with quarantine metadata preserved in import reports; latest smoke evidence includes PNG import `.codexuefn/reports/ImportAssets-20260524184657-1f192d457.json`, JPG/TGA/TIFF import `.codexuefn/reports/ImportAssets-20260524184808-ff9e7f32a.json`, OBJ import `.codexuefn/reports/ImportAssets-20260524184909-888167e08.json`, WAV import `.codexuefn/reports/ImportAssets-20260524185757-d861e6adc.json`, OGG/FLAC/AIFF import `.codexuefn/reports/ImportAssets-20260524185910-61bbb916f.json`, FBX static import `.codexuefn/reports/ImportAssets-20260524185048-00ec656a5.json`, FBX skeletal import `.codexuefn/reports/ImportAssets-20260524190018-60c00b47a.json`, FBX animation import `.codexuefn/reports/ImportAssets-20260524190025-5d3d443be.json`, USDA import `.codexuefn/reports/ImportAssets-20260524185426-d792d470b.json`, USDC import `.codexuefn/reports/ImportAssets-20260524185537-0c73847c1.json`, USDZ import `.codexuefn/reports/ImportAssets-20260524185647-cee44f581.json`, and Alembic import `.codexuefn/reports/ImportAssets-20260524185255-54b6f1c22.json`. Import success writes `.codexuefn/provenance/` records that bind the UE package/object path to the quarantined source hash, quarantine ID, import settings, import method, and source-file hash. The default smoke script now proves gate coverage for multiple imported classes: Texture2D packet `.codexuefn/packets/20260524184757-ed86b56e2.json`, StaticMesh packet `.codexuefn/packets/20260524185026-4167b70fb.json`, Alembic StaticMesh packet `.codexuefn/packets/20260524185414-85e22d852.json`, and SoundWave packet `.codexuefn/packets/20260524185858-43bc57465.json` all passed `provenance_gate`; packet `.codexuefn/packets/20260524185036-f46e4450c.json` blocked with `provenance.record_missing` after the static-mesh provenance record was temporarily moved. The blocked fixture `test-assets/CodexBlockedScript.ps1` has metadata `.codexuefn/quarantine/24315f895826643cf7b6aad05cb62ef15dab2d9b4223e48605f26a937004cb3d/metadata.json` with `riskSeverity=blocked` and risk code `quarantine.executable_or_script_extension`; import preflight `.codexuefn/reports/ImportAssetsPreflight-20260524185425-9a4f3e72d.json` fails before UE launch with explicit provenance, license, type, risk, and eligibility errors. The duplicate audio preflight report `.codexuefn/reports/ImportAssets-20260524190012-1dfa234cf.json` proves same-basename sources fail with `imported_asset_count=0` and `import.duplicate_destination_in_request`.

FBX import settings are now part of the audited import surface. Targeted smoke `.codexuefn/reports/ImportAssets-20260524233427-667cea186.json` preserves quarantine metadata and proves requested/effective `UFbxImportUI` settings for `test-assets\BlenderCube.fbx`; raw validation `.codexuefn/reports/Validate-20260524233433-399f5a354.json` failed closed when UE left the requested lightmap UV channel unavailable; repair and post-repair validation `.codexuefn/reports/RepairAssets-20260524233442-76d95a54c.json` and `.codexuefn/reports/Validate-20260524233500-019073401.json` prove the sandbox asset was normalized before approval/export. The repaired quarantined asset then passed packet/export/host-verifier evidence through `.codexuefn/packets/20260524234104-01c616b45.json`, `.codexuefn/reports/ExecuteExport-20260524234104-01c616b45.json`, and `.codexuefn/reports/VerifyUefn-20260524234345-1c583d2ac.json`, which confirms the staged UEFN file hash/size but not in-UEFN loading.

GLB is now an eligible commandlet-backed mesh source when dependency inspection passes. Latest smoke evidence `.codexuefn/reports/ImportAssets-20260524185055-626654fc9.json` imported `test-assets/CodexTriangle.glb` through `UAssetImportTask`, preserved the quarantine metadata and `InterchangeAssetImportData`, and saved a real `StaticMesh`; observation `.codexuefn/reports/Observe-20260524185101-0e5fd9fea.json` passed with `unknown_is_pass=false`, 13 rendered visuals, and 0 failed visuals. The GLB-derived package also passed packet/export/hash-preflight evidence through `.codexuefn/packets/20260524150018-6dd615905.json`, `.codexuefn/reports/ExecuteExport-20260524150018-6dd615905.json`, and `.codexuefn/reports/VerifyUefn-20260524150048-29ee6f8cb.json`.

Sidecar `.gltf` is eligible only when every local URI sidecar is copied into quarantine storage and validated before UE launch. Metadata `.codexuefn/quarantine/a4194fe1bec3a4e444a517d82690f11fe0a4ba5c996253bdca5a99abd9e389a4/metadata.json` records `CodexTriangle.bin`, `storedSidecarCopyStatus=passed`, `storedCopyStatus=copied`, and matching source/stored SHA-256. `.codexuefn/reports/ImportAssets-20260524162720-883b77ae0.json` imported the quarantined `.gltf` through `UAssetImportTask`; `.codexuefn/reports/Observe-20260524162747-2a4d4ab11.json` passed with 13 rendered static-mesh visuals; `.codexuefn/reports/ImportAssetsPreflight-20260524163356-f2a12dc4c.json` proves a missing stored sidecar blocks before Unreal launch.

Text USD/USDA is eligible only when the dependency model is `usd_text_asset_path_sidecar_scan` and reports no blocking issues. Fixture `test-assets/CodexTriangle.usda` imported through `UAssetImportTask` with `USDImporter` and `InterchangeOpenUSD` enabled, then observed and packet-planned in the latest smoke through `.codexuefn/reports/ImportAssets-20260524173738-f136de2a3.json`, `.codexuefn/reports/Observe-20260524173744-35b627f32.json`, and `.codexuefn/packets/20260524173838-0d726946e.json`; earlier direct UEFN Content export evidence remains `.codexuefn/reports/ExecuteExport-20260524172712-4611b8dfa.json`. Binary/container USD (`.usdc`, `.usdz`) is eligible for tested embedded single-file fixtures when the dependency model is `single_file_or_embedded_dependencies`; evidence is `.codexuefn/quarantine/5426a92414adb0dafec1bebb03329cbb05109e896cda86468b63d4c66b186e7b/metadata.json`, `.codexuefn/quarantine/5eb0181163d3306b349c81cca3fd7ec5215d7db1ae88294dfea986f6bc06cd1c/metadata.json`, `.codexuefn/reports/ImportAssets-20260524181707-1c2b51816.json`, `.codexuefn/reports/ImportAssets-20260524181842-40ee899aa.json`, and `.codexuefn/reports/ExecuteExport-20260524182016-9690bd8f3.json`. Alembic (`.abc`) is eligible for tested Ogawa single-file fixtures when the dependency model is `single_file_or_embedded_dependencies`; evidence is `.codexuefn/quarantine/23aca4d1c33170d42910a4303baf61557a89bf68c69d59a054dd0a6d6a292788/metadata.json`, `.codexuefn/reports/ImportAssets-20260524183301-75338624e.json`, `.codexuefn/reports/RepairAssets-20260524183455-f50988efe.json`, `.codexuefn/reports/Observe-20260524183522-7a5baeb73.json`, and `.codexuefn/reports/ExecuteExport-20260524183625-8a0b74f93.json`.

## Edge cases
Old-schema quarantine records, stale extension classification, missing source URLs, unknown licenses, changed source hashes, script/archive sidecars, missing OBJ/glTF/USD sidecar dependencies, unsupported sources, moved provenance records, and raw imported assets that fail domain validation all block import or export. A successful UE import is not enough; the host provenance registry and post-import validation must remain stable through plan and export.

## Examples
Run `quarantine add --file .\Downloads\Asset.fbx --source-url <url> --license <license> --attribution <name>`, then `import --file .\Downloads\Asset.fbx --dest /Game/Imported --kind static-mesh`. Plan export only after the packet shows a passing `provenance_gate`; verify blocked fixtures fail before UE launch.

## Stop rules
Stop if license/provenance is unknown, source is suspicious, file type is unsupported, or validation cannot be completed.
