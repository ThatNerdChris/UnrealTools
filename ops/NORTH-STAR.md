# North Star — the standard every agent and the overseer MUST enforce

Non-negotiable goal context. Read this before triaging, auditing, or building anything.

## What we are building
The AI model is the ARTIST. This project is the TOOLS the artist works with — like a DCC tool / the Material Editor — **NOT a recipe book.** End goal: production-ready tooling that lets an AI quickly do real creative work without fighting inadequate, cumbersome, or error-prone tools.

## The instrument test (apply to EVERY proposed capability or fix)
The tool must give the artist **generality through composition**: low-level, composable operations the artist combines freely (e.g., create ANY node and wire ANY connection), not a fixed menu of canned presets/styles/templates/flags.

**REJECT the recipe-book smell:** a narrow canned feature/flag/style/template added just to "pass a challenge." The challenge-battery items are **ACCEPTANCE TESTS for general capabilities — not a feature checklist.** If a proposed fix only satisfies its specific challenge and does not generalize by composition, it is the WRONG fix — send it back or escalate for a general design.

Concrete example:
- ❌ recipe book: "add a `--triplanar` flag", "add a hex-brick template", "add a fixed `--style` list".
- ✅ instrument: "author an arbitrary material node graph (place any node, wire any pin), so triplanar / hex / custom HLSL / layer blends are all built by composition."

## Quality is the artist's job, not the tool's
Asset aesthetic quality is the model-artist's judgment and improves on its own timeline. The tool's success metric is: does it give full expressive control + fast visual feedback and never get in the way? Do NOT build a fake "AAA quality" gate and do not score asset beauty. Judge the TOOL on expressiveness, generality, and reliability.

## Honesty
The tool must never silently ignore requested intent or report success it did not achieve. Unsupported intent fails closed with a clear message.
