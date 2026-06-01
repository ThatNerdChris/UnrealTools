# 0004-author-material-custom-hlsl

Origin report: ops/reports/reviewed/0003-custom-hlsl-expression.md
Intent: give the artist real low-level expression authoring â€” a Custom/HLSL node feeding a material input.

Task: implement the improvement direction in the origin report â€” real MaterialExpressionCustom support in author-material (e.g. `--custom-hlsl <code>`, typed inputs, output type, target root input), validated and renderable through `--runtime editor`, with validation/observation exposing the Custom node and its connection. The report's minimal repro must now produce a real Custom node, not a flat parameter material.

Done when:
- The report's minimal repro produces a material containing the requested MaterialExpressionCustom feeding the target input; live-validate + observe confirm it.
- A regression test covers it; full green-gate passes.

Constraints: HALT-ON-AMBIGUITY on any real design fork (input typing, compile-error handling) â€” stop and write a report rather than guessing. Do not weaken gates. (Lands after 0003.)

FAILED: HALT-ON-AMBIGUITY â€” implementing Custom/HLSL authoring now would require inventing the public contract for input typing, output typing/inference, and compile-error semantics; see `ops/reports/pending/0005-custom-hlsl-contract-ambiguity.md`.
