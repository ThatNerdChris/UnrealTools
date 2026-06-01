# 0007-layer-stack-surface-ambiguity
Challenge: ad-hoc
What the artist tried to do: Land goal `0006-author-material-layer-stack` while preserving a coherent public API for composing layer functions into a root material.
Exact steps / commands run:
  `git pull --ff-only`
  `Get-Content -Raw .\ops\goals\pending\0006-author-material-layer-stack.md`
  `Get-Content -Raw .\ops\reports\reviewed\0001-two-layer-material-composition.md`
  `rg -n "material-layer|material-layer-blend|base_color_function|MaterialAttributes|BlendMaterialAttributes" .\src .\unreal -g "*.cs" -g "*.py" -g "*.cpp" -g "*.h"`
  `Get-Content -Raw .\unreal\CodexAssetAutomation\Source\CodexAssetAutomation\Private\CodexAssetAutomationBPLibrary.MaterialAuthoring.cpp`
What happened (the blocker): The repo can already author layer functions and layer-blend functions, but there is no public command surface for composing them into a root material. Implementing `0006` now would require choosing between multiple owner-visible API shapes called out in the goal itself: extend `author-material` with repeated `--layer` / `--layer-blend` flags, add a dedicated `author-material-layer-stack`, or define a richer request schema for multi-layer stacks, mask parameters, and optional texture masks. That is an architectural fork, and the goal explicitly says to stop rather than guess.
Minimal repro: The only exposed composition hook today is `--base-color-function`, and the reviewed origin report already proves it refuses `MaterialLayerBlend` functions as a root-material composition path.
Why this is a tool inadequacy (not an artist mistake): The missing capability is real, but the blocker for HANDS is API ownership, not just coding. Any implementation here would permanently choose how artists describe multi-layer stacks, mask slots, and parameter exposure.
Proposed improvement direction: OVERSEER/owner should select the public composition surface first. Minimum decisions: extend `author-material` versus add a dedicated command; exact repeated-flag or JSON schema for bottom/top layers and blend functions; whether v1 supports only scalar masks or also texture masks.
Artifacts: `ops/goals/pending/0006-author-material-layer-stack.md`; `ops/reports/reviewed/0001-two-layer-material-composition.md`; `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationBPLibrary.MaterialAuthoring.cpp`.
