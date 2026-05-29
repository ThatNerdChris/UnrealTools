# Outstanding Engineering Issues: Two Workstreams

Resolve the outstanding engineering issues in C:\Users\user\Desktop\UnrealTools across TWO workstreams with DIFFERENT change policies. Workstream A is behavior-neutral. Workstream B is an intentional, evidence-gated change to the UEFN verification design that may only ever make the tool's claims MORE honest, never less. Do NOT start editing until you have investigated and reported findings for the workstream you are starting. The two workstreams are independent; do Workstream A first (it is contained and behavior-neutral), then Workstream B.

=== SHARED RAILS (apply to both workstreams) ===
- The .NET CLI must stay green throughout: `dotnet build .\src\CodexUefnTools.Cli\CodexUefnTools.Cli.csproj -c Release` at 0 warnings/0 errors, and the test suite (`dotnet run --project .\tests\CodexUefnTools.Tests\CodexUefnTools.Tests.csproj -c Release`) passing.
- Work in small, separately-labeled commits; run the regression checks after each and advance only when green.
- Never weaken, skip, or delete a test or gate to make things pass.
- Do not touch or commit .codexuefn/ runtime state (you MAY read its report history as read-only evidence) or the real UE/UEFN content projects (compiling the plugin's gitignored Binaries/Intermediate is fine).
- Preserve unrelated worktree changes.
- Overarching principle: the tool must NEVER report or imply a UEFN outcome it did not actually prove. Every status string must mean exactly what it says.
- End with a report: what was verified, what was handed back for a local step, what is blocked, and anything needing my decision.

=== WORKSTREAM A - finish the C++ cleanup (behavior-neutral) ===
Two issues remain from the prior codebase-hardening work:
- Issue A1 (cosmetic decomposition, MUST be replaced with a real one): CodexAssetAutomationBPLibrary.cpp and CodexAssetAutomationCommandlet.cpp were split into fixed ~1000-line fragments (.inl files under CodexAssetAutomationBPLibraryParts/ and the analogous Commandlet parts folder, commit 0241cc7) that are simply #included back into the original .cpp. It is still one translation unit chopped by line count, and CI (.github/workflows/ci.yml) only builds the .NET CLI, so the split was never compile-verified.
- Issue A2 (unverified behavior change): commit 2be20ac changed FindControlRigComponent and FindSkeletalMeshComponent in unreal/CodexAssetAutomation/Source/CodexAssetAutomation/Private/CodexVehicleShowcaseDriveComponent.cpp - the not-found fallback went from returning Components[0] to returning the first valid component plus a UE_LOG warning, with new bWarned* members in the header. The hardening goal required zero behavior change.

Investigate first (report before editing): actively locate the UE build toolchain - do NOT assume it is absent; resolve the engine association and the repo's `build-plugin`/`install-plugin` commands, find UnrealBuildTool and the exact command that compiles THIS plugin. Report the part-file layout, the module Build.cs, and the precise before/after behavior of the two functions vs commit 7af5f47.

Resolve Issue A1 - the REAL decomposition, never a revert: replace the .inl chop with separate, independently-compiled .cpp translation units grouped by responsibility (named for what they do), wired into Build.cs. PURE CODE MOVE: assembled logic identical to the original; edits limited to includes / forward declarations / internal-linkage needed to compile. No cosmetic chop may remain, and restoring the original single files is NOT an acceptable completed outcome. If the toolchain IS reachable: iterate until the plugin compiles cleanly. If it is NOT reachable: still perform the full real split as a reviewable pure move, mark it NOT-YET-COMPILE-VERIFIED, then STOP and hand it back with the exact build command, a summary of what moved where, and confirmation the .NET build/tests are still green - report it as awaiting-my-compile, never as done, never collapsed to the monolith.

Resolve Issue A2 (no compiler needed): default to reverting both functions to their exact behavior at 7af5f47, verified by diff. If you judge the robustness fix worth keeping, do NOT decide silently - isolate it in its own commit, explain old-vs-new, and flag it for my explicit confirmation.

Workstream A blocked-stop: if the toolchain is absent, hand back the uncompiled-but-reviewable split with the build command and stop. If a specific unit cannot compile with move-only edits, restore just that file and report the exact error. Never ship a known-broken split; never silently keep the A2 change.

=== WORKSTREAM B - honest UEFN verification redesign (intentional, evidence-gated) ===
Context: the in-UEFN Python "bridge" tries to prove exported assets loaded inside UEFN, via ~7 runtimes (remote, startup-script injection, commandlet launch, pending, manual, http-bridge, reflection). The report history shows it essentially never succeeds: remote_execution finds zero Python nodes, startup scripts do not run, and -ExecutePythonScript crashed UEFN with an access violation. Meanwhile the production scope was quietly redefined (docs/uefn-publish-validation-boundary.md) so host-side file migration is "the only in-scope UEFN requirement" and the bridge is "optional diagnostics." The goal of this workstream is to make the verification design HONEST and SMALL, working with the surfaces UEFN actually exposes instead of fighting the sandbox.

Investigate first (report before editing): scan the .codexuefn report history and git history and answer one decisive question - has the Python load_asset proof EVER returned a real failure (or a real pass that mattered) that host-side file-integrity + the reflection/registry path would NOT have caught? Produce the concrete tiered redesign proposal and the exact list of code/runtimes to remove. CHECKPOINT: report this proposal and the evidence finding. If the evidence shows the Python load-proof ever uniquely caught a real failure, PAUSE and flag it for my decision before removing that capability. Otherwise proceed.

Target design:
- Tier 1 (host, always, no UEFN/Python): file present, inside configured UEFN Content, SHA-256 + size match the post-export evidence. Label this honestly as STAGING INTEGRITY ONLY - explicitly NOT proof of UEFN ingestion.
- Tier 2 (UEFN, platform-aligned, no Python): keep the `reflection` runtime (reads UEFN's generated Verse asset digest) and/or the native Asset Registry path for mounted-package presence + class identity. This is the one path that works WITH the platform; it stays.
- Tier 3 (optional, at most ONE honest best-effort path): a load check that runs ONLY when UEFN is already open and genuinely advertising a remote-execution node, and reports an explicit not_proven otherwise. Never fabricated, never required.
- Remove: the transports that do not work and exist only to chase Python activation - fresh/headless UEFN launch, startup-script injection, the -ExecutePythonScript wrapper, the in-editor HTTP/Slate-tick job server (unless the evidence proves it uniquely works on this build), and the version-pinned heuristic state machine (the not_proven_python_interpreter_not_initialized / running_editor_precedes_bridge_config / restrictive-mode lattice) that exists only to narrate those failures. Delete the dead Python scripts and their C# loaders along with them.

Honesty mandate (the core of this workstream):
- Every verify-uefn and audit status must accurately distinguish: "staged on disk (host)", "registered/visible in UEFN (reflection)", "load not proven", and "UEFN-valid + publishable = a MANUAL, Epic-owned step outside this tool's scope". No status may imply ingestion or validity that was not proven.
- README and AGENTS.md must be updated so the documented scope and gates match this honest reality - the previously moved finish line is corrected, not preserved.

Workstream B constraints:
- This intentionally changes verification behavior, but ONLY toward more-honest claims. Do not remove any verification that the evidence proves catches real failures; do not introduce any new overclaim.
- Do not change .NET build cleanliness or the output of any command UNRELATED to verification.
- For the verify-uefn / audit commands whose behavior intentionally changes: update ONLY their golden characterization cases, deliberately, documenting old-vs-new output in the commit; every unrelated command's golden case must stay byte-identical (proving the redesign did not leak).
- Report-schema and packet changes must be backward-compatible or migrated; existing .codexuefn packets/reports must still load, and downstream gates (uefn-export-audit, builddoc-audit) must still pass - with any previously-overclaiming status corrected.

Workstream B blocked-stop: if the evidence shows the Python load-proof uniquely caught real failures, pause and flag before removing it. If retiring a transport would break a downstream audit without a clean migration, stop and report. Never silently drop verification, and never leave an overclaiming status in place just to make a gate pass.
