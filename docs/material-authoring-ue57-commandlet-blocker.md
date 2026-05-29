# UE 5.7 Material Authoring Runtime Findings

Status: production-capable through the tested live UE editor runtime as of 2026-05-24. UE 5.7 commandlet-only material graph authoring remains blocked and is documented below as an unavailable runtime path, not as the production path.

## Capability

`author-material` and `author-material-instance` are production-capable only through the live UE editor runtime:

```powershell
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Asset --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Asset --base-color-texture /Game/Path/T_BaseColor --normal-texture /Game/Path/T_Normal --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Translucent --emissive-color 0.2,0.7,1,1 --opacity 0.55 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_Masked --emissive-color 0,0.2,0.05,1 --opacity-mask 0.6 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material --path /Game/Path/M_OrmWpo --orm-texture /Game/Path/T_ORM --world-position-offset 0,0,0.02 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_Asset --parent /Game/Path/M_Asset --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_Asset --parent /Game/Path/M_Asset --texture BaseColorTexture=/Game/Path/T_BaseColor --texture NormalTexture=/Game/Path/T_Normal --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_Translucent --parent /Game/Path/M_Translucent --emissive-color 1,0.3,0.05,1 --opacity 0.35 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-material-instance --path /Game/Path/MI_OrmWpo --parent /Game/Path/M_OrmWpo --orm-texture /Game/Path/T_ORM --world-position-offset 0,0,0.04 --runtime editor
dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- plan --asset /Game/Path/MI_Asset --runtime editor
```

The live editor path creates real `UMaterial` and `UMaterialInstanceConstant` packages, saves them in the UE sandbox project, runs a fresh live-editor validation pass, and records a commandlet validation baseline when planning export. Current tested material coverage includes scalar/vector parameters, a `TextureSampleParameter2D` named `BaseColorTexture` multiplied by the `BaseColor` vector parameter, a `TextureSampleParameter2D` named `NormalTexture` connected to `Normal`, a `TextureSampleParameter2D` named `OrmTexture` split through component masks into AmbientOcclusion/Roughness/Metallic, emissive color parameters connected to `EmissiveColor`, translucent opacity connected to `Opacity`, masked opacity-mask connected to `OpacityMask`, `WorldPositionOffset`, blend-mode reporting, and material-instance scalar/vector/texture overrides. The export command still uses the UE commandlet and `IAssetTools::MigratePackages`; the approved packet carries the live-editor validation override so the commandlet migration step does not silently treat unknown material graph state as pass.

`observe --runtime editor` now uses the same live editor C++ bridge to render deterministic material evidence from the actual saved assets: `material_graph_summary` diagrams from `UMaterial.GetExpressions` and root inputs, `material_preview_thumbnail` PNGs from UE's editor thumbnail renderer, `material_preview_scene_render` PNGs from `FMaterialThumbnailScene + FSceneViewFamily`, `material_instance_parameter_summary` diagrams from scalar/vector/texture override arrays, and `material_instance_parent_preview_comparison` PNGs. Raw parent `UMaterial` assets are rendered through a transient `UMaterialInstanceConstant` proxy because this UE 5.7 runtime reports no direct thumbnail renderer for class `Material`, while material instances do render through `ThumbnailTools::RenderThumbnail`. Commandlet material observation is allowed to render persisted instance override arrays, but commandlet graph observation must not be used as the approval gate for live-authored material graphs because UE 5.7 reloads those editor graphs as empty in commandlet mode.

Commandlet-only material graph creation remains blocked. UE 5.7 commandlets can create a material graph in memory, but a separate commandlet process reloads the saved `.uasset` with an empty graph. This is tracked as a runtime limitation, not a general project/runtime failure.

Material-function graph creation uses a different production gate. Live editor authoring plus separate live editor validation is now the supported runtime for generated material functions; commandlet graph validation is unavailable because UE 5.7 commandlets report empty material-function graphs even for stock engine functions. Generated material functions have direct host export evidence into UEFN Content and can satisfy Tier 1 staging integrity through `uefn-export-audit`. UEFN-visible package evidence is a separate Tier 2 `verify-uefn` reflection, Asset Registry, or CmdLink Asset Registry gate. See `docs/material-function-authoring-ue57-blocker.md`.

## Live Editor Evidence

- Base material authoring: `.codexuefn/reports/LiveEditorAuthor-20260524004413-fd89de480.json`
  - `runtime`: `live_unreal_editor_cpp_bridge`
  - operation: `create_material`
  - saved package: `/Game/CodexAutomationAuthoring/LiveMaterial_20260523204412/M_LiveEditorMaterial`
  - graph after authoring: `node_count = 3`, `edge_count = 3`
  - connected inputs: `BaseColor`, `Roughness`, `Metallic`
- Fresh live-editor validation: `.codexuefn/reports/LiveEditorValidate-20260524004424-cee06be5b.json`
  - `status`: `passed`
  - `runtime`: `live_unreal_editor_python`
  - `unknown_is_pass`: `false`
  - graph: `node_count = 3`, `edge_count = 3`
- Commandlet validation of the same material: `.codexuefn/reports/Validate-20260524004447-97513f364.json`
  - `status`: `failed`
  - issue: `material.graph_empty`
  - graph: `node_count = 0`, `edge_count = 0`
- Base material export plan with live validation override: `.codexuefn/reports/PlanExport-20260524004506-9e61389ea.json`
  - packet: `.codexuefn/packets/20260524004506-9e61389ea.json`
  - `validation_runtime_resolution.status`: `applied`
  - `validation.status`: `passed`

## Material Instance Evidence

- Material instance authoring: `.codexuefn/reports/LiveEditorAuthor-20260524004639-143d64dc5.json`
  - operation: `create_material_instance`
  - saved package: `/Game/CodexAutomationAuthoring/LiveMaterial_20260523204412/MI_LiveEditorMaterial`
- Fresh live-editor validation: `.codexuefn/reports/LiveEditorValidate-20260524004651-75337eab2.json`
  - `status`: `passed`
  - parent: `/Game/CodexAutomationAuthoring/LiveMaterial_20260523204412/M_LiveEditorMaterial`
  - scalar overrides: `Roughness`, `Metallic`
  - vector override: `BaseColor`
  - parent graph: `node_count = 3`, `edge_count = 3`
- Material instance export plan: `.codexuefn/reports/PlanExport-20260524004711-bbb7b3e86.json`
  - packet: `.codexuefn/packets/20260524004711-bbb7b3e86.json`
  - package files: base material and material instance
  - `validation.status`: `passed`
- Export after validator fix: `.codexuefn/reports/ExecuteExport-20260524004711-bbb7b3e86.json`
  - `status`: `completed`
  - `expected_file_count`: `2`
  - `existing_after_export_count`: `2`
  - `validation.runtime`: `live_unreal_editor_python`
  - `commandlet_validation_overridden`: `true`
- UEFN bridge attempts for the exported packet: `.codexuefn/reports/VerifyUefn-20260524005047-cacf93cfb.json`, `.codexuefn/reports/VerifyUefn-20260524005806-f48045344.json`
  - `status`: `failed`
  - issue: `uefn.remote_node_not_found`
  - cause: the currently open UEFN editor had not been restarted after remote-execution config was written
  - latest report includes host-side file preflight showing both expected material files exist under UEFN Content, but still does not claim UEFN asset ingestion
- Rollback manifest: `.codexuefn/rollback/20260524004711-bbb7b3e86/rollback.json`
  - rollback is pending for the two isolated material files because the open UEFN editor holds file handles
- Repeat smoke run: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring`
  - base material author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524005548-47239e2ac.json`, `.codexuefn/reports/LiveEditorValidate-20260524005600-b576c7f70.json`
  - material instance author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524005611-69f922718.json`, `.codexuefn/reports/LiveEditorValidate-20260524005623-34277252a.json`
  - editor-runtime plan packet: `.codexuefn/packets/20260524005636-5b2c175c0.json`

## Texture Graph and Normal-Map Evidence

- Texture-repair implementation rebuild log: `.codexuefn/logs/Build-20260524014837-c1bfede3eadf4f83bdc2da1404127c74.log`
- Imported normal-map fixture: `.codexuefn/reports/ImportAssets-20260524014543-cab3e3228.json`
  - source: `test-assets/CodexFlatNormal.png`
  - imported package: `/Game/CodexAutomationMaterialTests/CodexFlatNormal`
- Initial normal-texture material validation failure: `.codexuefn/reports/LiveEditorValidate-20260524014626-12b4ffeb1.json`
  - `compile_status`: `failed`
  - issue: imported texture used color settings, so UE rejected a Normal sampler for `/Game/CodexAutomationMaterialTests/CodexFlatNormal`
- Texture repair commandlet report and fresh validation: `.codexuefn/reports/RepairAssets-20260524014901-a39224cef.json`, `.codexuefn/reports/Validate-20260524014909-92363c5a6.json`
  - repaired settings: `compression = TC_Normalmap`, `srgb = false`, `lod_group = TEXTUREGROUP_WorldNormalMap`
  - fresh validation: `status = passed`, `unknown_is_pass = false`
- Textured material author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524014929-6c0a2452a.json`, `.codexuefn/reports/LiveEditorValidate-20260524014942-8627764d1.json`
  - `status`: `passed`
  - graph: `node_count = 6`, `edge_count = 6`
  - connected inputs: `BaseColor`, `Roughness`, `Metallic`, `Normal`
  - used textures: `/Game/CodexAutomationSmoke/T_CodexSmokeTexture`, `/Game/CodexAutomationMaterialTests/CodexFlatNormal`
  - property analysis reports one texture sample on `base_color` and one on `normal`
- Textured material instance author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524014958-daa6dce03.json`, `.codexuefn/reports/LiveEditorValidate-20260524015010-c2a90593c.json`
  - `status`: `passed`
  - parent graph: `node_count = 6`, `edge_count = 6`
  - texture overrides: `BaseColorTexture` and `NormalTexture`
- Textured material instance export: `.codexuefn/reports/PlanExport-20260524015034-88111f55f.json`, `.codexuefn/packets/20260524015034-88111f55f.json`, `.codexuefn/reports/ExecuteExport-20260524015034-88111f55f.json`
  - export result: `expected_file_count = 4`, `existing_after_export_count = 4`, `migration_event_count = 4`
  - dependencies migrated or confirmed: base material, material instance, repaired normal texture, and existing base color texture
- UEFN bridge attempt after export: `.codexuefn/reports/VerifyUefn-20260524015113-df9ac2a24.json`
  - host preflight found all 4 expected files under UEFN Content
  - The historical Python-load proof remained unproven with `uefn.remote_node_not_found`; current verification should report Tier 1 staging integrity or Tier 2 platform-aligned visibility instead of queuing a manual bridge.
- Rollback manifest: `.codexuefn/rollback/20260524015034-88111f55f/rollback.json`
  - manifest is ready but was not executed so the staged test files remain available for a UEFN restart/bridge pass
- Self-contained smoke run: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring`
  - capability: `.codexuefn/reports/Capability-20260524015550-819ab805a.json`
  - base-color texture import: `.codexuefn/reports/ImportAssets-20260524015713-125e3260e.json`
  - normal texture import/repair/validation: `.codexuefn/reports/ImportAssets-20260524015719-5a328e080.json`, `.codexuefn/reports/RepairAssets-20260524015724-649c5f9fb.json`, `.codexuefn/reports/Validate-20260524015732-41069d672.json`
  - material author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524015741-e08ecbcde.json`, `.codexuefn/reports/LiveEditorValidate-20260524015753-f4b01d468.json`
  - material instance author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524015804-893cd4b48.json`, `.codexuefn/reports/LiveEditorValidate-20260524015816-975327a5a.json`
  - editor-runtime plan packet: `.codexuefn/packets/20260524015829-81304e6d0.json`
- Updated self-contained smoke run after emissive/opacity coverage was added to the script:
  - capability: `.codexuefn/reports/Capability-20260524021320-00fce11c4.json`
  - textured material author/validation/plan: `.codexuefn/reports/LiveEditorAuthor-20260524021510-525239a87.json`, `.codexuefn/reports/LiveEditorValidate-20260524021607-878d9bfc1.json`, `.codexuefn/packets/20260524021559-9d1099c78.json`
  - advanced translucent material author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524021620-c892751cd.json`, `.codexuefn/reports/LiveEditorValidate-20260524021631-261c71ae9.json`
  - advanced translucent material instance author/validation/plan: `.codexuefn/reports/LiveEditorAuthor-20260524021644-0c7b64eb7.json`, `.codexuefn/reports/LiveEditorValidate-20260524021716-5ce31944c.json`, `.codexuefn/packets/20260524021708-35e3ac88b.json`
  - live validation result: `status = passed`, `unknown_is_pass = false`, `blend_mode = BLEND_Translucent`, `node_count = 5`, connected inputs `BaseColor`, `Metallic`, `Roughness`, `EmissiveColor`, and `Opacity`
  - packet result: accepted only the documented commandlet `material.graph_empty` baseline while keeping commandlet and live-editor evidence in the packet
- Updated self-contained smoke run after packed ORM/WPO coverage was added to the script:
  - ORM mask texture import/repair/validation: `.codexuefn/reports/ImportAssets-20260524022808-5ddb8f443.json`, `.codexuefn/reports/RepairAssets-20260524022831-bf7b559c5.json`, `.codexuefn/reports/Validate-20260524022839-c860d4283.json`
  - ORM/WPO material author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524023103-bfd41ef64.json`, `.codexuefn/reports/LiveEditorValidate-20260524023115-4dda8c1c0.json`
  - ORM/WPO material instance author/validation/plan: `.codexuefn/reports/LiveEditorAuthor-20260524023127-fdc34c9d2.json`, `.codexuefn/reports/LiveEditorValidate-20260524023200-f19980481.json`, `.codexuefn/packets/20260524023152-92783be34.json`
  - live validation result: `status = passed`, `unknown_is_pass = false`, `compile_status = passed`, `node_count = 8`, connected inputs `BaseColor`, `Metallic`, `Roughness`, `WorldPositionOffset`, and `AmbientOcclusion`
  - texture repair result: `compression = TC_Masks`, `srgb = false`, `lod_group = TEXTUREGROUP_World`
- Updated self-contained smoke run after material thumbnail and parent comparison coverage was re-run with the current default smoke gates:
  - capability: `.codexuefn/reports/Capability-20260524073833-3f96ac413.json`
  - texture import/repair evidence: `.codexuefn/reports/ImportAssets-20260524074622-fd5d54dd4.json`, `.codexuefn/reports/ImportAssets-20260524074627-5c696cebc.json`, `.codexuefn/reports/RepairAssets-20260524074638-98c246e51.json`, `.codexuefn/reports/Validate-20260524074646-d2acdc853.json`, `.codexuefn/reports/ImportAssets-20260524074633-384732d2c.json`, `.codexuefn/reports/RepairAssets-20260524074655-9fc10d3d2.json`, and `.codexuefn/reports/Validate-20260524074703-203a38439.json`
  - textured material instance validation/observation: `.codexuefn/reports/LiveEditorValidate-20260524074749-2f5cb898d.json`, `.codexuefn/reports/LiveEditorObserve-20260524074822-f761cdb3e.json`, output `.codexuefn/observations/20260524074822-022af5178`
  - translucent/emissive material instance validation/observation: `.codexuefn/reports/LiveEditorValidate-20260524074912-fb5f66a50.json`, `.codexuefn/reports/LiveEditorObserve-20260524074945-dedfedf9f.json`, output `.codexuefn/observations/20260524074945-1aaa8ace6`
  - ORM/WPO material instance validation/observation: `.codexuefn/reports/LiveEditorValidate-20260524075034-cae33941f.json`, `.codexuefn/reports/LiveEditorObserve-20260524075107-2a9a1e020.json`, output `.codexuefn/observations/20260524075107-105ca0ce1`
  - result: all three observations passed live validation with `unknown_is_pass=false`, `visual_status=rendered`, zero failed visuals, and rendered `material_graph_summary`, `material_preview_thumbnail`, `material_instance_parameter_summary`, and `material_instance_parent_preview_comparison` PNGs. Parent comparison used a transient `UMaterialInstanceConstant` proxy and recorded nonzero thumbnail deltas for each tested instance.
- Targeted preview-scene renderer evidence after adding the UE preview-scene path:
  - plugin build: `.codexuefn/logs/Build-20260524084307-b25c994e25e04e36935054d9b71ec6a4.log`
  - capability: `.codexuefn/reports/Capability-20260524084145-64d19cfee.json` reports `material_preview_scene_observation=true`
  - observation: `.codexuefn/reports/LiveEditorObserve-20260524084334-516317eec.json`, output `.codexuefn/observations/20260524084334-04f66a859`
  - result: the ORM/WPO material instance observation passed with `status=observation_bundle_ready`, `visual_rendered_count=5`, `visual_failed_count=0`, and a rendered `material_preview_scene_render` PNG at `.codexuefn/observations/20260524084334-04f66a859/_Game_CodexAutomationAuthoring_LiveMaterialSmoke_20260524033838_MI_CodexOrmWpo_20260524033838_material_preview_scene.png`. The image was rendered through `FMaterialThumbnailScene + FSceneViewFamily` at 768x768, recorded preview primitive `sphere`, and had `visible_pixel_fraction=1`.
- Full live material smoke after the preview-scene assertion was added:
  - command: `scripts/run-real-smoke.ps1 -SkipPluginInstallBuild -IncludeLiveMaterialAuthoring`
  - capability: `.codexuefn/reports/Capability-20260524084922-f12f96ddc.json`
  - textured material observation: `.codexuefn/reports/LiveEditorObserve-20260524085912-60b3ff603.json`, output `.codexuefn/observations/20260524085912-c43df4902`
  - translucent/emissive material observation: `.codexuefn/reports/LiveEditorObserve-20260524090042-8a933d1cc.json`, output `.codexuefn/observations/20260524090042-0775045a8`
  - ORM/WPO material observation: `.codexuefn/reports/LiveEditorObserve-20260524090209-4eda5c9c4.json`, output `.codexuefn/observations/20260524090209-177b13fd7`
  - result: all three observations passed with `status=observation_bundle_ready`, `visual_rendered_count=5`, `visual_failed_count=0`, and rendered `material_preview_scene_render` PNGs on disk. The smoke script now requires `material_preview_scene_render` in addition to graph, thumbnail, parameter, and parent-vs-instance comparison visuals.
- Crash-regression guard after the earlier material preview-scene renderer assert:
  - targeted observation: `.codexuefn/reports/LiveEditorObserve-20260524095324-e91b42ff2.json`, log `.codexuefn/logs/UnrealEditor-20260524095324-ac9d110404f64d4680e569c9050454b8.log`
  - result: the ORM/WPO material instance observation passed with `status=observation_bundle_ready`, validation `unknown_is_pass=false`, `visual_rendered_count=5`, `visual_failed_count=0`, and a 768x768 `material_preview_scene_render` through `FMaterialThumbnailScene + FSceneViewFamily` with `visible_pixel_fraction=1`. No new UE crash folder was created; the latest sandbox crash folder remained `UECC-Windows-DAF120474E91C1C7CD5E0FBAE1AAE415_0000` from 2026-05-24 04:42:07.

## Emissive, Opacity, and Blend-Mode Evidence

- Translucent emissive material author/initial validation: `.codexuefn/reports/LiveEditorAuthor-20260524020155-14caac3c7.json`, `.codexuefn/reports/LiveEditorValidate-20260524020208-162188571.json`
- Masked emissive material author/initial validation: `.codexuefn/reports/LiveEditorAuthor-20260524020225-0267c6571.json`, `.codexuefn/reports/LiveEditorValidate-20260524020237-5877d8a3f.json`
- Translucent emissive material instance author/initial validation: `.codexuefn/reports/LiveEditorAuthor-20260524020303-239474a05.json`, `.codexuefn/reports/LiveEditorValidate-20260524020315-3cdbca97e.json`
- Fresh commandlet validation after adding blend reporting: `.codexuefn/reports/Validate-20260524020631-65af91de4.json`
  - expected status: `failed`
  - reason: commandlet graph extraction still reports `material.graph_empty`
  - useful persisted data: `blend_mode = BLEND_Translucent` or `BLEND_Masked`, `opacity_mask_clip_value = 0.33329999446868896`, and material-instance scalar/vector override counts
- Fresh live-editor validation after adding blend reporting: `.codexuefn/reports/LiveEditorValidate-20260524020656-39057db8d.json`
  - `M_CodexTranslucentEmissive`: `status = passed`, `blend_mode = BLEND_Translucent`, `node_count = 5`, connected inputs `BaseColor`, `Metallic`, `Roughness`, `EmissiveColor`, and `Opacity`
  - `M_CodexMasked`: `status = passed`, `blend_mode = BLEND_Masked`, `node_count = 5`, connected inputs `BaseColor`, `Metallic`, `Roughness`, `EmissiveColor`, and `OpacityMask`
  - `MI_CodexTranslucentEmissive`: `status = passed`, `blend_mode = BLEND_Translucent`, parent graph `node_count = 5`, scalar overrides `Roughness`, `Metallic`, and `Opacity`, vector overrides `BaseColor` and `EmissiveColor`
- Advanced material export packet/report: `.codexuefn/packets/20260524020718-a695c3dee.json`, `.codexuefn/reports/ExecuteExport-20260524020718-a695c3dee.json`
  - export result: `expected_file_count = 2`, `existing_after_export_count = 2`, `migration_event_count = 2`
  - dependencies migrated or confirmed: translucent base material and translucent material instance
- UEFN bridge attempt after export: `.codexuefn/reports/VerifyUefn-20260524020805-d3e3883a8.json`
  - host preflight found both expected files under `UEFN_Test_Here/Content/CodexAutomationAuthoring/AdvancedMaterial_202605240202`
  - The historical Python-load proof remained unproven with `uefn.remote_node_not_found`; current verification should report Tier 1 staging integrity or Tier 2 platform-aligned visibility instead of queuing a manual bridge.
- Rollback manifest: `.codexuefn/rollback/20260524020718-a695c3dee/rollback.json`
  - manifest is ready but was not executed so the staged test files remain available for a UEFN restart/bridge pass

## Packed ORM and WPO Evidence

- Mask texture import/repair/validation: `.codexuefn/reports/ImportAssets-20260524022224-dd41dae46.json`, `.codexuefn/reports/RepairAssets-20260524022234-57a7a5a18.json`, `.codexuefn/reports/Validate-20260524022242-14eb36ff3.json`
  - repaired settings: `compression = TC_Masks`, `srgb = false`, `lod_group = TEXTUREGROUP_World`, `mip_gen_settings = TMGS_FromTextureGroup`
- ORM/WPO material author/validation: `.codexuefn/reports/LiveEditorAuthor-20260524022309-94ef18e4c.json`, `.codexuefn/reports/LiveEditorValidate-20260524022323-c97d12d7e.json`
- ORM/WPO material instance author/validation/plan: `.codexuefn/reports/LiveEditorAuthor-20260524022341-f16ed27c5.json`, `.codexuefn/reports/LiveEditorValidate-20260524022417-441bc79ff.json`, `.codexuefn/packets/20260524022409-f925175ca.json`
  - `status = passed`, `unknown_is_pass = false`, `compile_status = passed`, `blend_mode = BLEND_Opaque`, `node_count = 8`, `edge_count = 8`
  - connected inputs: `BaseColor`, `Metallic`, `Roughness`, `WorldPositionOffset`, and `AmbientOcclusion`
  - instance overrides: vector `BaseColor` and `WorldPositionOffset`, texture `OrmTexture`
- ORM/WPO export and UEFN bridge attempt: `.codexuefn/reports/ExecuteExport-20260524022409-f925175ca.json`, `.codexuefn/reports/VerifyUefn-20260524022457-112914f2d.json`
  - export result: `expected_file_count = 3`, `existing_after_export_count = 3`
  - host preflight found the parent material, instance, and repaired mask texture under UEFN Content
  - The historical Python-load proof remained unproven with `uefn.remote_node_not_found`; current verification should report Tier 1 staging integrity or Tier 2 platform-aligned visibility instead of queuing a manual bridge.

## Commandlet Blocker Evidence

- In-process commandlet authoring report: `.codexuefn/reports/AuthorAssets-20260523153104-92a5d7e76.json`
  - `status`: `completed`
  - material graph: `node_count = 2`, `edge_count = 2`
  - expression collection: `editor_only_expression_collection_count = 2`
- Fresh commandlet reload validation report: `.codexuefn/reports/Validate-20260523153112-460477447.json`
  - `status`: `failed`
  - issue: `material.graph_empty`
  - material graph: `node_count = 0`, `edge_count = 0`
  - expression collection: `editor_only_expression_collection_count = 0`

## Attempts

- Created materials with `UMaterialFactoryNew::FactoryCreateNew`.
- Created expressions with `UMaterialEditingLibrary::CreateMaterialExpression`.
- Connected root inputs through `UMaterialEditorOnlyData`.
- Marked material, editor-only data, expressions, and package dirty.
- Tested expression outers under both `UMaterial` and `UMaterialEditorOnlyData`.
- Tested `GEditor->SavePackage`, `UPackage::SavePackage`, and `UEditorLoadingAndSavingUtils::SavePackages`.
- Tested `LoadObject(..., LOAD_EditorOnly)` during validation.
- Duplicated `/Engine/BasicShapes/BasicShapeMaterial`, edited parameter defaults, saved, and revalidated.
- Investigated UE 5.7 source for `UMaterial::PostLoad`, `UMaterialInterfaceEditorOnlyData::Serialize`, `FPackageHarvester`, optional object saving, and legacy `Expressions_DEPRECATED` migration.
- Tested direct access to legacy material fields by compiling with a private access override; the commandlet could set the fields in memory, but they were not serialized into the saved package and did not survive fresh reload.
- Researched open-source UE AI-agent/MCP implementations, including `tumourlove/monolith`, `db-lyon/ue-mcp`, `ChiR24/Unreal_mcp`, and `PRQELT/Autonomix`.
- Tested the `db-lyon/ue-mcp`-style manual expression path (`NewObject` plus `Material->GetExpressionCollection().AddExpression`) in this commandlet. The authoring process reported a valid graph in memory, but a separate fresh validation commandlet reloaded an empty graph.
- Tested the same authoring intent through a full UE editor process. This path persisted material graph data and passed fresh live-editor validation.

## Current Reason

UE 5.7 stores material graph data in `UMaterialEditorOnlyData`, which is an optional editor-only object. In commandlet saves, the graph expressions and root input links created through the public editor APIs are present in memory and compile there, but they are not written back into the `.uasset` in a way that a fresh commandlet load recovers.

The full UE editor runtime does persist the same practical material and material instance workflow in the sandbox project. Therefore the project uses commandlets for deterministic migration/export and a live UE editor runtime for material graph authoring and validation.

## Safe Behavior

- Commandlet validation treats a material or material-instance parent with an extracted empty graph and no connected root inputs as `material.graph_empty`.
- `author-material --runtime commandlet` and `author-material-instance --runtime commandlet` remain blocked by fresh validation.
- `author-material --runtime editor` and `author-material-instance --runtime editor` require a fresh live-editor validation report with `unknown_is_pass=false`.
- `plan --runtime editor` records the commandlet baseline and applies the live-editor validation override only when the live validation passed cleanly.
- Export still requires an approved packet, host evidence, source/destination checks, rollback manifest creation, and UE-side migration.

## Remaining Work

- UEFN Python package-load proof is optional and currently unclaimed unless an already-open UEFN editor advertises a remote-execution node. The production gates are Tier 1 `uefn-export-audit` after export and, when needed, Tier 2 `verify-uefn` reflection, Asset Registry, or CmdLink Asset Registry visibility.
- The pending rollback for `.codexuefn/rollback/20260524004711-bbb7b3e86/rollback.json` should be rerun after UEFN releases the file handles.
- Interactive Material Editor viewport UI capture remains unimplemented. Material functions and layered material functions are authored and reload-validated through the live editor runtime; commandlet graph validation remains blocked by the UE 5.7 material-function runtime blind spot, and direct host export into UEFN Content is Tier 1 staging evidence when paired with `uefn-export-audit`. See `docs/material-function-authoring-ue57-blocker.md`. UE thumbnail preview, `FMaterialThumbnailScene + FSceneViewFamily` preview-scene rendering, and parent-vs-instance thumbnail comparison are now tested; they are deterministic editor-rendered evidence, but they are not the same as controlling the open Material Editor tab viewport.
