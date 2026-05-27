# UE5 Production Goal - Skeletal Bone Workflows

## Requirements covered
- Tracks UE5 skeletal mesh and bone workflows for the production-grade goal.
- Covers bone creation, editing, moving, renaming, reparenting, measuring, committing, validating, and visual measurement evidence.

## Current status
- Focused skeletal/bone workflow now has current real-project pass evidence.
- The prior commandlet/live-editor bridge crash path was reproduced, fixed, and revalidated with a clean crash audit.
- Final cross-workflow audit and final UE5 inspection are complete.

## Files/assets changed
- Created this progress file.
- Source changed: `C:\Users\user\Desktop\UnrealTools\src\CodexUefnTools.Cli\Program.cs`.
- Latest focused run authored material `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorAuthor-20260527162935-5d5c4e4b6.json`.
- Latest focused run validated material `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\LiveEditorValidate-20260527162948-4b195cd4b.json`.
- Latest focused run wrote skeleton edit report `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5SkeletonEdit-20260527163000-db214122b.json`.
- Edited UE asset: `/Game/CodexProductionExamples/Skeletal/BoneEditing/SK_CodexMeasuredBoneEdit`.
- Assigned material: `/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/Materials/M_CodexSuperheroFemale_Textured_20260527122934`.

## Tests or commands run
- `rg --files`
- `rg -n "author-skeleton-edit|author-bone-edit|SkeletonModifier|bone|reparent|rename|measure|skeletal mesh|LiveEditorObserve" C:\Users\user\Desktop\UnrealTools\src C:\Users\user\Desktop\UnrealTools\docs C:\Users\user\Desktop\UnrealTools\scripts`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`
- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release`
- `.\scripts\run-real-smoke.ps1 -SkipPluginInstallBuild -OnlySkeletonEdit`

## Screenshots/reports/evidence paths
- Clean smoke crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527122924.json` (`status: passed`, 0 new crash dumps).
- Skeleton edit report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Ue5SkeletonEdit-20260527163000-db214122b.json` (`status: passed`).
- Observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527163004-c67cf5df5.json` (`status: observation_bundle_ready`, `visual_rendered_count: 13`).
- Viewport screenshot: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\Ue5SkeletonEdit-20260527163000-db214122b\ue5-editor-viewport.png`.
- Visual evidence directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527163004-e402ed78c`.
- Commandlet observation log: `C:\Users\user\Desktop\UnrealTools\.codexuefn\logs\UnrealEditor-Cmd-20260527163004-2c4db510a44448e08e8bce579c87cefb.log`.
- Current skeletal weight-paint observation report: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\Observe-20260527171059-aa4da981a.json` (`status: observation_bundle_ready`, `visual_rendered_count: 13`).
- Current skeletal weight-paint visual directory: `C:\Users\user\Desktop\UnrealTools\.codexuefn\observations\20260527171059-b3c25ed4a`.
- Current skeletal weight-paint crash audit: `C:\Users\user\Desktop\UnrealTools\.codexuefn\reports\RealSmokeCrashAudit-20260527131051.json` (`status: passed`).

## Failures/blockers
- No current skeletal workflow blocker after the clean focused rerun.
- Resolved blocker: commandlet observation previously crashed from startup bridge `EditorAssetLibrary.SyncBrowserToObjects` in commandlet runtime; the installed bridge now skips Slate/content-browser sync in commandlets and commandlet launches refresh the bridge.
- Resolved blocker: a stale visible-editor pending request was processed during an unrelated live material run; direct UE5 live-editor Python launches now clear stale pending requests before launch.

## Remaining limitations
- No workflow-specific limitation remains after final audit and visible UE5 inspection.

## Next actions
- None for this workflow unless the specification changes.
