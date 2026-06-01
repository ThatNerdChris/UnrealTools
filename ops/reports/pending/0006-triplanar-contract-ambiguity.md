# 0006-triplanar-contract-ambiguity
Challenge: ad-hoc
What the artist tried to do: Land goal `0005-author-material-worldspace-triplanar` without guessing the requested projection graph contract.
Exact steps / commands run:
  `git pull --ff-only`
  `Get-Content -Raw .\ops\goals\pending\0005-author-material-worldspace-triplanar.md`
  `Get-Content -Raw .\ops\reports\reviewed\0004-triplanar-worldspace-projection.md`
  `rg -n "triplanar|projection-space|projection-scale|world_position_offset|VertexNormalWS|WorldPosition" .\src .\unreal -g "*.cs" -g "*.py" -g "*.cpp" -g "*.h"`
  `Get-Content -Raw .\unreal\CodexAssetAutomation\Source\CodexAssetAutomation\Private\CodexAssetAutomationBPLibrary.MaterialAuthoring.cpp`
What happened (the blocker): There is no existing triplanar/world-space authoring surface in the CLI or UE bridge. The only world/vertex-data use in repo material authoring today is the handcrafted production-material bridge, which is not a reusable public command contract. Implementing `0005` now requires choosing the public graph shape: whether projection is texture-backed or parameter-only, which source space values are supported (`WorldPosition`, `ObjectPosition`, `VertexNormalWS`, etc.), how axis weighting/blending is exposed, and whether the requested `--world-position-offset` constant should remain part of the same command surface. The goal says to stop on design forks.
Minimal repro: The current public material authoring surface accepts `--world-position-offset` only as a constant vector parameter and has no schema for triplanar/world-space nodes beyond that.
Why this is a tool inadequacy (not an artist mistake): The origin report already proved the artist request was real and the current tool dropped it. The remaining blocker is defining the public authoring contract for a nontrivial graph family, not simply wiring one hidden implementation path.
Proposed improvement direction: OVERSEER/owner should pin the first supported projection contract: required node family, allowed spaces, whether texture sampling is part of v1, and the exact flags/JSON fields that represent triplanar scale, axis blend sharpness, and optional WPO coupling.
Artifacts: `ops/goals/pending/0005-author-material-worldspace-triplanar.md`; `ops/reports/reviewed/0004-triplanar-worldspace-projection.md`; `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationBPLibrary.MaterialAuthoring.cpp`.
