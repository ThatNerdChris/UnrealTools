param(
    [string]$OutputPath
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
if ([string]::IsNullOrWhiteSpace($OutputPath)) {
    $OutputPath = Join-Path $RepoRoot "test-assets\CodexTriangle.abc"
}

$EngineRoot = "C:\Program Files\Epic Games\UE_5.7\Engine"
$AlembicRoot = Join-Path $EngineRoot "Source\ThirdParty\Alembic\Deploy\alembic-1.8.7"
$ImathRoot = Join-Path $EngineRoot "Source\ThirdParty\Imath\Deploy\Imath-3.1.12"
$AlembicInclude = Join-Path $AlembicRoot "include"
$ImathInclude = Join-Path $ImathRoot "include"
$ImathFlatInclude = Join-Path $ImathInclude "Imath"
$AlembicLib = Join-Path $AlembicRoot "VS2015\x64\lib\Alembic.lib"
$ImathLib = Join-Path $ImathRoot "VS2015\x64\lib\Imath-3_1.lib"
$SourcePath = Join-Path $PSScriptRoot "GenerateAlembicFixture.cpp"
$BuildDir = Join-Path $RepoRoot ".codexuefn\tools\alembic-fixture"
$ExePath = Join-Path $BuildDir "GenerateAlembicFixture.exe"
$ObjPath = Join-Path $BuildDir "GenerateAlembicFixture.obj"

foreach ($Path in @($AlembicInclude, $ImathInclude, $ImathFlatInclude, $AlembicLib, $ImathLib, $SourcePath)) {
    if (-not (Test-Path -LiteralPath $Path)) {
        throw "Required path missing: $Path"
    }
}

$VsWhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path -LiteralPath $VsWhere)) {
    throw "vswhere.exe was not found at $VsWhere"
}

$VsPath = (& $VsWhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath).Trim()
if ([string]::IsNullOrWhiteSpace($VsPath)) {
    throw "No Visual Studio C++ toolchain with Microsoft.VisualStudio.Component.VC.Tools.x86.x64 was found"
}

$VcVars = Join-Path $VsPath "VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path -LiteralPath $VcVars)) {
    throw "vcvars64.bat was not found at $VcVars"
}

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $OutputPath) | Out-Null

$CompileAndRun = @(
    "call `"$VcVars`" >nul",
    "cl /nologo /std:c++17 /EHsc /MD /I`"$AlembicInclude`" /I`"$ImathInclude`" /I`"$ImathFlatInclude`" `"$SourcePath`" /Fo:`"$ObjPath`" /Fe:`"$ExePath`" /link `"$AlembicLib`" `"$ImathLib`"",
    "`"$ExePath`" `"$OutputPath`""
) -join " && "

& cmd.exe /d /s /c $CompileAndRun
if ($LASTEXITCODE -ne 0) {
    throw "Alembic fixture build or generation failed with exit code $LASTEXITCODE"
}

$Generated = Get-Item -LiteralPath $OutputPath
[pscustomobject]@{
    output = $Generated.FullName
    length = $Generated.Length
    sha256 = (Get-FileHash -LiteralPath $Generated.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
}
