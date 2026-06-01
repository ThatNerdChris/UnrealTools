# 0005-author-material-worldspace-triplanar

Origin report: ops/reports/reviewed/0004-triplanar-worldspace-projection.md
Intent: support world-space / triplanar projection inputs the fixed parameter set cannot express.

Task: implement the report's improvement direction â€” world-space / triplanar projection driven by world or vertex data in author-material, validated and renderable through `--runtime editor`. The report's blocking repro must now produce a graph with real world-space/triplanar nodes, not fixed parameters plus a constant WPO.

Done when:
- The repro produces the requested projection graph; live-validate + observe confirm it.
- A regression test covers it; full green-gate passes.

Constraints: HALT-ON-AMBIGUITY on design forks â€” stop and write a report. Do not weaken gates. (Lands after 0003.)

FAILED: HALT-ON-AMBIGUITY â€” implementing world-space/triplanar authoring now would require choosing the public graph contract for source-space inputs, axis blending, and projection controls; see `ops/reports/pending/0006-triplanar-contract-ambiguity.md`.
