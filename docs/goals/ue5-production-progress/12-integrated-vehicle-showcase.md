# Integrated Vehicle Showcase Progress

## Requirements Covered
- From-scratch UE5 animated layered subsurface vehicle paint material.
- From-scratch trailing Niagara fire/spark effect with magenta flames and sparks.
- From-scratch simple skeletal car mesh with weighted wheels that can turn.
- Vehicle Control Rig with forward/reverse wheel spin and left/right steering controls.
- Offline-generated engine, acceleration, braking, and hard-turn audio imported as UE `SoundWave` assets.
- Integrated Blueprint combining the skeletal car, paint material, tailpipe Niagara effect, Control Rig metadata, and audio assets.
- Stable visible editor-open flow for user review.
- Focused validation, visual observation, crash/status audit, and UEFN export-only delivery for the integrated showcase.

## Current Status
- Repaired after the user-reported failure. The prior accepted screenshot is invalidated because it showed a tiny/dark car on a black void with overexposed magenta VFX dominating the frame.
- Root cause for the immediate editor exit was identified in the visible-open helper: `.codexuefn/scripts/OpenVehicleShowcaseForUser.py` passed an invalid callable/generated-class value to `EditorLevelLibrary.spawn_actor_from_class`, re-raised the Python error, and the `-ExecutePythonScript` session then quit the editor.
- The visible review path is now changed to a normal Unreal Editor launch plus a remote editor command. The last process check showed `UnrealEditor` PID `17236`, `Responding: true`, running from `C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe`.
- `/Game/CodexVehicleShowcase/Blueprints/BP_CodexMagentaTrailCar_Showcase` is opened in the editor for review.
- The repaired live Blueprint observation passed with a neutral floor/backdrop, a front-side camera angle, readable car scale, and a bounded magenta dominance gate. Final metrics include `magenta_bright_pixel_fraction=0.10107135474969062` against max `0.58`, `luma_std_dev=62.82338327659341`, `neutral_floor_added=true`, and `neutral_backdrop_added=true`.
- Final UE5 and documentation gates are green for this scoped pass: `ue5-production-audit`, `builddoc-audit`, `crash-status`, explicit showcase `uefn-export-audit`, broad current hash-backed `uefn-export-audit`, `dotnet build -c Release`, plugin build, skill contract check, and `git diff --check`.

## Files/Assets Changed
- Modified `.codexuefn/scripts/OpenVehicleShowcaseForUser.py` so the visible-open helper validates the generated Actor class, falls back to `spawn_actor_from_object`, keeps the editor usable on failure, and stops rethrowing script exceptions that close the visible review session.
- Modified `src/CodexUefnTools.Cli/Program.cs` to expose and tune the from-scratch showcase workflow, including darker animated subsurface paint defaults and parent material output gains: `OutputBaseColorGain=0.84`, `OutputEmissiveGain=0.26`, and `OutputReliefGain=0.42`.
- Modified `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationCommandlet.cpp` to add more authored car mesh detail, darker paint vertex colors, improved Blueprint composition, and a smaller better-positioned tailpipe Niagara component.
- Modified `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationBPLibrary.cpp` so live Actor Blueprint observation uses a neutral floor/backdrop, better camera and lighting, material/shader precompile barriers, captured primitive evidence, and a fail-closed magenta overdominance gate.
- Previously added native vehicle Control Rig support files remain part of this workflow: `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Public/CodexVehicleControlRigUnits.h`, `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexVehicleControlRigUnits.cpp`, `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Public/CodexVehicleShowcaseDriveComponent.h`, and `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexVehicleShowcaseDriveComponent.cpp`.
- Generated offline audio source files under `C:\Users\user\Desktop\UnrealTools\generated\vehicle_showcase_audio`.
- UE5 showcase assets authored under `/Game/CodexVehicleShowcase`: the integrated Blueprint, skeletal car, Control Rig, Niagara system, two VFX shard meshes, five materials, and four SoundWave assets.
- Latest UEFN export writes the current showcase package set under `C:\Users\user\Documents\Fortnite Projects\UEFN_Test_Here\Content\CodexVehicleShowcase`.

## Tests Or Commands Run
- Re-read the authoritative spec: `C:\Users\user\Desktop\UnrealTools\docs\goals\ue5-production-grade-full-spec.md`.
- Inspected the rejected screenshot and the current Unreal log at `C:\Users\user\AppData\Local\UnrealEngine\5.7\Saved\Logs\Unreal_5_Test_Here.log`.
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- install-plugin --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- build-plugin --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- author-production-material --path /Game/CodexVehicleShowcase/Materials/M_AnimatedSubsurfaceMagentaPaint --style animated-subsurface-car-paint --replace-existing --restart-editor --timeout-seconds 720 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- author-vehicle-skeletal-mesh --path /Game/CodexVehicleShowcase/Vehicles/SK_CodexMagentaTrailCar --replace-existing --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- validate --asset /Game/CodexVehicleShowcase/Vehicles/SK_CodexMagentaTrailCar --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- author-assets --asset /Game/CodexVehicleShowcase/Blueprints/BP_CodexMagentaTrailCar_Showcase --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- observe --asset /Game/CodexVehicleShowcase/Blueprints/BP_CodexMagentaTrailCar_Showcase --runtime editor --restart-editor --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- ue5-editor-inspect --asset /Game/CodexVehicleShowcase/Blueprints/BP_CodexMagentaTrailCar_Showcase --json`
- Normal Unreal Editor launch with `-messaging -nop4 -NoLiveCoding -NoSplash -AutoDeclinePackageRecovery`, followed by a remote command to open `/Game/CodexVehicleShowcase/Blueprints/BP_CodexMagentaTrailCar_Showcase`.
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- plan --asset /Game/CodexVehicleShowcase/Blueprints/BP_CodexMagentaTrailCar_Showcase --conflict ask --runtime editor --timeout-seconds 1800 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- approve --packet 20260528135807-a8163d03e --overwrite YES --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- export --packet 20260528135807-a8163d03e --timeout-seconds 1800 --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- uefn-export-audit --packet 20260528135807-a8163d03e --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- uefn-export-audit --packet all-exported-current-hash-backed --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- crash-status --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- ue5-production-audit --json`
- `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -- builddoc-audit --json`
- `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check-skill-contract.ps1`
- `git diff --check` passed with only LF-to-CRLF warnings.

## Screenshots/Reports/Evidence Paths
- Rejected old screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528063401-7eb031565\_Game_CodexVehicleShowcase_Blueprints_BP_CodexMagentaTrailCar_Showcase_actor_blueprint_lit_preview_scene.png`.
- Fixed material authoring report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionMaterial-20260528134544-f68581157.json`.
- Fixed skeletal vehicle validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260528134355-45a68fea2.json`.
- Integrated Blueprint author report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\AuthorAssets-20260528134629-47337d762.json`.
- Integrated Blueprint validation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Validate-20260528134638-1e63c1902.json`.
- Final repaired live Blueprint observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorObserve-20260528134827-fa41f3e3a.json`.
- Final repaired live Blueprint preview: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260528134827-c1053c2aa\_Game_CodexVehicleShowcase_Blueprints_BP_CodexMagentaTrailCar_Showcase_actor_blueprint_lit_preview_scene.png`.
- Editor inspect report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5EditorInspect-20260528135633-02edea6ba.json`.
- Latest plugin build log: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\Build-20260528134754-4ece5d043c20458a8e3b0781e8e4dce8.log`.
- Latest export packet: `C:\Users\user\Desktop\UnrealTools\.codexuefn\packets\20260528135807-a8163d03e.json`.
- Latest export report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\ExecuteExport-20260528135807-a8163d03e.json`.
- Latest rollback manifest: `C:\Users\user\Desktop\UnrealTools\.codexuefn\rollback\20260528135807-a8163d03e\rollback.json`.
- Latest explicit showcase export audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\UefnExportAudit-20260528135906-ce7bc91b7.json`.
- Latest broad current hash-backed export audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\UefnExportAudit-20260528140109-ea85bc60f.json`.
- Latest crash-status report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\CrashStatus-20260528135949-835b79b98.json`.
- Latest UE5 production audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5ProductionAudit-20260528135949-66a06db1b.json`.
- Latest BuildDoc audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\BuildDocAudit-20260528135949-2c199a8e7.json`.

## Failures/Blockers
- Resolved: previous preview evidence was visually unacceptable and is invalidated.
- Resolved: visible editor review exited due to Python helper failure plus `-ExecutePythonScript` behavior. The stable review path now uses a normal editor launch and a remote command.
- Resolved: the parent animated paint material previously hardcoded brighter output gains than the tuned instance values. The parent graph now uses the tuned parameter defaults.
- Resolved: the assembled Blueprint preview was too dark and VFX-dominated. The observer now uses neutral staging, improved lighting/camera, and a magenta dominance gate that fails closed.
- No current blocker remains for this integrated showcase repair pass.

## Remaining Limitations
- Automated validation proves package integrity, graph/control/VFX/audio structure, rendered visibility metrics, export hashes, and editor process stability. It does not prove every subjective art direction preference or final AAA art polish standard without human review.
- Subjective audio mix quality is not judged by the playback probe. Current proof covers generated source provenance, waveform/spectrogram evidence, import settings, loop/virtualization settings, and live UE playback-state transitions.
- UEFN scope is export-only: current files under the configured UEFN Content root are present and match recorded SHA-256/size evidence. UEFN runtime loading, memory calculation, moderation, publishing, Verse/device authoring, and island publishing are out of scope.
- UE 5.7 commandlet material graph extraction remains a documented blind spot for these live-authored material packages. Full editor live validation is authoritative for material graph integrity.

## Next Actions
- No remaining required action for this repair pass.
- If the user wants a different art direction, adjust the asset aesthetics in UE5 and rerun the same material, Blueprint observation, export, crash, UE5 audit, and BuildDoc audit gates.
