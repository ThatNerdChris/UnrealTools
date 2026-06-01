# 0008-procedural-graph-scope-ambiguity
Challenge: ad-hoc
What the artist tried to do: Land goal `0007-author-material-procedural-graph` without silently choosing a broad new procedural-graph product surface.
Exact steps / commands run:
  `git pull --ff-only`
  `Get-Content -Raw .\ops\goals\pending\0007-author-material-procedural-graph.md`
  `Get-Content -Raw .\ops\reports\reviewed\0002-procedural-node-network.md`
  `rg -n "author-production-material|style|TextureCoordinate|Noise|Abs|Lerp|Floor|Frac|SmoothStep|procedural" .\src .\unreal -g "*.cs" -g "*.py" -g "*.cpp" -g "*.h"`
  `Get-Content -Raw .\src\CodexUefnTools.Cli\Python\ue5_editor_inspection_bridge.py`
What happened (the blocker): The repo has two very different internal patterns today: a tiny fixed-parameter `author-material` surface and a handcrafted `author-production-material` preset builder. Goal `0007` asks for a much broader public surface: either arbitrary node placement/connection or named procedural templates with exposed controls. Choosing that first release shape is a product-scope decision, not a contained defect fix. The goal explicitly marks it as a substantial new surface and requires HALT-ON-AMBIGUITY on scope/design forks.
Minimal repro: The public command surface currently has no way to describe a procedural node network beyond fixed production-material styles and the simple parameter-based `author-material` operation.
Why this is a tool inadequacy (not an artist mistake): The reviewed origin report already proved the current style allow-list blocks the artist request. The blocker here is selecting the first supported authoring model for procedural graphs, not finding hidden implementation support.
Proposed improvement direction: OVERSEER/owner should choose v1 scope: either a constrained node recipe format with a small allow-list of math/coordinate nodes, or a procedural-template catalog with explicit exposed controls. That decision should precede any HANDS implementation.
Artifacts: `ops/goals/pending/0007-author-material-procedural-graph.md`; `ops/reports/reviewed/0002-procedural-node-network.md`; `src/CodexUefnTools.Cli/Python/ue5_editor_inspection_bridge.py`.
