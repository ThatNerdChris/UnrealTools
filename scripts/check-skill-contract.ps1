param(
    [string]$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
)

$ErrorActionPreference = "Stop"

$requiredSkills = @(
    "sandbox_project_safety",
    "uefn_export_import",
    "approval_rollback",
    "validation_repair",
    "observation_bundles",
    "static_meshes",
    "textures",
    "materials",
    "material_instances",
    "collision",
    "lods",
    "uvs",
    "lightmaps",
    "skeletal_meshes",
    "animations",
    "control_rig",
    "niagara_vfx",
    "audio",
    "widgets_ui",
    "downloaded_assets_quarantine"
)

$requiredHeadings = @(
    "Scope",
    "Non-goals",
    "Required tools",
    "Required observations",
    "Required measurements",
    "Validators",
    "Repair loop",
    "UEFN compatibility notes",
    "Switch/current-gen practices",
    "LLM strengths",
    "LLM weaknesses",
    "Failure modes",
    "Edge cases",
    "Approval requirements",
    "Logs and regression tests",
    "Examples",
    "Stop rules"
)

$skillsRoot = Join-Path $RepoRoot "skills"
$agentGuidePath = Join-Path $RepoRoot "AGENTS.md"
$skillIndexPath = Join-Path $skillsRoot "README.md"
$failures = New-Object System.Collections.Generic.List[object]

foreach ($skill in $requiredSkills) {
    $path = Join-Path $skillsRoot (Join-Path $skill "SKILL.md")
    if (-not (Test-Path -LiteralPath $path)) {
        $failures.Add([pscustomobject]@{
            skill = $skill
            path = $path
            issue = "missing_skill_file"
            missing_headings = @()
        })
        continue
    }

    $text = Get-Content -LiteralPath $path -Raw
    $missingHeadings = @()
    foreach ($heading in $requiredHeadings) {
        if ($text -notmatch ("(?m)^##\s+" + [regex]::Escape($heading) + "\s*$")) {
            $missingHeadings += $heading
        }
    }

    if ($missingHeadings.Count -gt 0) {
        $failures.Add([pscustomobject]@{
            skill = $skill
            path = $path
            issue = "missing_required_heading"
            missing_headings = $missingHeadings
        })
    }
}

$unexpectedSkillFiles = Get-ChildItem -LiteralPath $skillsRoot -Filter SKILL.md -Recurse |
    Where-Object { $requiredSkills -notcontains $_.Directory.Name }

foreach ($file in $unexpectedSkillFiles) {
    $failures.Add([pscustomobject]@{
        skill = $file.Directory.Name
        path = $file.FullName
        issue = "unexpected_skill_domain"
        missing_headings = @()
    })
}

if (-not (Test-Path -LiteralPath $agentGuidePath)) {
    $failures.Add([pscustomobject]@{
        skill = "project_packaging"
        path = $agentGuidePath
        issue = "missing_agents_file"
        missing_headings = @()
    })
}
else {
    $agentText = Get-Content -LiteralPath $agentGuidePath -Raw
    $missingAgentHeadings = @()
    foreach ($heading in @("Operating Model", "Skill Loading Protocol", "Runtime Boundaries", "Verification", "Change Discipline")) {
        if ($agentText -notmatch ("(?m)^##\s+" + [regex]::Escape($heading) + "\s*$")) {
            $missingAgentHeadings += $heading
        }
    }

    foreach ($requiredReference in @(
        @("skills/README.md", "skills\README.md"),
        @("scripts/check-skill-contract.ps1", "scripts\check-skill-contract.ps1")
    )) {
        $hasReference = $false
        foreach ($requiredText in $requiredReference) {
            if ($agentText.Contains($requiredText)) {
                $hasReference = $true
                break
            }
        }

        if (-not $hasReference) {
            $missingAgentHeadings += "reference: $($requiredReference[0])"
        }
    }

    if ($missingAgentHeadings.Count -gt 0) {
        $failures.Add([pscustomobject]@{
            skill = "project_packaging"
            path = $agentGuidePath
            issue = "missing_agent_instruction"
            missing_headings = $missingAgentHeadings
        })
    }
}

if (-not (Test-Path -LiteralPath $skillIndexPath)) {
    $failures.Add([pscustomobject]@{
        skill = "skill_library"
        path = $skillIndexPath
        issue = "missing_skill_library_index"
        missing_headings = @()
    })
}
else {
    $indexText = Get-Content -LiteralPath $skillIndexPath -Raw
    $missingIndexHeadings = @()
    foreach ($heading in @("Loading Rules", "Shared Workflow Skills", "Domain Index", "Maintenance Contract")) {
        if ($indexText -notmatch ("(?m)^##\s+" + [regex]::Escape($heading) + "\s*$")) {
            $missingIndexHeadings += $heading
        }
    }

    if ($missingIndexHeadings.Count -gt 0) {
        $failures.Add([pscustomobject]@{
            skill = "skill_library"
            path = $skillIndexPath
            issue = "missing_skill_library_heading"
            missing_headings = $missingIndexHeadings
        })
    }

    foreach ($skill in $requiredSkills) {
        $expectedIndexEntry = "skills/$skill/SKILL.md"
        if (-not $indexText.Contains($expectedIndexEntry)) {
            $failures.Add([pscustomobject]@{
                skill = $skill
                path = $skillIndexPath
                issue = "missing_skill_index_entry"
                missing_headings = @()
            })
        }
    }
}

$result = [pscustomobject]@{
    status = if ($failures.Count -eq 0) { "passed" } else { "failed" }
    checked_skill_count = $requiredSkills.Count
    required_heading_count = $requiredHeadings.Count
    checked_packaging_file_count = 2
    checked_skill_index_entry_count = $requiredSkills.Count
    failures = $failures
}

$result | ConvertTo-Json -Depth 6

if ($failures.Count -gt 0) {
    exit 1
}
