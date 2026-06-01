# 0003-author-material-fail-closed-unsupported-options

Origin reports: ops/reports/reviewed/0003-custom-hlsl-expression.md, ops/reports/reviewed/0004-triplanar-worldspace-projection.md
Intent: stop author-material from silently ignoring unsupported options/intent and reporting success â€” a real correctness/honesty defect (it wrote a plain 3-node material while claiming the HLSL/triplanar request succeeded).

Task: author-material (and the related author-* material commands) must FAIL CLOSED on any option or requested intent it does not actually implement: return a non-zero exit with an explicit "unsupported option" message and author nothing, instead of accepting the flag, ignoring it, and reporting success. Covers at least `--custom-hlsl`, `--custom-output`, and any world-space/triplanar intent surfaced in the origin reports, plus any other accepted-but-unimplemented options you find while implementing this.

Done when:
- Passing an unsupported/unimplemented material option causes a non-zero exit and a clear message; no asset is written; no success is reported. (Lands BEFORE the capability goals 0004/0005.)
- A mutation-verified regression test proves it: an unsupported option => failure; disabling the new guard turns that test red (record the red output).
- Full green-gate passes (ops/README.md). Behavior for SUPPORTED options is unchanged and existing golden hashes stay byte-identical.

Constraints: this is the must-fix-first honesty fix. Do not weaken existing gates. HALT-ON-AMBIGUITY if "supported vs unsupported" is unclear for some option â€” list those and stop rather than guessing.

PASS: material authoring now rejects unsupported options up front across `author-material`, `author-material-function`, and `author-material-instance`; the new CLI failure regressions proved no request/report artifacts are written, mutation-disabled guards turned those tests red, and the full green-gate passed cleanly.
