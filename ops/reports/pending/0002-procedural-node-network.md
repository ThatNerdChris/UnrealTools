# 0002-procedural-node-network
Challenge: 2. Procedural pattern from a node network: e.g. tiling bricks/hex via math + coordinate nodes, no imported texture.
What the artist tried to do: Build a no-texture procedural hex/brick tile material from math and coordinate nodes.
Exact steps / commands run:
  `git pull`
  Pre-write snapshot recorded at `.codexuefn/project-snapshots/materials-dogfood-20260530224229/manifest.json` for `/Game/CodexAutomationDogfood/ProceduralPattern_20260530224229`.
  `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-production-material --path /Game/CodexAutomationDogfood/ProceduralPattern_20260530224229/M_HexBrickPattern --style hex-brick-tiles --replace-existing --timeout-seconds 420 --json`
  `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- crash-status --json`
What happened (the blocker): The material command refused the requested procedural target before launching the editor: `--style must be hero-sci-fi-panel, oxidized-copper, opal-ceramic, or animated-subsurface-car-paint.` No material was authored and there was no render to inspect.
Minimal repro:
  `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- author-production-material --path /Game/CodexAutomationDogfood/ProceduralPattern_20260530224229/M_HexBrickPattern --style hex-brick-tiles --replace-existing --timeout-seconds 420 --json`
Why this is a tool inadequacy (not an artist mistake): The challenge tests arbitrary procedural graph authoring: coordinate math, tiling, thresholds, and pattern composition without imported textures. The public tool surface exposes fixed production-material styles and the simpler `author-material` parameter set, but no operation to create arbitrary math/coordinate nodes or describe a target pattern graph. Choosing one of the allow-listed presets would be an ugly workaround because it changes the requested asset instead of letting the artist build the intended procedural node network.
Proposed improvement direction: Add a procedural graph authoring surface that can place and connect common math/coordinate nodes, either through a constrained recipe format (`texcoord`, `frac`, `floor`, `abs`, `step/smoothstep`, `lerp`, scalar/vector parameters) or named procedural templates with exposed dimensions, mortar width, bevel, color, roughness, and seed controls. The command should validate and render the final material through `--runtime editor`.
Artifacts: `.codexuefn/project-snapshots/materials-dogfood-20260530224229/manifest.json`; command stderr/stdout above; `.codexuefn/reports/CrashStatus-20260530224241-a4309dda8.json`.
