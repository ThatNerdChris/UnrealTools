# 0006-author-material-layer-stack

Origin report: ops/reports/reviewed/0001-two-layer-material-composition.md
Intent: composable material layer-stack authoring â€” the core recipe-book -> instrument capability.

Task: implement the report's improvement direction â€” an operation that composes existing material-layer + layer-blend functions into a root material's layer stack with an artist-controlled mask (e.g. `author-material --layer Bottom=... --layer Top=... --layer-blend ... --mask-scalar BlendAlpha=...`, or a dedicated `author-material-layer-stack`). It must wire material attributes into the root material, expose the mask as a scalar (and optionally texture) parameter, validate via `--runtime editor`, and render via observe. The report's blocking repro must now produce a real blended two-layer material.

Done when:
- The repro produces a working composed layer-stack material; live-validate + observe confirm the blend.
- A regression test covers it; full green-gate passes.

Constraints: this is a substantial new authoring surface. HALT-ON-AMBIGUITY on any architectural/design fork â€” stop and write a report for owner review rather than guessing. Do not weaken gates.

FAILED: HALT-ON-AMBIGUITY â€” implementing layer-stack composition now would require choosing the public command/API shape for multi-layer composition and mask exposure; see `ops/reports/pending/0007-layer-stack-surface-ambiguity.md`.
