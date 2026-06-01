# 0005-custom-hlsl-contract-ambiguity
Challenge: ad-hoc
What the artist tried to do: Land goal `0004-author-material-custom-hlsl` without inventing a new material-authoring contract.
Exact steps / commands run:
  `git pull --ff-only`
  `Get-Content -Raw .\ops\goals\pending\0004-author-material-custom-hlsl.md`
  `Get-Content -Raw .\ops\reports\reviewed\0003-custom-hlsl-expression.md`
  `rg -n "MaterialExpressionCustom|custom_hlsl|custom-hlsl|custom_output|custom-output|create_material|base_color_function|world_position_offset" .\src\CodexUefnTools.Cli -g "*.cs" -g "*.py"`
  `Get-Content -Raw .\src\CodexUefnTools.Cli\Python\live_editor_authoring.py`
  `Get-Content -Raw .\unreal\CodexAssetAutomation\Source\CodexAssetAutomation\Private\CodexAssetAutomationBPLibrary.MaterialAuthoring.cpp`
What happened (the blocker): The inspected implementation has no latent `MaterialExpressionCustom` path. The Python fallback only authors a fixed three-node parameter material, and the live-editor C++ bridge only supports the existing fixed fields (`base_color`, textures, emissive, opacity, ORM, WPO, base-color-function). Landing `0004` now requires choosing a brand-new public contract for at least three unspecified behaviors: how custom inputs are declared and typed, how the custom node output type is selected or inferred, and whether compile errors should fail authoring immediately or be left for validate/observe. The goal explicitly says HALT-ON-AMBIGUITY on those design forks.
Minimal repro: Inspect the current authoring surfaces. There is no existing CLI/request schema for custom-node inputs/output typing, only the fixed operation fields above.
Why this is a tool inadequacy (not an artist mistake): The origin report is correct that the current tool cannot author Custom/HLSL expressions. The blocker for this goal is not implementation effort alone; it is that the required user-facing contract is under-specified, and guessing it would create an owner-visible API without direction.
Proposed improvement direction: OVERSEER/owner should choose the intended contract before HANDS implements it. Minimum decisions needed: `--custom-input` syntax and allowed types, whether `--custom-output-type` is explicit or inferred from `--custom-output`, and whether compile failures are author-time hard errors or validate-time failures.
Artifacts: `ops/goals/pending/0004-author-material-custom-hlsl.md`; `ops/reports/reviewed/0003-custom-hlsl-expression.md`; `src/CodexUefnTools.Cli/Python/live_editor_authoring.py`; `unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexAssetAutomationBPLibrary.MaterialAuthoring.cpp`.
