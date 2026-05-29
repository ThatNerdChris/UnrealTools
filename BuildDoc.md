# Project Intent and North Star

This document describes what I want this project to become.

It is not a step-by-step implementation plan. The implementation should use the best engineering approach supported by current evidence, official documentation, runtime capability checks, and the attached research report.

The goal is not a prototype. The goal is a production-grade system that feels reliable, polished, and built around the real strengths and weaknesses of GPT-5.5.

---

# Core Outcome

I want a workflow where Codex Desktop, powered by GPT-5.5, can work inside a sandboxed Unreal Engine environment while I continue working in UEFN.

Codex should be able to create, inspect, modify, repair, validate, and prepare assets in Unreal Engine, then export approved `.uasset` assets and their required dependencies directly into the UEFN project directory I specify.

All creative and technical asset work should happen in Unreal Engine. The live UEFN project should only receive approved exported assets. Codex should not directly modify my live UEFN project in any other way.

The final system should let GPT-5.5 act like a capable Unreal/UEFN asset-production assistant, not a chat assistant that gives me instructions.

---

# North Star

GPT-5.5 should be treated as the reasoning, coding, orchestration, diagnostic, and review layer.

GPT-5.5 should not be treated as the source of truth for editor state, geometry, compatibility, export safety, platform readiness, project paths, validation status, or package dependencies.

The ideal system gives GPT-5.5 useful superpowers through deterministic tools.

Code should handle repetitive, exact, risky, path-sensitive, state-sensitive, validation-heavy, and mechanically verifiable work.

GPT-5.5 should focus on reasoning, diagnosis, tradeoffs, creative judgment, repair planning, interpretation of logs, and deciding what needs attention next.

The system should maximize GPT-5.5's strengths while aggressively minimizing known weaknesses such as hallucinated editor state, poor spatial certainty from single screenshots, tool-use drift, overconfidence, missed subgoals, path mistakes, long-horizon degradation, and silent failures.

---

# Research Standard

Careful and methodical research is the foundation of this project.

The attached research and architecture report is the current baseline. Current official Epic, Unreal Engine, UEFN, OpenAI/Codex/GPT-5.5, MCP, and relevant vendor sources should be treated as the highest-quality evidence.

Guesses and unsupported assumptions are not acceptable.

If a capability is not proven by official documentation, runtime feature detection, or direct validation, it should be treated as unknown until verified.

Benchmarks that are not specifically about Unreal/UEFN asset production do not prove that GPT-5.5 can perform that specific task perfectly. They are useful context, not proof.

Community complaints, forum posts, Reddit comments, and social reports can help identify recurring pain points, but they should not be treated as authoritative by themselves.

---

# What I Want the System to Be Able to Handle

The project should support asset work broadly, except for full level design and Verse device authoring.

In scope:

- Static meshes.
- Skeletal meshes.
- Materials.
- Material instances.
- Textures.
- UVs.
- Lightmaps.
- Collision.
- LODs.
- Downloaded asset quarantine.
- Asset provenance and license metadata.
- Control Rig Blueprints.
- Animations.
- Niagara / VFX.
- Audio.
- Widgets / UI.
- Asset import settings.
- Asset repair.
- Asset validation.
- Visual observation bundles.
- Numeric measurement reports.
- Editor logs and diagnostics.
- Approval packets.
- `.uasset` export into UEFN.
- Rollback.
- Testing and regression.
- Domain-specific SKILL.md files.

Out of scope:

- Designing entire levels.
- Autonomous full map layout.
- Verse device authoring.
- Unapproved live UEFN project edits.
- External DCC dependencies.
- Manual project-path typing by the LLM.
- Vision-only validation for geometry, UVs, collision, weights, skeletons, or platform readiness.

I do not want Blender or another external DCC application to be part of this project.

---

# UEFN Boundary

The live UEFN project is a protected target.

Codex/GPT-5.5 can have full autonomy inside its Unreal Engine sandbox, but it should only request permission when it wants to export approved assets into the live UEFN project.

The export boundary is the most important safety boundary in the project.

I want the system to export actual `.uasset` packages and required dependencies into the correct UEFN project content location using code-based path resolution and validation.

I do not want GPT-5.5 manually guessing, typing, or improvising project paths.

The target UEFN project should be selected, resolved, validated, remembered, and checked by code.

Before export, I want to see exactly what will be written, what dependencies are included, what conflicts exist, what validation passed or failed, what risks remain, and what rollback information exists.

Only after I approve that exact export packet should anything be written into the UEFN project.

---

# Unreal / UEFN Version Intent

I want maximum compatibility and maximum functionality.

The implementation should not blindly lock itself to one engine version if a broader compatible range works.

If a newer stable Unreal Engine version enables materially better tooling, inspection, validation, automation, or GPT-friendly workflows, that should be considered.

If UE 5.0+ or another broad range works, that is preferable.

If the best target is somewhere in the middle, the project should support that honestly.

The attached research currently points toward a stable UE 5.7.x default, with feature detection and caution around UE 5.8 while it is preview-only. That should be updated only if current official evidence and validation prove a better answer.

UEFN should be treated as version-sensitive and capability-detected. The system should not assume UEFN API coverage that has not been verified.

---

# Asset Quality Target

The asset quality target is:

**Nintendo Switch UEFN compatible, while still looking great on current-generation platforms.**

This should guide SKILL.md files, validators, warnings, and best practices.

It should not become arbitrary hardcoded limitations unless those limits are backed by official evidence, project policy, or validation results.

UEFN changes over time, so the system should be version-aware and evidence-driven.

---

# Vision and Observation Intent

I do not want the LLM relying on one static screenshot.

For 3D assets, the system should know when multi-angle visual observation is needed.

The visual system should provide useful, clean, centered views without excessive tool calls.

For meshes and 3D assets, I want multi-angle observation bundles when relevant, including views such as front, back, left, right, top, bottom, and 3/4 angles. When appropriate, I also want wireframe, collision, normals/tangents, UV, material, skeleton, weight, LOD, and before/after views.

The screenshots should be framed intelligently by code, not eyeballed by the LLM. They should avoid clipping, bad centering, confusing lighting, or noisy presentation.

Visuals are for qualitative review. They should be paired with deterministic measurements.

The LLM should be able to look at an asset, understand what seems visually wrong, then use measurement and validation tools to confirm what is actually wrong.

---

# Mesh Editing Intent

Mesh work should combine visual inspection with precise deterministic measurement.

I want the LLM to have enough tooling to inspect and reason about meshes from all relevant angles without needing a huge number of tool calls.

I also want precise tools for measurements and diagnostics, including bounds, pivot, scale, orientation, topology, triangles, normals, tangents, UVs, material slots, collision, LODs, skeletons, skin weights, deformation, and animation pose testing.

Mesh cleanup should never be blind.

For example, if the system is cleaning up an NPC mesh, it must be designed so GPT-5.5 does not accidentally remove fingers, destroy deformation areas, break weights, damage UVs, delete important small accessories, or create geometry that fails UEFN validation.

High-risk areas such as fingers, face, clothing edges, hair cards, accessories, sockets, weapons, and joint deformation zones need special care.

The system should be built around the idea that many mesh mistakes are subtle and that vision alone is not enough.

---

# Tooling Philosophy

The system should give GPT-5.5 superpowers, not busy work.

Where code can reliably do something in one step instead of five, code should do it.

Where a task is deterministic, risky, repetitive, or state-sensitive, tools should handle it.

Where reasoning, judgment, diagnosis, interpretation, or creative tradeoff is needed, GPT-5.5 should be able to use the tool results and make a decision.

The final workflow should feel like a capable technical artist and tools engineer working beside me inside Unreal, not like a fragile automation script.

---

# Validation Intent

An asset should not become "ready" because the LLM says it looks good.

Readiness should come from validation.

Every asset type should have the validators needed for that domain. If a validator cannot fully prove something because an API is unavailable or undocumented, the system should represent that honestly as unknown, blocked, or waiver-required.

Unknown should never silently become pass.

Validation should cover the relevant asset domains, including UE5 asset validity, UEFN host staging integrity, UEFN platform-aligned visibility where available, import success, dependencies, materials, textures, meshes, UVs, lightmaps, collision, LODs, skeletons, weights, deformation, animation, Control Rig, Niagara, audio, widgets/UI, downloaded asset quarantine, export packets, stale approvals, rollback, and path safety.

UE validity is not the same as UEFN validity.

For the current production scope, UEFN is a protected destination for approved UE5-created packages. Tier 1 proves host staging integrity only: files are under the configured UEFN Content directory and match recorded size/hash evidence. Tier 2 may prove platform-aligned UEFN visibility through generated reflection, generated Asset Registry cache, or live CmdLink Asset Registry evidence. Full UObject load, memory calculation, moderation, Creator Portal, and publish-readiness concerns are outside this tool unless a current report proves that exact gate.

---

# Downloaded Asset Intent

Downloaded or external assets should be quarantined first.

I want provenance, license metadata, hashes, file types, dependency information, suspicious-content handling, import settings, normalization, and UEFN compatibility to be tracked before anything can become export-eligible.

No downloaded asset should ever go directly into the live UEFN project.

---

# SKILL.md Intent

I want domain-specific SKILL.md files for every major workflow area.

Each SKILL.md should be detailed, practical, and designed around GPT-5.5's strengths and weaknesses.

Required SKILL.md domains:

1. sandbox_project_safety
2. uefn_export_import
3. approval_rollback
4. validation_repair
5. observation_bundles
6. static_meshes
7. textures
8. materials
9. material_instances
10. collision
11. lods
12. uvs
13. lightmaps
14. skeletal_meshes
15. animations
16. control_rig
17. niagara_vfx
18. audio
19. widgets_ui
20. downloaded_assets_quarantine

Each SKILL.md should preserve the same product intent: help GPT-5.5 make better decisions while deterministic tools remain the source of truth.

The repo should also include a root `AGENTS.md` and `skills/README.md` so fresh agents can discover the project operating rules, select only the relevant domain skills, and avoid loading unrelated workflow context for narrow requests.

They should include scope, non-goals, required tools, required observations, required measurements, validators, repair loops, UEFN compatibility notes, Nintendo Switch/current-gen best practices, LLM strengths, LLM weaknesses, failure modes, edge cases, approval requirements, logs, regression tests, stop rules, and examples.

---

# Safety and Reliability Intent

I want the system to be designed so it does not create arbitrary edge-case failures that interrupt my workflow.

I do not want to babysit it through predictable problems.

The system should be built for:

- deterministic state reads;
- explicit side-effect tracking;
- before/after evidence;
- scoped sandbox edits;
- approval-gated target writes;
- rollback;
- stale approval detection;
- dependency closure;
- path safety;
- version awareness;
- feature detection;
- logs;
- validation;
- regression testing;
- clear risk reporting.

The system should not silently continue after a critical uncertainty.

It should not pretend something is valid when it is unverified.

It should not make destructive changes without snapshots, evidence, and recovery paths.

---

# Final Quality Bar

The final project should not feel like a prototype.

It should be polished, careful, testable, and built from the research rather than rushed assumptions.

I want maximum effort and no cut corners.

Any bugs, unhandled edge cases, vague validators, weak approval boundaries, missing SKILL.md files, unsafe path behavior, unsupported claims, or vision-only validation would be considered a failure of the project's intent.

The desired outcome is a system that works out of the box as much as current Unreal/UEFN tooling allows, and is honest, explicit, and safe wherever current tooling still requires validation or capability detection.
