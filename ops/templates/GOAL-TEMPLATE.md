# <NNNN-slug>
Origin report: <ops/reports/reviewed/...>
Intent: <one line — what tool capability/fix this delivers>
Task: <precise, self-contained instructions the fix-worker runs verbatim>
Done when:
- <objective, checkable criteria>
- The originating blocking repro now succeeds, committed as a permanent regression test.
- Full green-gate passes (see ops/README.md).
Constraints:
- Test-only unless a production change is explicitly required; if so, isolate it, document
  it, and keep it behavior-neutral elsewhere.
- HALT-ON-AMBIGUITY: if the fix needs a real behavior decision or can't keep the suite
  green, STOP, revert, and write a report. Do not force it.
