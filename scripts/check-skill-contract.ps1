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

$result = [pscustomobject]@{
    status = if ($failures.Count -eq 0) { "passed" } else { "failed" }
    checked_skill_count = $requiredSkills.Count
    required_heading_count = $requiredHeadings.Count
    failures = $failures
}

$result | ConvertTo-Json -Depth 6

if ($failures.Count -gt 0) {
    exit 1
}
