Bring the engineering quality of the CodexUefnTools codebase at C:\Users\user\Desktop\UnrealTools up to a maintainable, well-tested, modular standard, covering the .NET CLI (`src/CodexUefnTools.Cli`) and the Unreal C++ plugin (`unreal/CodexAssetAutomation`). This is a code-quality and architecture task only. Do NOT change any externally observable behavior, command contract, report schema, or safety invariant. The product must do exactly what it does today; it must simply be structured, typed, and tested so it can be changed safely in the future.

This goal has no token or time limit. Do not stop because the work is long. Treat each workstream below as a high-level task that must be designed, implemented, verified against the regression net, and committed before moving to the next. The single hardest constraint is zero behavioral regression: every CLI command, flag, default, exit code, JSON field, and safety rule must behave identically before and after. Build the safety net first; refactor second.

## Outcome (what is true when this is done)

- The core CLI logic is backed by automated tests that run non-interactively and fail when behavior changes. Coverage includes: CLI option parsing, the existing rule classes, the packet/approval **hash and stale-approval detection**, the **overwrite-conflict decision** logic, the UEFN packet selectors, and rollback-manifest handling.
- The JSON contracts (config, request, report, packet, rollback manifest, quarantine record) flow through **typed models** (records with explicit, preserved property names/casing) instead of ad-hoc `JsonObject["key"]` access. Today there are ~4,900 stringly-typed JSON access sites; a mistyped key currently compiles and fails only at runtime. After this work, the on-the-wire schema is identical but the code is type-checked.
- The ~1,100 lines of Python currently embedded inside C# string literals (the `Build*Python(...)` methods in `Program.cs`, e.g. `BuildUefnVerificationPython`, `BuildUefnHttpBridgePython`) live as real `.py` files that are loaded at runtime and templated only for per-run paths. The emitted bridge/verification/audit behavior is unchanged.
- `src/CodexUefnTools.Cli/Program.cs` (currently ~28,000 lines / ~510 static methods / one file) is decomposed into cohesive per-area files (e.g. bridge, readiness, audits, crash, authoring, import/repair, plan/approve/export/verify, rollback, quarantine) behind the existing 37-command dispatch. No single source file is materially larger than ~1,500 lines.
- A CI workflow under `.github/workflows/` runs build, tests, and `git diff --check` on push and PR, and is green.
- (Gated workstream — only if the UE plugin build environment is present.) The C++ `CodexAssetAutomationBPLibrary.cpp` (~14,900 lines) and `CodexAssetAutomationCommandlet.cpp` (~11,300 lines) are split into cohesive translation units, the plugin still builds, and command outputs are unchanged.

## Verification surface (the evidence that proves "done" — audit against these, do not assume)

Run from the workspace root (Codex must `cd` into the repo; `WorkspaceRoot()` keys off `BuildDoc.md`):

- `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` — clean, with no new warnings.
- `git diff --check` — clean.
- A real test runner is green (`dotnet test`, or the existing `dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release` if you keep the lightweight harness). If you migrate to a framework, update README "Regression Gates" and `AGENTS.md` so the documented gate command still matches reality.
- **Golden / characterization tests are the primary regression proof.** Before refactoring, capture a baseline of every command's emitted JSON on fixed fixtures; after each change, assert the output is semantically identical, **normalizing volatile fields** (timestamps, GUIDs, absolute machine paths, run-specific hashes). A diff in any normalized field is a regression and blocks progress.
- `scripts/check-skill-contract.ps1` passes (run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check-skill-contract.ps1`) if `AGENTS.md`, `skills/README.md`, or any `skills/*/SKILL.md` changed.
- The existing evidence gates still return accepted statuses (no regression): `builddoc-audit`, `ue5-production-audit`, `uefn-export-audit --packet all-exported-current-hash-backed`, and `crash-status`, each via `dotnet run --project .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release -- <command>`.
- Structural checks: no `Build*Python` method returns multi-line embedded Python (the scripts are now files); `Program.cs` is below the size threshold and command handlers live in per-area files; a `.github/workflows/*.yml` exists and runs build + tests.

## Constraints (what must NOT regress)

- Every CLI command name, alias, flag, default value, exit code, and JSON output field/casing is preserved exactly. Prove this with the golden tests, not by inspection.
- All safety invariants are preserved verbatim: UEFN content writes only through approved packets; approval is stale if source or target hashes change or the packet expires; `plan` defaults to `--conflict ask` and `approve` refuses conflicted targets until `--overwrite YES|NO`; rollback snapshots and quarantine provenance behave identically; UEFN publishing, memory calculation, Creator Portal readiness, and moderation remain out of scope.
- The UEFN bridge, readiness, audit, and crash-detection heuristics are **structurally extracted only — no behavior change**. The version-pinned detection logic and its exact emitted state strings (e.g. `not_proven_python_interpreter_not_initialized`, `activation_required_current_session`, `documented_unavailable`) must be preserved character-for-character. Do not "improve," simplify the meaning of, or re-tune what the bridge detects; this code is deliberately calibrated against a specific UEFN build.
- On-disk runtime state formats (`.codexuefn/config.json`, packets, reports, rollback manifests, quarantine records) stay backward-compatible. Existing `.codexuefn/` data must still load and validate after the change; if a model needs a new field, default it so old files keep working.
- Preserve any uncommitted worktree changes. Do not reset, delete, or overwrite unrelated files.

## Boundaries (permitted inputs, files, and tools)

- May modify: `src/`, `tests/`, `scripts/`, `.github/`, `unreal/CodexAssetAutomation/Source/`, `docs/`, and `README.md` / `AGENTS.md` only to keep documented gates accurate.
- Must NOT modify or commit `.codexuefn/` (gitignored runtime state, ~1.5 GB of downloads/crashes/evidence), the real UE sandbox project, or the real UEFN target project.
- Must NOT perform any live UE/UEFN action that mutates the configured real projects: no imports into the real projects, no UE-side migration/export, no UEFN writes, no publishing. This task changes source code only; it does not author or export assets.
- Allowed tools: the .NET SDK (build/test), git (many small commits), PowerShell scripts already in `scripts/`, and the UE plugin build (`build-plugin` / UnrealBuildTool) only when that environment is actually available.
- Read `AGENTS.md` and `skills/README.md` first and follow the existing change discipline. Load a `skills/*/SKILL.md` only if a workstream actually touches that domain's behavior (it should not, since behavior is frozen).

## Iteration policy (how to choose the next action between turns)

Work the workstreams in dependency order; do not skip ahead. After each step, run the full verification surface and only advance when it is green. Commit per completed step with a clear message; prefer many small verified commits over one large change.

1. **Safety net first.** Capture golden JSON baselines for every command on fixed fixtures, then add characterization tests plus typed-model round-trip tests. Nothing else proceeds until the net exists and is green. This is the foundation that makes every later refactor provably safe.
2. **Typed models.** Introduce records for config/request/report/packet/manifest/quarantine and route (de)serialization through them, keeping emitted property names, casing, and order identical. Verify against golden baselines.
3. **Extract embedded Python** to `.py` files loaded at runtime (template only per-run paths). Verify bridge/verify/audit reports are unchanged.
4. **Decompose `Program.cs`** into per-area files behind the unchanged dispatch, extracting one cohesive area at a time and verifying after each extraction.
5. **CI** wiring the now-green gates (build + tests + `git diff --check`).
6. **C++ decomposition (gated).** Only if the plugin build environment is present: split the large `.cpp` files, keep the plugin building, and verify command outputs are unchanged. If the build environment is absent, treat this workstream as blocked and report it; do not blind-refactor C++ that cannot be compiled.

## Blocked stop condition

- If any refactor cannot keep a command's output, a safety invariant, or a gate identical without changing behavior: STOP that workstream, leave the code in its last green committed state, and report the exact conflict (file, command, gate, and why). Do not weaken, delete, or `[Skip]` a test, gate, or invariant to make the goal "pass."
- If the UE plugin build environment is unavailable, mark the C++ workstream blocked and report; the .NET workstreams still complete the goal.
- End with a report separating: workstreams completed and verified, the regression evidence (which gates are green), anything left blocked, and any limitation discovered along the way. Do not call the goal complete while any core logic remains untyped/untested, any command lacks a golden test, the bridge Python is still embedded in C# strings, `Program.cs` is still a single monolith, or CI is absent.
