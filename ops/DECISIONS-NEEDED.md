# Decisions Needed — Owner Inbox

This is your SINGLE inbox for decisions only you can make. **One voice writes here: the OVERSEER (Codex).** Codex never pings you directly — it escalates ambiguity to `ops/escalations/`, the overseer triages, and only genuine owner calls land here, each pre-framed with a recommendation.

- **EMPTY** (and `owner_decisions_pending: 0` in STATUS) = nothing needs you.
- **Non-empty** = the loop is waiting on you.

**To answer, either:** (a) tell Codex in chat ("approve D1–D4", "go broader on D3", etc.) and the overseer writes the implementation goals, or (b) write your choice on an item's `ANSWER:` line and the overseer picks it up on its next run.

---

## Open decisions

The loop is currently blocked here. The 4 substantive "instrument" capabilities each halted because the repo has **no public contract** for them and they need an API/scope call. All four are *additive* new authoring surfaces (no change to existing behavior). **Blanket recommendation:** approve a FOCUSED first version of each — just enough to pass its challenge — and defer breadth. The goal is proving the tool can compose/express, not shipping the full feature.

### D1 — Custom/HLSL expression node  (challenge 3; orig report 0003, escalation 0005)
Add a minimal `author-material --custom-hlsl "<code>" --custom-output <Input>` that creates one `MaterialExpressionCustom` feeding one root input?
**Recommend:** YES, minimal single-node version; defer typed multi-input/struct outputs.
ANSWER:

### D2 — World-space / triplanar projection  (challenge 4; orig report 0004, escalation 0006)
Add one focused world-space/triplanar projection input (e.g. `--triplanar` on base color)?
**Recommend:** YES, one focused projection mode; defer full per-axis/blend control.
ANSWER:

### D3 — Composable material layer-stack  (challenge 1; orig report 0001, escalation 0007) — the biggest win
Which surface composes layer + layer-blend functions into a root material: a dedicated command, or flags on `author-material`?
**Recommend:** a dedicated `author-material-layer-stack --bottom <MF> --top <MF> --blend <MF> --mask-scalar BlendAlpha=..` (cleaner than overloading author-material).
ANSWER:

### D4 — Procedural node-network  (challenge 2; orig report 0002, escalation 0008)
An arbitrary math/coordinate node DSL, or a small set of named procedural templates with exposed params (bricks/hex/checker; tile size, mortar, color, seed)?
**Recommend:** start with named templates (bounded, gets the win); expand to an arbitrary-node DSL later if needed.
ANSWER:

---

## Resolved (archive)
(none yet)
