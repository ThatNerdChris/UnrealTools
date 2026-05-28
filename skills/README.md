# UnrealTools Skill Library

This folder is the repo-local skill library for UE5/UEFN asset automation. Each skill is a focused `SKILL.md` file intended to be read only when its domain is relevant.

## Loading Rules

1. Read the root `AGENTS.md` first.
2. Select the domain skill from the index below.
3. Add shared workflow skills only when the request touches safety, validation, visual proof, export, rollback, or downloaded assets.
4. Prefer deterministic reports, validators, observations, packets, logs, and audits over model judgment.
5. Do not load every skill into context for a narrow task.

## Shared Workflow Skills

| Trigger | Skill | Use |
| --- | --- | --- |
| Any real UE/UEFN project write | `skills/sandbox_project_safety/SKILL.md` | Keep writes on intended projects and isolated generated paths. |
| Validation failure or repair loop | `skills/validation_repair/SKILL.md` | Diagnose failures, repair assets, and rerun proof gates. |
| Visual proof or screenshots | `skills/observation_bundles/SKILL.md` | Produce and evaluate rendered evidence. |
| UEFN export or project presence | `skills/uefn_export_import/SKILL.md` | Plan, migrate, and verify staged content. |
| Approval, stale packet, or rollback | `skills/approval_rollback/SKILL.md` | Enforce packet approval, conflict decisions, and rollback behavior. |
| External/downloaded inputs | `skills/downloaded_assets_quarantine/SKILL.md` | Require provenance, license, sidecar, and suspicious-content checks. |

## Domain Index

| Request area | Skill | Notes |
| --- | --- | --- |
| Static mesh import, edit, validation, observation | `skills/static_meshes/SKILL.md` | Pair with collision, LOD, UV, or lightmap skills as needed. |
| Texture import, repair, settings, preview | `skills/textures/SKILL.md` | Required before texture-backed materials when compression or color space matters. |
| Base material creation, editing, graph validation | `skills/materials/SKILL.md` | Use live editor runtime for UE 5.7 material graph authoring. |
| Material instance creation, overrides, parent comparison | `skills/material_instances/SKILL.md` | Read with materials for parent graph and dependency closure. |
| Collision authoring and validation | `skills/collision/SKILL.md` | Use for static mesh collision and collision-complexity changes. |
| LOD generation and checks | `skills/lods/SKILL.md` | Use for LOD count, screen size, and reduced mesh gates. |
| UV inspection and repair | `skills/uvs/SKILL.md` | Use for UV overlap, bounds, padding, and texel-density proof. |
| Lightmap channels and density | `skills/lightmaps/SKILL.md` | Use with static meshes when lightmap UVs or resolution are part of the task. |
| Skeletal mesh import, skeletons, weights, slots | `skills/skeletal_meshes/SKILL.md` | Pair with animations or Control Rig for rigged workflows. |
| Animation import, pose checks, preview frames | `skills/animations/SKILL.md` | Use for animation validation and frame evidence. |
| Control Rig authoring, validation, runtime solve | `skills/control_rig/SKILL.md` | Use for rig graphs, controls, source-backed rigs, and pose comparison. |
| Niagara systems and VFX | `skills/niagara_vfx/SKILL.md` | Use live editor runtime for non-empty UE 5.7 Niagara authoring. |
| Audio import, repair, playback, settings | `skills/audio/SKILL.md` | Use for SoundWave, attenuation, concurrency, and playback probes. |
| Widget Blueprint and UI workflows | `skills/widgets_ui/SKILL.md` | Use for UMG render evidence and controller navigation. |
| Import/export safety and configured projects | `skills/sandbox_project_safety/SKILL.md` | Shared guard for real project work. |
| UEFN export/import workflow | `skills/uefn_export_import/SKILL.md` | Shared guard for migration and UEFN visibility checks. |
| Approval and rollback workflow | `skills/approval_rollback/SKILL.md` | Shared guard for packet approval, overwrite, stale approval, and rollback. |
| Validation and repair workflow | `skills/validation_repair/SKILL.md` | Shared guard for failing validators and repair cycles. |
| Observation bundles | `skills/observation_bundles/SKILL.md` | Shared guard for visual QA outputs and report status. |
| Downloaded asset quarantine | `skills/downloaded_assets_quarantine/SKILL.md` | Shared guard for external source assets. |

## Maintenance Contract

Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check-skill-contract.ps1` after changing this index, `AGENTS.md`, any domain `SKILL.md`, or the contract script. The contract requires all 20 BuildDoc skill domains, required section headings, this library index, and the root agent guide.
