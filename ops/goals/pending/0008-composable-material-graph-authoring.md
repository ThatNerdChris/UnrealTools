# 0008-composable-material-graph-authoring

Origin: owner decision D1–D4 (RESOLVED — build the instrument, not four canned features). Read ops/NORTH-STAR.md first. The four canned per-challenge features were recipe-book shortcuts and are explicitly NOT what we want.

Intent: build the INSTRUMENT — a general, composable material node-graph authoring capability — so the AI artist can build arbitrary material graphs by composition, the way a human works in the Material Editor. The four materials challenges become ACCEPTANCE TESTS this one capability must satisfy by composition, NOT by bespoke per-challenge commands/flags/templates.

Task: add a general material-graph authoring surface to the live-editor runtime that lets the caller:
- create ANY material expression node by type (e.g. TextureCoordinate, WorldPosition, Constant / Scalar / Vector parameters, Add/Multiply/Lerp/Dot/Floor/Frac/Abs/Step/OneMinus, Panner, TextureSample, MaterialFunctionCall incl. layer & layer-blend functions, Custom/HLSL, etc.);
- set each node's properties;
- WIRE any node output to any node input, including the root material inputs (BaseColor, Roughness, Metallic, Normal, EmissiveColor, Opacity/OpacityMask, WorldPositionOffset, AmbientOcclusion, and material-attribute/layer inputs);
- then live-validate and render via `observe --runtime editor`.
Propose a concrete graph-description input (e.g. a JSON node/edge description, or an explicit create-node / set-prop / connect operation sequence) — that design choice is APPROVED to proceed; pick the simplest expressive form and document it. Fail closed on unknown node types or invalid wiring with a clear error (never silently ignore — preserve the 0003 honesty guarantee).

Acceptance tests — each MUST be achieved BY COMPOSING nodes through this one surface (bespoke per-challenge commands/flags/templates are DISALLOWED):
- A1 (was challenge 3): a Custom/HLSL node feeding a root input.
- A2 (was challenge 4): triplanar / world-space projection built from WorldPosition + math + samplers.
- A3 (was challenge 1): a two-layer blend built by wiring layer + layer-blend functions into the root.
- A4 (was challenge 2): a procedural tiling pattern (hex/brick) built from TextureCoordinate + frac/floor/step math, with no imported texture.
Each must author + live-validate (unknown_is_pass=false) + render via observe, and its graph must contain the real composed nodes (proven in validation/observation output), not a flattened parameter material.

Done when: the general capability exists; all four acceptance tests pass by composition; new regression coverage proves each AND proves fail-closed on bad node types / invalid wiring; full green-gate passes; ops/CHALLENGES.md challenges 1–4 marked passed with the note "satisfied by composition via the general node-graph surface."

Constraints (from ops/NORTH-STAR.md): generality through composition — do NOT implement this as four canned features or a fixed style/template allow-list. Do not weaken gates. HALT-ON-AMBIGUITY only on a genuine design fork you cannot resolve safely (escalate it); the overall direction (general node-graph authoring) is APPROVED, so proceed. This is a large capability — deliver it incrementally if needed, but the acceptance bar is all four tests passing by composition.
