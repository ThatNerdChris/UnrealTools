# 0007-author-material-procedural-graph

Origin report: ops/reports/reviewed/0002-procedural-node-network.md
Intent: arbitrary procedural node-network authoring with no imported textures.

Task: implement the report's improvement direction â€” a procedural graph authoring surface that places and connects common math/coordinate nodes (texcoord, frac, floor, abs, step/smoothstep, lerp, scalar/vector parameters), or named procedural templates with exposed controls (tile size, mortar width, bevel, color, roughness, seed), validated and renderable via `--runtime editor`. The report's blocking repro (a hex/brick tile pattern) must now produce a real procedural material from a node network rather than being refused by the fixed style allow-list.

Done when:
- The repro produces the requested procedural pattern material from a node network; live-validate + observe confirm it.
- A regression test covers it; full green-gate passes.

Constraints: substantial new surface. HALT-ON-AMBIGUITY on scope/design forks â€” stop and write a report for owner review. Do not weaken gates.

FAILED: HALT-ON-AMBIGUITY â€” implementing procedural graph authoring now would require picking the first public scope between arbitrary node recipes and curated procedural templates; see `ops/reports/pending/0008-procedural-graph-scope-ambiguity.md`.
