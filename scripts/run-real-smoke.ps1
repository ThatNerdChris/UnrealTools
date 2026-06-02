param(
    [switch]$SkipPluginInstallBuild,
    [switch]$IncludeLiveMaterialAuthoring,
    [switch]$IncludeMaterialFunctionGate,
    [switch]$OnlyMaterialFunctionGate,
    [switch]$OnlyComposableMaterialGraph,
    [switch]$OnlyUefnReadiness,
    [switch]$OnlyUefnReflectionAllExported,
    [switch]$OnlyUefnReflectionCurrentContent,
    [switch]$OnlyUefnReflectionCurrentHashBacked,
    [switch]$OnlyUefnAssetRegistryCurrentHashBacked,
    [switch]$OnlyUefnCmdLinkAssetRegistryCurrentHashBacked,
    [switch]$OnlyControlRigCustomSolve,
    [switch]$OnlyControlRigControls,
    [switch]$OnlyControlRigModular,
    [switch]$OnlyNiagaraLiveStateless,
    [switch]$OnlyAnimationLivePreview,
    [switch]$OnlyAudioLivePlayback,
    [switch]$OnlyAudioSettings,
    [switch]$OnlyWidgetRuntimeInput,
    [switch]$OnlyWidgetAnimatedState,
    [switch]$OnlyFbxImportSettings,
    [switch]$OnlySkeletalWeightPaint,
    [switch]$OnlySkeletonEdit,
    [switch]$IncludeUefnExportRollback
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$Project = Join-Path $RepoRoot "src/CodexUefnTools.Cli/CodexUefnTools.Cli.csproj"
$script:UnrealCrashBaseline = $null
$script:SmokeRunId = Get-Date -Format "yyyyMMddHHmmss"

function Clear-SmokeNativeExitCode {
    $global:LASTEXITCODE = 0
}

function Test-SmokeTransientNativeProcessExitCode {
    param([int]$ExitCode)
    return $ExitCode -eq -1073741502
}

function Write-SmokeTransientNativeProcessRetry {
    param(
        [int]$ExitCode,
        [int]$Attempt,
        [string]$CommandLabel
    )

    Write-Warning "Transient native process initialization failure exit ${ExitCode} on attempt ${Attempt}: ${CommandLabel}; retrying once."
    Start-Sleep -Seconds 3
    Clear-SmokeNativeExitCode
}

function Get-UnrealCrashRoots {
    $Roots = @(
        (Join-Path $env:LOCALAPPDATA "CrashReportClient\Saved\Crashes"),
        (Join-Path $env:LOCALAPPDATA "UnrealEditorFortnite\Saved\Crashes"),
        (Join-Path $env:USERPROFILE "Documents\Unreal Projects\Unreal_5_Test_Here\Saved\Crashes"),
        (Join-Path $env:USERPROFILE "Documents\Fortnite Projects\UEFN_Test_Here\Saved\Crashes")
    )
    return $Roots | Where-Object { $_ -and (Test-Path -LiteralPath $_) }
}

function Get-UnrealCrashSnapshot {
    $Snapshot = @{}
    foreach ($Root in Get-UnrealCrashRoots) {
        foreach ($CrashDir in @(Get-ChildItem -LiteralPath $Root -Directory -ErrorAction SilentlyContinue)) {
            $Key = "$Root|$($CrashDir.Name)"
            $Snapshot[$Key] = [pscustomobject]@{
                Root = $Root
                Name = $CrashDir.Name
                FullName = $CrashDir.FullName
                LastWriteUtc = $CrashDir.LastWriteTimeUtc
                HasCrashContext = Test-Path -LiteralPath (Join-Path $CrashDir.FullName "CrashContext.runtime-xml")
                HasMinidump = Test-Path -LiteralPath (Join-Path $CrashDir.FullName "UEMinidump.dmp")
                LogFileCount = @(
                    Get-ChildItem -LiteralPath $CrashDir.FullName -File -ErrorAction SilentlyContinue |
                        Where-Object { $_.Extension -in @(".log", ".txt") }
                ).Count
            }
        }
    }
    return $Snapshot
}

function Get-UnrealCrashConfigRoots {
    $Roots = @(
        (Join-Path $env:USERPROFILE "Documents\Unreal Projects\Unreal_5_Test_Here\Saved\Config\CrashReportClient"),
        (Join-Path $env:USERPROFILE "Documents\Fortnite Projects\UEFN_Test_Here\Saved\Config\CrashReportClient")
    )
    return $Roots | Where-Object { $_ -and (Test-Path -LiteralPath $_) }
}

function Get-UnrealCrashConfigSnapshot {
    $Snapshot = @()
    foreach ($Root in Get-UnrealCrashConfigRoots) {
        foreach ($CrashDir in @(Get-ChildItem -LiteralPath $Root -Directory -Filter "UECC-*" -ErrorAction SilentlyContinue)) {
            $CrashContextPath = Join-Path $CrashDir.FullName "CrashContext.runtime-xml"
            $MinidumpPath = Join-Path $CrashDir.FullName "UEMinidump.dmp"
            $LogFileCount = @(
                Get-ChildItem -LiteralPath $CrashDir.FullName -File -ErrorAction SilentlyContinue |
                    Where-Object { $_.Extension -in @(".log", ".txt") }
            ).Count
            $ContainsCrashDump = (Test-Path -LiteralPath $CrashContextPath) -or (Test-Path -LiteralPath $MinidumpPath) -or $LogFileCount -gt 0
            $Snapshot += [pscustomobject]@{
                root = $Root
                name = $CrashDir.Name
                full_name = $CrashDir.FullName
                last_write_utc = $CrashDir.LastWriteTimeUtc.ToString("yyyy-MM-ddTHH:mm:ssZ")
                has_crash_context = Test-Path -LiteralPath $CrashContextPath
                has_minidump = Test-Path -LiteralPath $MinidumpPath
                log_file_count = $LogFileCount
                diagnostic_only = -not $ContainsCrashDump
            }
        }
    }
    return @($Snapshot | Sort-Object last_write_utc -Descending | Select-Object -First 25)
}

function Convert-UnrealCrashSnapshotToRows {
    param(
        [hashtable]$Snapshot
    )

    return @(
        $Snapshot.Values |
            Sort-Object Root, Name |
            ForEach-Object {
                [pscustomobject]@{
                    root = $_.Root
                    name = $_.Name
                    full_name = $_.FullName
                    last_write_utc = $_.LastWriteUtc.ToString("yyyy-MM-ddTHH:mm:ssZ")
                    has_crash_context = [bool]$_.HasCrashContext
                    has_minidump = [bool]$_.HasMinidump
                    log_file_count = [int]$_.LogFileCount
                }
            }
    )
}

function Get-NewOrChangedUnrealCrashes {
    param(
        [hashtable]$Baseline,
        [hashtable]$Current
    )

    $NewOrChanged = @()
    foreach ($Key in $Current.Keys) {
        $Entry = $Current[$Key]
        if (-not $Baseline.ContainsKey($Key)) {
            $NewOrChanged += $Entry
            continue
        }

        $BaselineEntry = $Baseline[$Key]
        if ($Entry.LastWriteUtc -gt $BaselineEntry.LastWriteUtc) {
            $NewOrChanged += $Entry
        }
    }

    return @($NewOrChanged)
}

function Assert-NoNewUnrealCrashes {
    param(
        [string]$Context
    )

    if ($null -eq $script:UnrealCrashBaseline) {
        return
    }

    $Current = Get-UnrealCrashSnapshot
    $NewOrChanged = Get-NewOrChangedUnrealCrashes $script:UnrealCrashBaseline $Current
    if ($NewOrChanged.Count -gt 0) {
        $Lines = $NewOrChanged |
            Sort-Object LastWriteUtc |
            ForEach-Object { "$($_.FullName) last_write_utc=$($_.LastWriteUtc.ToString("yyyy-MM-ddTHH:mm:ssZ"))" }
        throw "Unreal crash detected during ${Context}:`n$($Lines -join "`n")"
    }
}

function Write-UnrealCrashAuditReport {
    param(
        [string]$Status,
        [string]$Context,
        [object[]]$NewOrChanged
    )

    $ReportsDir = Join-Path $RepoRoot ".codexuefn\reports"
    if (-not (Test-Path -LiteralPath $ReportsDir)) {
        New-Item -ItemType Directory -Path $ReportsDir | Out-Null
    }

    $Current = Get-UnrealCrashSnapshot
    $ReportPath = Join-Path $ReportsDir "RealSmokeCrashAudit-$script:SmokeRunId.json"
    $Payload = [ordered]@{
        schema_version = "1.0.0"
        report_type = "real_smoke_crash_audit"
        status = $Status
        run_id = $script:SmokeRunId
        generated_at_utc = [DateTime]::UtcNow.ToString("yyyy-MM-ddTHH:mm:ssZ")
        context = $Context
        policy = "Fail on new or updated real crash dump directories under Saved/Crashes. Config-only CrashReportClient UECC directories are diagnostic unless they contain a crash context, minidump, or log."
        crash_dump_roots = @(Get-UnrealCrashRoots)
        baseline_crash_dump_count = if ($script:UnrealCrashBaseline) { $script:UnrealCrashBaseline.Count } else { 0 }
        current_crash_dump_count = $Current.Count
        baseline_crash_dump_directories = if ($script:UnrealCrashBaseline) { Convert-UnrealCrashSnapshotToRows $script:UnrealCrashBaseline } else { @() }
        current_crash_dump_directories = Convert-UnrealCrashSnapshotToRows $Current
        new_or_changed_crash_dump_directories = @(
            $NewOrChanged |
                Sort-Object LastWriteUtc |
                ForEach-Object {
                    [pscustomobject]@{
                        root = $_.Root
                        name = $_.Name
                        full_name = $_.FullName
                        last_write_utc = $_.LastWriteUtc.ToString("yyyy-MM-ddTHH:mm:ssZ")
                        has_crash_context = [bool]$_.HasCrashContext
                        has_minidump = [bool]$_.HasMinidump
                        log_file_count = [int]$_.LogFileCount
                    }
                }
        )
        crash_report_client_config_directories = Get-UnrealCrashConfigSnapshot
    }

    $Payload | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $ReportPath -Encoding UTF8
    Write-Host "Crash audit report: $ReportPath"
}

function Invoke-CheckedProcess {
    param(
        [string]$FilePath,
        [string[]]$Arguments
    )

    $CommandLabel = "$FilePath $($Arguments -join ' ')"
    for ($Attempt = 1; $Attempt -le 2; $Attempt++) {
        Write-Host ">> $CommandLabel"
        & $FilePath @Arguments
        $ExitCode = $LASTEXITCODE
        Assert-NoNewUnrealCrashes $CommandLabel
        if ($ExitCode -eq 0) {
            Clear-SmokeNativeExitCode
            return
        }
        if ((Test-SmokeTransientNativeProcessExitCode $ExitCode) -and $Attempt -lt 2) {
            Write-SmokeTransientNativeProcessRetry $ExitCode $Attempt $CommandLabel
            continue
        }
        throw "Command failed with exit code ${ExitCode}: $CommandLabel"
    }
}

function Invoke-CodexUefn {
    param(
        [Parameter(ValueFromRemainingArguments = $true)]
        [string[]]$Arguments
    )

    Invoke-CheckedProcess "dotnet" (@("run", "--project", $Project, "--") + $Arguments)
}

function Invoke-CodexUefnCapture {
    param(
        [string[]]$Arguments
    )

    $CommandLabel = "dotnet run --project $Project -- $($Arguments -join ' ')"
    for ($Attempt = 1; $Attempt -le 2; $Attempt++) {
        Write-Host ">> $CommandLabel"
        $Output = & dotnet run --project $Project -- @Arguments 2>&1
        $ExitCode = $LASTEXITCODE
        $Output | ForEach-Object { Write-Host $_ }
        if ($ExitCode -eq 0) {
            Clear-SmokeNativeExitCode
            return $Output
        }
        Assert-NoNewUnrealCrashes $CommandLabel
        if ((Test-SmokeTransientNativeProcessExitCode $ExitCode) -and $Attempt -lt 2) {
            Write-SmokeTransientNativeProcessRetry $ExitCode $Attempt $CommandLabel
            continue
        }
        throw "Command failed with exit code ${ExitCode}: $CommandLabel"
    }
}

function Invoke-CodexUefnCaptureFailure {
    param(
        [string[]]$Arguments
    )

    $CommandLabel = "dotnet run --project $Project -- $($Arguments -join ' ')"
    for ($Attempt = 1; $Attempt -le 2; $Attempt++) {
        Write-Host ">> $CommandLabel"
        $PreviousErrorActionPreference = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        try {
            $Output = & dotnet run --project $Project -- @Arguments 2>&1
            $ExitCode = $LASTEXITCODE
        }
        finally {
            $ErrorActionPreference = $PreviousErrorActionPreference
        }
        $Output | ForEach-Object { Write-Host $_ }
        Assert-NoNewUnrealCrashes $CommandLabel
        if ($ExitCode -eq 0) {
            throw "Command unexpectedly succeeded: $CommandLabel"
        }
        if (Test-SmokeTransientNativeProcessExitCode $ExitCode) {
            if ($Attempt -lt 2) {
                Write-SmokeTransientNativeProcessRetry $ExitCode $Attempt $CommandLabel
                continue
            }
            throw "Command failed with transient native process initialization exit ${ExitCode}: $CommandLabel"
        }
        Clear-SmokeNativeExitCode
        return $Output
    }
}

function Invoke-CodexUefnReport {
    param(
        [string[]]$Arguments
    )

    $Output = Invoke-CodexUefnCapture $Arguments
    $ReportPath = ($Output | ForEach-Object { $_.ToString().Trim() } | Where-Object { $_ -match "\.codexuefn[\\/]+reports[\\/]+.+\.json$" } | Select-Object -Last 1).ToString()
    if (-not $ReportPath) {
        throw "Could not find report path in command output: $($Arguments -join ' ')"
    }
    if (-not [System.IO.Path]::IsPathRooted($ReportPath)) {
        $ReportPath = Join-Path $RepoRoot $ReportPath
    }
    if (-not (Test-Path $ReportPath)) {
        throw "Report path was not written: $ReportPath"
    }
    return $ReportPath
}

function Invoke-CodexUefnReportFailure {
    param(
        [string[]]$Arguments
    )

    $Output = Invoke-CodexUefnCaptureFailure $Arguments
    $ReportPath = ($Output | ForEach-Object { $_.ToString().Trim() } | Where-Object { $_ -match "\.codexuefn[\\/]+reports[\\/]+.+\.json$" } | Select-Object -Last 1).ToString()
    if (-not $ReportPath) {
        throw "Could not find failure report path in command output: $($Arguments -join ' ')"
    }
    if (-not [System.IO.Path]::IsPathRooted($ReportPath)) {
        $ReportPath = Join-Path $RepoRoot $ReportPath
    }
    if (-not (Test-Path $ReportPath)) {
        throw "Failure report path was not written: $ReportPath"
    }
    return $ReportPath
}

function Invoke-CodexUefnReportAnyExit {
    param(
        [string[]]$Arguments
    )

    $CommandLabel = "dotnet run --project $Project -- $($Arguments -join ' ')"
    for ($Attempt = 1; $Attempt -le 2; $Attempt++) {
        Write-Host ">> $CommandLabel"
        $PreviousErrorActionPreference = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        try {
            $Output = & dotnet run --project $Project -- @Arguments 2>&1
            $ExitCode = $LASTEXITCODE
        }
        finally {
            $ErrorActionPreference = $PreviousErrorActionPreference
        }
        $Output | ForEach-Object { Write-Host $_ }
        Assert-NoNewUnrealCrashes $CommandLabel
        $ReportPath = ($Output | ForEach-Object { $_.ToString().Trim() } | Where-Object { $_ -match "\.codexuefn[\\/]+reports[\\/]+.+\.json$" } | Select-Object -Last 1).ToString()
        if ((Test-SmokeTransientNativeProcessExitCode $ExitCode) -and -not $ReportPath -and $Attempt -lt 2) {
            Write-SmokeTransientNativeProcessRetry $ExitCode $Attempt $CommandLabel
            continue
        }
        if (-not $ReportPath) {
            throw "Could not find report path in command output: $($Arguments -join ' ')"
        }
        if (-not [System.IO.Path]::IsPathRooted($ReportPath)) {
            $ReportPath = Join-Path $RepoRoot $ReportPath
        }
        if (-not (Test-Path $ReportPath)) {
            throw "Report path was not written: $ReportPath"
        }
        Clear-SmokeNativeExitCode
        return [pscustomobject]@{
            ReportPath = $ReportPath
            ExitCode = $ExitCode
            Output = $Output
        }
    }
}

function Invoke-CodexUefnPacket {
    param(
        [string[]]$Arguments
    )

    $Output = Invoke-CodexUefnCapture $Arguments
    $PacketPath = ($Output | ForEach-Object { $_.ToString().Trim() } | Where-Object { $_ -match "\.codexuefn[\\/]+packets[\\/]+.+\.json$" } | Select-Object -Last 1).ToString()
    if (-not $PacketPath) {
        throw "Could not find packet path in command output: $($Arguments -join ' ')"
    }
    if (-not [System.IO.Path]::IsPathRooted($PacketPath)) {
        $PacketPath = Join-Path $RepoRoot $PacketPath
    }
    if (-not (Test-Path $PacketPath)) {
        throw "Packet path was not written: $PacketPath"
    }
    return $PacketPath
}

function Invoke-QuarantineAdd {
    param(
        [string[]]$Arguments
    )

    $Output = Invoke-CodexUefnCapture (@("quarantine", "add") + $Arguments)
    $MetadataPath = ($Output | ForEach-Object { $_.ToString().Trim() } | Where-Object { $_ -match "\.codexuefn[\\/]+quarantine[\\/]+.+[\\/]metadata\.json$" } | Select-Object -Last 1).ToString()
    if (-not $MetadataPath) {
        throw "Could not find quarantine metadata path in output: $($Arguments -join ' ')"
    }
    if (-not [System.IO.Path]::IsPathRooted($MetadataPath)) {
        $MetadataPath = Join-Path $RepoRoot $MetadataPath
    }
    if (-not (Test-Path $MetadataPath)) {
        throw "Quarantine metadata path was not written: $MetadataPath"
    }
    return $MetadataPath
}

function Assert-QuarantineImportEligible {
    param(
        [string]$MetadataPath,
        [string]$ExpectedExtension
    )

    $Metadata = Get-Content $MetadataPath -Raw | ConvertFrom-Json
    if ($Metadata.schemaVersion -ne "1.1.0") {
        throw "Quarantine metadata schema is not current: $MetadataPath schema=$($Metadata.schemaVersion)"
    }
    if ($Metadata.extension -ne $ExpectedExtension) {
        throw "Quarantine metadata extension mismatch: $MetadataPath extension=$($Metadata.extension)"
    }
    if (-not [bool]$Metadata.sourceKnown -or -not [bool]$Metadata.licenseKnown) {
        throw "Quarantine metadata lacks source/license gate: $MetadataPath"
    }
    if (-not [bool]$Metadata.supportedBySandboxImport -or -not [bool]$Metadata.importEligible) {
        throw "Quarantine metadata is not import eligible: $MetadataPath"
    }
    if ([bool]$Metadata.exportEligible) {
        throw "Quarantine metadata should never be export eligible before sandbox import and approval: $MetadataPath"
    }
    if ($Metadata.riskSeverity -notin @("passed", "warning")) {
        throw "Quarantine metadata has blocking risk: $MetadataPath risk=$($Metadata.riskSeverity)"
    }
    if (-not $Metadata.dependencyInformation -or $Metadata.dependencyInformation.status -ne "checked") {
        throw "Quarantine metadata did not record dependency inspection: $MetadataPath"
    }
}

function Assert-GltfSidecarFixture {
    param(
        [string]$GltfPath,
        [string]$ExpectedBufferReference
    )

    $FullGltfPath = $GltfPath
    if (-not [System.IO.Path]::IsPathRooted($FullGltfPath)) {
        $FullGltfPath = Join-Path $RepoRoot $FullGltfPath
    }
    if (-not (Test-Path -LiteralPath $FullGltfPath)) {
        throw "glTF sidecar fixture is missing: $FullGltfPath"
    }

    $Gltf = Get-Content -LiteralPath $FullGltfPath -Raw | ConvertFrom-Json
    $Buffer = @($Gltf.buffers | Where-Object { $_.uri -eq $ExpectedBufferReference }) | Select-Object -First 1
    if (-not $Buffer) {
        throw "glTF fixture does not reference expected buffer sidecar '$ExpectedBufferReference': $FullGltfPath"
    }

    $BufferPath = Join-Path (Split-Path -Parent $FullGltfPath) $ExpectedBufferReference
    if (-not (Test-Path -LiteralPath $BufferPath)) {
        throw "glTF buffer sidecar is missing: $BufferPath"
    }

    $BufferSize = (Get-Item -LiteralPath $BufferPath).Length
    if ([int64]$Buffer.byteLength -ne [int64]$BufferSize) {
        throw "glTF buffer sidecar size mismatch: expected $($Buffer.byteLength) bytes, found $BufferSize bytes"
    }
}

function Assert-QuarantineDependencyModel {
    param(
        [string]$MetadataPath,
        [string]$ExpectedModel
    )

    $Metadata = Get-Content -LiteralPath $MetadataPath -Raw | ConvertFrom-Json
    if (-not $Metadata.dependencyInformation -or $Metadata.dependencyInformation.status -ne "checked") {
        throw "Quarantine metadata did not record dependency inspection: $MetadataPath"
    }
    if ($Metadata.dependencyInformation.model -ne $ExpectedModel) {
        throw "Quarantine dependency model mismatch: $MetadataPath model=$($Metadata.dependencyInformation.model) expected=$ExpectedModel"
    }
    if ([int]$Metadata.dependencyInformation.blockingIssueCount -ne 0) {
        throw "Quarantine dependency model reported blocking issues: $MetadataPath blocking=$($Metadata.dependencyInformation.blockingIssueCount)"
    }
}

function Assert-QuarantineStoredSidecarCopied {
    param(
        [string]$MetadataPath,
        [string]$ExpectedReference
    )

    $Metadata = Get-Content -LiteralPath $MetadataPath -Raw | ConvertFrom-Json
    if ($Metadata.dependencyInformation.storedSidecarCopyStatus -ne "passed") {
        throw "Quarantine sidecar copy status did not pass: $MetadataPath status=$($Metadata.dependencyInformation.storedSidecarCopyStatus)"
    }

    $Sidecar = @($Metadata.dependencyInformation.sidecarFiles | Where-Object { $_.reference -eq $ExpectedReference }) | Select-Object -First 1
    if (-not $Sidecar) {
        throw "Quarantine metadata missing expected sidecar reference '$ExpectedReference': $MetadataPath"
    }
    if ($Sidecar.storedCopyStatus -ne "copied" -or -not [bool]$Sidecar.storedExists -or -not $Sidecar.storedPath) {
        throw "Quarantine metadata did not record a copied stored sidecar for '$ExpectedReference': $MetadataPath"
    }
    if (-not (Test-Path -LiteralPath $Sidecar.storedPath)) {
        throw "Stored sidecar file is missing on disk: $($Sidecar.storedPath)"
    }
    if ($Sidecar.storedSha256 -ne $Sidecar.sha256 -or [int64]$Sidecar.storedSizeBytes -ne [int64]$Sidecar.sizeBytes) {
        throw "Stored sidecar hash/size does not match source metadata: $MetadataPath"
    }
}

function Assert-ImportReportQuarantineMetadata {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "completed") {
        throw "Import report did not complete: $ReportPath status=$($Report.status)"
    }
    foreach ($Group in @($Report.imports)) {
        if (-not $Group.quarantine_metadata -or $Group.quarantine_metadata.schemaVersion -ne "1.1.0") {
            throw "Import report did not preserve current quarantine metadata: $ReportPath"
        }
        if (-not [bool]$Group.quarantine_metadata.importEligible) {
            throw "Import report quarantine metadata is not import eligible: $ReportPath"
        }
        if (-not $Group.import_settings -or -not $Group.import_settings.destination_path) {
            throw "Import report did not preserve import settings: $ReportPath"
        }
    }
}

function Assert-ImportReportContainsDomain {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedDomains,
        [string]$ExpectedImportKind
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "completed") {
        throw "Import report did not complete: $ReportPath status=$($Report.status)"
    }

    $Groups = @($Report.imports)
    if ($Groups.Count -lt 1) {
        throw "Import report has no import groups: $ReportPath"
    }
    if ($ExpectedImportKind -and (@($Groups | Where-Object { $_.import_kind -eq $ExpectedImportKind }).Count -lt 1)) {
        throw "Import report missing expected import kind '$ExpectedImportKind': $ReportPath"
    }

    $ImportedAssets = @($Groups | ForEach-Object { @($_.imported_assets) } | Where-Object { $_ })
    if ($ImportedAssets.Count -lt 1) {
        throw "Import report has no imported assets: $ReportPath"
    }
    foreach ($Asset in $ImportedAssets) {
        if (-not $Asset.object_path -or -not $Asset.package -or -not $Asset.asset_class -or -not $Asset.domain -or -not $Asset.package_file) {
            throw "Import report imported asset is missing object/package/class/domain/package file evidence: $ReportPath"
        }
    }

    $Domains = @($ImportedAssets | ForEach-Object { $_.domain } | Select-Object -Unique)
    foreach ($Domain in $ExpectedDomains) {
        if ($Domains -notcontains $Domain) {
            throw "Import report missing expected domain '$Domain': $ReportPath domains=$($Domains -join ',')"
        }
    }
}

function Assert-ImportReportContainsImportMethod {
    param(
        [string]$ReportPath,
        [string]$ExpectedImportMethod
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Methods = @($Report.imports | ForEach-Object { $_.import_method } | Select-Object -Unique)
    if ($Methods -notcontains $ExpectedImportMethod) {
        throw "Import report missing expected import method '$ExpectedImportMethod': $ReportPath methods=$($Methods -join ',')"
    }
}

function Assert-FbxImportSettingsReport {
    param(
        [string]$ReportPath,
        [string]$ExpectedImportKind
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "completed") {
        throw "FBX import settings report did not complete: $ReportPath status=$($Report.status)"
    }

    $Group = @($Report.imports | Where-Object { $_.import_method -eq "UAssetImportTask" -and $_.import_kind -eq $ExpectedImportKind } | Select-Object -First 1)
    if ($Group.Count -le 0) {
        throw "FBX import settings report did not include the expected UAssetImportTask group: $ReportPath kind=$ExpectedImportKind"
    }

    $Requested = $Group[0].import_settings
    $Effective = $Group[0].effective_import_settings
    if (-not $Requested -or -not $Effective) {
        throw "FBX import settings report did not preserve requested and effective settings: $ReportPath"
    }
    if ($Effective.status -ne "applied" -or $Effective.format -ne "fbx" -or $Effective.task_options_class -ne "FbxImportUI") {
        throw "FBX effective settings did not record UFbxImportUI application: $ReportPath status=$($Effective.status) format=$($Effective.format) class=$($Effective.task_options_class)"
    }
    if ($Effective.mesh_type_to_import -ne "static_mesh") {
        throw "FBX effective settings did not force static mesh import: $ReportPath mesh_type=$($Effective.mesh_type_to_import)"
    }

    $ExpectedBoolSettings = @{
        fbx_combine_meshes = $false
        fbx_generate_lightmap_uvs = $true
        fbx_auto_generate_collision = $true
        fbx_one_convex_hull_per_ucx = $false
        fbx_import_materials = $true
        fbx_import_textures = $true
    }
    foreach ($Key in $ExpectedBoolSettings.Keys) {
        $Expected = [bool]$ExpectedBoolSettings[$Key]
        if ([bool]$Requested.$Key -ne $Expected) {
            throw "FBX requested setting mismatch: $ReportPath $Key requested=$($Requested.$Key) expected=$Expected"
        }
        if ([bool]$Effective.$Key -ne $Expected) {
            throw "FBX effective setting mismatch: $ReportPath $Key effective=$($Effective.$Key) expected=$Expected"
        }
        $RequestedFlag = "${Key}_requested"
        if ([bool]$Effective.$RequestedFlag -ne $true) {
            throw "FBX effective settings did not mark $Key as explicitly requested: $ReportPath"
        }
    }
}

function Assert-ImportReportFailedWithIssue {
    param(
        [string]$ReportPath,
        [string]$ExpectedIssueCode
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "failed") {
        throw "Import report should have failed: $ReportPath status=$($Report.status)"
    }
    $Issue = @($Report.issues | Where-Object { $_.code -eq $ExpectedIssueCode }) | Select-Object -First 1
    if (-not $Issue) {
        $Codes = @($Report.issues | ForEach-Object { $_.code }) -join ","
        throw "Import report missing expected issue '$ExpectedIssueCode': $ReportPath codes=$Codes"
    }
    if ([int]$Report.imported_asset_count -ne 0) {
        throw "Failed import report should not include imported assets: $ReportPath imported=$($Report.imported_asset_count)"
    }
    $ImportedGroups = @($Report.imports | Where-Object { $_.status -eq "imported" })
    if ($ImportedGroups.Count -ne 0) {
        throw "Failed import report should not contain imported groups: $ReportPath imported_groups=$($ImportedGroups.Count)"
    }
}

function Assert-ValidationReportFailedWithIssue {
    param(
        [string]$ReportPath,
        [string]$ExpectedIssueCode
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "failed") {
        throw "Validation report should have failed: $ReportPath status=$($Report.status)"
    }
    if ([bool]$Report.unknown_is_pass) {
        throw "Validation report should fail closed with unknown_is_pass=false: $ReportPath"
    }

    $IssueCodes = @($Report.assets | ForEach-Object { @($_.issues) } | ForEach-Object { $_.code })
    if ($IssueCodes -notcontains $ExpectedIssueCode) {
        throw "Validation report missing expected issue '$ExpectedIssueCode': $ReportPath codes=$($IssueCodes -join ',')"
    }
}

function Assert-ValidationReportPassed {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "passed" -or [bool]$Report.unknown_is_pass) {
        throw "Validation report did not pass with unknown_is_pass=false: $ReportPath status=$($Report.status) unknown_is_pass=$($Report.unknown_is_pass)"
    }
    if ([int]$Report.error_count -ne 0) {
        throw "Validation report has errors: $ReportPath errors=$($Report.error_count)"
    }
}

function Get-ImportedAssetPackageByDomain {
    param(
        [string]$ReportPath,
        [string]$Domain
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.imports | ForEach-Object { @($_.imported_assets) } | Where-Object { $_.domain -eq $Domain -and $_.package }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Import report has no imported asset package for domain '$Domain': $ReportPath"
    }

    return [string]$Asset.package
}

function Assert-PlanProvenanceGatePassed {
    param(
        [string]$PacketPath,
        [string]$ExpectedPackage
    )

    $Packet = Get-Content $PacketPath -Raw | ConvertFrom-Json
    $Plan = $Packet.plan
    if (-not $Plan) {
        throw "Packet has no plan: $PacketPath"
    }
    if ($Plan.status -ne "ready_for_approval" -or -not [bool]$Plan.ready) {
        throw "Plan is not ready for approval: $PacketPath status=$($Plan.status) ready=$($Plan.ready)"
    }
    if (-not $Plan.provenance_gate -or $Plan.provenance_gate.status -ne "passed") {
        throw "Plan provenance gate did not pass: $PacketPath status=$($Plan.provenance_gate.status)"
    }
    if ([int]$Plan.provenance_gate.checked_package_count -lt 1 -or [int]$Plan.provenance_gate.imported_package_count -lt 1) {
        throw "Plan provenance gate did not check imported packages: $PacketPath checked=$($Plan.provenance_gate.checked_package_count) imported=$($Plan.provenance_gate.imported_package_count)"
    }
    if ([int]$Plan.provenance_gate.blocking_issue_count -ne 0) {
        throw "Plan provenance gate has blocking issues: $PacketPath blocking=$($Plan.provenance_gate.blocking_issue_count)"
    }

    $PackageFile = @($Plan.package_files | Where-Object { $_.package -eq $ExpectedPackage }) | Select-Object -First 1
    if (-not $PackageFile) {
        throw "Plan package files do not include expected package '$ExpectedPackage': $PacketPath"
    }
    if (-not [bool]$PackageFile.requires_external_provenance) {
        throw "Imported package was not marked as requiring external provenance: $PacketPath package=$ExpectedPackage"
    }
    if (-not $PackageFile.import_provenance -or $PackageFile.import_provenance.recordType -ne "imported_asset_provenance") {
        throw "Plan package file lacks imported asset provenance: $PacketPath package=$ExpectedPackage"
    }
    if (-not $PackageFile.import_provenance.quarantineMetadata -or -not [bool]$PackageFile.import_provenance.quarantineMetadata.sourceKnown -or -not [bool]$PackageFile.import_provenance.quarantineMetadata.licenseKnown) {
        throw "Plan provenance lacks known source/license metadata: $PacketPath package=$ExpectedPackage"
    }
    if (-not $PackageFile.provenance_record_path -or -not (Test-Path $PackageFile.provenance_record_path)) {
        throw "Plan provenance record path is missing on disk: $PacketPath path=$($PackageFile.provenance_record_path)"
    }

    $HostEvidence = @($Packet.hostEvidence.files | Where-Object { $_.package -eq $ExpectedPackage }) | Select-Object -First 1
    if (-not $HostEvidence -or -not [bool]$HostEvidence.requiresExternalProvenance -or -not [bool]$HostEvidence.provenanceRecordExists -or -not $HostEvidence.provenanceRecordSha256) {
        throw "Packet host evidence did not bind the provenance record: $PacketPath package=$ExpectedPackage"
    }

    return $PackageFile.provenance_record_path
}

function Assert-PlanProvenanceGateFailed {
    param(
        [string]$PacketPath,
        [string]$ExpectedIssueCode
    )

    $Packet = Get-Content $PacketPath -Raw | ConvertFrom-Json
    $Plan = $Packet.plan
    if (-not $Plan) {
        throw "Packet has no plan: $PacketPath"
    }
    if ($Plan.status -ne "blocked" -or [bool]$Plan.ready) {
        throw "Plan was not blocked as expected: $PacketPath status=$($Plan.status) ready=$($Plan.ready)"
    }
    if (-not $Plan.provenance_gate -or $Plan.provenance_gate.status -ne "failed") {
        throw "Plan provenance gate did not fail as expected: $PacketPath status=$($Plan.provenance_gate.status)"
    }
    $IssueCodes = @($Plan.provenance_gate.issues | ForEach-Object { $_.code })
    if ($IssueCodes -notcontains $ExpectedIssueCode) {
        throw "Plan provenance gate missing issue $ExpectedIssueCode in $PacketPath; issues=$($IssueCodes -join ',')"
    }
}

function Assert-QuarantineBlockedMetadata {
    param(
        [string]$MetadataPath,
        [string]$ExpectedExtension,
        [string]$ExpectedRiskCode
    )

    $Metadata = Get-Content $MetadataPath -Raw | ConvertFrom-Json
    if ($Metadata.schemaVersion -ne "1.1.0") {
        throw "Blocked quarantine metadata schema is not current: $MetadataPath"
    }
    if ($Metadata.extension -ne $ExpectedExtension) {
        throw "Blocked quarantine metadata extension mismatch: $MetadataPath extension=$($Metadata.extension)"
    }
    if ([bool]$Metadata.importEligible) {
        throw "Blocked quarantine metadata should not be import eligible: $MetadataPath"
    }
    if ($Metadata.riskSeverity -ne "blocked") {
        throw "Blocked quarantine metadata should report blocked risk: $MetadataPath risk=$($Metadata.riskSeverity)"
    }
    $RiskCodes = @($Metadata.riskFindings | ForEach-Object { $_.code })
    if ($RiskCodes -notcontains $ExpectedRiskCode) {
        throw "Blocked quarantine metadata missing risk code $ExpectedRiskCode in $MetadataPath"
    }
}

function Assert-ImportPreflightBlockedReport {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.mode -ne "import_assets_preflight" -or $Report.status -ne "failed") {
        throw "Import preflight report did not fail as expected: $ReportPath"
    }
    if ($Report.errorCount -lt 1) {
        throw "Import preflight report has no errors: $ReportPath"
    }
    if (-not $Report.quarantineMetadata -or [bool]$Report.quarantineMetadata.importEligible) {
        throw "Import preflight report did not include blocked quarantine metadata: $ReportPath"
    }
}

function Assert-ObservationReport {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedKinds
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "observation_bundle_ready") {
        throw "Observation report is not ready: $ReportPath status=$($Report.status)"
    }
    if ($Report.validation.status -ne "passed") {
        throw "Observation validation did not pass: $ReportPath validation=$($Report.validation.status)"
    }
    if ([bool]$Report.validation.unknown_is_pass) {
        throw "Observation validation allowed unknown pass: $ReportPath"
    }
    if ([int]$Report.visual_failed_count -ne 0) {
        throw "Observation report has failed visuals: $ReportPath failed=$($Report.visual_failed_count)"
    }
    if (@("rendered", "rendered_with_warnings") -notcontains [string]$Report.visual_status) {
        throw "Observation visual_status is not rendered: $ReportPath visual_status=$($Report.visual_status)"
    }
    if ([int]$Report.visual_rendered_count -le 0) {
        throw "Observation rendered no visual outputs: $ReportPath"
    }

    foreach ($Kind in $ExpectedKinds) {
        $Matches = @($Report.visual_images | Where-Object { $_.kind -eq $Kind -and @("rendered", "rendered_with_warnings") -contains [string]$_.status })
        if ($Matches.Count -le 0) {
            throw "Observation report missing rendered visual kind '$Kind': $ReportPath"
        }
    }

    foreach ($Image in @($Report.visual_images | Where-Object { @("rendered", "rendered_with_warnings") -contains [string]$_.status })) {
        if (-not $Image.path -or -not (Test-Path $Image.path)) {
            throw "Rendered visual path is missing on disk: $ReportPath path=$($Image.path)"
        }
    }
}

function Assert-WidgetControllerNavigationValidation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "passed") {
        throw "Widget validation did not pass: $ReportPath status=$($Report.status)"
    }
    if ([bool]$Report.unknown_is_pass) {
        throw "Widget validation allowed unknown pass: $ReportPath"
    }

    $Asset = @($Report.assets | Where-Object { $_.domain -eq "widgets_ui" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Widget validation report has no widgets_ui asset: $ReportPath"
    }
    $Navigation = $Asset.domain_report.controller_navigation
    if (-not $Navigation -or $Navigation.status -ne "checked") {
        throw "Widget controller navigation was not cleanly checked: $ReportPath status=$($Navigation.status)"
    }
    if ([int]$Navigation.focusable_widget_count -lt 2) {
        throw "Widget smoke expected at least two focusable widgets: $ReportPath count=$($Navigation.focusable_widget_count)"
    }
    if ([int]$Navigation.explicit_rule_count -lt 4) {
        throw "Widget smoke expected at least four explicit navigation rules: $ReportPath count=$($Navigation.explicit_rule_count)"
    }
    if ([int]$Navigation.focusable_with_explicit_navigation_count -lt 2) {
        throw "Widget smoke expected at least two focusable widgets with explicit navigation: $ReportPath count=$($Navigation.focusable_with_explicit_navigation_count)"
    }
    if ([int]$Navigation.focusable_without_explicit_navigation_count -ne 0) {
        throw "Widget smoke had focusable widgets without explicit navigation: $ReportPath count=$($Navigation.focusable_without_explicit_navigation_count)"
    }
}

function Assert-WidgetMenuAnimationValidation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "passed") {
        throw "Widget animation validation did not pass: $ReportPath status=$($Report.status)"
    }
    if ([bool]$Report.unknown_is_pass) {
        throw "Widget animation validation allowed unknown pass: $ReportPath"
    }

    $Asset = @($Report.assets | Where-Object { $_.domain -eq "widgets_ui" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Widget animation validation report has no widgets_ui asset: $ReportPath"
    }
    $Animations = $Asset.domain_report.menu_animations
    if (-not $Animations -or $Animations.status -ne "checked") {
        throw "Widget menu animation was not cleanly checked: $ReportPath status=$($Animations.status) reason=$($Animations.reason)"
    }
    if ([int]$Animations.animation_count -lt 1) {
        throw "Widget menu animation validation expected at least one animation: $ReportPath count=$($Animations.animation_count)"
    }
    if ([int]$Animations.render_opacity_track_count -lt 1) {
        throw "Widget menu animation validation expected a RenderOpacity track: $ReportPath count=$($Animations.render_opacity_track_count)"
    }
    if ([int]$Animations.float_key_count -lt 3) {
        throw "Widget menu animation validation expected at least three keyed float values: $ReportPath count=$($Animations.float_key_count)"
    }
    if ([int]$Animations.failed_animation_count -ne 0) {
        throw "Widget menu animation validation reported failed animations: $ReportPath failed=$($Animations.failed_animation_count)"
    }
}

function Assert-WidgetRuntimeNavigationObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets | Where-Object { $_.domain -eq "widgets_ui" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Widget live observation did not validate a widgets_ui asset: $ReportPath"
    }

    $Navigation = $Asset.domain_report.runtime_navigation
    if (-not $Navigation) {
        throw "Widget live observation did not include runtime navigation traversal evidence: $ReportPath"
    }
    if ($Navigation.status -ne "checked") {
        throw "Widget runtime navigation traversal was not checked: $ReportPath status=$($Navigation.status) reason=$($Navigation.reason)"
    }
    if ($Navigation.runtime -ne "live_unreal_editor_cpp_bridge") {
        throw "Widget runtime navigation used an unexpected runtime: $ReportPath runtime=$($Navigation.runtime)"
    }
    if ($Navigation.method -ne "slate_virtual_window_controller_navigation") {
        throw "Widget runtime navigation used an unexpected method: $ReportPath method=$($Navigation.method)"
    }
    if (-not [bool]$Navigation.registered_virtual_window) {
        throw "Widget runtime navigation did not register a Slate virtual window: $ReportPath"
    }
    if ([int]$Navigation.attempted_transition_count -lt 4) {
        throw "Widget runtime navigation attempted too few transitions: $ReportPath attempted=$($Navigation.attempted_transition_count)"
    }
    if ([int]$Navigation.failed_transition_count -ne 0) {
        throw "Widget runtime navigation reported failed transitions: $ReportPath failed=$($Navigation.failed_transition_count)"
    }
    if ([int]$Navigation.checked_transition_count -ne [int]$Navigation.attempted_transition_count) {
        throw "Widget runtime navigation checked count did not match attempted count: $ReportPath checked=$($Navigation.checked_transition_count) attempted=$($Navigation.attempted_transition_count)"
    }

    $InputNavigation = $Navigation.input_event_navigation
    if (-not $InputNavigation) {
        throw "Widget live observation did not include raw gamepad key-event navigation evidence: $ReportPath"
    }
    if ($InputNavigation.status -ne "checked") {
        throw "Widget raw gamepad key-event navigation was not checked: $ReportPath status=$($InputNavigation.status) reason=$($InputNavigation.reason)"
    }
    if ($InputNavigation.method -ne "slate_gamepad_key_event_navigation") {
        throw "Widget raw gamepad key-event navigation used an unexpected method: $ReportPath method=$($InputNavigation.method)"
    }
    if ([bool]$InputNavigation.physical_device_polled) {
        throw "Widget raw gamepad key-event probe unexpectedly claimed physical controller polling: $ReportPath"
    }
    if ([int]$InputNavigation.attempted_transition_count -lt 2) {
        throw "Widget raw gamepad key-event navigation attempted too few directional transitions: $ReportPath attempted=$($InputNavigation.attempted_transition_count)"
    }
    if ([int]$InputNavigation.failed_transition_count -ne 0) {
        throw "Widget raw gamepad key-event navigation reported failed transitions: $ReportPath failed=$($InputNavigation.failed_transition_count)"
    }
    if ([int]$InputNavigation.checked_transition_count -ne [int]$InputNavigation.attempted_transition_count) {
        throw "Widget raw gamepad key-event checked count did not match attempted count: $ReportPath checked=$($InputNavigation.checked_transition_count) attempted=$($InputNavigation.attempted_transition_count)"
    }

    $GameplayInput = $Asset.domain_report.gameplay_viewport_input
    if (-not $GameplayInput) {
        throw "Widget live observation did not include the PIE gameplay viewport input quarantine report: $ReportPath"
    }
    if ($GameplayInput.method -ne "pie_game_viewport_gamepad_key_event_navigation") {
        throw "Widget PIE gameplay viewport input used an unexpected method: $ReportPath method=$($GameplayInput.method)"
    }
    if ($GameplayInput.status -ne "quarantined") {
        throw "Widget PIE gameplay viewport input must remain quarantined in the default smoke gate: $ReportPath status=$($GameplayInput.status) reason=$($GameplayInput.reason)"
    }
    if ([bool]$GameplayInput.custom_pie_window_registered -or [bool]$GameplayInput.pie_requested -or [bool]$GameplayInput.pie_play_world_started -or [bool]$GameplayInput.widget_added_to_player_screen) {
        throw "Widget PIE gameplay viewport input quarantine report indicates the unsafe PIE path ran: $ReportPath"
    }
    if (-not $GameplayInput.reason -or -not $GameplayInput.crash_evidence) {
        throw "Widget PIE gameplay viewport input quarantine report lacks reason or crash evidence: $ReportPath"
    }
    if ([bool]$GameplayInput.physical_device_polled) {
        throw "Widget PIE gameplay viewport quarantine unexpectedly claimed physical controller polling: $ReportPath"
    }

    foreach ($Attempt in @($Navigation.attempts)) {
        if ($Attempt.status -ne "checked") {
            throw "Widget runtime navigation attempt did not pass: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) status=$($Attempt.status) reason=$($Attempt.reason)"
        }
        if ($Attempt.navigation_genesis -ne "controller") {
            throw "Widget runtime navigation attempt was not controller-origin: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) genesis=$($Attempt.navigation_genesis)"
        }
        if (-not [bool]$Attempt.source_path_found -or -not [bool]$Attempt.target_path_found) {
            throw "Widget runtime navigation attempt lacked a Slate focus path: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction)"
        }
        if (-not [bool]$Attempt.source_focus_ready -or -not [bool]$Attempt.focus_before_is_source) {
            throw "Widget runtime navigation attempt could not focus source: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction)"
        }
        if (-not [bool]$Attempt.focus_reached_expected) {
            throw "Widget runtime navigation attempt did not reach expected target: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) focus_after=$($Attempt.focus_after) expected=$($Attempt.expected_focus_after)"
        }
        if ($Attempt.input_event_status -eq "checked") {
            if ($Attempt.input_event_origin -ne "gamepad_dpad_synthesized_fkeyevent") {
                throw "Widget raw input attempt did not use synthesized gamepad D-pad key event: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) origin=$($Attempt.input_event_origin)"
            }
            if ([bool]$Attempt.input_event_physical_device_polled) {
                throw "Widget raw input attempt unexpectedly claimed physical controller polling: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction)"
            }
            if (-not [bool]$Attempt.input_event_direction_matches_rule) {
                throw "Widget raw input attempt key did not map to the expected navigation direction: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) key=$($Attempt.input_event_key) mapped=$($Attempt.input_event_navigation_direction)"
            }
            if (-not [bool]$Attempt.input_event_key_down_handled) {
                throw "Widget raw input attempt key down was not handled: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) key=$($Attempt.input_event_key)"
            }
            if (-not [bool]$Attempt.input_event_focus_reached_expected) {
                throw "Widget raw input attempt did not reach expected target: $ReportPath source=$($Attempt.source_widget) direction=$($Attempt.direction) focus_after=$($Attempt.input_event_focus_after) expected=$($Attempt.input_event_expected_focus_after)"
            }
        }
    }
}

function Assert-WidgetAnimatedStateObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets | Where-Object { $_.domain -eq "widgets_ui" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Widget animated-state observation did not validate a widgets_ui asset: $ReportPath"
    }

    $Animations = $Asset.domain_report.menu_animations
    if (-not $Animations -or $Animations.status -ne "checked") {
        throw "Widget animated-state observation validation did not include checked menu animations: $ReportPath status=$($Animations.status)"
    }

    $AnimationState = $Asset.domain_report.animation_state
    if (-not $AnimationState) {
        throw "Widget animated-state observation did not include animation_state evidence: $ReportPath"
    }
    if ($AnimationState.status -ne "checked") {
        throw "Widget animated-state observation was not checked: $ReportPath status=$($AnimationState.status) reason=$($AnimationState.reason)"
    }
    if ($AnimationState.runtime -ne "live_unreal_editor_cpp_bridge") {
        throw "Widget animated-state observation used an unexpected runtime: $ReportPath runtime=$($AnimationState.runtime)"
    }
    if ($AnimationState.method -ne "umg_widget_animation_render_opacity_time_sampling") {
        throw "Widget animated-state observation used an unexpected method: $ReportPath method=$($AnimationState.method)"
    }
    if ([int]$AnimationState.rendered_state_count -ne 3) {
        throw "Widget animated-state observation did not render three sampled states: $ReportPath rendered=$($AnimationState.rendered_state_count)"
    }
    if (-not [bool]$AnimationState.opacity_changed_at_mid) {
        throw "Widget animated-state observation did not detect the mid-state opacity change: $ReportPath start=$($AnimationState.start_render_opacity) mid=$($AnimationState.mid_render_opacity) end=$($AnimationState.end_render_opacity)"
    }

    $StateRenders = @($Report.visual_images | Where-Object { $_.kind -eq "widget_animation_state_render" -and $_.status -eq "rendered" })
    if ($StateRenders.Count -lt 3) {
        throw "Widget animated-state observation missing rendered state images: $ReportPath count=$($StateRenders.Count)"
    }
    foreach ($Image in $StateRenders) {
        if (-not $Image.path -or -not (Test-Path $Image.path)) {
            throw "Widget animated-state rendered image path is missing on disk: $ReportPath path=$($Image.path)"
        }
        if (-not $Image.bound_widget) {
            throw "Widget animated-state rendered image does not identify a bound widget: $ReportPath path=$($Image.path)"
        }
    }
}

function Assert-ControlRigGoldenPoseObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets | Where-Object { $_.domain -eq "control_rig" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Control Rig observation did not validate a control_rig asset: $ReportPath"
    }

    $PoseTests = $Asset.domain_report.pose_tests
    if (-not $PoseTests -or $PoseTests.status -ne "checked") {
        throw "Control Rig runtime pose tests did not pass: $ReportPath status=$($PoseTests.status)"
    }
    if (-not [bool]$PoseTests.forward_solve_event_evaluated) {
        throw "Control Rig forward-solve event was not evaluated: $ReportPath"
    }
    if ([int]$PoseTests.invalid_transform_count -ne 0) {
        throw "Control Rig runtime pose tests reported invalid transforms: $ReportPath invalid=$($PoseTests.invalid_transform_count)"
    }

    $GoldenPose = $PoseTests.golden_pose
    if (-not $GoldenPose -or $GoldenPose.status -ne "checked") {
        throw "Control Rig no-op golden-pose comparison was not checked: $ReportPath status=$($GoldenPose.status) reason=$($GoldenPose.reason)"
    }
    if ([int]$GoldenPose.compared_bone_count -le 0) {
        throw "Control Rig golden-pose comparison compared no bones: $ReportPath"
    }
    if ([int]$GoldenPose.missing_expected_bone_count -ne 0 -or [int]$GoldenPose.mismatched_bone_count -ne 0) {
        throw "Control Rig golden-pose mismatch: $ReportPath missing=$($GoldenPose.missing_expected_bone_count) mismatched=$($GoldenPose.mismatched_bone_count)"
    }
    if ([double]$GoldenPose.max_translation_delta_cm -gt [double]$GoldenPose.translation_tolerance_cm) {
        throw "Control Rig golden-pose translation delta exceeds tolerance: $ReportPath delta=$($GoldenPose.max_translation_delta_cm) tolerance=$($GoldenPose.translation_tolerance_cm)"
    }
    if ([double]$GoldenPose.max_rotation_delta_degrees -gt [double]$GoldenPose.rotation_tolerance_degrees) {
        throw "Control Rig golden-pose rotation delta exceeds tolerance: $ReportPath delta=$($GoldenPose.max_rotation_delta_degrees) tolerance=$($GoldenPose.rotation_tolerance_degrees)"
    }
    if ([double]$GoldenPose.max_scale_delta -gt [double]$GoldenPose.scale_tolerance) {
        throw "Control Rig golden-pose scale delta exceeds tolerance: $ReportPath delta=$($GoldenPose.max_scale_delta) tolerance=$($GoldenPose.scale_tolerance)"
    }
}

function Assert-ControlRigModularSourceValidation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Validation = if ($Report.validation) { $Report.validation } else { $Report }
    if ($Validation.status -ne "passed") {
        throw "Control Rig modular validation did not pass: $ReportPath status=$($Validation.status)"
    }
    if ([bool]$Validation.unknown_is_pass) {
        throw "Control Rig modular validation allowed unknown pass: $ReportPath"
    }

    $Asset = @($Validation.assets | Where-Object { $_.domain -eq "control_rig" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Control Rig modular validation did not inspect a control_rig asset: $ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Control Rig modular domain report was not extracted: $ReportPath"
    }
    if ($Domain.compile_status -ne "passed" -or $Domain.blueprint_status -ne "up_to_date") {
        throw "Control Rig modular asset did not compile cleanly: $ReportPath compile=$($Domain.compile_status) blueprint=$($Domain.blueprint_status)"
    }
    if (-not [bool]$Domain.generated_class_is_modular_rig) {
        throw "Control Rig modular asset did not report a generated UModularRig class: $ReportPath parent=$($Domain.parent_class) generated=$($Domain.generated_class)"
    }

    $Hierarchy = $Domain.hierarchy
    if (-not $Hierarchy -or $Hierarchy.status -ne "checked") {
        throw "Control Rig modular hierarchy was not checked: $ReportPath status=$($Hierarchy.status)"
    }
    if ([int]$Hierarchy.bones.count -le 0) {
        throw "Control Rig modular hierarchy did not import source bones: $ReportPath"
    }
    if ([int]$Hierarchy.connectors.count -lt 1) {
        throw "Control Rig modular hierarchy did not expose a modular connector: $ReportPath"
    }
    if ([int]$Hierarchy.roots.count -lt 2) {
        throw "Control Rig modular hierarchy did not include both connector and source skeleton roots: $ReportPath roots=$($Hierarchy.roots.count)"
    }
    if (-not $Hierarchy.preview_skeletal_mesh -or -not $Hierarchy.resolved_preview_mesh) {
        throw "Control Rig modular hierarchy did not retain the source preview skeletal mesh: $ReportPath preview=$($Hierarchy.preview_skeletal_mesh) resolved=$($Hierarchy.resolved_preview_mesh)"
    }

    $PoseTests = $Domain.pose_tests
    if (-not $PoseTests -or $PoseTests.status -ne "checked") {
        throw "Control Rig modular runtime pose tests did not pass: $ReportPath status=$($PoseTests.status)"
    }
    if (-not [bool]$PoseTests.generated_class_is_control_rig -or -not [bool]$PoseTests.generated_class_is_modular_rig) {
        throw "Control Rig modular runtime class flags are wrong: $ReportPath control_rig=$($PoseTests.generated_class_is_control_rig) modular=$($PoseTests.generated_class_is_modular_rig)"
    }
    if (-not [bool]$PoseTests.preview_mesh_initial_transforms_applied -or -not [bool]$PoseTests.construction_event_evaluated -or -not [bool]$PoseTests.forward_solve_event_evaluated) {
        throw "Control Rig modular runtime did not initialize/evaluate required events: $ReportPath preview=$($PoseTests.preview_mesh_initial_transforms_applied) construction=$($PoseTests.construction_event_evaluated) forward=$($PoseTests.forward_solve_event_evaluated)"
    }
    if ([int]$PoseTests.runtime_bone_count -lt [int]$Hierarchy.bones.count -or [int]$PoseTests.sampled_transform_count -le 0 -or [int]$PoseTests.invalid_transform_count -ne 0) {
        throw "Control Rig modular runtime transform evidence is invalid: $ReportPath runtime_bones=$($PoseTests.runtime_bone_count) hierarchy_bones=$($Hierarchy.bones.count) samples=$($PoseTests.sampled_transform_count) invalid=$($PoseTests.invalid_transform_count)"
    }

    $GoldenPose = $PoseTests.golden_pose
    if (-not $GoldenPose -or $GoldenPose.status -ne "checked" -or $GoldenPose.method -ne "no_op_forward_solve_vs_preview_mesh_reference_pose") {
        throw "Control Rig modular no-op golden-pose comparison was not checked: $ReportPath status=$($GoldenPose.status) method=$($GoldenPose.method) reason=$($GoldenPose.reason)"
    }
    if ([int]$GoldenPose.compared_bone_count -lt [int]$Hierarchy.bones.count -or [int]$GoldenPose.missing_expected_bone_count -ne 0 -or [int]$GoldenPose.mismatched_bone_count -ne 0) {
        throw "Control Rig modular golden-pose mismatch: $ReportPath compared=$($GoldenPose.compared_bone_count) missing=$($GoldenPose.missing_expected_bone_count) mismatched=$($GoldenPose.mismatched_bone_count)"
    }
}

function Assert-JsonVector3Close {
    param(
        [object]$Actual,
        [double[]]$Expected,
        [double]$Tolerance,
        [string]$Context
    )

    $ActualArray = @($Actual)
    if ($ActualArray.Count -ne 3 -or $Expected.Count -ne 3) {
        throw "$Context did not contain three components: actual=$($ActualArray.Count) expected=$($Expected.Count)"
    }
    for ($Index = 0; $Index -lt 3; $Index++) {
        $Delta = [math]::Abs(([double]$ActualArray[$Index]) - ([double]$Expected[$Index]))
        if ($Delta -gt $Tolerance) {
            throw "$Context component $Index mismatch: expected=$($Expected[$Index]) actual=$($ActualArray[$Index]) delta=$Delta tolerance=$Tolerance"
        }
    }
}

function Assert-ControlRigControlFixtureValidation {
    param(
        [string]$ReportPath,
        [string]$ExpectedTargetBone,
        [string]$ExpectedShapeName = "Default",
        [double[]]$ExpectedShapeTranslation = @(0.0, 0.0, 0.0),
        [double[]]$ExpectedShapeScale = @(1.0, 1.0, 1.0)
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Validation = if ($Report.validation) { $Report.validation } else { $Report }
    if ($Validation.status -ne "passed") {
        throw "Control Rig control fixture validation did not pass: $ReportPath status=$($Validation.status)"
    }
    if ([bool]$Validation.unknown_is_pass) {
        throw "Control Rig control fixture validation allowed unknown pass: $ReportPath"
    }

    $Asset = @($Validation.assets | Where-Object { $_.domain -eq "control_rig" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Control Rig control fixture validation did not inspect a control_rig asset: $ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Control Rig control fixture domain report was not extracted: $ReportPath"
    }
    if ($Domain.compile_status -ne "passed" -or $Domain.blueprint_status -ne "up_to_date") {
        throw "Control Rig control fixture asset did not compile cleanly: $ReportPath compile=$($Domain.compile_status) blueprint=$($Domain.blueprint_status)"
    }
    if ([bool]$Domain.generated_class_is_modular_rig) {
        throw "Control Rig control fixture unexpectedly authored a modular rig: $ReportPath"
    }

    $Hierarchy = $Domain.hierarchy
    if (-not $Hierarchy -or $Hierarchy.status -ne "checked") {
        throw "Control Rig control fixture hierarchy was not checked: $ReportPath status=$($Hierarchy.status)"
    }
    if ([int]$Hierarchy.bones.count -le 0) {
        throw "Control Rig control fixture hierarchy did not import source bones: $ReportPath"
    }
    if ([int]$Hierarchy.controls.count -lt 1) {
        throw "Control Rig control fixture hierarchy did not persist authored controls: $ReportPath"
    }

    $PoseTests = $Domain.pose_tests
    if (-not $PoseTests -or $PoseTests.status -ne "checked") {
        throw "Control Rig control fixture runtime pose tests did not pass: $ReportPath status=$($PoseTests.status)"
    }
    if ([int]$PoseTests.runtime_control_count -lt 1) {
        throw "Control Rig control fixture runtime hierarchy had no controls: $ReportPath"
    }
    if ([int]$PoseTests.invalid_transform_count -ne 0 -or -not [bool]$PoseTests.forward_solve_event_evaluated) {
        throw "Control Rig control fixture runtime transform evidence is invalid: $ReportPath invalid=$($PoseTests.invalid_transform_count) forward=$($PoseTests.forward_solve_event_evaluated)"
    }

    $Fixture = $PoseTests.control_fixture
    if (-not $Fixture -or -not [bool]$Fixture.present -or -not [bool]$Fixture.valid) {
        throw "Control Rig control fixture metadata was missing or invalid: $ReportPath present=$($Fixture.present) valid=$($Fixture.valid) reason=$($Fixture.invalid_reason)"
    }
    if ([string]$Fixture.fixture -ne "source_fk_control") {
        throw "Control Rig control fixture used unexpected fixture type: $ReportPath fixture=$($Fixture.fixture)"
    }
    if ([string]$Fixture.target_bone -ne $ExpectedTargetBone) {
        throw "Control Rig control fixture target bone mismatch: $ReportPath expected=$ExpectedTargetBone actual=$($Fixture.target_bone)"
    }
    if ([string]$Fixture.control_type -ne "EulerTransform" -or [string]$Fixture.runtime_control_type -ne "EulerTransform") {
        throw "Control Rig control fixture control type mismatch: $ReportPath authored=$($Fixture.control_type) runtime=$($Fixture.runtime_control_type)"
    }
    if (-not [bool]$Fixture.shape_visible -or -not [bool]$Fixture.runtime_shape_visible -or -not $Fixture.shape_name -or -not $Fixture.runtime_shape_name) {
        throw "Control Rig control fixture did not persist a visible control shape: $ReportPath shape=$($Fixture.shape_name) runtime=$($Fixture.runtime_shape_name) visible=$($Fixture.shape_visible)/$($Fixture.runtime_shape_visible)"
    }
    if ([string]$Fixture.shape_name -ne $ExpectedShapeName -or [string]$Fixture.runtime_shape_name -ne $ExpectedShapeName -or -not [bool]$Fixture.runtime_shape_name_matches) {
        throw "Control Rig control fixture shape name mismatch: $ReportPath expected=$ExpectedShapeName shape=$($Fixture.shape_name) runtime=$($Fixture.runtime_shape_name) matches=$($Fixture.runtime_shape_name_matches)"
    }
    if (-not [bool]$Fixture.shape_resolved) {
        throw "Control Rig control fixture shape was not resolved from real shape libraries: $ReportPath status=$($Fixture.shape_resolve_status)"
    }
    if (-not [bool]$Fixture.shape_transform_present -or -not $Fixture.shape_transform -or -not [bool]$Fixture.shape_transform.is_valid) {
        throw "Control Rig control fixture shape transform metadata is missing or invalid: $ReportPath present=$($Fixture.shape_transform_present)"
    }
    Assert-JsonVector3Close $Fixture.shape_transform.translation $ExpectedShapeTranslation 0.001 "Control Rig control fixture authored shape translation $ReportPath"
    Assert-JsonVector3Close $Fixture.shape_transform.scale $ExpectedShapeScale 0.001 "Control Rig control fixture authored shape scale $ReportPath"
    if (-not [bool]$Fixture.runtime_initial_local_shape_valid -or -not [bool]$Fixture.runtime_current_local_shape_valid) {
        throw "Control Rig control fixture runtime local shape transforms were invalid: $ReportPath initial=$($Fixture.runtime_initial_local_shape_valid) current=$($Fixture.runtime_current_local_shape_valid)"
    }
    if (-not [bool]$Fixture.runtime_initial_local_shape_matches -or -not [bool]$Fixture.runtime_current_local_shape_matches) {
        throw "Control Rig control fixture runtime local shape transforms did not match metadata: $ReportPath initial=$($Fixture.runtime_initial_local_shape_matches) current=$($Fixture.runtime_current_local_shape_matches) initial_delta=$($Fixture.runtime_initial_local_shape_translation_delta_cm)/$($Fixture.runtime_initial_local_shape_rotation_delta_degrees)/$($Fixture.runtime_initial_local_shape_scale_delta) current_delta=$($Fixture.runtime_current_local_shape_translation_delta_cm)/$($Fixture.runtime_current_local_shape_rotation_delta_degrees)/$($Fixture.runtime_current_local_shape_scale_delta)"
    }
    Assert-JsonVector3Close $Fixture.runtime_initial_local_shape.translation $ExpectedShapeTranslation 0.001 "Control Rig control fixture runtime initial shape translation $ReportPath"
    Assert-JsonVector3Close $Fixture.runtime_initial_local_shape.scale $ExpectedShapeScale 0.001 "Control Rig control fixture runtime initial shape scale $ReportPath"
    if (-not [bool]$Fixture.runtime_control_found -or -not [bool]$Fixture.runtime_target_bone_found) {
        throw "Control Rig control fixture runtime hierarchy did not contain the expected control/target: $ReportPath control=$($Fixture.runtime_control_found) target=$($Fixture.runtime_target_bone_found)"
    }

    $ControlDetail = @($Hierarchy.controls.details | Where-Object { [string]$_.name -eq [string]$Fixture.control_name }) | Select-Object -First 1
    if (-not $ControlDetail) {
        throw "Control Rig control fixture hierarchy details did not include the authored control: $ReportPath control=$($Fixture.control_name)"
    }
    if ([string]$ControlDetail.animation_type -ne "AnimationControl" -or [string]$ControlDetail.control_type -ne "EulerTransform") {
        throw "Control Rig control fixture hierarchy detail has wrong settings: $ReportPath animation=$($ControlDetail.animation_type) type=$($ControlDetail.control_type)"
    }
    if (-not [bool]$ControlDetail.shape_visible -or -not [bool]$ControlDetail.is_visible -or -not $ControlDetail.shape_name) {
        throw "Control Rig control fixture hierarchy detail did not expose a visible shape: $ReportPath visible=$($ControlDetail.shape_visible) is_visible=$($ControlDetail.is_visible) shape=$($ControlDetail.shape_name)"
    }
    if ([string]$ControlDetail.shape_name -ne $ExpectedShapeName) {
        throw "Control Rig control fixture hierarchy detail shape name mismatch: $ReportPath expected=$ExpectedShapeName actual=$($ControlDetail.shape_name)"
    }
    if (-not $ControlDetail.initial_local_shape -or -not [bool]$ControlDetail.initial_local_shape.is_valid -or -not $ControlDetail.current_local_shape -or -not [bool]$ControlDetail.current_local_shape.is_valid) {
        throw "Control Rig control fixture hierarchy detail did not report valid local shape transforms: $ReportPath"
    }
    Assert-JsonVector3Close $ControlDetail.initial_local_shape.translation $ExpectedShapeTranslation 0.001 "Control Rig control fixture hierarchy initial local shape translation $ReportPath"
    Assert-JsonVector3Close $ControlDetail.initial_local_shape.scale $ExpectedShapeScale 0.001 "Control Rig control fixture hierarchy initial local shape scale $ReportPath"
    if (-not $ControlDetail.initial_global_offset -or -not [bool]$ControlDetail.initial_global_offset.is_valid) {
        throw "Control Rig control fixture did not report a valid initial global offset: $ReportPath"
    }

    if ($Report.visual_images) {
        $ImagesWithControls = @($Report.visual_images | Where-Object {
            @("control_rig_hierarchy_projection", "control_rig_runtime_pose_projection") -contains [string]$_.kind -and
            @("rendered", "rendered_with_warnings") -contains [string]$_.status -and
            [int]$_.control_count -gt 0
        })
        if ($ImagesWithControls.Count -lt 2) {
            throw "Control Rig control fixture observation did not render projections with controls: $ReportPath count=$($ImagesWithControls.Count)"
        }
    }
}

function Assert-ControlRigExpectedSolveValidation {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedTargetBones
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Validation = if ($Report.validation) { $Report.validation } else { $Report }
    if ($Validation.status -ne "passed") {
        throw "Control Rig expected-solve validation did not pass: $ReportPath status=$($Validation.status)"
    }
    if ([bool]$Validation.unknown_is_pass) {
        throw "Control Rig expected-solve validation allowed unknown pass: $ReportPath"
    }

    $Assets = @($Validation.assets | Where-Object { $_.domain -eq "control_rig" })
    if ($Assets.Count -lt $ExpectedTargetBones.Count) {
        throw "Control Rig expected-solve validation saw too few Control Rig assets: $ReportPath expected=$($ExpectedTargetBones.Count) actual=$($Assets.Count)"
    }

    foreach ($TargetBone in $ExpectedTargetBones) {
        $Asset = @($Assets | Where-Object {
            $_.domain_report -and
            $_.domain_report.pose_tests -and
            $_.domain_report.pose_tests.expected_solve -and
            [string]$_.domain_report.pose_tests.expected_solve.target_bone -eq $TargetBone
        }) | Select-Object -First 1
        if (-not $Asset) {
            throw "Control Rig expected-solve validation did not find target bone ${TargetBone}: $ReportPath"
        }

        $Domain = $Asset.domain_report
        if ($Domain.compile_status -ne "passed") {
            throw "Control Rig expected-solve asset did not compile: $ReportPath target=$TargetBone compile=$($Domain.compile_status)"
        }

        $RigVm = $Domain.rigvm_graph
        if (-not $RigVm -or $RigVm.status -ne "checked") {
            throw "Control Rig expected-solve report missing RigVM graph evidence: $ReportPath target=$TargetBone"
        }
        if (-not [bool]$RigVm.contains_begin_execution_unit -or -not [bool]$RigVm.contains_set_transform_unit) {
            throw "Control Rig expected-solve graph lacks BeginExecution/SetTransform units: $ReportPath target=$TargetBone begin=$($RigVm.contains_begin_execution_unit) set_transform=$($RigVm.contains_set_transform_unit)"
        }
        if ([int]$RigVm.model_count -lt 1 -or [int]$RigVm.node_count -lt 2) {
            throw "Control Rig expected-solve graph has too few models/nodes: $ReportPath target=$TargetBone models=$($RigVm.model_count) nodes=$($RigVm.node_count)"
        }

        $PoseTests = $Domain.pose_tests
        if (-not $PoseTests -or $PoseTests.status -ne "checked" -or -not [bool]$PoseTests.forward_solve_event_evaluated) {
            throw "Control Rig expected-solve pose tests did not evaluate forward solve: $ReportPath target=$TargetBone"
        }
        if ([int]$PoseTests.invalid_transform_count -ne 0) {
            throw "Control Rig expected-solve pose tests reported invalid transforms: $ReportPath target=$TargetBone invalid=$($PoseTests.invalid_transform_count)"
        }

        $ExpectedSolve = $PoseTests.expected_solve
        if (-not $ExpectedSolve -or -not [bool]$ExpectedSolve.valid -or $ExpectedSolve.mode -ne "expected_set_transform") {
            throw "Control Rig expected-solve metadata is invalid: $ReportPath target=$TargetBone mode=$($ExpectedSolve.mode) valid=$($ExpectedSolve.valid)"
        }

        $GoldenPose = $PoseTests.golden_pose
        if (-not $GoldenPose -or $GoldenPose.status -ne "checked") {
            throw "Control Rig expected-solve comparison was not checked: $ReportPath target=$TargetBone status=$($GoldenPose.status) reason=$($GoldenPose.reason)"
        }
        if ($GoldenPose.method -ne "authored_set_transform_forward_solve_vs_expected_global_transform") {
            throw "Control Rig expected-solve comparison used the wrong method: $ReportPath target=$TargetBone method=$($GoldenPose.method)"
        }
        if ([int]$GoldenPose.compared_bone_count -lt 1 -or [int]$GoldenPose.missing_expected_bone_count -ne 0 -or [int]$GoldenPose.mismatched_bone_count -ne 0) {
            throw "Control Rig expected-solve comparison failed bone counts: $ReportPath target=$TargetBone compared=$($GoldenPose.compared_bone_count) missing=$($GoldenPose.missing_expected_bone_count) mismatched=$($GoldenPose.mismatched_bone_count)"
        }
        if ([double]$GoldenPose.max_translation_delta_cm -gt [double]$GoldenPose.translation_tolerance_cm) {
            throw "Control Rig expected-solve translation delta exceeds tolerance: $ReportPath target=$TargetBone delta=$($GoldenPose.max_translation_delta_cm) tolerance=$($GoldenPose.translation_tolerance_cm)"
        }
        if ([double]$GoldenPose.max_rotation_delta_degrees -gt [double]$GoldenPose.rotation_tolerance_degrees) {
            throw "Control Rig expected-solve rotation delta exceeds tolerance: $ReportPath target=$TargetBone delta=$($GoldenPose.max_rotation_delta_degrees) tolerance=$($GoldenPose.rotation_tolerance_degrees)"
        }
        if ([double]$GoldenPose.max_scale_delta -gt [double]$GoldenPose.scale_tolerance) {
            throw "Control Rig expected-solve scale delta exceeds tolerance: $ReportPath target=$TargetBone delta=$($GoldenPose.max_scale_delta) tolerance=$($GoldenPose.scale_tolerance)"
        }
    }
}

function Assert-AnimationSkinnedShadedObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "animation_skinned_mesh_projection" -and @("rendered", "rendered_with_warnings") -contains [string]$_.status
    })
    if ($Images.Count -lt 6) {
        throw "Animation observation rendered too few skinned projection frames: $ReportPath count=$($Images.Count)"
    }

    foreach ($Image in $Images) {
        if ([string]$Image.render_style -ne "filled_material_slot_cpu_skinned_projection_with_wire_overlay") {
            throw "Animation skinned projection is not the material-slot CPU-skinned renderer: $ReportPath view=$($Image.view) style=$($Image.render_style)"
        }
        if ([int]$Image.filled_triangle_count -le 0 -or [int]$Image.filled_triangle_count -lt [int]$Image.triangle_count) {
            throw "Animation skinned projection did not fill all rendered triangles: $ReportPath view=$($Image.view) filled=$($Image.filled_triangle_count) triangles=$($Image.triangle_count)"
        }
        if ([int]$Image.material_slot_count -le 0 -or [int]$Image.resolved_material_slot_count -le 0) {
            throw "Animation skinned projection did not resolve skeletal material slots: $ReportPath view=$($Image.view) slots=$($Image.material_slot_count) resolved=$($Image.resolved_material_slot_count)"
        }
        if ([int]$Image.unknown_material_triangle_count -ne 0) {
            throw "Animation skinned projection has unresolved material triangles: $ReportPath view=$($Image.view) unknown=$($Image.unknown_material_triangle_count)"
        }
        if (@($Image.section_materials).Count -ne [int]$Image.section_count) {
            throw "Animation skinned projection section-material metadata mismatch: $ReportPath view=$($Image.view) sections=$($Image.section_count) metadata=$(@($Image.section_materials).Count)"
        }
        $DistinctSectionColors = @($Image.section_materials | Where-Object { $_.color_rgba } | Select-Object -ExpandProperty color_rgba -Unique)
        if ([int]$Image.section_count -gt 1 -and $DistinctSectionColors.Count -le 1) {
            throw "Animation skinned projection did not assign distinct section material colors: $ReportPath view=$($Image.view)"
        }
        foreach ($Section in @($Image.section_materials)) {
            if (-not [bool]$Section.material_resolved -or -not $Section.material) {
                throw "Animation skinned projection section material was not resolved: $ReportPath view=$($Image.view) section=$($Section.section_index)"
            }
            if ([int]$Section.filled_triangle_count -lt 0 -or [int]$Section.filled_triangle_count -gt [int]$Section.triangle_count) {
                throw "Animation skinned projection section fill count is invalid: $ReportPath view=$($Image.view) section=$($Section.section_index) filled=$($Section.filled_triangle_count) triangles=$($Section.triangle_count)"
            }
        }
    }
}

function Assert-LiveAnimationThumbnailObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets | Where-Object { $_.domain -eq "animations" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Live animation observation did not validate an animations asset: $ReportPath"
    }

    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "animation_editor_thumbnail_render" -and [string]$_.status -eq "rendered"
    })
    if ($Images.Count -ne 1) {
        throw "Live animation observation should render exactly one editor thumbnail: $ReportPath count=$($Images.Count)"
    }

    $Image = $Images[0]
    if ([string]$Image.runtime -ne "live_unreal_editor_cpp_bridge") {
        throw "Animation thumbnail was not produced by the live editor C++ bridge: $ReportPath runtime=$($Image.runtime)"
    }
    if ([string]$Image.renderer -ne "ThumbnailTools::RenderThumbnail + UAnimSequenceThumbnailRenderer + FAnimationSequenceThumbnailScene") {
        throw "Animation thumbnail used an unexpected renderer: $ReportPath renderer=$($Image.renderer)"
    }
    if ([int]$Image.width -ne 768 -or [int]$Image.height -ne 768) {
        throw "Animation thumbnail has unexpected dimensions: $ReportPath width=$($Image.width) height=$($Image.height)"
    }
    if ([int64]$Image.bytes -le 0 -or [int]$Image.visible_pixel_count -le 0 -or [double]$Image.visible_pixel_fraction -le 0.01) {
        throw "Animation thumbnail appears blank or unreadable: $ReportPath bytes=$($Image.bytes) visible=$($Image.visible_pixel_count) fraction=$($Image.visible_pixel_fraction)"
    }
    if (-not $Image.thumbnail_skeletal_mesh -or [string]$Image.thumbnail_skeletal_mesh -eq "unknown") {
        throw "Animation thumbnail did not record the resolved preview skeletal mesh: $ReportPath"
    }
    if (-not $Image.thumbnail_mesh_resolution -or [string]$Image.thumbnail_mesh_resolution -eq "unknown") {
        throw "Animation thumbnail did not record the preview mesh resolution method: $ReportPath"
    }

    $PreviewFrames = @($Report.visual_images | Where-Object {
        $_.kind -eq "animation_lit_preview_scene_frame" -and [string]$_.status -eq "rendered"
    })
    if ($PreviewFrames.Count -lt 3) {
        throw "Live animation observation rendered too few preview-scene playback frames: $ReportPath count=$($PreviewFrames.Count)"
    }

    $ExpectedSamples = @("start", "mid", "end")
    foreach ($Sample in $ExpectedSamples) {
        $Frame = @($PreviewFrames | Where-Object { [string]$_.view -eq $Sample }) | Select-Object -First 1
        if (-not $Frame) {
            throw "Live animation observation is missing $Sample preview-scene frame: $ReportPath"
        }
        if ([string]$Frame.runtime -ne "live_unreal_editor_cpp_bridge") {
            throw "Animation preview-scene frame was not produced by the live editor C++ bridge: $ReportPath sample=$Sample runtime=$($Frame.runtime)"
        }
        if ([string]$Frame.renderer -ne "FThumbnailPreviewScene + USkeletalMeshComponent single-node animation playback + FSceneViewFamily") {
            throw "Animation preview-scene frame used an unexpected renderer: $ReportPath sample=$Sample renderer=$($Frame.renderer)"
        }
        if (-not [bool]$Frame.uses_lit_editor_renderer) {
            throw "Animation preview-scene frame did not mark lit editor renderer usage: $ReportPath sample=$Sample"
        }
        if ([int]$Frame.width -ne 768 -or [int]$Frame.height -ne 768) {
            throw "Animation preview-scene frame has unexpected dimensions: $ReportPath sample=$Sample width=$($Frame.width) height=$($Frame.height)"
        }
        if ([int64]$Frame.bytes -le 0 -or [int]$Frame.visible_pixel_count -le 0 -or [double]$Frame.visible_pixel_fraction -le 0.01) {
            throw "Animation preview-scene frame appears blank or unreadable: $ReportPath sample=$Sample bytes=$($Frame.bytes) visible=$($Frame.visible_pixel_count) fraction=$($Frame.visible_pixel_fraction)"
        }
        if ([double]$Frame.luma_std_dev -lt 1.0 -or [double]$Frame.max_luma -lt 10.0) {
            throw "Animation preview-scene frame lacks useful image detail: $ReportPath sample=$Sample luma_std_dev=$($Frame.luma_std_dev) max_luma=$($Frame.max_luma)"
        }
        if (-not $Frame.preview_skeletal_mesh -or [string]$Frame.preview_skeletal_mesh -eq "unknown") {
            throw "Animation preview-scene frame did not record the resolved preview skeletal mesh: $ReportPath sample=$Sample"
        }
        if ([int]$Frame.preview_mesh_material_slot_count -le 0) {
            throw "Animation preview-scene frame did not report material slots: $ReportPath sample=$Sample slots=$($Frame.preview_mesh_material_slot_count)"
        }
        if (-not (Test-Path -LiteralPath $Frame.path)) {
            throw "Animation preview-scene frame file does not exist: $ReportPath sample=$Sample path=$($Frame.path)"
        }
    }
}

function Assert-StaticMeshMaterialSlotObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "static_mesh_material_slot_projection" -and @("rendered", "rendered_with_warnings") -contains [string]$_.status
    })
    if ($Images.Count -le 0) {
        throw "Static mesh observation rendered no material-slot projection: $ReportPath"
    }

    foreach ($Image in $Images) {
        if ([string]$Image.render_style -ne "filled_lod0_material_slot_projection_with_wire_overlay") {
            throw "Static mesh material-slot projection used wrong renderer: $ReportPath view=$($Image.view) style=$($Image.render_style)"
        }
        if ([int]$Image.triangle_count -le 0 -or [int]$Image.filled_triangle_count -lt [int]$Image.triangle_count) {
            throw "Static mesh material-slot projection did not fill every reported triangle: $ReportPath view=$($Image.view) filled=$($Image.filled_triangle_count) triangles=$($Image.triangle_count)"
        }
        if ([int]$Image.material_slot_count -le 0) {
            throw "Static mesh material-slot projection resolved no material slots: $ReportPath view=$($Image.view)"
        }
        if ([int]$Image.unknown_slot_triangle_count -ne 0) {
            throw "Static mesh material-slot projection has unknown slot triangles: $ReportPath view=$($Image.view) unknown=$($Image.unknown_slot_triangle_count)"
        }
    }
}

function Assert-StaticMeshTopologyObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets)[0]
    if (-not $Asset -or $Asset.domain -ne "static_meshes") {
        throw "Static mesh observation did not validate a static mesh asset: $ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Static mesh domain report was not extracted: $ReportPath"
    }
    if ([int]$Domain.degenerate_triangle_count -ne 0 -or [bool]$Domain.degenerate_triangles) {
        throw "Static mesh smoke asset reported degenerate triangles: $ReportPath count=$($Domain.degenerate_triangle_count)"
    }
    if ([int]$Domain.non_manifold_edge_count -ne 0 -or [bool]$Domain.non_manifold_edges) {
        throw "Static mesh smoke asset reported non-manifold edges: $ReportPath count=$($Domain.non_manifold_edge_count)"
    }
    if ([int]$Domain.flipped_normal_count -ne 0 -or [bool]$Domain.flipped_normals) {
        throw "Static mesh smoke asset reported normal orientation mismatches: $ReportPath count=$($Domain.flipped_normal_count)"
    }

    $NormalsTangents = $Domain.normals_tangents
    if (-not $NormalsTangents) {
        throw "Static mesh report is missing normals_tangents evidence: $ReportPath"
    }
    if (@("checked", "checked_with_warnings") -notcontains [string]$NormalsTangents.status) {
        throw "Static mesh normals/tangents status is not checked: $ReportPath status=$($NormalsTangents.status)"
    }
    if ([int]$NormalsTangents.invalid_normal_count -ne 0) {
        throw "Static mesh smoke asset has invalid normals: $ReportPath count=$($NormalsTangents.invalid_normal_count)"
    }
    if ([int]$NormalsTangents.invalid_tangent_count -gt 0) {
        if ([string]$NormalsTangents.status -ne "checked_with_warnings") {
            throw "Invalid tangents were not reflected in normals_tangents status: $ReportPath status=$($NormalsTangents.status) invalid=$($NormalsTangents.invalid_tangent_count)"
        }
        $InvalidTangentIssues = @($Asset.issues | Where-Object { $_.code -eq "mesh.invalid_tangents" -and $_.severity -eq "warning" })
        if ($InvalidTangentIssues.Count -le 0) {
            throw "Invalid tangents did not produce a validation warning: $ReportPath invalid=$($NormalsTangents.invalid_tangent_count)"
        }
    }
}

function Assert-StaticMeshUvLightmapObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets | Where-Object { $_.domain -eq "static_meshes" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Static mesh observation did not validate a static mesh asset for UV checks: $ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Static mesh domain report was not extracted for UV checks: $ReportPath"
    }

    $UvAnalysis = $Domain.uv_analysis
    if (-not $UvAnalysis -or $UvAnalysis.status -ne "checked") {
        throw "Static mesh UV analysis was not checked: $ReportPath status=$($UvAnalysis.status)"
    }
    if ([int]$UvAnalysis.channel_count -lt 2) {
        throw "Static mesh smoke asset should expose at least texture UV0 and lightmap UV1: $ReportPath channels=$($UvAnalysis.channel_count)"
    }

    $RequiredChannels = @(0, [int]$Domain.lightmap.coordinate_index)
    foreach ($ChannelIndex in $RequiredChannels) {
        $Channel = @($UvAnalysis.channels | Where-Object { [int]$_.channel -eq $ChannelIndex }) | Select-Object -First 1
        if (-not $Channel) {
            throw "Static mesh UV analysis is missing channel ${ChannelIndex}: $ReportPath"
        }
        if ($Channel.status -ne "checked") {
            throw "Static mesh UV channel ${ChannelIndex} was not checked: $ReportPath status=$($Channel.status)"
        }
        if ([int]$Channel.triangle_count -le 0) {
            throw "Static mesh UV channel ${ChannelIndex} reported no triangles: $ReportPath"
        }
        if ([int]$Channel.degenerate_uv_triangle_count -ne 0) {
            throw "Static mesh UV channel ${ChannelIndex} has degenerate UV triangles: $ReportPath count=$($Channel.degenerate_uv_triangle_count)"
        }
        if ([bool]$Channel.out_of_bounds -or [int]$Channel.out_of_bounds_triangle_count -ne 0) {
            throw "Static mesh UV channel ${ChannelIndex} has out-of-bounds triangles: $ReportPath count=$($Channel.out_of_bounds_triangle_count)"
        }
        if ([bool]$Channel.overlap -or [int]$Channel.overlapping_pair_count -ne 0) {
            throw "Static mesh UV channel ${ChannelIndex} has overlapping UV triangles: $ReportPath pairs=$($Channel.overlapping_pair_count)"
        }
        if (-not $Channel.padding -or $Channel.padding.status -ne "checked") {
            throw "Static mesh UV channel ${ChannelIndex} padding was not checked: $ReportPath status=$($Channel.padding.status)"
        }
        if (-not $Channel.texel_density -or $Channel.texel_density.status -ne "checked") {
            throw "Static mesh UV channel ${ChannelIndex} texel density was not checked: $ReportPath status=$($Channel.texel_density.status)"
        }
    }

    $Lightmap = $Domain.lightmap
    if (-not $Lightmap -or $Lightmap.status -ne "checked") {
        throw "Static mesh lightmap settings were not checked: $ReportPath status=$($Lightmap.status)"
    }
    if ([int]$Lightmap.coordinate_index -ne 1 -or [int]$Lightmap.resolution -ne 64) {
        throw "Static mesh smoke asset has unexpected lightmap settings: $ReportPath channel=$($Lightmap.coordinate_index) resolution=$($Lightmap.resolution)"
    }
    if ([bool]$Domain.lightmap_overlap) {
        throw "Static mesh lightmap channel reports overlap: $ReportPath"
    }
    if (-not $Domain.lightmap_padding -or $Domain.lightmap_padding.status -ne "checked") {
        throw "Static mesh lightmap padding was not checked: $ReportPath status=$($Domain.lightmap_padding.status)"
    }

    $UvImages = @($Report.visual_images | Where-Object { $_.kind -eq "static_mesh_uv" -and $_.status -eq "rendered" })
    foreach ($ChannelIndex in $RequiredChannels) {
        $Image = @($UvImages | Where-Object { [int]$_.uv_channel -eq $ChannelIndex }) | Select-Object -First 1
        if (-not $Image) {
            throw "Static mesh observation did not render UV channel ${ChannelIndex}: $ReportPath"
        }
        if ([int64]$Image.bytes -le 0 -or [int]$Image.triangle_count -le 0) {
            throw "Static mesh UV channel ${ChannelIndex} visual is empty or triangle-free: $ReportPath bytes=$($Image.bytes) triangles=$($Image.triangle_count)"
        }
        if (-not (Test-Path -LiteralPath $Image.path)) {
            throw "Static mesh UV channel ${ChannelIndex} visual path is missing: $ReportPath path=$($Image.path)"
        }
    }
}

function Assert-TextureSourceObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets)[0]
    if (-not $Asset -or $Asset.domain -ne "textures") {
        throw "Texture observation did not validate a texture asset: $ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Texture domain report was not extracted: $ReportPath"
    }
    if (-not [bool]$Domain.power_of_two) {
        throw "Texture is not power-of-two in smoke report: $ReportPath"
    }
    if ([string]$Domain.source_format -eq "unknown" -or -not $Domain.source_dimensions) {
        throw "Texture source data was not available in smoke report: $ReportPath"
    }
    if ([int]$Domain.source_dimensions.width -le 0 -or [int]$Domain.source_dimensions.height -le 0) {
        throw "Texture source dimensions are invalid: $ReportPath"
    }

    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "texture_source_preview" -and [string]$_.status -eq "rendered"
    })
    if ($Images.Count -ne 1) {
        throw "Texture observation should render exactly one source preview: $ReportPath count=$($Images.Count)"
    }

    $Image = $Images[0]
    if ([int]$Image.source_width -le 0 -or [int]$Image.source_height -le 0 -or [int]$Image.bytes -le 0) {
        throw "Texture source preview metadata is invalid: $ReportPath"
    }
}

function Assert-TextureFormatObservation {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedAssetPaths
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Assets = @($Report.validation.assets)
    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "texture_source_preview" -and [string]$_.status -eq "rendered"
    })
    if ($Images.Count -lt $ExpectedAssetPaths.Count) {
        throw "Texture format observation did not render enough source previews: $ReportPath expected=$($ExpectedAssetPaths.Count) actual=$($Images.Count)"
    }

    foreach ($ExpectedAssetPath in $ExpectedAssetPaths) {
        $Asset = @($Assets | Where-Object {
            $_.requested_path -eq $ExpectedAssetPath -or $_.object_path -like "$ExpectedAssetPath.*"
        }) | Select-Object -First 1
        if (-not $Asset -or $Asset.domain -ne "textures") {
            throw "Texture format observation did not validate expected texture asset: $ExpectedAssetPath report=$ReportPath"
        }

        $Domain = $Asset.domain_report
        if (-not $Domain -or $Domain.status -ne "extracted" -or [string]$Domain.source_format -eq "unknown") {
            throw "Texture format domain report did not expose source data: $ExpectedAssetPath report=$ReportPath"
        }
        if ([int]$Domain.source_dimensions.width -le 0 -or [int]$Domain.source_dimensions.height -le 0) {
            throw "Texture format source dimensions are invalid: $ExpectedAssetPath report=$ReportPath"
        }

        $Image = @($Images | Where-Object { $_.asset -like "$ExpectedAssetPath.*" }) | Select-Object -First 1
        if (-not $Image -or [int64]$Image.bytes -le 0 -or -not (Test-Path -LiteralPath $Image.path)) {
            throw "Texture format source preview is missing or empty: $ExpectedAssetPath report=$ReportPath"
        }
    }
}

function Assert-AudioFormatObservation {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedAssetPaths
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Assets = @($Report.validation.assets)
    $Waveforms = @($Report.visual_images | Where-Object {
        $_.kind -eq "sound_waveform_preview" -and [string]$_.status -eq "rendered"
    })
    $Spectrograms = @($Report.visual_images | Where-Object {
        $_.kind -eq "sound_spectrogram_preview" -and [string]$_.status -eq "rendered"
    })
    if ($Waveforms.Count -lt $ExpectedAssetPaths.Count) {
        throw "Audio format observation did not render enough waveform previews: $ReportPath expected=$($ExpectedAssetPaths.Count) actual=$($Waveforms.Count)"
    }
    if ($Spectrograms.Count -lt $ExpectedAssetPaths.Count) {
        throw "Audio format observation did not render enough spectrogram previews: $ReportPath expected=$($ExpectedAssetPaths.Count) actual=$($Spectrograms.Count)"
    }

    foreach ($ExpectedAssetPath in $ExpectedAssetPaths) {
        $Asset = @($Assets | Where-Object {
            $_.requested_path -eq $ExpectedAssetPath -or $_.package -eq $ExpectedAssetPath -or $_.object_path -like "$ExpectedAssetPath.*"
        }) | Select-Object -First 1
        if (-not $Asset -or $Asset.domain -ne "audio") {
            throw "Audio format observation did not validate expected audio asset: $ExpectedAssetPath report=$ReportPath"
        }

        $Domain = $Asset.domain_report
        if (-not $Domain -or $Domain.status -ne "extracted") {
            throw "Audio format domain report was not extracted: $ExpectedAssetPath report=$ReportPath"
        }
        if ([double]$Domain.duration -le 0 -or [int]$Domain.sample_rate -le 0 -or [int]$Domain.channels -le 0) {
            throw "Audio format domain report has invalid timing/channel metadata: $ExpectedAssetPath report=$ReportPath"
        }

        $Memory = $Domain.memory_estimate
        if (-not $Memory -or [string]$Memory.imported_pcm_status -ne "available" -or [int64]$Memory.imported_pcm_bytes -le 0) {
            throw "Audio format imported PCM was not available for visual verification: $ExpectedAssetPath report=$ReportPath status=$($Memory.imported_pcm_status)"
        }

        $Waveform = @($Waveforms | Where-Object { $_.asset -like "$ExpectedAssetPath.*" }) | Select-Object -First 1
        if (-not $Waveform -or [int64]$Waveform.bytes -le 0 -or [int64]$Waveform.raw_pcm_bytes -le 0 -or -not (Test-Path -LiteralPath $Waveform.path)) {
            throw "Audio format waveform preview is missing or empty: $ExpectedAssetPath report=$ReportPath"
        }

        $Spectrogram = @($Spectrograms | Where-Object { $_.asset -like "$ExpectedAssetPath.*" }) | Select-Object -First 1
        if (-not $Spectrogram -or [int64]$Spectrogram.bytes -le 0 -or [double]$Spectrogram.duration_seconds -le 0 -or -not (Test-Path -LiteralPath $Spectrogram.path)) {
            throw "Audio format spectrogram preview is missing or empty: $ExpectedAssetPath report=$ReportPath"
        }
    }
}

function Assert-LiveAudioPlaybackObservation {
    param(
        [string]$ReportPath,
        [string]$ExpectedAssetPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if (-not [bool]$Report.enable_audio_playback) {
        throw "Live audio observation did not run with audio playback enabled: $ReportPath"
    }

    $Asset = @($Report.validation.assets | Where-Object {
        $_.domain -eq "audio" -and ($_.requested_path -eq $ExpectedAssetPath -or $_.object_path -like "$ExpectedAssetPath.*")
    }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Live audio observation did not validate the expected SoundWave: $ExpectedAssetPath report=$ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Live audio domain report was not extracted: $ReportPath"
    }
    if ([double]$Domain.duration -le 0 -or [int]$Domain.sample_rate -le 0 -or [int]$Domain.channels -le 0) {
        throw "Live audio domain report has invalid timing/channel metadata: $ReportPath"
    }
    if (-not $Domain.live_playback_probe -or [string]$Domain.live_playback_probe.status -ne "checked") {
        throw "Live audio playback probe did not pass: $ReportPath status=$($Domain.live_playback_probe.status) reason=$($Domain.live_playback_probe.reason)"
    }

    $Probe = $Domain.live_playback_probe
    if (-not [bool]$Probe.engine_uses_sound) {
        throw "Live audio playback probe ran with Unreal sound disabled: $ReportPath"
    }
    if (-not [bool]$Probe.audio_component_created -or -not [bool]$Probe.play_called -or -not [bool]$Probe.stop_called) {
        throw "Live audio playback probe did not create/play/stop a UAudioComponent: $ReportPath"
    }
    if ((-not [bool]$Probe.immediate_is_playing) -and (-not [bool]$Probe.post_wait_is_playing)) {
        throw "Live audio playback probe never reported a playing state: $ReportPath after_play=$($Probe.play_state_after_play) after_wait=$($Probe.play_state_after_wait)"
    }
    if (-not [bool]$Probe.stopped_after_stop) {
        throw "Live audio playback probe did not stop cleanly: $ReportPath state_after_stop=$($Probe.play_state_after_stop)"
    }

    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "sound_live_playback_probe" -and [string]$_.status -eq "rendered"
    })
    if ($Images.Count -ne 1) {
        throw "Live audio observation should render exactly one playback probe visual: $ReportPath count=$($Images.Count)"
    }

    $Image = $Images[0]
    if ([string]$Image.runtime -ne "live_unreal_editor_cpp_bridge") {
        throw "Live audio playback visual was not produced by the live editor C++ bridge: $ReportPath runtime=$($Image.runtime)"
    }
    if ([string]$Image.renderer -ne "UAudioComponent playback probe + imported PCM waveform raster") {
        throw "Live audio playback visual used an unexpected renderer: $ReportPath renderer=$($Image.renderer)"
    }
    if ([int]$Image.width -ne 1024 -or [int]$Image.height -lt 100) {
        throw "Live audio playback visual has unexpected dimensions: $ReportPath width=$($Image.width) height=$($Image.height)"
    }
    if ([int64]$Image.bytes -le 0 -or [int64]$Image.raw_pcm_bytes -le 0 -or [int]$Image.sample_rate -le 0 -or [int]$Image.num_channels -le 0) {
        throw "Live audio playback visual has invalid PCM metadata: $ReportPath bytes=$($Image.bytes) raw=$($Image.raw_pcm_bytes)"
    }
    if ([double]$Image.rms_level -le 0 -or [double]$Image.peak_level -le 0) {
        throw "Live audio playback visual has silent level metadata: $ReportPath rms=$($Image.rms_level) peak=$($Image.peak_level)"
    }
    if (-not (Test-Path -LiteralPath $Image.path)) {
        throw "Live audio playback visual file does not exist: $ReportPath path=$($Image.path)"
    }
}

function Test-JsonBooleanTrue {
    param(
        [object]$Value
    )

    if ($null -eq $Value) {
        return $false
    }
    if ($Value -is [bool]) {
        return [bool]$Value
    }

    $Text = ([string]$Value).Trim().ToLowerInvariant()
    return @("true", "1", "yes") -contains $Text
}

function Assert-JsonNumberNear {
    param(
        [object]$Value,
        [double]$Expected,
        [double]$Tolerance,
        [string]$Message
    )

    $Actual = [double]$Value
    if ([Math]::Abs($Actual - $Expected) -gt $Tolerance) {
        throw "$Message expected=$Expected actual=$Actual"
    }
}

function Assert-AudioSettingsRepairReport {
    param(
        [string]$ReportPath,
        [string]$ExpectedAssetPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.mode -ne "repair_assets" -or $Report.status -ne "completed") {
        throw "Audio settings repair report did not complete: $ReportPath mode=$($Report.mode) status=$($Report.status)"
    }
    if ([int]$Report.error_count -ne 0) {
        throw "Audio settings repair reported errors: $ReportPath errors=$($Report.error_count)"
    }

    $Operation = @($Report.operations | Where-Object {
        $_.operation -eq "repair_audio" -and $_.asset_path -eq $ExpectedAssetPath
    } | Select-Object -Last 1)[0]
    if (-not $Operation) {
        throw "Audio settings repair report did not include repair_audio operation for ${ExpectedAssetPath}: $ReportPath"
    }
    if (@("repaired", "repaired_with_warnings") -notcontains [string]$Operation.status) {
        throw "Audio settings repair did not mark the operation repaired: $ReportPath status=$($Operation.status)"
    }
    if (-not [bool]$Operation.saved) {
        throw "Audio settings repair did not save the SoundWave package: $ReportPath"
    }

    $Domain = $Operation.domain_report
    if (-not $Domain -or $Domain.domain -ne "audio" -or $Domain.status -ne "extracted") {
        throw "Audio settings repair did not return an extracted audio domain report: $ReportPath"
    }
    if (-not (Test-JsonBooleanTrue $Domain.loop)) {
        throw "Audio settings repair did not persist looping=true: $ReportPath loop=$($Domain.loop)"
    }
    if ([string]$Domain.virtualization_mode -ne "PlayWhenSilent") {
        throw "Audio settings repair did not persist PlayWhenSilent virtualization: $ReportPath virtualization=$($Domain.virtualization_mode)"
    }

    $Attenuation = $Domain.attenuation
    if (-not $Attenuation -or [string]$Attenuation.status -ne "checked") {
        throw "Audio settings repair did not attach checked attenuation settings: $ReportPath status=$($Attenuation.status)"
    }
    if (-not $Attenuation.settings_asset -or [string]$Attenuation.settings_asset -notmatch "/SA_") {
        throw "Audio settings repair did not create or attach a SoundAttenuation asset: $ReportPath asset=$($Attenuation.settings_asset)"
    }
    if (-not (Test-JsonBooleanTrue $Attenuation.attenuate_enabled)) {
        throw "Audio settings repair did not enable attenuation: $ReportPath"
    }
    if (-not (Test-JsonBooleanTrue $Attenuation.spatialization_enabled)) {
        throw "Audio settings repair did not enable spatialization: $ReportPath"
    }
    if ([string]$Attenuation.attenuation_shape -ne "Sphere") {
        throw "Audio settings repair did not configure sphere attenuation: $ReportPath shape=$($Attenuation.attenuation_shape)"
    }
    Assert-JsonNumberNear $Attenuation.attenuation_shape_extents.x 325 0.01 "Audio settings repair did not persist attenuation radius"
    Assert-JsonNumberNear $Attenuation.falloff_distance 1200 0.01 "Audio settings repair did not persist attenuation falloff"

    $Concurrency = $Domain.concurrency
    if (-not $Concurrency -or [string]$Concurrency.status -ne "checked") {
        throw "Audio settings repair did not attach checked concurrency settings: $ReportPath status=$($Concurrency.status)"
    }
    if ([int]$Concurrency.concurrency_set_count -lt 1) {
        throw "Audio settings repair did not attach a SoundConcurrency asset: $ReportPath"
    }
    $ConcurrencyAsset = @($Concurrency.settings_assets | Where-Object {
        $_.settings_asset -and [string]$_.settings_asset -match "/SC_"
    } | Select-Object -First 1)[0]
    if (-not $ConcurrencyAsset) {
        throw "Audio settings repair did not create or attach a named SoundConcurrency asset: $ReportPath"
    }
    if ([int]$ConcurrencyAsset.max_count -ne 2) {
        throw "Audio settings repair did not persist max concurrent count: $ReportPath max_count=$($ConcurrencyAsset.max_count)"
    }
    if ([string]$ConcurrencyAsset.resolution_rule -ne "StopOldest") {
        throw "Audio settings repair did not persist StopOldest concurrency rule: $ReportPath rule=$($ConcurrencyAsset.resolution_rule)"
    }
}

function Assert-SkeletalMeshObservation {
    param(
        [string]$ReportPath,
        [int]$MinimumVertexCount = 1,
        [int]$MinimumBoneCount = 1,
        [int]$MinimumTriangleCount = 1,
        [switch]$AllowVerticesOverFourInfluences
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Asset = @($Report.validation.assets)[0]
    if (-not $Asset -or $Asset.domain -ne "skeletal_meshes") {
        throw "Skeletal observation did not validate a skeletal mesh asset: $ReportPath"
    }

    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Skeletal mesh domain report was not extracted: $ReportPath"
    }

    $SkinWeights = $Domain.skin_weights
    if (-not $SkinWeights -or $SkinWeights.status -ne "checked") {
        throw "Skeletal mesh skin weights were not checked: $ReportPath"
    }
    if ([int]$SkinWeights.vertex_count -le 0 -or [int]$SkinWeights.weighted_vertices -le 0) {
        throw "Skeletal mesh reported no weighted vertices: $ReportPath"
    }
    if ([int]$SkinWeights.vertex_count -lt $MinimumVertexCount) {
        throw "Skeletal mesh vertex count is below the required production gate: $ReportPath vertices=$($SkinWeights.vertex_count) minimum=$MinimumVertexCount"
    }
    if ([int]$SkinWeights.unweighted_vertices -ne 0) {
        throw "Skeletal mesh has unweighted vertices: $ReportPath unweighted=$($SkinWeights.unweighted_vertices)"
    }
    if ([int]$SkinWeights.expected_weight_sum -ne 65535 -or [int]$SkinWeights.min_weight_sum -ne 65535 -or [int]$SkinWeights.average_weight_sum -ne 65535 -or [int]$SkinWeights.max_weight_sum -ne 65535) {
        throw "Skeletal mesh skin weights are not normalized to UE's expected 16-bit sum: $ReportPath expected=$($SkinWeights.expected_weight_sum) min=$($SkinWeights.min_weight_sum) avg=$($SkinWeights.average_weight_sum) max=$($SkinWeights.max_weight_sum)"
    }
    if ([int]$SkinWeights.non_normalized_weight_sum_vertices -ne 0 -or [int]$SkinWeights.invalid_bone_map_influences -ne 0) {
        throw "Skeletal mesh skin weight integrity failed: $ReportPath non_normalized=$($SkinWeights.non_normalized_weight_sum_vertices) invalid_bone_map=$($SkinWeights.invalid_bone_map_influences)"
    }

    $Influences = $Domain.influences
    if (-not $Influences -or $Influences.status -ne "checked") {
        throw "Skeletal mesh influence summary was not checked: $ReportPath"
    }
    $MaxSupportedInfluences = 8
    if ($Influences.PSObject.Properties.Name -contains "max_supported_influences") {
        $MaxSupportedInfluences = [int]$Influences.max_supported_influences
    }
    if ([int]$Influences.max_influences -le 0 -or [int]$Influences.max_influences -gt $MaxSupportedInfluences) {
        throw "Skeletal mesh max influence count is outside UE-supported limits: $ReportPath max=$($Influences.max_influences) supported=$MaxSupportedInfluences"
    }
    if ([int]$Influences.vertices_over_8_influences -ne 0 -or [int]$Influences.invalid_bone_map_influences -ne 0) {
        throw "Skeletal mesh influence integrity failed: $ReportPath over8=$($Influences.vertices_over_8_influences) invalid_bone_map=$($Influences.invalid_bone_map_influences)"
    }
    if (-not $AllowVerticesOverFourInfluences -and [int]$Influences.vertices_over_4_influences -ne 0) {
        throw "Skeletal mesh has vertices over the strict four-influence smoke limit: $ReportPath over4=$($Influences.vertices_over_4_influences)"
    }

    $PoseTests = $Domain.pose_tests
    if (-not $PoseTests -or $PoseTests.status -ne "passed" -or [int]$PoseTests.bone_count -le 0 -or [int]$PoseTests.invalid_bone_count -ne 0) {
        throw "Skeletal mesh bind-pose sanity did not pass: $ReportPath"
    }
    if ([int]$PoseTests.bone_count -lt $MinimumBoneCount) {
        throw "Skeletal mesh bone count is below the required production gate: $ReportPath bones=$($PoseTests.bone_count) minimum=$MinimumBoneCount"
    }

    $MaterialSlots = $Domain.material_slots
    if (-not $MaterialSlots -or $MaterialSlots.status -ne "checked") {
        throw "Skeletal mesh material-slot coverage was not checked: $ReportPath"
    }
    if ([int]$MaterialSlots.triangle_count -lt $MinimumTriangleCount) {
        throw "Skeletal mesh triangle count is below the required production gate: $ReportPath triangles=$($MaterialSlots.triangle_count) minimum=$MinimumTriangleCount"
    }
    if ([int]$MaterialSlots.sections_missing_resolved_material_count -ne 0 -or [int]$MaterialSlots.unknown_material_triangle_count -ne 0) {
        throw "Skeletal mesh material-slot coverage has unresolved sections: $ReportPath missing_sections=$($MaterialSlots.sections_missing_resolved_material_count) unknown_triangles=$($MaterialSlots.unknown_material_triangle_count)"
    }

    $SkeletonImages = @($Report.visual_images | Where-Object {
        $_.kind -eq "skeletal_reference_skeleton_projection" -and [string]$_.status -eq "rendered"
    })
    if ($SkeletonImages.Count -lt 4) {
        throw "Skeletal mesh observation rendered too few skeleton projections: $ReportPath count=$($SkeletonImages.Count)"
    }
    foreach ($Image in $SkeletonImages) {
        if ([int]$Image.bone_count -ne [int]$PoseTests.bone_count) {
            throw "Skeletal mesh skeleton projection bone count mismatch: $ReportPath view=$($Image.view) image=$($Image.bone_count) validation=$($PoseTests.bone_count)"
        }
    }

    $Histograms = @($Report.visual_images | Where-Object {
        $_.kind -eq "skeletal_skin_weight_histogram" -and [string]$_.status -eq "rendered"
    })
    if ($Histograms.Count -ne 1) {
        throw "Skeletal mesh observation should render exactly one skin-weight histogram: $ReportPath count=$($Histograms.Count)"
    }
    if ([int]$Histograms[0].max_influence_count -ne [int]$Influences.max_influences) {
        throw "Skeletal skin-weight histogram influence count mismatch: $ReportPath image=$($Histograms[0].max_influence_count) validation=$($Influences.max_influences)"
    }

    $WeightPaintImages = @($Report.visual_images | Where-Object {
        $_.kind -eq "skeletal_skin_weight_projection" -and [string]$_.status -eq "rendered"
    })
    if ($WeightPaintImages.Count -lt 4) {
        throw "Skeletal mesh observation rendered too few per-bone skin-weight heatmaps: $ReportPath count=$($WeightPaintImages.Count)"
    }
    foreach ($Image in $WeightPaintImages) {
        if ([string]$Image.render_style -ne "filled_lod0_skin_weight_heatmap_projection_with_wire_overlay") {
            throw "Skeletal skin-weight heatmap did not use the production heatmap renderer: $ReportPath view=$($Image.view) style=$($Image.render_style)"
        }
        if (-not $Image.bone_name -or [int]$Image.influenced_vertex_count -le 0 -or [int]$Image.filled_triangle_count -le 0) {
            throw "Skeletal skin-weight heatmap lacks useful weight-paint coverage: $ReportPath view=$($Image.view) bone=$($Image.bone_name) vertices=$($Image.influenced_vertex_count) triangles=$($Image.filled_triangle_count)"
        }
        if ([int]$Image.invalid_index_count -ne 0 -or [int]$Image.invalid_influence_count -ne 0) {
            throw "Skeletal skin-weight heatmap reported invalid topology/influences: $ReportPath view=$($Image.view) invalid_indices=$($Image.invalid_index_count) invalid_influences=$($Image.invalid_influence_count)"
        }
    }
}

function Assert-SkeletonEditReport {
    param(
        [string]$ReportPath,
        [string]$ExpectedMaterialPath = "",
        [int]$ExpectedMaterialSlotIndex = -1
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.mode -ne "ue5_author_skeleton_edit" -or $Report.status -ne "passed") {
        throw "Skeleton edit report did not pass: $ReportPath mode=$($Report.mode) status=$($Report.status)"
    }
    if ([int]$Report.errorCount -ne 0) {
        throw "Skeleton edit report has errors: $ReportPath errors=$($Report.errorCount)"
    }

    $Measurements = $Report.measurements
    if (-not $Measurements) {
        throw "Skeleton edit report has no measurements: $ReportPath"
    }
    if ([int]$Measurements.source_bone_count -lt 60) {
        throw "Skeleton edit source bone count is too low for the production gate: $ReportPath source=$($Measurements.source_bone_count)"
    }
    if ([int]$Measurements.actual_bone_count_delta -ne 2 -or [int]$Measurements.edited_bone_count -ne ([int]$Measurements.source_bone_count + 2)) {
        throw "Skeleton edit did not persist exactly two authored bones: $ReportPath source=$($Measurements.source_bone_count) edited=$($Measurements.edited_bone_count) delta=$($Measurements.actual_bone_count_delta)"
    }
    if ([string]$Measurements.parent_bone -ne [string]$Measurements.edited_parent) {
        throw "Skeleton edit parent measurement mismatch: $ReportPath expected=$($Measurements.parent_bone) actual=$($Measurements.edited_parent)"
    }
    if ([string]$Measurements.tip_parent -ne [string]$Measurements.created_then_renamed_bone) {
        throw "Skeleton edit tip parent measurement mismatch: $ReportPath expected=$($Measurements.created_then_renamed_bone) actual=$($Measurements.tip_parent)"
    }
    if ([double]$Measurements.edited_translation_error_magnitude_cm -gt 0.01 -or [double]$Measurements.tip_translation_error_magnitude_cm -gt 0.01) {
        throw "Skeleton edit centimeter measurements exceeded tolerance: $ReportPath edited_error=$($Measurements.edited_translation_error_magnitude_cm) tip_error=$($Measurements.tip_translation_error_magnitude_cm)"
    }

    $FailedOperations = @($Report.operations | Where-Object { -not [bool]$_.passed })
    if ($FailedOperations.Count -gt 0) {
        throw "Skeleton edit report has failed operations: $ReportPath operations=$($FailedOperations.operation -join ',')"
    }
    foreach ($RequiredOperation in @("add_bone", "set_bone_transform", "rename_bone", "parent_bone", "commit_skeleton_to_skeletal_mesh")) {
        $Matches = @($Report.operations | Where-Object { $_.operation -eq $RequiredOperation -and [bool]$_.passed })
        if ($Matches.Count -le 0) {
            throw "Skeleton edit report missing required operation '$RequiredOperation': $ReportPath"
        }
    }
    if ($ExpectedMaterialPath) {
        $MaterialAssignment = @($Report.operations | Where-Object {
            $_.operation -eq "assign_material_slot" -and
            [bool]$_.passed -and
            [int]$_.slot_index -eq $ExpectedMaterialSlotIndex -and
            [string]$_.material -eq $ExpectedMaterialPath -and
            [string]$_.assigned_material -match [regex]::Escape($ExpectedMaterialPath)
        }) | Select-Object -First 1
        if (-not $MaterialAssignment) {
            throw "Skeleton edit report did not persist the expected material assignment: $ReportPath material=$ExpectedMaterialPath slot=$ExpectedMaterialSlotIndex"
        }
    }

    foreach ($Screenshot in @($Report.screenshots)) {
        if ($Screenshot.path -and -not (Test-Path -LiteralPath $Screenshot.path)) {
            $Deadline = (Get-Date).AddSeconds(20)
            while ((Get-Date) -lt $Deadline -and -not (Test-Path -LiteralPath $Screenshot.path)) {
                Start-Sleep -Milliseconds 500
            }
            if (-not (Test-Path -LiteralPath $Screenshot.path)) {
                throw "Skeleton edit screenshot path is missing on disk: $ReportPath path=$($Screenshot.path)"
            }
        }
    }
}

function Assert-LiveMaterialPreviewSceneObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    $Images = @($Report.visual_images | Where-Object {
        $_.kind -eq "material_preview_scene_render" -and [string]$_.status -eq "rendered"
    })
    if ($Images.Count -le 0) {
        throw "Live material observation rendered no material preview-scene image: $ReportPath"
    }

    foreach ($Image in $Images) {
        if ([string]$Image.renderer -ne "FMaterialThumbnailScene + FSceneViewFamily") {
            throw "Material preview-scene image used an unexpected renderer: $ReportPath renderer=$($Image.renderer)"
        }
        if ([string]$Image.runtime -ne "live_unreal_editor_cpp_bridge") {
            throw "Material preview-scene image was not produced by the live editor C++ bridge: $ReportPath runtime=$($Image.runtime)"
        }
        if ([int]$Image.width -ne 768 -or [int]$Image.height -ne 768) {
            throw "Material preview-scene image has unexpected dimensions: $ReportPath width=$($Image.width) height=$($Image.height)"
        }
        if ([int64]$Image.bytes -le 0 -or [int]$Image.visible_pixel_count -le 0 -or [double]$Image.visible_pixel_fraction -le 0.01) {
            throw "Material preview-scene image appears blank or unreadable: $ReportPath bytes=$($Image.bytes) visible=$($Image.visible_pixel_count) fraction=$($Image.visible_pixel_fraction)"
        }
        if ([string]$Image.preview_material -eq "unknown" -or -not $Image.preview_material) {
            throw "Material preview-scene image did not record the preview material: $ReportPath"
        }
    }
}

function Assert-TexturedMaterialValidation {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedTextures
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "passed") {
        throw "Textured material validation did not pass: $ReportPath status=$($Report.status)"
    }
    $Asset = @($Report.assets | Where-Object { $_.domain -eq "materials" }) | Select-Object -First 1
    if (-not $Asset) {
        throw "Textured material validation did not include a material asset: $ReportPath"
    }
    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.compile_status -ne "passed") {
        throw "Textured material did not compile: $ReportPath compile=$($Domain.compile_status)"
    }
    if ([int]$Domain.graph.node_count -lt 6 -or [int]$Domain.graph.edge_count -lt 6) {
        throw "Textured material graph is too small for the production material-import gate: $ReportPath nodes=$($Domain.graph.node_count) edges=$($Domain.graph.edge_count)"
    }
    if ([int]$Domain.estimated_texture_samples_ps -lt 2) {
        throw "Textured material did not retain at least two pixel-shader texture samples: $ReportPath samples=$($Domain.estimated_texture_samples_ps)"
    }
    $ConnectedInputs = @($Domain.graph.material_inputs | Where-Object { [bool]$_.connected } | ForEach-Object { [string]$_.field })
    foreach ($RequiredInput in @("BaseColor", "Normal")) {
        if ($ConnectedInputs -notcontains $RequiredInput) {
            throw "Textured material input was not connected: $ReportPath input=$RequiredInput"
        }
    }
    $UsedTextures = @($Domain.used_textures | ForEach-Object { [string]$_ })
    foreach ($TexturePath in $ExpectedTextures) {
        $Matches = @($UsedTextures | Where-Object { $_ -match [regex]::Escape($TexturePath) })
        if ($Matches.Count -le 0) {
            throw "Textured material did not use expected imported texture: $ReportPath texture=$TexturePath"
        }
    }
}

function New-MaterialGraphFile {
    param(
        [string]$Name,
        [object]$Graph
    )

    $GraphDir = Join-Path $RepoRoot ".codexuefn\graphs"
    New-Item -ItemType Directory -Force -Path $GraphDir | Out-Null
    $GraphPath = Join-Path $GraphDir $Name
    $Graph | ConvertTo-Json -Depth 32 | Set-Content -LiteralPath $GraphPath -Encoding UTF8
    return $GraphPath
}

function Assert-CommandOutputContains {
    param(
        [string[]]$Output,
        [string]$ExpectedText,
        [string]$Context
    )

    $Joined = ($Output | ForEach-Object { $_.ToString() }) -join "`n"
    if ($Joined -notmatch [regex]::Escape($ExpectedText)) {
        throw "$Context did not include expected failure text '$ExpectedText'."
    }
}

function Assert-ReportContainsText {
    param(
        [string]$ReportPath,
        [string]$ExpectedText,
        [string]$Context
    )

    if (-not (Test-Path -LiteralPath $ReportPath)) {
        throw "$Context report does not exist: $ReportPath"
    }
    $Text = Get-Content -LiteralPath $ReportPath -Raw
    if ($Text -notmatch [regex]::Escape($ExpectedText)) {
        throw "$Context report did not include expected text '$ExpectedText': $ReportPath"
    }
}

function Get-MaterialValidationAsset {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "passed" -or [bool]$Report.unknown_is_pass) {
        throw "Composable material graph validation did not pass with unknown_is_pass=false: $ReportPath status=$($Report.status)"
    }
    $Asset = @($Report.assets | Where-Object { $_.domain -eq "materials" } | Select-Object -First 1)
    if ($Asset.Count -le 0) {
        throw "Composable material graph validation did not include a material asset: $ReportPath"
    }
    return $Asset[0]
}

function Assert-MaterialRootInputSource {
    param(
        [object]$Domain,
        [string]$InputName,
        [string]$ExpectedSourceClass
    )

    $Input = @($Domain.graph.material_inputs | Where-Object {
        [string]$_.field -eq $InputName -and [bool]$_.connected
    } | Select-Object -First 1)
    if ($Input.Count -le 0) {
        throw "Composable material graph root input is not connected: input=$InputName"
    }
    if ($ExpectedSourceClass -and [string]$Input[0].source_expression_class -ne $ExpectedSourceClass) {
        throw "Composable material graph root input has unexpected source: input=$InputName expected=$ExpectedSourceClass actual=$($Input[0].source_expression_class)"
    }
}

function Assert-ComposableGraphValidation {
    param(
        [string]$ReportPath,
        [string]$Acceptance,
        [string[]]$ExpectedNodeClasses,
        [string]$RootInput,
        [string]$RootSourceClass = ""
    )

    $Asset = Get-MaterialValidationAsset $ReportPath
    $Domain = $Asset.domain_report
    if (-not $Domain -or $Domain.compile_status -ne "passed") {
        throw "Composable material graph $Acceptance did not compile: $ReportPath compile=$($Domain.compile_status)"
    }
    if (-not $Domain.graph -or $Domain.graph.status -ne "extracted") {
        throw "Composable material graph $Acceptance missing extracted graph evidence: $ReportPath"
    }
    if ([int]$Domain.graph.node_count -lt $ExpectedNodeClasses.Count) {
        throw "Composable material graph $Acceptance has too few nodes: $ReportPath nodes=$($Domain.graph.node_count)"
    }
    $Classes = @($Domain.graph.nodes | ForEach-Object { [string]$_.class })
    foreach ($Class in $ExpectedNodeClasses) {
        if ($Classes -notcontains $Class) {
            throw "Composable material graph $Acceptance missing node class ${Class}: $ReportPath classes=$($Classes -join ',')"
        }
    }
    Assert-MaterialRootInputSource $Domain $RootInput $RootSourceClass
    return $Domain
}

function Assert-ComposableMaterialObservation {
    param(
        [string]$AssetPath
    )

    $ObservationReport = Invoke-CodexUefnReport @(
        "observe",
        "--asset", $AssetPath,
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-ObservationReport $ObservationReport @("material_graph_summary", "material_preview_thumbnail", "material_preview_scene_render")
    Assert-LiveMaterialPreviewSceneObservation $ObservationReport
    return $ObservationReport
}

function Assert-MaterialFunctionKindValidation {
    param(
        [string]$ReportPath,
        [string]$ExpectedUsage
    )

    $Report = Get-Content $ReportPath -Raw | ConvertFrom-Json
    if ($Report.status -ne "passed" -or [bool]$Report.unknown_is_pass) {
        throw "Material function validation did not pass with unknown_is_pass=false: $ReportPath status=$($Report.status)"
    }
    $Asset = @($Report.assets | Where-Object { $_.domain -eq "material_functions" } | Select-Object -First 1)
    if ($Asset.Count -le 0) {
        throw "Material function validation did not include a material function asset: $ReportPath"
    }
    if ([string]$Asset[0].domain_report.usage -ne $ExpectedUsage) {
        throw "Material function usage mismatch: $ReportPath expected=$ExpectedUsage actual=$($Asset[0].domain_report.usage)"
    }
}

function Assert-LayerStackGraphValidation {
    param(
        [string]$ReportPath,
        [string[]]$ExpectedLayers,
        [string[]]$ExpectedBlends
    )

    $Asset = Get-MaterialValidationAsset $ReportPath
    $Domain = $Asset.domain_report
    if (-not [bool]$Domain.use_material_attributes) {
        throw "Layer-stack material did not enable material attributes: $ReportPath"
    }
    if ($Domain.compile_status -ne "passed") {
        throw "Layer-stack material did not compile: $ReportPath compile=$($Domain.compile_status)"
    }
    if ([int]$Domain.graph.material_attribute_layer_stack_count -ne 1 -or [int]$Domain.graph.valid_material_attribute_layer_stack_count -ne 1) {
        throw "Layer-stack validation did not prove one valid MaterialAttributeLayers node: $ReportPath count=$($Domain.graph.material_attribute_layer_stack_count) valid=$($Domain.graph.valid_material_attribute_layer_stack_count)"
    }
    if ([int]$Domain.graph.node_count -eq 3 -and [int]$Domain.graph.edge_count -eq 1) {
        throw "Layer-stack validation still resembles the old collapsed graph: $ReportPath nodes=$($Domain.graph.node_count) edges=$($Domain.graph.edge_count)"
    }
    Assert-MaterialRootInputSource $Domain "MaterialAttributes" "MaterialExpressionMaterialAttributeLayers"

    $StackNode = @($Domain.graph.nodes | Where-Object { $_.class -eq "MaterialExpressionMaterialAttributeLayers" } | Select-Object -First 1)
    if ($StackNode.Count -le 0 -or -not $StackNode[0].material_layer_stack) {
        throw "Layer-stack validation did not expose material_layer_stack node evidence: $ReportPath"
    }
    $Stack = $StackNode[0].material_layer_stack
    if ($Stack.status -ne "checked" -or -not [bool]$Stack.count_valid -or -not [bool]$Stack.editor_only_counts_valid -or -not [bool]$Stack.layer_graph_built) {
        throw "Layer-stack invariant evidence is not checked: $ReportPath status=$($Stack.status) count_valid=$($Stack.count_valid) editor_counts=$($Stack.editor_only_counts_valid) built=$($Stack.layer_graph_built)"
    }
    if ([int]$Stack.layer_count -ne $ExpectedLayers.Count -or [int]$Stack.blend_count -ne $ExpectedBlends.Count) {
        throw "Layer-stack count mismatch: $ReportPath layers=$($Stack.layer_count) blends=$($Stack.blend_count)"
    }
    $LayerPaths = @($Stack.layers | ForEach-Object { [string]$_.asset_path })
    foreach ($Layer in $ExpectedLayers) {
        if (-not (@($LayerPaths | Where-Object { $_ -match [regex]::Escape($Layer) }).Count -gt 0)) {
            throw "Layer-stack missing expected layer function: $ReportPath layer=$Layer"
        }
    }
    $BlendPaths = @($Stack.blends | ForEach-Object { [string]$_.asset_path })
    foreach ($Blend in $ExpectedBlends) {
        if (-not (@($BlendPaths | Where-Object { $_ -match [regex]::Escape($Blend) }).Count -gt 0)) {
            throw "Layer-stack missing expected blend function: $ReportPath blend=$Blend"
        }
    }
}

function Get-ReportPathsFromOutput {
    param(
        [string[]]$Output
    )

    return @(
        $Output |
            ForEach-Object { $_.ToString().Trim() } |
            Where-Object { $_ -match "\.codexuefn[\\/]+reports[\\/]+.+\.json$" } |
            ForEach-Object {
                if ([System.IO.Path]::IsPathRooted($_)) {
                    $_
                }
                else {
                    Join-Path $RepoRoot $_
                }
            }
    )
}

function Assert-UefnOperatorActivationGuidance {
    param(
        [object]$Report,
        [string]$ReportPath
    )

    $Guidance = $Report.operatorActivationGuidance
    if (-not $Guidance) {
        throw "UEFN report is missing operatorActivationGuidance: $ReportPath"
    }
    if ($Guidance.required_runtime_mode -ne "live_loaded_uefn_editor_python_bridge") {
        throw "UEFN operator guidance has unexpected required runtime mode '$($Guidance.required_runtime_mode)': $ReportPath"
    }
    if ([bool]$Guidance.python_console_input_mode_required -ne $true) {
        throw "UEFN operator guidance does not require Python console input mode: $ReportPath"
    }
    foreach ($FalseField in @("tools_enable_python_is_sufficient", "visible_output_log_is_sufficient", "settings_level_python_is_sufficient")) {
        if ([bool]$Guidance.$FalseField) {
            throw "UEFN operator guidance incorrectly allows weak runtime evidence via ${FalseField}: $ReportPath"
        }
    }

    $PythonModeText = "$($Guidance.python_console_input_mode)"
    if (-not $PythonModeText -or $PythonModeText -notmatch "(?i)Python mode") {
        throw "UEFN operator guidance does not clearly identify Python console mode: $ReportPath"
    }
    $CmdModeText = "$($Guidance.cmd_console_input_mode)"
    if (-not $CmdModeText -or $CmdModeText -notmatch "(?i)(default|cmd|ue)" -or $CmdModeText -notmatch "UnrealConsoleCommand") {
        throw "UEFN operator guidance does not clearly separate Cmd/UE console commands: $ReportPath"
    }

    $SuccessRequiresText = (@($Guidance.success_requires) | ForEach-Object { "$_" }) -join "`n"
    foreach ($RequiredEvidence in @("Python interpreter initialization", "HTTP bridge listener", "pending bridge report", "Python remote")) {
        if ($SuccessRequiresText -notmatch [regex]::Escape($RequiredEvidence)) {
            throw "UEFN operator guidance is missing success evidence '$RequiredEvidence': $ReportPath"
        }
    }

    $SequenceText = (@($Guidance.preferred_activation_sequence) | ForEach-Object { "$_" }) -join "`n"
    if ($SequenceText -notmatch "(?i)select Python" -or $SequenceText -notmatch "UnrealConsoleCommand") {
        throw "UEFN operator guidance does not preserve Python-vs-Cmd activation sequence: $ReportPath"
    }

    $NotesText = (@($Guidance.notes) | ForEach-Object { "$_" }) -join "`n"
    if ($NotesText -notmatch "(?i)settings-level evidence" -or $NotesText -notmatch "(?i)do not bypass interpreter initialization") {
        throw "UEFN operator guidance notes no longer document the interpreter-initialization boundary: $ReportPath"
    }
}

function Assert-UefnReadinessReport {
    param(
        [string]$ReportPath,
        [int]$ExitCode
    )

    $Report = Get-Content -Raw -LiteralPath $ReportPath | ConvertFrom-Json
    if ($Report.mode -ne "uefn_readiness") {
        throw "UEFN readiness report has unexpected mode '$($Report.mode)': $ReportPath"
    }
    if ($Report.status -eq "passed" -and $ExitCode -ne 0) {
        throw "UEFN readiness report passed but command exited ${ExitCode}: $ReportPath"
    }
    if ($Report.status -in @("failed", "attention") -and $ExitCode -eq 0) {
        throw "UEFN readiness report $($Report.status) but command exited 0: $ReportPath"
    }
    if ($Report.status -notin @("passed", "failed", "attention")) {
        throw "UEFN readiness report has unsupported status '$($Report.status)': $ReportPath"
    }
    Assert-UefnOperatorActivationGuidance $Report $ReportPath

    $RequiredChecks = @(
        "uefn_project",
        "uefn_root",
        "uefn_content_path",
        "uefn_executable",
        "uefn_python",
        "remote_execution_py",
        "project_python_enabled",
        "startup_bridge",
        "startup_init"
    )
    foreach ($CheckName in $RequiredChecks) {
        $Check = @($Report.checks | Where-Object { $_.name -eq $CheckName } | Select-Object -Last 1)[0]
        if (-not $Check -or $Check.passed -ne $true) {
            throw "UEFN readiness required check did not pass: $CheckName in $ReportPath"
        }
    }

    if ($Report.configVerification.status -ne "passed") {
        throw "UEFN readiness config verification did not pass: $ReportPath"
    }
    if (-not $Report.revisionControlIgnore -or $Report.revisionControlIgnore.covers_content_python -ne $true) {
        throw "UEFN readiness did not prove .urcignore covers verification-only Content/Python bridge files: $ReportPath"
    }
    $SyntaxChecks = @($Report.pythonSyntaxChecks)
    if ($SyntaxChecks.Count -lt 2) {
        throw "UEFN readiness did not record both startup Python syntax checks: $ReportPath"
    }
    foreach ($SyntaxCheck in $SyntaxChecks) {
        if ($SyntaxCheck.passed -ne $true -or $SyntaxCheck.status -ne "passed") {
            throw "UEFN readiness syntax check did not pass: $($SyntaxCheck.label) in $ReportPath"
        }
    }

    $IssueCodes = @($Report.issues | ForEach-Object { $_.code })
    $WarningCodes = @($Report.warnings | ForEach-Object { $_.code })
    $RuntimeRestartRequired = [bool]$Report.runtimeDiagnostics.restart_required_for_running_processes
    $ManualBridgeCanRun = $false
    if ($Report.manualBridgeActivation) {
        $ManualBridgeCanRun = [bool]$Report.manualBridgeActivation.can_run_in_current_editor
    }
    if (-not $Report.currentCrashSession -or -not $Report.currentCrashSession.crash_loop_assessment) {
        throw "UEFN readiness report is missing current crash-loop diagnostics: $ReportPath"
    }
    $CurrentCrashLoopStatus = [string]$Report.currentCrashSession.crash_loop_assessment.status
    if ([string]::IsNullOrWhiteSpace($CurrentCrashLoopStatus)) {
        throw "UEFN readiness report has an empty current crash-loop status: $ReportPath"
    }
    if (-not $Report.packageLoadVerificationReadiness -or [string]::IsNullOrWhiteSpace([string]$Report.packageLoadVerificationReadiness.current_crash_loop_status)) {
        throw "UEFN readiness package-load summary is missing current_crash_loop_status: $ReportPath"
    }
    if ([bool]$Report.currentCrashSession.crash_loop_assessment.current_session_crash_loop_detected) {
        throw "UEFN readiness detected a current-session crash loop; inspect currentCrashSession before continuing: $ReportPath"
    }
    if ([string]$Report.packageLoadVerificationReadiness.current_crash_loop_status -ne $CurrentCrashLoopStatus) {
        throw "UEFN readiness package-load crash-loop status does not match currentCrashSession: $ReportPath"
    }
    if ($Report.status -eq "failed") {
        $UnexpectedIssues = @($IssueCodes | Where-Object { $_ -ne "uefn.readiness_requires_editor_restart" })
        if ($UnexpectedIssues.Count -gt 0) {
            throw "UEFN readiness failed with unexpected issue code(s): $($UnexpectedIssues -join ', ') in $ReportPath"
        }
        if ($IssueCodes -notcontains "uefn.readiness_requires_editor_restart") {
            throw "UEFN readiness failed without the explicit stale-editor restart issue: $ReportPath"
        }
        if (-not $RuntimeRestartRequired) {
            throw "UEFN readiness reported restart issue but runtime diagnostics do not require restart: $ReportPath"
        }
        if ($ManualBridgeCanRun) {
            throw "UEFN readiness reported restart-required failure even though the manual bridge can run in the current editor: $ReportPath"
        }
    }
    elseif ($Report.status -eq "attention") {
        if ($IssueCodes.Count -gt 0) {
            throw "UEFN readiness attention state must not carry blocking host issues: $($IssueCodes -join ', ') in $ReportPath"
        }
        if (-not $Report.packageLoadVerificationReadiness) {
            throw "UEFN readiness attention report is missing packageLoadVerificationReadiness: $ReportPath"
        }
        if ($Report.hostPreflightStatus -ne "passed") {
            throw "UEFN readiness attention report did not preserve hostPreflightStatus=passed: $ReportPath"
        }
        if ([bool]$Report.packageLoadVerificationReadiness.runtime_available_now) {
            throw "UEFN readiness attention report says a package-load runtime is available: $ReportPath"
        }
        $PackageBlockingCodes = @($Report.packageLoadVerificationReadiness.blocking_diagnostic_codes)
        if ($PackageBlockingCodes.Count -eq 0) {
            throw "UEFN readiness attention report did not record package-load blocking diagnostic codes: $ReportPath"
        }
        if ($Report.packageLoadVerificationReadiness.status -notin @(
            "manual_bridge_activation_required",
            "python_interpreter_not_initialized",
            "python_activation_not_observed",
            "python_probe_observed_bridge_not_started",
            "needs_open_uefn_editor",
            "not_available"
        )) {
            throw "UEFN readiness attention report has unexpected package-load readiness status '$($Report.packageLoadVerificationReadiness.status)': $ReportPath"
        }
        if ($Report.packageLoadVerificationReadiness.status -eq "python_interpreter_not_initialized" -and
            $PackageBlockingCodes -notcontains "uefn.readiness_python_interpreter_not_initialized") {
            throw "UEFN readiness attention report did not attach the interpreter-initialization blocker to packageLoadVerificationReadiness: $ReportPath"
        }
        if ($Report.packageLoadVerificationReadiness.status -eq "manual_bridge_activation_required") {
            if ($PackageBlockingCodes -notcontains "uefn.readiness_manual_bridge_activation_required") {
                throw "UEFN readiness attention report did not attach the manual bridge activation blocker to packageLoadVerificationReadiness: $ReportPath"
            }
            $CanRunManualBridge = [bool]$Report.packageLoadVerificationReadiness.manual_bridge_can_run_in_current_editor
            $CanActivateManualBridge = [bool]$Report.packageLoadVerificationReadiness.manual_bridge_can_activate_in_current_editor
            if (-not ($CanRunManualBridge -or $CanActivateManualBridge)) {
                throw "UEFN readiness reported manual_bridge_activation_required without a proven manual bridge run or activation path: $ReportPath"
            }
        }
        if (-not $Report.pythonActivationSurface) {
            throw "UEFN readiness attention report is missing pythonActivationSurface diagnostics: $ReportPath"
        }
        $CmdLinkProbe = $Report.pythonActivationSurface.cmdlink_activation_probe
        if ($CmdLinkProbe) {
            if ([bool]$CmdLinkProbe.unknown_command_is_pass) {
                throw "UEFN CmdLink diagnostic allowed an unknown command to count as a pass: $ReportPath"
            }
            if ([bool]$CmdLinkProbe.is_full_package_load_verification -or [bool]$CmdLinkProbe.package_load_verification_runtime_proven) {
                throw "UEFN CmdLink diagnostic incorrectly claims full package-load verification: $ReportPath"
            }
            if ($CmdLinkProbe.status -eq "connected_python_not_observed" -and $CmdLinkProbe.classification -ne "cmdlink_unreal_console_only_python_deferred_or_uninitialized") {
                throw "UEFN CmdLink diagnostic has unexpected non-observed classification '$($CmdLinkProbe.classification)': $ReportPath"
            }
        }
        $UiAutomationArtifacts = @(Get-ChildItem -LiteralPath (Join-Path $RepoRoot ".codexuefn\logs") -Filter "uefn-ui-automation-discovery-*.json" -ErrorAction SilentlyContinue)
        if ($UiAutomationArtifacts.Count -gt 0) {
            $ManualUiProbeEvidence = $Report.pythonActivationSurface.manual_ui_probe_evidence
            if (-not $ManualUiProbeEvidence) {
                throw "UEFN readiness attention report is missing manual_ui_probe_evidence while UI Automation discovery artifacts exist: $ReportPath"
            }
            $ManualUiProbeProperties = @($ManualUiProbeEvidence.PSObject.Properties.Name)
            foreach ($RequiredUiField in @("ui_automation_probe_count", "ui_automation_activation_control_match_count", "ui_automation_no_activation_controls_count")) {
                if ($ManualUiProbeProperties -notcontains $RequiredUiField) {
                    throw "UEFN readiness manual_ui_probe_evidence is missing ${RequiredUiField}: $ReportPath"
                }
            }
            if ([int]$ManualUiProbeEvidence.ui_automation_probe_count -lt 1) {
                throw "UEFN readiness did not summarize existing UI Automation discovery artifacts: $ReportPath"
            }
        }
        $ColdBootEvidence = $Report.pythonActivationSurface.cold_boot_activation_evidence
        if (-not $ColdBootEvidence) {
            throw "UEFN readiness attention report is missing cold_boot_activation_evidence: $ReportPath"
        }
        if (-not $RuntimeRestartRequired -and [bool]$ColdBootEvidence.init_unreal_not_executed_after_cold_boot) {
            if ($ColdBootEvidence.status -ne "cold_boot_without_python_init_or_init_unreal_execution") {
                throw "UEFN readiness cold-boot evidence has unexpected status '$($ColdBootEvidence.status)': $ReportPath"
            }
            if ([bool]$ColdBootEvidence.startup_init_exists -ne $true -or [bool]$ColdBootEvidence.startup_bridge_exists -ne $true) {
                throw "UEFN readiness cold-boot evidence did not preserve generated bridge file existence: $ReportPath"
            }
        }
        $ActivationBlocker = $Report.pythonActivationSurface.activation_blocker_classification
        if (-not $ActivationBlocker) {
            throw "UEFN readiness attention report is missing activation_blocker_classification: $ReportPath"
        }
        if ($ActivationBlocker.runtime_mode_others_use -ne "live_loaded_editor_python_bridge") {
            throw "UEFN readiness activation blocker did not record the live-editor bridge runtime used by working projects: $ReportPath"
        }
        if ([bool]$ActivationBlocker.ue_authoring_export_runtime_is_wrong) {
            throw "UEFN readiness activation blocker incorrectly says the UE authoring/export runtime is wrong: $ReportPath"
        }
        if ([bool]$ActivationBlocker.settings_level_python_is_sufficient -or
            [bool]$ActivationBlocker.udp_messaging_is_sufficient -or
            [bool]$ActivationBlocker.command_line_python_flags_are_sufficient -or
            [bool]$ActivationBlocker.reflection_is_full_package_load_proof) {
            throw "UEFN readiness activation blocker allows weak UEFN evidence to satisfy full package-load verification: $ReportPath"
        }
        if ($Report.packageLoadVerificationReadiness.status -eq "python_interpreter_not_initialized") {
            if ($ActivationBlocker.status -ne "settings_level_python_without_interpreter_initialization") {
                throw "UEFN readiness activation blocker has unexpected status '$($ActivationBlocker.status)' for interpreter-not-initialized state: $ReportPath"
            }
            $MissingRuntimeEvidence = @($ActivationBlocker.missing_runtime_evidence)
            foreach ($RequiredMissing in @("python_interpreter_initialized", "http_bridge_listener", "uefn_owned_python_remote_execution_socket")) {
                if ($MissingRuntimeEvidence -notcontains $RequiredMissing) {
                    throw "UEFN readiness activation blocker did not preserve missing runtime evidence '$RequiredMissing': $ReportPath"
                }
            }
        }
    }
    else {
        if ($IssueCodes.Count -gt 0) {
            throw "UEFN readiness passed with issues present: $($IssueCodes -join ', ') in $ReportPath"
        }
        if ($RuntimeRestartRequired -and $ManualBridgeCanRun) {
            if ($WarningCodes -notcontains "uefn.readiness_manual_bridge_available_current_editor") {
                throw "UEFN readiness passed in current-editor manual bridge mode without the explicit manual-bridge warning: $ReportPath"
            }
            if ($Report.verificationRuntimePath.status -ne "manual_current_editor_available") {
                throw "UEFN readiness did not record manual_current_editor_available runtime path: $ReportPath"
            }
        }
    }

    if ($Report.pending -and $Report.pending.linked_report) {
        $LinkedProperties = @($Report.pending.linked_report.PSObject.Properties.Name)
        if ($LinkedProperties -notcontains "pending_provenance_passed") {
            throw "UEFN readiness pending linked report did not include pending_provenance_passed: $ReportPath"
        }
        if ($LinkedProperties -notcontains "pending_provenance_reason") {
            throw "UEFN readiness pending linked report did not include pending_provenance_reason: $ReportPath"
        }
        if ($Report.pending.passed -eq $true -and $Report.pending.linked_report.pending_provenance_passed -ne $true) {
            throw "UEFN readiness marked pending verification passed without linked startup-bridge provenance: $ReportPath"
        }
    }
}

function Assert-UefnPythonModeReport {
    param(
        [string]$ReportPath,
        [int]$ExitCode,
        [string]$ExpectedStatus,
        [bool]$ExpectMutationRequested,
        [bool]$ExpectBackup,
        [bool]$ExpectFailure
    )

    $Report = Get-Content -Raw -LiteralPath $ReportPath | ConvertFrom-Json
    if ($Report.mode -ne "uefn_python_mode") {
        throw "UEFN Python mode report has unexpected mode '$($Report.mode)': $ReportPath"
    }
    if ($Report.status -ne $ExpectedStatus) {
        throw "UEFN Python mode report has unexpected status '$($Report.status)', expected '$ExpectedStatus': $ReportPath"
    }
    if ($ExpectFailure -and $ExitCode -eq 0) {
        throw "UEFN Python mode failure report exited 0: $ReportPath"
    }
    if (-not $ExpectFailure -and $ExitCode -ne 0) {
        throw "UEFN Python mode report exited ${ExitCode}: $ReportPath"
    }
    if ([bool]$Report.mutationRequested -ne $ExpectMutationRequested) {
        throw "UEFN Python mode mutationRequested mismatch in $ReportPath"
    }
    if ([bool]$Report.changed) {
        throw "UEFN Python mode smoke must not mutate settings: $ReportPath"
    }
    if ([bool]$Report.settingsChangeCanProvePythonInitialization) {
        throw "UEFN Python mode report incorrectly treats settings as interpreter proof: $ReportPath"
    }
    if (-not $Report.before -or -not $Report.after) {
        throw "UEFN Python mode report did not include before/after diagnostics: $ReportPath"
    }
    foreach ($Field in @("bValkyrieRestrictiveMode", "bSaveValkyrieRestrictiveMode", "enablePythonOverride")) {
        if (@($Report.before.PSObject.Properties.Name) -notcontains $Field) {
            throw "UEFN Python mode before diagnostics missing ${Field}: $ReportPath"
        }
        if (@($Report.after.PSObject.Properties.Name) -notcontains $Field) {
            throw "UEFN Python mode after diagnostics missing ${Field}: $ReportPath"
        }
        if ("$($Report.before.$Field)" -ne "$($Report.after.$Field)") {
            throw "UEFN Python mode smoke changed ${Field}: $ReportPath"
        }
    }
    if (-not $Report.runtimeDiagnostics -or -not $Report.runtimeDiagnostics.local_project_python_user_setting) {
        throw "UEFN Python mode report did not include local project Python runtime diagnostics: $ReportPath"
    }
    if ($Report.runtimeDiagnostics.local_project_python_user_setting.status -ne "passed") {
        throw "UEFN Python mode local project Python user setting is not passed: $ReportPath"
    }
    if ($ExpectBackup) {
        if (-not $Report.backupPath -or -not (Test-Path -LiteralPath $Report.backupPath)) {
            throw "UEFN Python mode backup was not written: $ReportPath"
        }
        if ($Report.settingsPath -and (Test-Path -LiteralPath $Report.settingsPath)) {
            $CurrentHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $Report.settingsPath).Hash
            $BackupHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $Report.backupPath).Hash
            if ($CurrentHash -ne $BackupHash) {
                throw "UEFN Python mode backup does not match current settings: $ReportPath"
            }
        }
    }

    $IssueCodes = @($Report.issues | ForEach-Object { $_.code })
    if ($ExpectedStatus -eq "blocked_running_editor") {
        if ($IssueCodes -notcontains "uefn.python_mode_running_editor_write_refused") {
            throw "UEFN Python mode running-editor refusal did not include the expected issue code: $ReportPath"
        }
        if ([int]$Report.runningUefnProcessCount -le 0) {
            throw "UEFN Python mode reported running-editor refusal without a running UEFN process: $ReportPath"
        }
    }
    elseif ($IssueCodes.Count -gt 0) {
        throw "UEFN Python mode non-failure report included issues: $($IssueCodes -join ', ') in $ReportPath"
    }
}

function Invoke-UefnPythonModeGate {
    $DryRunResult = Invoke-CodexUefnReportAnyExit @("uefn-python-mode", "--dry-run", "--set-restrictive-mode", "false")
    Assert-UefnPythonModeReport $DryRunResult.ReportPath $DryRunResult.ExitCode "dry_run" $true $false $false
    Write-Host "UEFN Python mode dry-run report: $($DryRunResult.ReportPath)"

    $BackupResult = Invoke-CodexUefnReportAnyExit @("uefn-python-mode", "--backup-only")
    Assert-UefnPythonModeReport $BackupResult.ReportPath $BackupResult.ExitCode "backup_created" $false $true $false
    Write-Host "UEFN Python mode backup report: $($BackupResult.ReportPath)"

    $BackupReport = Get-Content -Raw -LiteralPath $BackupResult.ReportPath | ConvertFrom-Json
    if ([int]$BackupReport.runningUefnProcessCount -gt 0) {
        $BlockedResult = Invoke-CodexUefnReportAnyExit @("uefn-python-mode", "--set-restrictive-mode", "false")
        Assert-UefnPythonModeReport $BlockedResult.ReportPath $BlockedResult.ExitCode "blocked_running_editor" $true $false $true
        Write-Host "UEFN Python mode running-editor refusal report: $($BlockedResult.ReportPath)"
    }
    else {
        Write-Host "UEFN Python mode running-editor refusal skipped: no UEFN process is currently running."
    }
}

function Assert-UefnPendingStatusReport {
    param(
        [string]$ReportPath,
        [int]$ExitCode
    )

    $Report = Get-Content -Raw -LiteralPath $ReportPath | ConvertFrom-Json
    if ($Report.mode -ne "verify_uefn_pending_status") {
        throw "UEFN pending-status report has unexpected mode '$($Report.mode)': $ReportPath"
    }
    if ($Report.status -eq "passed" -and $ExitCode -ne 0) {
        throw "UEFN pending-status report passed but command exited ${ExitCode}: $ReportPath"
    }
    if ($Report.status -eq "failed" -and $ExitCode -eq 0) {
        throw "UEFN pending-status report failed but command exited 0: $ReportPath"
    }
    if ($Report.status -notin @("passed", "failed")) {
        throw "UEFN pending-status report has unsupported status '$($Report.status)': $ReportPath"
    }

    if (-not $Report.bridge -or -not $Report.bridge.host_runtime_diagnostics) {
        throw "UEFN pending-status report did not include host runtime diagnostics: $ReportPath"
    }
    if (-not $Report.bridge.startup_restart_gate) {
        throw "UEFN pending-status report did not include startup_restart_gate: $ReportPath"
    }
    if (-not $Report.bridge.startup_bridge_status_path) {
        throw "UEFN pending-status report did not record startup bridge status path: $ReportPath"
    }

    $Gate = $Report.bridge.startup_restart_gate
    $RuntimeRestartRequired = [bool]$Report.bridge.host_runtime_diagnostics.restart_required_for_running_processes
    $LocalProjectPythonPermissionReloadRequired = [bool]$Gate.local_project_python_permission_reload_required
    if ([bool]$Gate.restart_required -ne $RuntimeRestartRequired) {
        throw "UEFN pending-status restart gate disagrees with host runtime diagnostics: $ReportPath"
    }
    $ManualBridgeCanRun = [bool]$Gate.manual_bridge_can_run_without_restart
    $ManualBridgeCanActivate = [bool]$Gate.manual_bridge_can_activate_without_restart
    $ExpectedCanCompleteWithoutRestart = (-not $RuntimeRestartRequired) -or $ManualBridgeCanRun -or $ManualBridgeCanActivate
    if ([bool]$Gate.can_complete_pending_startup_without_editor_restart -ne $ExpectedCanCompleteWithoutRestart) {
        throw "UEFN pending-status restart gate has inconsistent can_complete flag: $ReportPath"
    }

    $IssueCodes = @($Report.issues | ForEach-Object { $_.code })
    $HasWait = $Report.PSObject.Properties.Name -contains "wait"
    if ($RuntimeRestartRequired) {
        if ($Report.status -ne "failed" -or $ExitCode -eq 0) {
            throw "UEFN pending-status should fail until a passing in-UEFN report exists: $ReportPath"
        }

        if ($Report.pending_exists -eq $true -and $Report.pending) {
            $PendingStatus = "$($Report.pending.status)".Trim().ToLowerInvariant()
            if ($ManualBridgeCanRun -or $ManualBridgeCanActivate) {
                if ($ManualBridgeCanRun) {
                    if ($Gate.status -ne "manual_bridge_available") {
                        throw "UEFN pending-status restart gate should expose manual_bridge_available when current-editor bridge can run: $ReportPath"
                    }
                }
                elseif ($Gate.status -ne "manual_bridge_activation_available") {
                    throw "UEFN pending-status restart gate should expose manual_bridge_activation_available when current-editor bridge can be activated: $ReportPath"
                }
                if ($HasWait -and $Report.wait.outcome -eq "blocked_restart_required") {
                    throw "UEFN pending-status wait should not fail fast for restart when the manual bridge can run or be activated: $ReportPath"
                }
                if ($PendingStatus -in @("queued", "pending", "retry")) {
                    $ExpectedManualIssue = if ($ManualBridgeCanRun) {
                        "uefn.pending_manual_bridge_required_current_editor"
                    }
                    else {
                        "uefn.pending_manual_bridge_activation_required"
                    }
                    if ($IssueCodes -notcontains $ExpectedManualIssue) {
                        throw "UEFN pending-status queued request did not include explicit current-editor manual bridge issue '$ExpectedManualIssue': $ReportPath"
                    }
                }
            }
            else {
                if ($Gate.status -ne "blocked") {
                    throw "UEFN pending-status restart gate should be blocked when runtime diagnostics require restart and manual bridge is unavailable: $ReportPath"
                }
                if ($HasWait -and $Report.wait.outcome -ne "blocked_restart_required") {
                    throw "UEFN pending-status wait did not fail fast on stale-editor restart gate: $ReportPath outcome=$($Report.wait.outcome)"
                }
                if (-not $Gate.next_safe_command_after_restart) {
                    throw "UEFN pending-status blocked restart gate did not include a next safe command: $ReportPath"
                }
                if ($LocalProjectPythonPermissionReloadRequired) {
                    if ($Gate.manual_bridge_status -ne "not_available_local_project_python_reload_required") {
                        throw "UEFN pending-status local Python permission reload gate did not mark the manual bridge unavailable for that reason: $ReportPath"
                    }
                    if ($PendingStatus -in @("queued", "pending", "retry") -and $IssueCodes -notcontains "uefn.pending_local_project_python_permission_reload_required") {
                        throw "UEFN pending-status queued request did not include explicit local Python permission reload issue: $ReportPath"
                    }
                }
                if ($PendingStatus -in @("queued", "pending", "retry") -and $IssueCodes -notcontains "uefn.pending_startup_verification_requires_editor_restart") {
                    throw "UEFN pending-status queued request did not include explicit restart-required issue: $ReportPath"
                }
            }
        }
    }
    else {
        if ($Gate.status -ne "clear") {
            throw "UEFN pending-status restart gate should be clear when runtime diagnostics do not require restart: $ReportPath"
        }
        if ($HasWait -and $Report.wait.outcome -eq "blocked_restart_required") {
            throw "UEFN pending-status wait reported blocked restart even though runtime diagnostics do not require restart: $ReportPath"
        }
    }

    if ($Report.status -eq "passed" -and $IssueCodes.Count -gt 0) {
        throw "UEFN pending-status passed with issues present: $($IssueCodes -join ', ') in $ReportPath"
    }

    if ($Report.linked_report) {
        $LinkedProperties = @($Report.linked_report.PSObject.Properties.Name)
        if ($LinkedProperties -notcontains "pending_provenance_passed") {
            throw "UEFN pending-status linked report did not include pending_provenance_passed: $ReportPath"
        }
        if ($LinkedProperties -notcontains "pending_provenance_reason") {
            throw "UEFN pending-status linked report did not include pending_provenance_reason: $ReportPath"
        }
        if ($Report.status -eq "passed" -and $Report.linked_report.pending_provenance_passed -ne $true) {
            throw "UEFN pending-status passed without linked startup-bridge provenance: $ReportPath"
        }
    }
}

function Invoke-UefnReadinessGate {
    $PrepareReport = Invoke-CodexUefnReport @("prepare-uefn-bridge")
    $Prepare = Get-Content -Raw -LiteralPath $PrepareReport | ConvertFrom-Json
    if ($Prepare.status -ne "completed") {
        throw "prepare-uefn-bridge did not complete before readiness: $PrepareReport"
    }
    if (-not $Prepare.revisionControlIgnore -or $Prepare.revisionControlIgnore.covers_content_python -ne $true) {
        throw "prepare-uefn-bridge did not align .urcignore for verification-only Content/Python bridge files: $PrepareReport"
    }

    Invoke-UefnPythonModeGate

    $ReadinessResult = Invoke-CodexUefnReportAnyExit @("uefn-readiness")
    Assert-UefnReadinessReport $ReadinessResult.ReportPath $ReadinessResult.ExitCode
    Write-Host "UEFN readiness report: $($ReadinessResult.ReportPath)"

    $PendingStatusResult = Invoke-CodexUefnReportAnyExit @("verify-uefn", "--runtime", "pending-status", "--wait-seconds", "2", "--poll-seconds", "1")
    Assert-UefnPendingStatusReport $PendingStatusResult.ReportPath $PendingStatusResult.ExitCode
    Write-Host "UEFN pending-status report: $($PendingStatusResult.ReportPath)"
}

function Assert-UefnReflectionAllExportedReport {
    param(
        [string]$ReportPath,
        [int]$ExitCode,
        [string]$ExpectedSelectionMode = ""
    )

    $Report = Get-Content -Raw -LiteralPath $ReportPath | ConvertFrom-Json
    if ($Report.runtime -ne "uefn_generated_verse_asset_reflection") {
        throw "UEFN reflection report has unexpected runtime '$($Report.runtime)': $ReportPath"
    }
    if ($Report.status -eq "passed" -and $ExitCode -ne 0) {
        throw "UEFN reflection report passed but command exited ${ExitCode}: $ReportPath"
    }
    if ($Report.status -eq "failed" -and $ExitCode -eq 0) {
        throw "UEFN reflection report failed but command exited 0: $ReportPath"
    }
    if ($Report.status -notin @("passed", "failed")) {
        throw "UEFN reflection report has unsupported status '$($Report.status)': $ReportPath"
    }
    if ([bool]$Report.unknown_is_pass) {
        throw "UEFN reflection report must preserve unknown_is_pass=false: $ReportPath"
    }
    if ([int]$Report.packet_count -lt 1) {
        throw "UEFN reflection all-exported report did not include exported packets: $ReportPath"
    }
    if (@($Report.packet_paths).Count -ne [int]$Report.packet_count) {
        throw "UEFN reflection packet_paths count does not match packet_count: $ReportPath"
    }
    if ($ExpectedSelectionMode) {
        if (-not $Report.packet_selection) {
            throw "UEFN reflection report did not include packet_selection metadata: $ReportPath"
        }
        if ($Report.packet_selection.mode -ne $ExpectedSelectionMode) {
            throw "UEFN reflection report has unexpected packet_selection.mode '$($Report.packet_selection.mode)', expected '$ExpectedSelectionMode': $ReportPath"
        }
        if ([int]$Report.packet_selection.selected_package_file_count -ne @($Report.reflection_checks).Count) {
            throw "UEFN reflection packet_selection selected count does not match reflection_checks count: $ReportPath"
        }
        if ([int]$Report.packet_selection.selected_package_file_count -ne @($Report.file_checks).Count) {
            throw "UEFN reflection packet_selection selected count does not match file_checks count: $ReportPath"
        }
        if ([int]$Report.packet_selection.candidate_package_file_count -lt [int]$Report.packet_selection.selected_package_file_count) {
            throw "UEFN reflection packet_selection has fewer candidates than selected files: $ReportPath"
        }
        $Accounted = [int]$Report.packet_selection.selected_package_file_count + [int]$Report.packet_selection.skipped_package_file_count + [int]$Report.packet_selection.deduplicated_or_superseded_package_file_count
        if ($Accounted -ne [int]$Report.packet_selection.candidate_package_file_count) {
            throw "UEFN reflection packet_selection candidate accounting does not balance: $ReportPath"
        }
    }
    if (-not $Report.project_context -or [bool]$Report.project_context.identity_verified -ne $true) {
        throw "UEFN reflection report did not prove the configured UEFN project identity in the live log: $ReportPath"
    }
    if ([int]$Report.project_context.running_uefn_process_count -lt 1) {
        throw "UEFN reflection report did not observe a running UEFN process: $ReportPath"
    }
    if ([bool]$Report.project_context.reflection_output_generated_for_current_session -ne $true) {
        throw "UEFN reflection report did not prove current-session generated reflection output: $ReportPath"
    }
    if (-not $Report.bridge -or $Report.bridge.mode -ne "uefn_generated_verse_asset_reflection") {
        throw "UEFN reflection report did not preserve bridge mode metadata: $ReportPath"
    }
    if (-not $Report.bridge.host_runtime_diagnostics -or -not $Report.bridge.host_runtime_diagnostics.editor_log_evidence) {
        throw "UEFN reflection report did not include host runtime diagnostics: $ReportPath"
    }
    if (-not $Report.bridge.host_file_preflight) {
        throw "UEFN reflection report did not include host_file_preflight summary: $ReportPath"
    }
    if ([int]$Report.bridge.host_file_preflight.checked_file_count -ne @($Report.file_checks).Count) {
        throw "UEFN reflection host_file_preflight checked_file_count does not match file_checks count: $ReportPath"
    }
    if ([int]$Report.bridge.host_file_preflight.passed_file_count + [int]$Report.bridge.host_file_preflight.failed_file_count -ne @($Report.file_checks).Count) {
        throw "UEFN reflection host_file_preflight pass/fail counts do not match file_checks count: $ReportPath"
    }
    if (-not $Report.uefn_asset_reflection) {
        throw "UEFN reflection report is missing uefn_asset_reflection summary: $ReportPath"
    }

    $Reflection = $Report.uefn_asset_reflection
    if ([int]$Reflection.checked_package_count -lt 1) {
        throw "UEFN reflection report checked no migrated package files: $ReportPath"
    }
    if ([int]$Reflection.passed_package_count -lt 1) {
        throw "UEFN reflection report did not prove any exported package through UEFN-generated reflection: $ReportPath"
    }
    if ([int]$Reflection.checked_package_count -ne @($Report.reflection_checks).Count) {
        throw "UEFN reflection checked_package_count does not match reflection_checks count: $ReportPath"
    }
    if ([int]$Reflection.packet_count -ne [int]$Report.packet_count) {
        throw "UEFN reflection summary packet_count does not match report packet_count: $ReportPath"
    }
    if (-not $Reflection.type_mapping_summary) {
        throw "UEFN reflection report did not include type_mapping_summary: $ReportPath"
    }

    foreach ($Check in @($Report.reflection_checks)) {
        if (-not $Check.package) {
            throw "UEFN reflection check missing package path: $ReportPath"
        }
        if (-not $Check.type_mapping_status) {
            throw "UEFN reflection check missing type_mapping_status for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.passed -and [string]$Check.type_mapping_status -notin @("known_reflected_type")) {
            throw "UEFN reflection check passed with unsupported type mapping status '$($Check.type_mapping_status)' for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.passed -and [bool]$Check.full_package_load_verification_required) {
            throw "UEFN reflection check passed while still requiring full package-load verification for $($Check.package): $ReportPath"
        }
        if (-not [bool]$Check.passed -and -not [bool]$Check.full_package_load_verification_required) {
            throw "UEFN reflection failed check did not require full package-load verification for $($Check.package): $ReportPath"
        }
    }

    foreach ($FileCheck in @($Report.file_checks)) {
        if ($FileCheck.status -notin @("passed", "failed")) {
            throw "UEFN reflection file check has unsupported status '$($FileCheck.status)': $ReportPath"
        }
        if ($FileCheck.status -eq "passed" -and [int]$FileCheck.blocking_issue_count -ne 0) {
            throw "UEFN reflection file check passed with blocking issues: $($FileCheck.destination_file) in $ReportPath"
        }
        if ($FileCheck.status -eq "failed" -and [int]$FileCheck.blocking_issue_count -lt 1) {
            throw "UEFN reflection file check failed without blocking issue codes: $($FileCheck.destination_file) in $ReportPath"
        }
        if ([int]$FileCheck.blocking_issue_count -ne @($FileCheck.issue_codes).Count) {
            throw "UEFN reflection file check blocking_issue_count does not match issue_codes: $($FileCheck.destination_file) in $ReportPath"
        }
        if ($ExpectedSelectionMode -in @("all_exported_current_uefn_content_files", "all_exported_current_hash_backed_uefn_content_files")) {
            if ([bool]$FileCheck.inside_uefn_content -ne $true) {
                throw "UEFN current-content reflection file check includes a destination outside configured UEFN Content: $($FileCheck.destination_file) in $ReportPath"
            }
            if ([bool]$FileCheck.exists -ne $true) {
                throw "UEFN current-content reflection file check includes a missing destination: $($FileCheck.destination_file) in $ReportPath"
            }
        }
        if ($ExpectedSelectionMode -eq "all_exported_current_hash_backed_uefn_content_files") {
            if (-not $FileCheck.expected_sha256) {
                throw "UEFN hash-backed reflection file check is missing expected_sha256: $($FileCheck.destination_file) in $ReportPath"
            }
            if ($null -eq $FileCheck.expected_size_bytes) {
                throw "UEFN hash-backed reflection file check is missing expected_size_bytes: $($FileCheck.destination_file) in $ReportPath"
            }
            if ([bool]$FileCheck.sha256_matches_expected -ne $true) {
                throw "UEFN hash-backed reflection file check did not match expected SHA-256: $($FileCheck.destination_file) in $ReportPath"
            }
            if ([bool]$FileCheck.size_matches_expected -ne $true) {
                throw "UEFN hash-backed reflection file check did not match expected size: $($FileCheck.destination_file) in $ReportPath"
            }
            if ($FileCheck.status -ne "passed") {
                throw "UEFN hash-backed reflection file check failed host preflight: $($FileCheck.destination_file) in $ReportPath"
            }
        }
    }

    $IssueCodes = @($Report.issues | ForEach-Object { $_.code })
    if ($Report.status -eq "failed") {
        if ($IssueCodes.Count -lt 1) {
            throw "UEFN reflection failed without explicit issue codes: $ReportPath"
        }
        foreach ($Issue in @($Report.issues)) {
            $Code = "$($Issue.code)"
            if ($Code -notlike "uefn.reflection_*" -and $Code -notlike "uefn.host_preflight_*") {
                throw "UEFN reflection failed with unexpected issue code '$Code': $ReportPath"
            }
            if ($ExpectedSelectionMode -in @("all_exported_current_uefn_content_files", "all_exported_current_hash_backed_uefn_content_files") -and
                $Code -in @("uefn.host_preflight_file_missing", "uefn.host_preflight_path_outside_content")) {
                throw "UEFN current-content reflection failed with an issue that should have been filtered before verification: $Code in $ReportPath"
            }
            if ($ExpectedSelectionMode -eq "all_exported_current_hash_backed_uefn_content_files" -and $Code -like "uefn.host_preflight_*") {
                throw "UEFN hash-backed reflection failed host preflight even though selected rows should have current expected hash/size evidence: $Code in $ReportPath"
            }
            if ($Code -like "uefn.reflection_*") {
                if (-not $Issue.details -or [bool]$Issue.details.full_package_load_verification_required -ne $true) {
                    throw "UEFN reflection issue did not preserve full_package_load_verification_required=true: $($Issue.code) in $ReportPath"
                }
            }
            if ($Code -like "uefn.host_preflight_*" -and -not $Issue.destination_file) {
                throw "UEFN host-preflight issue did not preserve destination_file: $($Issue.code) in $ReportPath"
            }
        }
    }
    elseif ($IssueCodes.Count -gt 0) {
        throw "UEFN reflection passed with issues present: $($IssueCodes -join ', ') in $ReportPath"
    }

    if ($ExpectedSelectionMode -eq "all_exported_current_hash_backed_uefn_content_files") {
        if ([bool]$Report.packet_selection.hash_backed_current_uefn_content_files_only -ne $true) {
            throw "UEFN hash-backed reflection report did not mark hash_backed_current_uefn_content_files_only=true: $ReportPath"
        }
        if ([bool]$Report.packet_selection.requires_expected_destination_sha256 -ne $true -or
            [bool]$Report.packet_selection.requires_expected_destination_size_bytes -ne $true) {
            throw "UEFN hash-backed reflection report did not mark expected hash/size requirements: $ReportPath"
        }
        if ([int]$Report.packet_selection.skipped_hash_evidence_missing_count -lt 1) {
            throw "UEFN hash-backed reflection report did not expose skipped legacy rows with missing hash evidence: $ReportPath"
        }
        if ([int]$Report.bridge.host_file_preflight.failed_file_count -ne 0) {
            throw "UEFN hash-backed reflection host preflight should have no failed selected files: $ReportPath"
        }
    }
}

function Invoke-UefnReflectionAllExportedGate {
    $ReflectionResult = Invoke-CodexUefnReportAnyExit @("verify-uefn", "--packet", "all-exported", "--runtime", "reflection")
    Assert-UefnReflectionAllExportedReport $ReflectionResult.ReportPath $ReflectionResult.ExitCode "packet_paths"
    Write-Host "UEFN all-exported reflection report: $($ReflectionResult.ReportPath)"
}

function Invoke-UefnReflectionCurrentContentGate {
    $ReflectionResult = Invoke-CodexUefnReportAnyExit @("verify-uefn", "--packet", "all-exported-current-content", "--runtime", "reflection")
    Assert-UefnReflectionAllExportedReport $ReflectionResult.ReportPath $ReflectionResult.ExitCode "all_exported_current_uefn_content_files"
    Write-Host "UEFN current-content reflection report: $($ReflectionResult.ReportPath)"
}

function Invoke-UefnReflectionCurrentHashBackedGate {
    $ReflectionResult = Invoke-CodexUefnReportAnyExit @("verify-uefn", "--packet", "all-exported-current-hash-backed", "--runtime", "reflection")
    Assert-UefnReflectionAllExportedReport $ReflectionResult.ReportPath $ReflectionResult.ExitCode "all_exported_current_hash_backed_uefn_content_files"
    Write-Host "UEFN current hash-backed reflection report: $($ReflectionResult.ReportPath)"
}

function Assert-UefnAssetRegistryCurrentHashBackedReport {
    param(
        [string]$ReportPath,
        [int]$ExitCode
    )

    $Report = Get-Content -Raw -LiteralPath $ReportPath | ConvertFrom-Json
    if ($Report.runtime -ne "uefn_generated_asset_registry_cache") {
        throw "UEFN asset-registry report has unexpected runtime '$($Report.runtime)': $ReportPath"
    }
    if ($Report.status -ne "passed") {
        throw "UEFN asset-registry report did not pass: status=$($Report.status) exit=$ExitCode report=$ReportPath"
    }
    if ($ExitCode -ne 0) {
        throw "UEFN asset-registry report passed but command exited ${ExitCode}: $ReportPath"
    }
    if ([bool]$Report.unknown_is_pass) {
        throw "UEFN asset-registry report must preserve unknown_is_pass=false: $ReportPath"
    }
    if ([int]$Report.packet_count -lt 1) {
        throw "UEFN asset-registry report did not include exported packets: $ReportPath"
    }
    if (-not $Report.packet_selection) {
        throw "UEFN asset-registry report did not include packet_selection metadata: $ReportPath"
    }
    if ($Report.packet_selection.mode -ne "all_exported_current_hash_backed_uefn_content_files") {
        throw "UEFN asset-registry report has unexpected packet_selection.mode '$($Report.packet_selection.mode)': $ReportPath"
    }
    if ([bool]$Report.packet_selection.current_uefn_content_files_only -ne $true -or
        [bool]$Report.packet_selection.hash_backed_current_uefn_content_files_only -ne $true) {
        throw "UEFN asset-registry report did not restrict selection to current hash-backed UEFN Content files: $ReportPath"
    }
    if ([bool]$Report.packet_selection.requires_expected_destination_sha256 -ne $true -or
        [bool]$Report.packet_selection.requires_expected_destination_size_bytes -ne $true) {
        throw "UEFN asset-registry report did not require expected destination hash/size evidence: $ReportPath"
    }
    $Accounted = [int]$Report.packet_selection.selected_package_file_count + [int]$Report.packet_selection.skipped_package_file_count + [int]$Report.packet_selection.deduplicated_or_superseded_package_file_count
    if ($Accounted -ne [int]$Report.packet_selection.candidate_package_file_count) {
        throw "UEFN asset-registry packet_selection candidate accounting does not balance: $ReportPath"
    }
    if ([int]$Report.packet_selection.skipped_hash_evidence_missing_count -lt 1) {
        throw "UEFN asset-registry report did not expose skipped legacy rows with missing hash evidence: $ReportPath"
    }

    if (-not $Report.project_context -or [bool]$Report.project_context.identity_verified -ne $true) {
        throw "UEFN asset-registry report did not prove the configured UEFN project identity in the live log: $ReportPath"
    }
    if ([int]$Report.project_context.running_uefn_process_count -lt 1) {
        throw "UEFN asset-registry report did not observe a running UEFN process: $ReportPath"
    }
    if ([bool]$Report.project_context.asset_registry_cache_generated_for_current_session -ne $true) {
        throw "UEFN asset-registry report did not prove current-session generated Asset Registry cache output: $ReportPath"
    }

    if (-not $Report.uefn_asset_registry_cache) {
        throw "UEFN asset-registry report is missing uefn_asset_registry_cache summary: $ReportPath"
    }
    $Cache = $Report.uefn_asset_registry_cache
    if ($Cache.status -ne "passed") {
        throw "UEFN asset-registry cache summary did not pass: status=$($Cache.status) report=$ReportPath"
    }
    if ([bool]$Cache.selected_cache_exists -ne $true -or [bool]$Cache.cache_generated_for_current_session -ne $true) {
        throw "UEFN asset-registry cache summary did not prove an existing current-session cache: $ReportPath"
    }
    if ([int]$Cache.checked_package_count -lt 1) {
        throw "UEFN asset-registry cache summary checked no migrated package files: $ReportPath"
    }
    if ([int]$Cache.failed_package_count -ne 0) {
        throw "UEFN asset-registry cache summary has failed package checks: $ReportPath"
    }
    if ([int]$Cache.passed_package_count -ne [int]$Cache.checked_package_count) {
        throw "UEFN asset-registry cache summary pass count does not match checked count: $ReportPath"
    }
    if (-not $Cache.editor_log_evidence -or
        [bool]$Cache.editor_log_evidence.asset_registry_cache_written -ne $true -or
        [bool]$Cache.editor_log_evidence.asset_registry_gather_logged -ne $true -or
        [bool]$Cache.editor_log_evidence.asset_registry_on_files_loaded_logged -ne $true -or
        [bool]$Cache.editor_log_evidence.uncontrolled_asset_discovery_logged -ne $true) {
        throw "UEFN asset-registry cache summary did not include all required current-session editor log evidence: $ReportPath"
    }

    $Checks = @()
    if ($Report.PSObject.Properties.Name -contains "package_asset_checks" -and $null -ne $Report.package_asset_checks) {
        $Checks = @($Report.package_asset_checks)
    }
    if ($Checks.Count -ne [int]$Cache.checked_package_count) {
        throw "UEFN asset-registry package_asset_checks count does not match cache checked_package_count: $ReportPath"
    }
    if ($Checks.Count -ne [int]$Report.packet_selection.selected_package_file_count) {
        throw "UEFN asset-registry selected_package_file_count does not match package_asset_checks count: $ReportPath"
    }

    $CacheNearChecks = @($Checks | Where-Object { $_.class_metadata_source -eq "uefn_asset_registry_cache_near_package" })
    $HashBackedClassChecks = @($Checks | Where-Object { $_.class_metadata_source -eq "hash_backed_uefn_content_package_file" })
    if ($CacheNearChecks.Count -lt 1) {
        throw "UEFN asset-registry smoke did not cover any near-cache class metadata matches: $ReportPath"
    }
    if ($HashBackedClassChecks.Count -lt 1) {
        throw "UEFN asset-registry smoke did not cover hash-backed target package class metadata fallback: $ReportPath"
    }

    foreach ($Check in $Checks) {
        if ($Check.checked_by -ne "uefn_generated_asset_registry_cache") {
            throw "UEFN asset-registry check has unexpected checked_by '$($Check.checked_by)' for $($Check.package): $ReportPath"
        }
        if (-not $Check.package) {
            throw "UEFN asset-registry check is missing package path: $ReportPath"
        }
        if ([bool]$Check.passed -ne $true) {
            throw "UEFN asset-registry check did not pass for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.package_path_indexed -ne $true) {
            throw "UEFN asset-registry check passed without package_path_indexed=true for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.asset_class_available -ne $true -or [bool]$Check.asset_class_mapping_known -ne $true) {
            throw "UEFN asset-registry check passed without known asset class mapping for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.full_package_load_verification_required -ne $true) {
            throw "UEFN asset-registry check must preserve full_package_load_verification_required=true for $($Check.package): $ReportPath"
        }
        if ($Check.scope -ne "asset_registry_index_visibility_not_full_package_load") {
            throw "UEFN asset-registry check did not preserve non-load-asset scope for $($Check.package): $ReportPath"
        }
        if ($Check.asset_registry_status -notin @("indexed_package_path_and_class_metadata", "indexed_package_path_and_target_file_class_metadata")) {
            throw "UEFN asset-registry check passed with unsupported status '$($Check.asset_registry_status)' for $($Check.package): $ReportPath"
        }
        if ($Check.class_metadata_source -notin @("uefn_asset_registry_cache_near_package", "hash_backed_uefn_content_package_file")) {
            throw "UEFN asset-registry check passed with unsupported class_metadata_source '$($Check.class_metadata_source)' for $($Check.package): $ReportPath"
        }

        $TargetEvidence = $Check.target_package_class_evidence
        if (-not $TargetEvidence -or [bool]$TargetEvidence.passed -ne $true) {
            throw "UEFN asset-registry check is missing passed hash-backed target package evidence for $($Check.package): $ReportPath"
        }
        if ([bool]$TargetEvidence.destination_inside_uefn_content -ne $true -or
            [bool]$TargetEvidence.destination_exists -ne $true -or
            [bool]$TargetEvidence.destination_hash_matches_expected -ne $true -or
            [bool]$TargetEvidence.class_metadata_found_in_package_file -ne $true) {
            throw "UEFN asset-registry target package class evidence is incomplete for $($Check.package): $ReportPath"
        }
        if (-not $TargetEvidence.expected_destination_sha256 -or -not $TargetEvidence.destination_sha256) {
            throw "UEFN asset-registry target package class evidence is missing SHA-256 values for $($Check.package): $ReportPath"
        }

        if ($Check.class_metadata_source -eq "uefn_asset_registry_cache_near_package") {
            if ($Check.asset_registry_status -ne "indexed_package_path_and_class_metadata" -or
                [bool]$Check.class_metadata_indexed_near_package -ne $true -or
                -not $Check.matched_class_needle) {
                throw "UEFN asset-registry near-cache class metadata match is incomplete for $($Check.package): $ReportPath"
            }
        }
        if ($Check.class_metadata_source -eq "hash_backed_uefn_content_package_file") {
            if ($Check.asset_registry_status -ne "indexed_package_path_and_target_file_class_metadata" -or
                [bool]$Check.class_metadata_indexed_near_package -ne $false -or
                -not $TargetEvidence.matched_class_needle) {
                throw "UEFN asset-registry hash-backed fallback is incomplete for $($Check.package): $ReportPath"
            }
        }
    }

    $IssueCodes = @()
    if ($Report.PSObject.Properties.Name -contains "issues" -and $null -ne $Report.issues) {
        $IssueCodes = @($Report.issues | ForEach-Object { $_.code })
    }
    if ($IssueCodes.Count -gt 0) {
        throw "UEFN asset-registry passed with issues present: $($IssueCodes -join ', ') in $ReportPath"
    }
}

function Invoke-UefnAssetRegistryCurrentHashBackedGate {
    $AssetRegistryResult = Invoke-CodexUefnReportAnyExit @("verify-uefn", "--packet", "all-exported-current-hash-backed", "--runtime", "asset-registry")
    Assert-UefnAssetRegistryCurrentHashBackedReport $AssetRegistryResult.ReportPath $AssetRegistryResult.ExitCode
    Write-Host "UEFN current hash-backed asset-registry report: $($AssetRegistryResult.ReportPath)"
}

function Assert-UefnCmdLinkAssetRegistryCurrentHashBackedReport {
    param(
        [string]$ReportPath,
        [int]$ExitCode
    )

    $Report = Get-Content -Raw -LiteralPath $ReportPath | ConvertFrom-Json
    if ($Report.runtime -ne "uefn_live_cmdlink_asset_registry") {
        throw "UEFN CmdLink asset-registry report has unexpected runtime '$($Report.runtime)': $ReportPath"
    }
    if ($Report.status -ne "passed") {
        throw "UEFN CmdLink asset-registry report did not pass: status=$($Report.status) exit=$ExitCode report=$ReportPath"
    }
    if ($ExitCode -ne 0) {
        throw "UEFN CmdLink asset-registry report passed but command exited ${ExitCode}: $ReportPath"
    }
    if ([bool]$Report.unknown_is_pass) {
        throw "UEFN CmdLink asset-registry report must preserve unknown_is_pass=false: $ReportPath"
    }
    if (-not $Report.packet_selection -or $Report.packet_selection.mode -ne "all_exported_current_hash_backed_uefn_content_files") {
        throw "UEFN CmdLink asset-registry report has unexpected packet selection: $ReportPath"
    }
    if ([bool]$Report.packet_selection.current_uefn_content_files_only -ne $true -or
        [bool]$Report.packet_selection.hash_backed_current_uefn_content_files_only -ne $true -or
        [bool]$Report.packet_selection.requires_expected_destination_sha256 -ne $true -or
        [bool]$Report.packet_selection.requires_expected_destination_size_bytes -ne $true) {
        throw "UEFN CmdLink asset-registry report did not preserve current hash-backed selection gates: $ReportPath"
    }
    if ([int]$Report.bridge.host_file_preflight.failed_file_count -ne 0) {
        throw "UEFN CmdLink asset-registry host preflight should have no failed selected files: $ReportPath"
    }
    if (-not $Report.project_context -or
        [bool]$Report.project_context.identity_verified -ne $true -or
        [bool]$Report.project_context.project_mount_logged -ne $true -or
        [bool]$Report.project_context.project_open_success_logged -ne $true -or
        [int]$Report.project_context.running_uefn_process_count -lt 1 -or
        [bool]$Report.project_context.cmdlink_cmd_executor_proven -ne $true) {
        throw "UEFN CmdLink asset-registry report did not prove live UEFN project/CmdLink context: $ReportPath"
    }

    $Summary = $Report.uefn_cmdlink_asset_registry
    if (-not $Summary -or $Summary.status -ne "passed") {
        throw "UEFN CmdLink asset-registry summary did not pass: $ReportPath"
    }
    if ([int]$Summary.checked_package_count -lt 1 -or [int]$Summary.failed_package_count -ne 0 -or
        [int]$Summary.passed_package_count -ne [int]$Summary.checked_package_count) {
        throw "UEFN CmdLink asset-registry summary package counts are invalid: $ReportPath"
    }
    if ([bool]$Summary.python_required -ne $false -or
        [bool]$Summary.publish_validation_required -ne $false -or
        [bool]$Summary.full_uobject_load_performed -ne $false) {
        throw "UEFN CmdLink asset-registry summary overclaimed Python, publish, or UObject-load behavior: $ReportPath"
    }
    if (-not $Summary.source_diagnostics -or $Summary.source_diagnostics.status -ne "source_backed_native_live_asset_registry_console_query") {
        throw "UEFN CmdLink asset-registry summary lacks source-backed console command evidence: $ReportPath"
    }

    $Checks = @($Report.package_asset_checks)
    if ($Checks.Count -ne [int]$Summary.checked_package_count) {
        throw "UEFN CmdLink asset-registry package_asset_checks count does not match checked_package_count: $ReportPath"
    }
    if ($Checks.Count -ne [int]$Report.packet_selection.selected_package_file_count) {
        throw "UEFN CmdLink asset-registry selected_package_file_count does not match package_asset_checks count: $ReportPath"
    }
    $DirectResponseChecks = @($Checks | Where-Object { $_.class_metadata_source -eq "live_uefn_asset_registry_fassetdata" })
    if ($DirectResponseChecks.Count -lt 1) {
        throw "UEFN CmdLink asset-registry smoke did not cover any direct FAssetData class matches: $ReportPath"
    }

    foreach ($Check in $Checks) {
        if ($Check.checked_by -ne "uefn_live_cmdlink_asset_registry") {
            throw "UEFN CmdLink asset-registry check has unexpected checked_by '$($Check.checked_by)' for $($Check.package): $ReportPath"
        }
        if (-not $Check.package -or [bool]$Check.passed -ne $true) {
            throw "UEFN CmdLink asset-registry check did not pass for $($Check.package): $ReportPath"
        }
        if ($Check.live_asset_registry_status -ne "live_asset_registry_package_and_class") {
            throw "UEFN CmdLink asset-registry check has unsupported status '$($Check.live_asset_registry_status)' for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.fassetdata_returned -ne $true -or [bool]$Check.package_path_indexed -ne $true -or
            [bool]$Check.class_metadata_returned -ne $true -or [bool]$Check.asset_class_mapping_known -ne $true) {
            throw "UEFN CmdLink asset-registry check lacks FAssetData/package/class evidence for $($Check.package): $ReportPath"
        }
        if (-not $Check.live_asset_class_path -or -not $Check.live_asset_class_name) {
            throw "UEFN CmdLink asset-registry check lacks live class identity for $($Check.package): $ReportPath"
        }
        if ($Check.class_metadata_source -notin @("live_uefn_asset_registry_fassetdata", "live_uefn_log_asset_registry_echo_after_cmdlink")) {
            throw "UEFN CmdLink asset-registry check has unsupported class_metadata_source '$($Check.class_metadata_source)' for $($Check.package): $ReportPath"
        }
        if ($Check.scope -ne "live_uefn_asset_registry_fassetdata_not_uobject_load_or_publish") {
            throw "UEFN CmdLink asset-registry check did not preserve scope for $($Check.package): $ReportPath"
        }
        if ([bool]$Check.full_uobject_load_performed -ne $false -or
            [bool]$Check.python_required -ne $false -or
            [bool]$Check.publish_validation_required -ne $false) {
            throw "UEFN CmdLink asset-registry check overclaimed runtime behavior for $($Check.package): $ReportPath"
        }
    }

    $IssueCodes = @()
    if ($Report.PSObject.Properties.Name -contains "issues" -and $null -ne $Report.issues) {
        $IssueCodes = @($Report.issues | ForEach-Object { $_.code })
    }
    if ($IssueCodes.Count -gt 0) {
        throw "UEFN CmdLink asset-registry passed with issues present: $($IssueCodes -join ', ') in $ReportPath"
    }
}

function Invoke-UefnCmdLinkAssetRegistryCurrentHashBackedGate {
    $AssetRegistryResult = Invoke-CodexUefnReportAnyExit @("verify-uefn", "--packet", "all-exported-current-hash-backed", "--runtime", "cmdlink-asset-registry")
    Assert-UefnCmdLinkAssetRegistryCurrentHashBackedReport $AssetRegistryResult.ReportPath $AssetRegistryResult.ExitCode
    Write-Host "UEFN current hash-backed CmdLink asset-registry report: $($AssetRegistryResult.ReportPath)"
}

function Assert-MaterialFunctionLiveEditorGate {
    param(
        [string[]]$Output
    )

    $ReportPaths = Get-ReportPathsFromOutput $Output

    $LiveAuthorPath = $ReportPaths | Where-Object { (Split-Path -Leaf $_) -like "LiveEditorAuthor-*.json" } | Select-Object -Last 1
    $LiveValidatePath = $ReportPaths | Where-Object { (Split-Path -Leaf $_) -like "LiveEditorValidate-*.json" } | Select-Object -Last 1

    foreach ($Path in @($LiveAuthorPath, $LiveValidatePath)) {
        if (-not $Path -or -not (Test-Path -LiteralPath $Path)) {
            throw "Material function reload gate did not produce all expected reports. Reports: $($ReportPaths -join ', ')"
        }
    }

    $LiveAuthor = Get-Content -LiteralPath $LiveAuthorPath -Raw | ConvertFrom-Json
    if ($LiveAuthor.status -ne "completed") {
        throw "Material function live authoring did not complete: $LiveAuthorPath status=$($LiveAuthor.status)"
    }

    $Operation = @($LiveAuthor.operations | Where-Object { $_.operation -eq "create_material_function" } | Select-Object -Last 1)[0]
    if (-not $Operation -or -not [bool]$Operation.saved) {
        throw "Material function live authoring did not save a real asset: $LiveAuthorPath"
    }
    $AuthoredGraph = $Operation.graph_after_authoring
    if (-not $AuthoredGraph -or [int]$AuthoredGraph.node_count -le 0 -or [int]$AuthoredGraph.function_output_count -le 0) {
        throw "Material function live authoring did not produce a non-empty graph: $LiveAuthorPath"
    }

    $LiveValidate = Get-Content -LiteralPath $LiveValidatePath -Raw | ConvertFrom-Json
    if ($LiveValidate.status -ne "passed" -or [bool]$LiveValidate.unknown_is_pass) {
        throw "Material function live validation did not pass with unknown_is_pass=false: $LiveValidatePath"
    }
    $LiveAsset = @($LiveValidate.assets | Where-Object { $_.domain -eq "material_functions" } | Select-Object -Last 1)[0]
    if (-not $LiveAsset -or [int]$LiveAsset.domain_report.graph.node_count -le 0 -or [int]$LiveAsset.domain_report.graph.function_output_count -le 0) {
        throw "Material function live validation did not see the authored graph: $LiveValidatePath"
    }
}

function Assert-MaterialFunctionCommandletGraphBlindSpot {
    param(
        [string]$CommandletValidatePath
    )

    if (-not $CommandletValidatePath -or -not (Test-Path -LiteralPath $CommandletValidatePath)) {
        throw "Material function commandlet blind-spot report was not written: $CommandletValidatePath"
    }

    $CommandletValidate = Get-Content -LiteralPath $CommandletValidatePath -Raw | ConvertFrom-Json
    if ($CommandletValidate.status -ne "failed" -or [bool]$CommandletValidate.unknown_is_pass) {
        throw "Material function commandlet blind-spot diagnostic did not fail cleanly with unknown_is_pass=false: $CommandletValidatePath"
    }
    $CommandletAsset = @($CommandletValidate.assets | Where-Object { $_.domain -eq "material_functions" } | Select-Object -Last 1)[0]
    $IssueCodes = @($CommandletAsset.issues | ForEach-Object { [string]$_.code })
    foreach ($ExpectedCode in @("material_function.graph_empty", "material_function.output_missing")) {
        if ($IssueCodes -notcontains $ExpectedCode) {
            throw "Material function commandlet blind-spot diagnostic missed expected issue ${ExpectedCode}: $CommandletValidatePath"
        }
    }
    $ReloadedGraph = $CommandletAsset.domain_report.graph
    if (-not $ReloadedGraph -or [int]$ReloadedGraph.node_count -ne 0 -or [int]$ReloadedGraph.function_output_count -ne 0) {
        throw "Material function commandlet unexpectedly exposed graph data: $CommandletValidatePath"
    }
}

function Invoke-MaterialFunctionReloadGate {
    param(
        [string]$RunSuffix
    )

    $MaterialFunctionRoot = "/Game/CodexAutomationAuthoring/MaterialFunctionReloadGate_$RunSuffix"
    $MaterialFunctionPath = "$MaterialFunctionRoot/MF_CodexTint_$RunSuffix"
    $MaterialFunctionOutput = Invoke-CodexUefnCapture @(
        "author-material-function",
        "--path", $MaterialFunctionPath,
        "--kind", "default",
        "--tint", "0.35,0.85,1.0,1",
        "--scale", "0.9",
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-MaterialFunctionLiveEditorGate $MaterialFunctionOutput

    $StockFunctionCommandletReport = Invoke-CodexUefnReportFailure @(
        "validate",
        "--asset", "/Engine/ArtTools/RenderToTexture/MaterialFunctions/CheckerPattern.CheckerPattern",
        "--runtime", "commandlet"
    )
    Assert-MaterialFunctionCommandletGraphBlindSpot $StockFunctionCommandletReport
}

function Invoke-ComposableMaterialGraphGate {
    param(
        [string]$RunSuffix
    )

    $Root = "/Game/CodexAutomationAuthoring/ComposableMaterialGraph_$RunSuffix"

    $CustomMaterialPath = "$Root/M_A1_Custom_$RunSuffix"
    $CustomGraphPath = New-MaterialGraphFile "a1-custom-$RunSuffix.json" @{
        nodes = @(
            @{
                id = "customColor"
                type = "Custom"
                x = -420
                y = -80
                properties = @{
                    code = "return float3(0.0, 1.0, 0.25);"
                    output_type = "Float3"
                    desc = "A1 Custom HLSL BaseColor"
                }
            }
        )
        connections = @(
            @{ from = "customColor"; output = ""; to = "root"; input = "BaseColor" }
        )
    }
    $CustomReport = Invoke-CodexUefnReport @(
        "author-material",
        "--path", $CustomMaterialPath,
        "--graph-file", $CustomGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-ComposableGraphValidation -ReportPath $CustomReport -Acceptance "A1 custom HLSL" -ExpectedNodeClasses @("MaterialExpressionCustom") -RootInput "BaseColor" -RootSourceClass "MaterialExpressionCustom" | Out-Null
    Assert-ComposableMaterialObservation $CustomMaterialPath | Out-Null

    $WorldMaterialPath = "$Root/M_A2_WorldSpace_$RunSuffix"
    $WorldGraphPath = New-MaterialGraphFile "a2-world-space-$RunSuffix.json" @{
        nodes = @(
            @{ id = "world"; type = "WorldPosition"; x = -860; y = -120 },
            @{
                id = "scale"
                type = "ScalarParameter"
                x = -620
                y = -140
                properties = @{ parameter_name = "WorldScale"; default_value = 0.025 }
            },
            @{ id = "scaledWorld"; type = "Multiply"; x = -380; y = -80 }
        )
        connections = @(
            @{ from = "world"; output = ""; to = "scaledWorld"; input = "A" },
            @{ from = "scale"; output = ""; to = "scaledWorld"; input = "B" },
            @{ from = "scaledWorld"; output = ""; to = "root"; input = "BaseColor" }
        )
    }
    $WorldReport = Invoke-CodexUefnReport @(
        "author-material",
        "--path", $WorldMaterialPath,
        "--graph-file", $WorldGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-ComposableGraphValidation -ReportPath $WorldReport -Acceptance "A2 world-space graph" -ExpectedNodeClasses @("MaterialExpressionWorldPosition", "MaterialExpressionMultiply") -RootInput "BaseColor" -RootSourceClass "MaterialExpressionMultiply" | Out-Null
    Assert-ComposableMaterialObservation $WorldMaterialPath | Out-Null

    $TileMaterialPath = "$Root/M_A4_ProceduralTiling_$RunSuffix"
    $TileGraphPath = New-MaterialGraphFile "a4-procedural-tiling-$RunSuffix.json" @{
        nodes = @(
            @{ id = "uv"; type = "TextureCoordinate"; x = -860; y = -100 },
            @{
                id = "tiling"
                type = "ScalarParameter"
                x = -860
                y = 100
                properties = @{ parameter_name = "Tiling"; default_value = 12.0 }
            },
            @{ id = "scaled"; type = "Multiply"; x = -620; y = 0 },
            @{ id = "blue"; type = "Constant"; x = -380; y = 120; properties = @{ value = 0.2 } },
            @{ id = "color"; type = "AppendVector"; x = -120; y = 40 }
        )
        connections = @(
            @{ from = "uv"; output = ""; to = "scaled"; input = "A" },
            @{ from = "tiling"; output = ""; to = "scaled"; input = "B" },
            @{ from = "scaled"; output = ""; to = "color"; input = "A" },
            @{ from = "blue"; output = ""; to = "color"; input = "B" },
            @{ from = "color"; output = ""; to = "root"; input = "BaseColor" }
        )
    }
    $TileReport = Invoke-CodexUefnReport @(
        "author-material",
        "--path", $TileMaterialPath,
        "--graph-file", $TileGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    $TileDomain = Assert-ComposableGraphValidation -ReportPath $TileReport -Acceptance "A4 procedural tiling" -ExpectedNodeClasses @("MaterialExpressionTextureCoordinate", "MaterialExpressionMultiply", "MaterialExpressionAppendVector") -RootInput "BaseColor" -RootSourceClass "MaterialExpressionAppendVector"
    $UsedTextures = @($TileDomain.used_textures | ForEach-Object { [string]$_ })
    if ($UsedTextures.Count -ne 0) {
        throw "A4 procedural tiling unexpectedly used imported textures: $($UsedTextures -join ', ')"
    }
    Assert-ComposableMaterialObservation $TileMaterialPath | Out-Null

    $BottomLayerPath = "$Root/MF_A3_BottomLayer_$RunSuffix"
    $TopLayerPath = "$Root/MF_A3_TopLayer_$RunSuffix"
    $BlendPath = "$Root/MF_A3_LayerBlend_$RunSuffix"
    $BottomLayerReport = Invoke-CodexUefnReport @(
        "author-material-function",
        "--path", $BottomLayerPath,
        "--kind", "material-layer",
        "--base-color", "0.22,0.18,0.12,1",
        "--roughness", "0.85",
        "--metallic", "0",
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-MaterialFunctionKindValidation $BottomLayerReport "MaterialLayer"
    $TopLayerReport = Invoke-CodexUefnReport @(
        "author-material-function",
        "--path", $TopLayerPath,
        "--kind", "material-layer",
        "--base-color", "0.05,0.42,0.9,1",
        "--roughness", "0.35",
        "--metallic", "0",
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-MaterialFunctionKindValidation $TopLayerReport "MaterialLayer"
    $BlendReport = Invoke-CodexUefnReport @(
        "author-material-function",
        "--path", $BlendPath,
        "--kind", "material-layer-blend",
        "--alpha", "0.45",
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-MaterialFunctionKindValidation $BlendReport "MaterialLayerBlend"

    $LayerStackMaterialPath = "$Root/M_A3_TwoLayerStack_$RunSuffix"
    $LayerStackGraphPath = New-MaterialGraphFile "a3-layer-stack-$RunSuffix.json" @{
        nodes = @(
            @{
                id = "stack"
                type = "MaterialAttributeLayers"
                properties = @{
                    layers = @($BottomLayerPath, $TopLayerPath)
                    blends = @($BlendPath)
                }
            }
        )
        connections = @(
            @{ from = "stack"; output = ""; to = "root"; input = "MaterialAttributes" }
        )
    }
    $LayerStackReport = Invoke-CodexUefnReport @(
        "author-material",
        "--path", $LayerStackMaterialPath,
        "--graph-file", $LayerStackGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-LayerStackGraphValidation -ReportPath $LayerStackReport -ExpectedLayers @($BottomLayerPath, $TopLayerPath) -ExpectedBlends @($BlendPath)
    Assert-ComposableMaterialObservation $LayerStackMaterialPath | Out-Null

    $BadCountGraphPath = New-MaterialGraphFile "bad-layer-stack-count-$RunSuffix.json" @{
        nodes = @(
            @{
                id = "stack"
                type = "MaterialAttributeLayers"
                properties = @{
                    layers = @($BottomLayerPath, $TopLayerPath)
                    blends = @()
                }
            }
        )
        connections = @(
            @{ from = "stack"; output = ""; to = "root"; input = "MaterialAttributes" }
        )
    }
    $BadCountOutput = Invoke-CodexUefnCaptureFailure @(
        "author-material",
        "--path", "$Root/M_BadLayerCount_$RunSuffix",
        "--graph-file", $BadCountGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-CommandOutputContains $BadCountOutput "requires exactly layers - 1 blend functions" "Layer-stack count preflight"

    $BadRootGraphPath = New-MaterialGraphFile "bad-layer-stack-root-$RunSuffix.json" @{
        nodes = @(
            @{
                id = "stack"
                type = "MaterialAttributeLayers"
                properties = @{
                    layers = @($BottomLayerPath, $TopLayerPath)
                    blends = @($BlendPath)
                }
            }
        )
        connections = @(
            @{ from = "stack"; output = ""; to = "root"; input = "BaseColor" }
        )
    }
    $BadRootOutput = Invoke-CodexUefnCaptureFailure @(
        "author-material",
        "--path", "$Root/M_BadLayerRoot_$RunSuffix",
        "--graph-file", $BadRootGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-CommandOutputContains $BadRootOutput "must connect to root MaterialAttributes" "Layer-stack root preflight"

    $BadUsageGraphPath = New-MaterialGraphFile "bad-layer-stack-usage-$RunSuffix.json" @{
        nodes = @(
            @{
                id = "stack"
                type = "MaterialAttributeLayers"
                properties = @{
                    layers = @($BottomLayerPath, $BlendPath)
                    blends = @($TopLayerPath)
                }
            }
        )
        connections = @(
            @{ from = "stack"; output = ""; to = "root"; input = "MaterialAttributes" }
        )
    }
    $BadUsageReport = Invoke-CodexUefnReportFailure @(
        "author-material",
        "--path", "$Root/M_BadLayerUsage_$RunSuffix",
        "--graph-file", $BadUsageGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-ReportContainsText $BadUsageReport "invalid usage" "Layer-stack function-kind failure"

    $MissingLayerGraphPath = New-MaterialGraphFile "bad-layer-stack-missing-$RunSuffix.json" @{
        nodes = @(
            @{
                id = "stack"
                type = "MaterialAttributeLayers"
                properties = @{
                    layers = @($BottomLayerPath, "$Root/MF_A3_MissingLayer_$RunSuffix")
                    blends = @($BlendPath)
                }
            }
        )
        connections = @(
            @{ from = "stack"; output = ""; to = "root"; input = "MaterialAttributes" }
        )
    }
    $MissingLayerReport = Invoke-CodexUefnReportFailure @(
        "author-material",
        "--path", "$Root/M_MissingLayer_$RunSuffix",
        "--graph-file", $MissingLayerGraphPath,
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-ReportContainsText $MissingLayerReport "could not be loaded" "Layer-stack missing function failure"
}

function Assert-NiagaraLiveValidationEvidence {
    param(
        [object]$Validation,
        [string]$Context
    )

    if (-not $Validation) {
        throw "Niagara live validation evidence is missing: $Context"
    }
    if ($Validation.status -ne "passed" -or -not [bool]$Validation.ready -or [bool]$Validation.unknown_is_pass) {
        throw "Niagara live validation did not pass cleanly: $Context status=$($Validation.status) ready=$($Validation.ready) unknown_is_pass=$($Validation.unknown_is_pass)"
    }

    $Asset = @($Validation.assets | Where-Object { $_.domain -eq "niagara_vfx" } | Select-Object -First 1)
    if ($Asset.Count -le 0) {
        throw "Niagara live validation did not include a niagara_vfx asset: $Context"
    }

    $Domain = $Asset[0].domain_report
    if (-not $Domain -or $Domain.status -ne "extracted") {
        throw "Niagara live validation did not extract a domain report: $Context status=$($Domain.status)"
    }

    $Emitters = $Domain.emitters
    if (-not $Emitters -or $Emitters.status -ne "checked" -or [int]$Emitters.count -lt 1) {
        throw "Niagara live validation did not expose checked emitter handles: $Context status=$($Emitters.status) count=$($Emitters.count)"
    }
    if ([int]$Emitters.renderer_count -lt 1 -or [int]$Emitters.failed_emitter_data_count -ne 0) {
        throw "Niagara live validation did not expose clean renderer data: $Context renderers=$($Emitters.renderer_count) failed=$($Emitters.failed_emitter_data_count)"
    }

    $StatelessHandles = @($Emitters.handles | Where-Object { $_.mode -eq "Stateless" -and [bool]$_.enabled })
    if ($StatelessHandles.Count -lt 1) {
        throw "Niagara live validation did not expose an enabled stateless emitter handle: $Context"
    }

    $SpawnRate = $Domain.spawn_rate
    if (-not $SpawnRate -or $SpawnRate.status -ne "checked" -or [double]$SpawnRate.aggregate_spawn_rate -le 0 -or [int]$SpawnRate.parameter_count -lt 1) {
        throw "Niagara live validation did not expose checked spawn-rate evidence: $Context status=$($SpawnRate.status) rate=$($SpawnRate.aggregate_spawn_rate) parameters=$($SpawnRate.parameter_count)"
    }

    $Materials = $Domain.materials
    if (-not $Materials -or $Materials.status -ne "checked" -or [int]$Materials.count -lt 1) {
        throw "Niagara live validation did not expose renderer material dependencies: $Context status=$($Materials.status) count=$($Materials.count)"
    }

    $CpuGpuMode = $Domain.cpu_gpu_mode
    if (-not $CpuGpuMode -or $CpuGpuMode.status -ne "checked") {
        throw "Niagara live validation did not expose CPU/GPU mode evidence: $Context status=$($CpuGpuMode.status)"
    }

    $InnerObjects = $Domain.inner_niagara_objects
    if (-not $InnerObjects -or $InnerObjects.status -ne "checked" -or [int]$InnerObjects.stateless_emitter_count -lt 1 -or [int]$InnerObjects.renderer_count -lt 1) {
        throw "Niagara live validation did not expose expected inner Niagara objects: $Context stateless=$($InnerObjects.stateless_emitter_count) renderers=$($InnerObjects.renderer_count)"
    }
}

function Assert-NiagaraLiveEditorGate {
    param(
        [string[]]$Output
    )

    $ReportPaths = Get-ReportPathsFromOutput $Output
    $LiveAuthorPath = $ReportPaths | Where-Object { (Split-Path -Leaf $_) -like "LiveEditorAuthor-*.json" } | Select-Object -Last 1
    $LiveValidatePath = $ReportPaths | Where-Object { (Split-Path -Leaf $_) -like "LiveEditorValidate-*.json" } | Select-Object -Last 1

    foreach ($Path in @($LiveAuthorPath, $LiveValidatePath)) {
        if (-not $Path -or -not (Test-Path -LiteralPath $Path)) {
            throw "Niagara live editor authoring did not produce all expected reports. Reports: $($ReportPaths -join ', ')"
        }
    }

    $LiveAuthor = Get-Content -LiteralPath $LiveAuthorPath -Raw | ConvertFrom-Json
    if ($LiveAuthor.status -ne "completed") {
        throw "Niagara live authoring did not complete: $LiveAuthorPath status=$($LiveAuthor.status)"
    }

    $Operation = @($LiveAuthor.operations | Where-Object { $_.operation -eq "create_niagara_system" } | Select-Object -Last 1)
    if ($Operation.Count -le 0 -or -not [bool]$Operation[0].saved -or [int]$Operation[0].emitter_count_after_authoring -lt 1) {
        throw "Niagara live authoring did not save a non-empty Niagara system: $LiveAuthorPath"
    }
    $AuthoredEmitters = @($Operation[0].emitters_after_authoring)
    $EnabledStatelessAuthoredEmitters = @($AuthoredEmitters | Where-Object { $_.mode -eq "Stateless" -and [bool]$_.enabled })
    if ($EnabledStatelessAuthoredEmitters.Count -lt 1) {
        throw "Niagara live authoring did not record an enabled stateless emitter: $LiveAuthorPath"
    }

    $LiveValidate = Get-Content -LiteralPath $LiveValidatePath -Raw | ConvertFrom-Json
    Assert-NiagaraLiveValidationEvidence $LiveValidate $LiveValidatePath
}

function Assert-NiagaraCommandletBlindSpot {
    param(
        [string]$CommandletValidatePath
    )

    if (-not $CommandletValidatePath -or -not (Test-Path -LiteralPath $CommandletValidatePath)) {
        throw "Niagara commandlet blind-spot report was not written: $CommandletValidatePath"
    }

    $CommandletValidate = Get-Content -LiteralPath $CommandletValidatePath -Raw | ConvertFrom-Json
    if ($CommandletValidate.status -ne "failed" -or [bool]$CommandletValidate.unknown_is_pass) {
        throw "Niagara commandlet blind-spot diagnostic did not fail cleanly with unknown_is_pass=false: $CommandletValidatePath status=$($CommandletValidate.status)"
    }

    $Asset = @($CommandletValidate.assets | Where-Object { $_.domain -eq "niagara_vfx" } | Select-Object -First 1)
    if ($Asset.Count -le 0) {
        throw "Niagara commandlet blind-spot report did not include a niagara_vfx asset: $CommandletValidatePath"
    }

    $IssueCodes = @($Asset[0].issues | ForEach-Object { [string]$_.code })
    if ($IssueCodes -notcontains "niagara.emitter_handles_empty_with_inner_emitters") {
        throw "Niagara commandlet blind-spot diagnostic missed expected issue niagara.emitter_handles_empty_with_inner_emitters: $CommandletValidatePath"
    }

    $Domain = $Asset[0].domain_report
    if (-not $Domain -or $Domain.emitters.status -ne "failed" -or [int]$Domain.emitters.count -ne 0) {
        throw "Niagara commandlet blind-spot did not record failed zero-handle state: $CommandletValidatePath"
    }
    if ([int]$Domain.inner_niagara_objects.stateless_emitter_count -lt 1 -or [int]$Domain.inner_niagara_objects.renderer_count -lt 1) {
        throw "Niagara commandlet blind-spot did not prove inner stateless emitter/renderer objects exist: $CommandletValidatePath"
    }
}

function Assert-NiagaraLiveObservation {
    param(
        [string]$ReportPath
    )

    $Report = Get-Content -LiteralPath $ReportPath -Raw | ConvertFrom-Json
    if ($Report.runtime -ne "live_unreal_editor_python") {
        throw "Niagara observation did not use live editor runtime: $ReportPath runtime=$($Report.runtime)"
    }
    Assert-NiagaraLiveValidationEvidence $Report.validation $ReportPath

    $Images = @($Report.visual_images | Where-Object { $_.kind -eq "niagara_system_summary" -and $_.status -eq "rendered" })
    if ($Images.Count -lt 1) {
        throw "Niagara live observation did not render a clean niagara_system_summary image: $ReportPath"
    }

    $Image = $Images[0]
    if ($Image.runtime -ne "live_unreal_editor_cpp_bridge") {
        throw "Niagara summary image used an unexpected runtime: $ReportPath runtime=$($Image.runtime)"
    }
    if ([int]$Image.emitter_count -lt 1 -or [int]$Image.stateless_emitter_count -lt 1 -or [int]$Image.renderer_count -lt 1) {
        throw "Niagara summary image did not show a non-empty stateless sprite emitter: $ReportPath emitters=$($Image.emitter_count) stateless=$($Image.stateless_emitter_count) renderers=$($Image.renderer_count)"
    }
    if ([int]$Image.material_count -lt 1 -or [int]$Image.spawn_parameter_count -lt 1 -or [double]$Image.aggregate_spawn_rate -le 0) {
        throw "Niagara summary image did not show material/spawn evidence: $ReportPath materials=$($Image.material_count) spawn_params=$($Image.spawn_parameter_count) rate=$($Image.aggregate_spawn_rate)"
    }
    if (-not [bool]$Image.fixed_bounds_valid -or [bool]$Image.zero_handle_inner_emitter_mismatch) {
        throw "Niagara summary image reported invalid bounds or zero-handle mismatch in live runtime: $ReportPath bounds=$($Image.fixed_bounds_valid) mismatch=$($Image.zero_handle_inner_emitter_mismatch)"
    }
    if ([int64]$Image.bytes -le 0 -or [int]$Image.width -lt 256 -or [int]$Image.height -lt 256) {
        throw "Niagara summary image file evidence is too small or unreadable: $ReportPath bytes=$($Image.bytes) size=$($Image.width)x$($Image.height)"
    }

    $Frames = @($Report.visual_images | Where-Object { $_.kind -eq "niagara_lit_preview_scene_frame" -and $_.status -eq "rendered" })
    if ($Frames.Count -lt 3) {
        throw "Niagara live observation did not render three 24fps preview-scene frames: $ReportPath frames=$($Frames.Count)"
    }

    foreach ($Frame in $Frames) {
        if ($Frame.runtime -ne "live_unreal_editor_cpp_bridge") {
            throw "Niagara preview frame used an unexpected runtime: $ReportPath runtime=$($Frame.runtime)"
        }
        if (-not [bool]$Frame.uses_real_niagara_component -or -not [bool]$Frame.uses_scene_capture_component) {
            throw "Niagara preview frame did not prove UNiagaraComponent + USceneCaptureComponent2D rendering: $ReportPath"
        }
        if ([double]$Frame.frame_rate -ne 24.0) {
            throw "Niagara preview frame did not use 24fps sampling: $ReportPath frame_rate=$($Frame.frame_rate)"
        }
        if (-not [bool]$Frame.useful_frame -or [int64]$Frame.bright_pixel_count -lt 24 -or [double]$Frame.max_luma -lt 30.0) {
            throw "Niagara preview frame did not contain useful visible rendered particles: $ReportPath useful=$($Frame.useful_frame) bright=$($Frame.bright_pixel_count) max_luma=$($Frame.max_luma)"
        }
        if ([int64]$Frame.bytes -le 0 -or [int]$Frame.width -lt 256 -or [int]$Frame.height -lt 256) {
            throw "Niagara preview frame image file evidence is too small or unreadable: $ReportPath bytes=$($Frame.bytes) size=$($Frame.width)x$($Frame.height)"
        }
    }

    $MotionFrames = @($Frames | Where-Object { [bool]$_.motion_from_previous_passed })
    if ($MotionFrames.Count -lt 1) {
        throw "Niagara live observation did not prove motion between 24fps preview frames: $ReportPath"
    }

    $NiagaraAsset = @($Report.validation.assets | Where-Object { $_.domain -eq "niagara_vfx" } | Select-Object -First 1)
    if ($NiagaraAsset.Count -lt 1 -or -not $NiagaraAsset[0].domain_report.actual_visual) {
        throw "Niagara live observation did not include actual_visual validation details: $ReportPath"
    }

    $ActualVisual = $NiagaraAsset[0].domain_report.actual_visual
    if ($ActualVisual.status -ne "checked" `
        -or [int]$ActualVisual.rendered_frame_count -lt 3 `
        -or [int]$ActualVisual.useful_frame_count -lt 3 `
        -or [int]$ActualVisual.motion_pair_count -lt 1 `
        -or [double]$ActualVisual.frame_rate -ne 24.0 `
        -or [double]$ActualVisual.max_changed_pixel_fraction -le 0.0) {
        throw "Niagara actual visual gate did not pass: $ReportPath status=$($ActualVisual.status) frames=$($ActualVisual.rendered_frame_count) useful=$($ActualVisual.useful_frame_count) motion=$($ActualVisual.motion_pair_count)"
    }
}

function Assert-NiagaraLivePlanOverride {
    param(
        [string]$PacketPath
    )

    $Packet = Get-Content -LiteralPath $PacketPath -Raw | ConvertFrom-Json
    $Plan = $Packet.plan
    if (-not $Plan -or $Plan.status -ne "ready_for_approval" -or -not [bool]$Plan.ready) {
        throw "Niagara live plan was not ready for approval: $PacketPath status=$($Plan.status) ready=$($Plan.ready)"
    }
    if (-not $Plan.validation_override -or $Plan.validation_override.status -ne "accepted") {
        throw "Niagara live plan did not record an accepted validation override: $PacketPath"
    }
    if ($Plan.validation_runtime_resolution.status -ne "applied") {
        throw "Niagara live plan did not apply live editor validation resolution: $PacketPath status=$($Plan.validation_runtime_resolution.status)"
    }
    if ($Plan.commandlet_validation_baseline.status -ne "failed") {
        throw "Niagara live plan did not preserve the failed commandlet validation baseline: $PacketPath status=$($Plan.commandlet_validation_baseline.status)"
    }

    $AcceptedCodes = @($Plan.validation_override.acceptedCommandletBlockingIssueCodes | ForEach-Object { [string]$_ })
    if ($AcceptedCodes -notcontains "niagara.emitter_handles_empty_with_inner_emitters") {
        throw "Niagara live plan did not explicitly accept the documented commandlet-only Niagara issue: $PacketPath"
    }

    Assert-NiagaraLiveValidationEvidence $Plan.validation $PacketPath

    if (-not $Plan.uefn_project_verification -or $Plan.uefn_project_verification.status -ne "required_after_export") {
        throw "Niagara live plan did not preserve UEFN ingestion verification as required-after-export: $PacketPath"
    }
}

function Invoke-NiagaraLiveStatelessGate {
    param(
        [string]$RunSuffix
    )

    $NiagaraRoot = "/Game/CodexAutomationAuthoring/NiagaraLiveStateless_$RunSuffix"
    $NiagaraPath = "$NiagaraRoot/NS_LiveStateless_$RunSuffix"

    $NiagaraOutput = Invoke-CodexUefnCapture @(
        "author-niagara-system",
        "--path", $NiagaraPath,
        "--emitter-mode", "stateless-sprite",
        "--emitter-name", "CodexLiveSprite",
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-NiagaraLiveEditorGate $NiagaraOutput

    $CommandletValidatePath = Invoke-CodexUefnReportFailure @(
        "validate",
        "--asset", $NiagaraPath,
        "--runtime", "commandlet",
        "--timeout-seconds", "900"
    )
    Assert-NiagaraCommandletBlindSpot $CommandletValidatePath

    $LiveObservationReport = Invoke-CodexUefnReport @(
        "observe",
        "--asset", $NiagaraPath,
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-ObservationReport $LiveObservationReport @("niagara_system_summary", "niagara_lit_preview_scene_frame")
    Assert-NiagaraLiveObservation $LiveObservationReport

    $PlanPacket = Invoke-CodexUefnPacket @(
        "plan",
        "--asset", $NiagaraPath,
        "--runtime", "editor",
        "--conflict", "skip",
        "--timeout-seconds", "900"
    )
    Assert-NiagaraLivePlanOverride $PlanPacket
}

function Invoke-ControlRigCustomSolveGate {
    param(
        [string]$RunSuffix
    )

    $FbxSkeletalFixture = ".\test-assets\AnimatedCharacter.fbx"
    $FbxImportRoot = "/Game/CodexAutomationImportRegression/ControlRigSolve_$RunSuffix"
    $FbxSkeletalDest = "$FbxImportRoot/AnimatedCharacter"
    $SkeletalAssetPath = "$FbxSkeletalDest/AnimatedCharacter"

    $FbxSkeletalQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxSkeletalFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxSkeletalQuarantineMetadata ".fbx"
    $FbxSkeletalImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxSkeletalDest, "--kind", "skeletal-mesh", "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $FbxSkeletalImportReport
    Assert-ImportReportContainsDomain $FbxSkeletalImportReport @("skeletal_meshes") "skeletal_mesh"

    $ControlRigRoot = "/Game/CodexAutomationAuthoring/ControlRigSolve_$RunSuffix"
    $RootSolvePath = "$ControlRigRoot/CR_CustomSolve_$RunSuffix"
    $BoneSolvePath = "$ControlRigRoot/CR_CustomBoneSolve_$RunSuffix"

    Invoke-CodexUefn "author-control-rig" "--path" $RootSolvePath "--source" $SkeletalAssetPath "--replace-existing" "--solve-mode" "root-translation" "--translation" "10,0,0" "--timeout-seconds" "900"
    Invoke-CodexUefn "author-control-rig" "--path" $BoneSolvePath "--source" $SkeletalAssetPath "--replace-existing" "--solve-mode" "bone-translation" "--target-bone" "HandLeft" "--translation" "0,0,5" "--timeout-seconds" "900"

    $ValidationReport = Invoke-CodexUefnReport @("validate", "--asset", $RootSolvePath, "--asset", $BoneSolvePath, "--timeout-seconds", "900")
    Assert-ControlRigExpectedSolveValidation $ValidationReport @("Hips1", "HandLeft")

    $ObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $RootSolvePath, "--asset", $BoneSolvePath, "--timeout-seconds", "900")
    Assert-ObservationReport $ObservationReport @("control_rig_hierarchy_projection", "control_rig_runtime_pose_projection")
    Assert-ControlRigExpectedSolveValidation $ObservationReport @("Hips1", "HandLeft")
}

function Invoke-ControlRigControlsGate {
    param(
        [string]$RunSuffix
    )

    $FbxSkeletalFixture = ".\test-assets\AnimatedCharacter.fbx"
    $FbxImportRoot = "/Game/CodexAutomationImportRegression/ControlRigControls_$RunSuffix"
    $FbxSkeletalDest = "$FbxImportRoot/AnimatedCharacter"
    $SkeletalAssetPath = "$FbxSkeletalDest/AnimatedCharacter"

    $FbxSkeletalQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxSkeletalFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxSkeletalQuarantineMetadata ".fbx"
    $FbxSkeletalImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxSkeletalDest, "--kind", "skeletal-mesh", "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $FbxSkeletalImportReport
    Assert-ImportReportContainsDomain $FbxSkeletalImportReport @("skeletal_meshes") "skeletal_mesh"

    $ControlRigRoot = "/Game/CodexAutomationAuthoring/ControlRigControls_$RunSuffix"
    $ControlRigPath = "$ControlRigRoot/CR_SourceFkControl_$RunSuffix"
    $ExpectedControlShapeName = "Default"
    $ExpectedControlShapeTranslation = @(0.0, 6.0, 0.0)
    $ExpectedControlShapeScale = @(1.35, 1.35, 1.35)

    $AuthorOutput = Invoke-CodexUefnCapture @(
        "author-control-rig",
        "--path", $ControlRigPath,
        "--source", $SkeletalAssetPath,
        "--include-controls",
        "--control-target-bone", "HandLeft",
        "--control-shape-name", $ExpectedControlShapeName,
        "--control-shape-translation", "0,6,0",
        "--control-shape-rotation", "0,0,45",
        "--control-shape-scale", "1.35,1.35,1.35",
        "--replace-existing",
        "--timeout-seconds", "900")
    $AuthorReportPaths = @(
        $AuthorOutput |
            ForEach-Object { $_.ToString().Trim() } |
            Where-Object { $_ -match "\.codexuefn[\\/]+reports[\\/]+.+\.json$" } |
            ForEach-Object {
                if ([System.IO.Path]::IsPathRooted($_)) { $_ } else { Join-Path $RepoRoot $_ }
            }
    )
    $AuthorReport = @($AuthorReportPaths | Where-Object { (Split-Path -Leaf $_) -like "AuthorAssets-*.json" }) | Select-Object -Last 1
    $AuthorValidationReport = @($AuthorReportPaths | Where-Object { (Split-Path -Leaf $_) -like "Validate-*.json" }) | Select-Object -Last 1
    if (-not $AuthorReport -or -not (Test-Path -LiteralPath $AuthorReport)) {
        throw "Control Rig control fixture authoring did not write an AuthorAssets report."
    }
    if (-not $AuthorValidationReport -or -not (Test-Path -LiteralPath $AuthorValidationReport)) {
        throw "Control Rig control fixture authoring did not write the follow-up validation report."
    }

    $AuthorJson = Get-Content $AuthorReport -Raw | ConvertFrom-Json
    if ($AuthorJson.status -ne "completed" -or [int]$AuthorJson.authored_asset_count -ne 1) {
        throw "Control Rig control fixture authoring report did not complete cleanly: $AuthorReport status=$($AuthorJson.status) authored=$($AuthorJson.authored_asset_count)"
    }

    Assert-ControlRigControlFixtureValidation -ReportPath $AuthorValidationReport -ExpectedTargetBone "HandLeft" -ExpectedShapeName $ExpectedControlShapeName -ExpectedShapeTranslation $ExpectedControlShapeTranslation -ExpectedShapeScale $ExpectedControlShapeScale

    $ObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $ControlRigPath, "--timeout-seconds", "900")
    Assert-ObservationReport $ObservationReport @("control_rig_hierarchy_projection", "control_rig_runtime_pose_projection")
    Assert-ControlRigControlFixtureValidation -ReportPath $ObservationReport -ExpectedTargetBone "HandLeft" -ExpectedShapeName $ExpectedControlShapeName -ExpectedShapeTranslation $ExpectedControlShapeTranslation -ExpectedShapeScale $ExpectedControlShapeScale
}

function Invoke-ControlRigModularGate {
    param(
        [string]$RunSuffix
    )

    $FbxSkeletalFixture = ".\test-assets\AnimatedCharacter.fbx"
    $FbxImportRoot = "/Game/CodexAutomationImportRegression/ControlRigModular_$RunSuffix"
    $FbxSkeletalDest = "$FbxImportRoot/AnimatedCharacter"
    $SkeletalAssetPath = "$FbxSkeletalDest/AnimatedCharacter"

    $FbxSkeletalQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxSkeletalFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxSkeletalQuarantineMetadata ".fbx"
    $FbxSkeletalImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxSkeletalDest, "--kind", "skeletal-mesh", "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $FbxSkeletalImportReport
    Assert-ImportReportContainsDomain $FbxSkeletalImportReport @("skeletal_meshes") "skeletal_mesh"

    $ControlRigRoot = "/Game/CodexAutomationAuthoring/ControlRigModular_$RunSuffix"
    $ModularRigPath = "$ControlRigRoot/CR_ModularSource_$RunSuffix"

    $AuthorOutput = Invoke-CodexUefnCapture @("author-control-rig", "--path", $ModularRigPath, "--source", $SkeletalAssetPath, "--modular", "--replace-existing", "--timeout-seconds", "900")
    $AuthorReportPaths = @(
        $AuthorOutput |
            ForEach-Object { $_.ToString().Trim() } |
            Where-Object { $_ -match "\.codexuefn[\\/]+reports[\\/]+.+\.json$" } |
            ForEach-Object {
                if ([System.IO.Path]::IsPathRooted($_)) { $_ } else { Join-Path $RepoRoot $_ }
            }
    )
    $AuthorReport = @($AuthorReportPaths | Where-Object { (Split-Path -Leaf $_) -like "AuthorAssets-*.json" }) | Select-Object -Last 1
    $AuthorValidationReport = @($AuthorReportPaths | Where-Object { (Split-Path -Leaf $_) -like "Validate-*.json" }) | Select-Object -Last 1
    if (-not $AuthorReport -or -not (Test-Path -LiteralPath $AuthorReport)) {
        throw "Control Rig modular authoring did not write an AuthorAssets report."
    }
    if (-not $AuthorValidationReport -or -not (Test-Path -LiteralPath $AuthorValidationReport)) {
        throw "Control Rig modular authoring did not write the follow-up validation report."
    }

    $AuthorJson = Get-Content $AuthorReport -Raw | ConvertFrom-Json
    if ($AuthorJson.status -ne "completed" -or [int]$AuthorJson.authored_asset_count -ne 1) {
        throw "Control Rig modular authoring report did not complete cleanly: $AuthorReport status=$($AuthorJson.status) authored=$($AuthorJson.authored_asset_count)"
    }

    Assert-ControlRigModularSourceValidation $AuthorValidationReport

    $ObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $ModularRigPath, "--timeout-seconds", "900")
    Assert-ObservationReport $ObservationReport @("control_rig_hierarchy_projection", "control_rig_runtime_pose_projection")
    Assert-ControlRigModularSourceValidation $ObservationReport
}

function Invoke-FbxImportSettingsGate {
    param(
        [string]$RunSuffix
    )

    $FbxStaticFixture = ".\test-assets\BlenderCube.fbx"
    $FbxImportRoot = "/Game/CodexAutomationImportRegression/FbxImportSettings_$RunSuffix"
    $FbxStaticDest = "$FbxImportRoot/Static"
    $StaticAssetPath = "$FbxStaticDest/BlenderCube"

    $FbxStaticQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxStaticFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxStaticQuarantineMetadata ".fbx"

    $FbxStaticImportReport = Invoke-CodexUefnReport @(
        "import",
        "--file", $FbxStaticFixture,
        "--dest", $FbxStaticDest,
        "--kind", "static-mesh",
        "--fbx-combine-meshes", "false",
        "--fbx-generate-lightmap-uvs", "true",
        "--fbx-auto-generate-collision", "true",
        "--fbx-one-convex-hull-per-ucx", "false",
        "--fbx-import-materials", "true",
        "--fbx-import-textures", "true",
        "--replace-existing",
        "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $FbxStaticImportReport
    Assert-ImportReportContainsDomain $FbxStaticImportReport @("static_meshes") "static_mesh"
    Assert-FbxImportSettingsReport $FbxStaticImportReport "static_mesh"

    $PreRepairValidationReport = Invoke-CodexUefnReportFailure @("validate", "--asset", $StaticAssetPath, "--timeout-seconds", "900")
    Assert-ValidationReportFailedWithIssue $PreRepairValidationReport "static_mesh.lightmap_uv_channel_unavailable"

    Invoke-CodexUefn "repair-static-mesh" `
        "--asset" $StaticAssetPath `
        "--generate-lightmap-uvs" `
        "--lightmap-coordinate-index" "1" `
        "--lightmap-resolution" "64" `
        "--clear-simple-collision" `
        "--add-box-collision" `
        "--collision-complexity" "simple-and-complex" `
        "--lod-count" "2" `
        "--lod-percent-triangles" "1,0.5" `
        "--lod-screen-sizes" "1,0.5" `
        "--timeout-seconds" "900"

    $ValidationReport = Invoke-CodexUefnReport @("validate", "--asset", $StaticAssetPath, "--timeout-seconds", "900")
    $Validation = Get-Content -LiteralPath $ValidationReport -Raw | ConvertFrom-Json
    if ($Validation.status -ne "passed" -or [bool]$Validation.unknown_is_pass) {
        throw "FBX import settings validation did not pass with unknown_is_pass=false: $ValidationReport"
    }

    $ObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $StaticAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $ObservationReport @("static_mesh_projection", "static_mesh_uv", "static_mesh_simple_collision_projection")
}

function Invoke-SkeletalWeightPaintGate {
    param(
        [string]$AssetPath = "/Game/CodexProductionExamples/Skeletal/UniversalBaseCharacters/Superhero_Female_FullBody"
    )

    $ObservationReport = Invoke-CodexUefnReport @(
        "observe",
        "--asset", $AssetPath,
        "--timeout-seconds", "900"
    )
    Assert-ObservationReport $ObservationReport @("skeletal_reference_skeleton_projection", "skeletal_skin_weight_histogram", "skeletal_skin_weight_projection")
    Assert-SkeletalMeshObservation `
        $ObservationReport `
        -MinimumVertexCount 8000 `
        -MinimumBoneCount 60 `
        -MinimumTriangleCount 10000 `
        -AllowVerticesOverFourInfluences
}

function Invoke-SkeletonEditGate {
    param(
        [string]$RunSuffix,
        [string]$SourceAssetPath = "/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/SkeletalMeshes/Superhero_Female_FullBody",
        [string]$TargetAssetPath = "/Game/CodexProductionExamples/Skeletal/BoneEditing/SK_CodexMeasuredBoneEdit"
    )

    if (-not $RunSuffix) {
        $RunSuffix = Get-Date -Format "yyyyMMddHHmmss"
    }
    $MaterialPath = "/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/Materials/M_CodexSuperheroFemale_Textured_$RunSuffix"
    $BaseColorTexturePath = "/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/Textures/T_Superhero_Female_Dark_BaseColor"
    $NormalTexturePath = "/Game/CodexProductionExamples/Skeletal/UniversalBaseCharactersGltf/Superhero_Female_FullBody/Textures/T_Superhero_Female_Normal"
    $MaterialValidationReport = Invoke-CodexUefnReport @(
        "author-material",
        "--path", $MaterialPath,
        "--base-color-texture", $BaseColorTexturePath,
        "--normal-texture", $NormalTexturePath,
        "--roughness", "0.58",
        "--metallic", "0",
        "--replace-existing",
        "--runtime", "editor",
        "--timeout-seconds", "900"
    )
    Assert-TexturedMaterialValidation $MaterialValidationReport @($BaseColorTexturePath, $NormalTexturePath)

    $EditReport = Invoke-CodexUefnReport @(
        "author-skeleton-edit",
        "--source", $SourceAssetPath,
        "--path", $TargetAssetPath,
        "--parent-bone", "Head",
        "--new-bone", "CodexMeasuredBone",
        "--renamed-bone", "CodexMeasuredBone_Edited",
        "--initial-translation", "0,0,18",
        "--modified-translation", "0,0,32",
        "--tip-translation", "0,0,12",
        "--material", $MaterialPath,
        "--material-slot-index", "2",
        "--replace-existing",
        "--restart-editor",
        "--timeout-seconds", "900"
    )
    Assert-SkeletonEditReport $EditReport $MaterialPath 2

    $ObservationReport = Invoke-CodexUefnReport @(
        "observe",
        "--asset", $TargetAssetPath,
        "--timeout-seconds", "900"
    )
    Assert-ObservationReport $ObservationReport @("skeletal_reference_skeleton_projection", "skeletal_skin_weight_histogram", "skeletal_skin_weight_projection")
    Assert-SkeletalMeshObservation `
        $ObservationReport `
        -MinimumVertexCount 8000 `
        -MinimumBoneCount 67 `
        -MinimumTriangleCount 10000 `
        -AllowVerticesOverFourInfluences

    $Observation = Get-Content $ObservationReport -Raw | ConvertFrom-Json
    $ObservedMaterial = @(
        $Observation.validation.assets[0].domain_report.material_slots.slots |
            Where-Object { [int]$_.material_index -eq 2 -and [string]$_.material -match [regex]::Escape($MaterialPath) }
    ) | Select-Object -First 1
    if (-not $ObservedMaterial) {
        throw "Observed edited skeletal mesh did not retain the texture-driven material on body slot 2: $ObservationReport material=$MaterialPath"
    }
}

function Invoke-AnimationLivePreviewGate {
    param(
        [string]$RunSuffix
    )

    $FbxSkeletalFixture = ".\test-assets\AnimatedCharacter.fbx"
    $FbxImportRoot = "/Game/CodexAutomationImportRegression/AnimationLivePreview_$RunSuffix"
    $FbxSkeletalDest = "$FbxImportRoot/AnimatedCharacter"
    $FbxAnimationDest = "$FbxImportRoot/Animation"
    $SkeletalAssetPath = "$FbxSkeletalDest/AnimatedCharacter"
    $SkeletonAssetPath = "$FbxSkeletalDest/AnimatedCharacter_Skeleton"
    $AnimationAssetPath = "$FbxAnimationDest/AnimatedCharacter"

    $FbxSkeletalQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxSkeletalFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxSkeletalQuarantineMetadata ".fbx"

    $FbxSkeletalImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxSkeletalDest, "--kind", "skeletal-mesh", "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $FbxSkeletalImportReport
    Assert-ImportReportContainsDomain $FbxSkeletalImportReport @("skeletal_meshes") "skeletal_mesh"

    $FbxAnimationImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxAnimationDest, "--kind", "animation", "--skeleton", $SkeletonAssetPath, "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $FbxAnimationImportReport
    Assert-ImportReportContainsDomain $FbxAnimationImportReport @("animations") "animation"

    $LiveAnimationObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AnimationAssetPath, "--runtime", "editor", "--timeout-seconds", "600")
    Assert-ObservationReport $LiveAnimationObservationReport @("animation_editor_thumbnail_render", "animation_lit_preview_scene_frame")
    Assert-LiveAnimationThumbnailObservation $LiveAnimationObservationReport
}

function Invoke-AudioLivePlaybackGate {
    param(
        [string]$RunSuffix
    )

    $AudioFixture = ".\test-assets\SW_CodexSmokeTone.wav"
    Ensure-TestToneWav (Join-Path $RepoRoot $AudioFixture)

    $AudioRoot = "/Game/CodexAutomationImportRegression/AudioLivePlayback_$RunSuffix"
    $AudioAssetPath = "$AudioRoot/SW_CodexSmokeTone"
    $AudioQuarantineMetadata = Invoke-QuarantineAdd @("--file", $AudioFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $AudioQuarantineMetadata ".wav"

    $AudioImportReport = Invoke-CodexUefnReport @("import", "--file", $AudioFixture, "--dest", $AudioRoot, "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $AudioImportReport
    Assert-ImportReportContainsDomain $AudioImportReport @("audio") "auto"
    Assert-ImportReportContainsImportMethod $AudioImportReport "UAssetImportTask"

    $LiveAudioObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AudioAssetPath, "--runtime", "editor", "--enable-audio-playback", "--timeout-seconds", "600")
    Assert-ObservationReport $LiveAudioObservationReport @("sound_live_playback_probe")
    Assert-LiveAudioPlaybackObservation $LiveAudioObservationReport $AudioAssetPath
}

function Invoke-AudioSettingsGate {
    param(
        [string]$RunSuffix
    )

    $AudioFixture = ".\test-assets\SW_CodexSmokeTone.wav"
    Ensure-TestToneWav (Join-Path $RepoRoot $AudioFixture)

    $AudioRoot = "/Game/CodexAutomationImportRegression/AudioSettings_$RunSuffix"
    $AudioAssetPath = "$AudioRoot/SW_CodexSmokeTone"
    $AudioQuarantineMetadata = Invoke-QuarantineAdd @("--file", $AudioFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $AudioQuarantineMetadata ".wav"

    $AudioImportReport = Invoke-CodexUefnReport @("import", "--file", $AudioFixture, "--dest", $AudioRoot, "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $AudioImportReport
    Assert-ImportReportContainsDomain $AudioImportReport @("audio") "auto"
    Assert-ImportReportContainsImportMethod $AudioImportReport "UAssetImportTask"

    $AudioRepairOutput = Invoke-CodexUefnCapture @(
        "repair-audio",
        "--asset", $AudioAssetPath,
        "--looping", "true",
        "--attenuation-enabled", "true",
        "--attenuation-radius", "325",
        "--attenuation-falloff", "1200",
        "--spatialization", "true",
        "--concurrency-enabled", "true",
        "--max-concurrent", "2",
        "--resolution-rule", "stop-oldest",
        "--virtualization-mode", "play-when-silent",
        "--timeout-seconds", "900"
    )
    $AudioRepairReport = @(Get-ReportPathsFromOutput $AudioRepairOutput | Where-Object {
        (Split-Path -Leaf $_) -like "RepairAssets-*.json"
    } | Select-Object -Last 1)[0]
    if (-not $AudioRepairReport -or -not (Test-Path -LiteralPath $AudioRepairReport)) {
        throw "Audio settings repair did not produce a RepairAssets report. Reports: $((Get-ReportPathsFromOutput $AudioRepairOutput) -join ', ')"
    }
    Assert-AudioSettingsRepairReport $AudioRepairReport $AudioAssetPath

    $AudioValidationReport = Invoke-CodexUefnReport @("validate", "--asset", $AudioAssetPath, "--timeout-seconds", "900")
    Assert-ValidationReportPassed $AudioValidationReport

    $AudioObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AudioAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $AudioObservationReport @("sound_waveform_preview", "sound_spectrogram_preview")
    Assert-AudioFormatObservation $AudioObservationReport @($AudioAssetPath)
}

function Invoke-WidgetRuntimeInputGate {
    param(
        [string]$RunSuffix
    )

    $WidgetRoot = "/Game/CodexAutomationAuthoring/WidgetRuntimeInput_$RunSuffix"
    $WidgetPath = "$WidgetRoot/WBP_CodexRuntimeInput_$RunSuffix"

    $WidgetValidationReport = Invoke-CodexUefnReport @("author-widget", "--path", $WidgetPath, "--text", "Codex Runtime", "--with-controller-buttons", "--primary-label", "Accept", "--secondary-label", "Back", "--replace-existing")
    Assert-WidgetControllerNavigationValidation $WidgetValidationReport

    Remove-Item Env:\CODEX_ENABLE_WIDGET_PIE_VIEWPORT_PROBE -ErrorAction SilentlyContinue
    $WidgetObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $WidgetPath, "--runtime", "editor", "--timeout-seconds", "600")
    Assert-ObservationReport $WidgetObservationReport @("widget_umg_render")
    Assert-WidgetRuntimeNavigationObservation $WidgetObservationReport
}

function Invoke-WidgetAnimatedStateGate {
    param(
        [string]$RunSuffix
    )

    $WidgetRoot = "/Game/CodexAutomationAuthoring/WidgetAnimatedState_$RunSuffix"
    $WidgetPath = "$WidgetRoot/WBP_CodexAnimatedState_$RunSuffix"

    $WidgetValidationReport = Invoke-CodexUefnReport @("author-widget", "--path", $WidgetPath, "--text", "Codex Animated", "--with-controller-buttons", "--with-menu-animation", "--primary-label", "Accept", "--secondary-label", "Back", "--replace-existing")
    Assert-WidgetControllerNavigationValidation $WidgetValidationReport
    Assert-WidgetMenuAnimationValidation $WidgetValidationReport

    Remove-Item Env:\CODEX_ENABLE_WIDGET_PIE_VIEWPORT_PROBE -ErrorAction SilentlyContinue
    $WidgetObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $WidgetPath, "--runtime", "editor", "--timeout-seconds", "600")
    Assert-ObservationReport $WidgetObservationReport @("widget_umg_render", "widget_animation_state_render")
    Assert-WidgetRuntimeNavigationObservation $WidgetObservationReport
    Assert-WidgetAnimatedStateObservation $WidgetObservationReport
}

function Ensure-TestToneWav {
    param(
        [string]$Path
    )

    if (Test-Path $Path) {
        return
    }

    $Directory = Split-Path -Parent $Path
    if ($Directory -and -not (Test-Path $Directory)) {
        New-Item -ItemType Directory -Path $Directory | Out-Null
    }

    $SampleRate = 22050
    $DurationSeconds = 0.25
    $Channels = 1
    $BitsPerSample = 16
    $Frames = [int]($SampleRate * $DurationSeconds)
    $DataBytes = $Frames * $Channels * ($BitsPerSample / 8)
    $ByteRate = $SampleRate * $Channels * ($BitsPerSample / 8)
    $BlockAlign = $Channels * ($BitsPerSample / 8)
    $Amplitude = [int](32767 * 0.2)

    $Stream = [System.IO.File]::Create($Path)
    $Writer = New-Object System.IO.BinaryWriter($Stream)
    try {
        $Writer.Write([System.Text.Encoding]::ASCII.GetBytes("RIFF"))
        $Writer.Write([uint32](36 + $DataBytes))
        $Writer.Write([System.Text.Encoding]::ASCII.GetBytes("WAVE"))
        $Writer.Write([System.Text.Encoding]::ASCII.GetBytes("fmt "))
        $Writer.Write([uint32]16)
        $Writer.Write([uint16]1)
        $Writer.Write([uint16]$Channels)
        $Writer.Write([uint32]$SampleRate)
        $Writer.Write([uint32]$ByteRate)
        $Writer.Write([uint16]$BlockAlign)
        $Writer.Write([uint16]$BitsPerSample)
        $Writer.Write([System.Text.Encoding]::ASCII.GetBytes("data"))
        $Writer.Write([uint32]$DataBytes)

        for ($Index = 0; $Index -lt $Frames; $Index++) {
            $Sample = [int16]([Math]::Round([Math]::Sin(2 * [Math]::PI * 440 * $Index / $SampleRate) * $Amplitude))
            $Writer.Write($Sample)
        }
    }
    finally {
        $Writer.Dispose()
        $Stream.Dispose()
    }
}

function Get-FfmpegPath {
    $Command = Get-Command ffmpeg -ErrorAction SilentlyContinue
    if ($Command -and $Command.Source) {
        return $Command.Source
    }

    $KnownPath = "C:\ffmpeg\bin\ffmpeg.exe"
    if (Test-Path -LiteralPath $KnownPath) {
        return $KnownPath
    }

    throw "ffmpeg is required to create non-WAV audio smoke fixtures, but it was not found on PATH or at $KnownPath."
}

function Ensure-TestToneAudioFormatFixtures {
    param(
        [string]$WavPath
    )

    Ensure-TestToneWav $WavPath

    $Directory = Split-Path -Parent $WavPath
    if ($Directory -and -not (Test-Path -LiteralPath $Directory)) {
        New-Item -ItemType Directory -Path $Directory | Out-Null
    }

    $Ffmpeg = Get-FfmpegPath
    $Outputs = @(
        @{ Path = (Join-Path $Directory "SW_CodexSmokeToneOgg.ogg"); Args = @("-y", "-hide_banner", "-loglevel", "error", "-i", $WavPath, "-ar", "22050", "-ac", "1", "-c:a", "libvorbis") },
        @{ Path = (Join-Path $Directory "SW_CodexSmokeToneFlac.flac"); Args = @("-y", "-hide_banner", "-loglevel", "error", "-i", $WavPath, "-ar", "22050", "-ac", "1", "-c:a", "flac") },
        @{ Path = (Join-Path $Directory "SW_CodexSmokeToneAiff.aiff"); Args = @("-y", "-hide_banner", "-loglevel", "error", "-i", $WavPath, "-ar", "22050", "-ac", "1", "-c:a", "pcm_s16be") },
        @{ Path = (Join-Path $Directory "SW_CodexSmokeTone.ogg"); Args = @("-y", "-hide_banner", "-loglevel", "error", "-i", $WavPath, "-ar", "22050", "-ac", "1", "-c:a", "libvorbis") },
        @{ Path = (Join-Path $Directory "SW_CodexSmokeTone.flac"); Args = @("-y", "-hide_banner", "-loglevel", "error", "-i", $WavPath, "-ar", "22050", "-ac", "1", "-c:a", "flac") }
    )

    foreach ($Output in $Outputs) {
        if (Test-Path -LiteralPath $Output.Path) {
            continue
        }

        & $Ffmpeg @($Output.Args + @($Output.Path))
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $Output.Path)) {
            throw "ffmpeg failed to create audio smoke fixture: $($Output.Path)"
        }
    }
}

Push-Location $RepoRoot
try {
    $script:UnrealCrashBaseline = Get-UnrealCrashSnapshot

    Invoke-CheckedProcess "dotnet" @("build", $Project)

    if (-not $SkipPluginInstallBuild) {
        Invoke-CodexUefn "install-plugin"
        Invoke-CodexUefn "build-plugin"
    }

    Invoke-CodexUefn "capability"

    $RunSuffix = Get-Date -Format "yyyyMMddHHmmss"
    if ($OnlyUefnReadiness) {
        Invoke-UefnReadinessGate
        Assert-NoNewUnrealCrashes "uefn readiness gate"
        Write-UnrealCrashAuditReport "passed" "uefn_readiness_gate_completed" @()
        return
    }

    if ($OnlyUefnReflectionAllExported) {
        Invoke-UefnReflectionAllExportedGate
        Assert-NoNewUnrealCrashes "uefn all-exported reflection gate"
        Write-UnrealCrashAuditReport "passed" "uefn_all_exported_reflection_gate_completed" @()
        return
    }

    if ($OnlyUefnReflectionCurrentContent) {
        Invoke-UefnReflectionCurrentContentGate
        Assert-NoNewUnrealCrashes "uefn current-content reflection gate"
        Write-UnrealCrashAuditReport "passed" "uefn_current_content_reflection_gate_completed" @()
        return
    }

    if ($OnlyUefnReflectionCurrentHashBacked) {
        Invoke-UefnReflectionCurrentHashBackedGate
        Assert-NoNewUnrealCrashes "uefn current hash-backed reflection gate"
        Write-UnrealCrashAuditReport "passed" "uefn_current_hash_backed_reflection_gate_completed" @()
        return
    }

    if ($OnlyUefnAssetRegistryCurrentHashBacked) {
        Invoke-UefnAssetRegistryCurrentHashBackedGate
        Assert-NoNewUnrealCrashes "uefn current hash-backed asset-registry gate"
        Write-UnrealCrashAuditReport "passed" "uefn_current_hash_backed_asset_registry_gate_completed" @()
        return
    }

    if ($OnlyUefnCmdLinkAssetRegistryCurrentHashBacked) {
        Invoke-UefnCmdLinkAssetRegistryCurrentHashBackedGate
        Assert-NoNewUnrealCrashes "uefn current hash-backed CmdLink asset-registry gate"
        Write-UnrealCrashAuditReport "passed" "uefn_current_hash_backed_cmdlink_asset_registry_gate_completed" @()
        return
    }

    if ($OnlyMaterialFunctionGate) {
        Invoke-MaterialFunctionReloadGate $RunSuffix
        Assert-NoNewUnrealCrashes "material function reload gate"
        Write-UnrealCrashAuditReport "passed" "material_function_reload_gate_completed" @()
        return
    }

    if ($OnlyComposableMaterialGraph) {
        Invoke-ComposableMaterialGraphGate $RunSuffix
        Assert-NoNewUnrealCrashes "composable material graph gate"
        Write-UnrealCrashAuditReport "passed" "composable_material_graph_gate_completed" @()
        return
    }

    if ($OnlyControlRigCustomSolve) {
        Invoke-ControlRigCustomSolveGate $RunSuffix
        Assert-NoNewUnrealCrashes "control rig custom solve gate"
        Write-UnrealCrashAuditReport "passed" "control_rig_custom_solve_gate_completed" @()
        return
    }

    if ($OnlyControlRigControls) {
        Invoke-ControlRigControlsGate $RunSuffix
        Assert-NoNewUnrealCrashes "control rig controls gate"
        Write-UnrealCrashAuditReport "passed" "control_rig_controls_gate_completed" @()
        return
    }

    if ($OnlyControlRigModular) {
        Invoke-ControlRigModularGate $RunSuffix
        Assert-NoNewUnrealCrashes "control rig modular gate"
        Write-UnrealCrashAuditReport "passed" "control_rig_modular_gate_completed" @()
        return
    }

    if ($OnlyNiagaraLiveStateless) {
        Invoke-NiagaraLiveStatelessGate $RunSuffix
        Assert-NoNewUnrealCrashes "niagara live stateless gate"
        Write-UnrealCrashAuditReport "passed" "niagara_live_stateless_gate_completed" @()
        return
    }

    if ($OnlyAnimationLivePreview) {
        Invoke-AnimationLivePreviewGate $RunSuffix
        Assert-NoNewUnrealCrashes "animation live preview gate"
        Write-UnrealCrashAuditReport "passed" "animation_live_preview_gate_completed" @()
        return
    }

    if ($OnlyAudioLivePlayback) {
        Invoke-AudioLivePlaybackGate $RunSuffix
        Assert-NoNewUnrealCrashes "audio live playback gate"
        Write-UnrealCrashAuditReport "passed" "audio_live_playback_gate_completed" @()
        return
    }

    if ($OnlyAudioSettings) {
        Invoke-AudioSettingsGate $RunSuffix
        Assert-NoNewUnrealCrashes "audio settings gate"
        Write-UnrealCrashAuditReport "passed" "audio_settings_gate_completed" @()
        return
    }

    if ($OnlyWidgetRuntimeInput) {
        Invoke-WidgetRuntimeInputGate $RunSuffix
        Assert-NoNewUnrealCrashes "widget runtime input gate"
        Write-UnrealCrashAuditReport "passed" "widget_runtime_input_gate_completed" @()
        return
    }

    if ($OnlyWidgetAnimatedState) {
        Invoke-WidgetAnimatedStateGate $RunSuffix
        Assert-NoNewUnrealCrashes "widget animated state gate"
        Write-UnrealCrashAuditReport "passed" "widget_animated_state_gate_completed" @()
        return
    }

    if ($OnlyFbxImportSettings) {
        Invoke-FbxImportSettingsGate $RunSuffix
        Assert-NoNewUnrealCrashes "fbx import settings gate"
        Write-UnrealCrashAuditReport "passed" "fbx_import_settings_gate_completed" @()
        return
    }

    if ($OnlySkeletalWeightPaint) {
        Invoke-SkeletalWeightPaintGate
        Assert-NoNewUnrealCrashes "skeletal weight paint gate"
        Write-UnrealCrashAuditReport "passed" "skeletal_weight_paint_gate_completed" @()
        return
    }

    if ($OnlySkeletonEdit) {
        Invoke-SkeletonEditGate -RunSuffix $RunSuffix
        Assert-NoNewUnrealCrashes "skeleton edit gate"
        Write-UnrealCrashAuditReport "passed" "skeleton_edit_gate_completed" @()
        return
    }

    $FbxImportRoot = "/Game/CodexAutomationImportRegression/FbxSmoke_$RunSuffix"
    if ($IncludeUefnExportRollback) {
        $AuthorRoot = "/Game/CodexAutomationAuthoring/Smoke_$RunSuffix"
        $WidgetPath = "$AuthorRoot/WBP_CodexSmoke_$RunSuffix"
        $NiagaraPath = "$AuthorRoot/NS_CodexSmoke_$RunSuffix"
        $ControlRigPath = "$AuthorRoot/CR_CodexSmoke_$RunSuffix"
    }
    else {
        $AuthorRoot = "/Game/CodexAutomationAuthoring"
        $WidgetPath = "$AuthorRoot/WBP_CodexSmoke"
        $NiagaraPath = "$AuthorRoot/NS_CodexSmoke"
        $ControlRigPath = "$AuthorRoot/CR_CodexSmoke"
    }

    $TextureAssetPath = "/Game/CodexAutomationImportRegression/Textures/CodexBaseColor"
    $TextureQuarantineMetadata = Invoke-QuarantineAdd @("--file", ".\test-assets\CodexBaseColor.png", "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $TextureQuarantineMetadata ".png"
    $TextureImportReport = Invoke-CodexUefnReport @("import", "--file", ".\test-assets\CodexBaseColor.png", "--dest", "/Game/CodexAutomationImportRegression/Textures", "--replace-existing")
    Assert-ImportReportQuarantineMetadata $TextureImportReport
    $TextureObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $TextureAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $TextureObservationReport @("texture_source_preview")
    Assert-TextureSourceObservation $TextureObservationReport
    $TexturePlanPacket = Invoke-CodexUefnPacket @("plan", "--asset", $TextureAssetPath, "--conflict", "skip")
    Assert-PlanProvenanceGatePassed $TexturePlanPacket $TextureAssetPath | Out-Null

    $TextureFormatRoot = "/Game/CodexAutomationImportRegression/TextureFormats_$RunSuffix"
    $TextureFormatFixtures = @(
        @{ File = ".\test-assets\CodexFormatSmokeJpeg.jpg"; Extension = ".jpg"; Asset = "$TextureFormatRoot/CodexFormatSmokeJpeg" },
        @{ File = ".\test-assets\CodexFormatSmokeTga.tga"; Extension = ".tga"; Asset = "$TextureFormatRoot/CodexFormatSmokeTga" },
        @{ File = ".\test-assets\CodexFormatSmokeTiff.tif"; Extension = ".tif"; Asset = "$TextureFormatRoot/CodexFormatSmokeTiff" }
    )
    $TextureFormatImportArgs = @("import", "--dest", $TextureFormatRoot, "--replace-existing")
    foreach ($Fixture in $TextureFormatFixtures) {
        $FormatMetadata = Invoke-QuarantineAdd @("--file", $Fixture.File, "--source-url", "local-fixture", "--license", "internal-test")
        Assert-QuarantineImportEligible $FormatMetadata $Fixture.Extension
        $TextureFormatImportArgs += @("--file", $Fixture.File)
    }
    $TextureFormatImportReport = Invoke-CodexUefnReport $TextureFormatImportArgs
    Assert-ImportReportQuarantineMetadata $TextureFormatImportReport
    Assert-ImportReportContainsDomain $TextureFormatImportReport @("textures") "auto"
    Assert-ImportReportContainsImportMethod $TextureFormatImportReport "FImageUtils::CreateTexture"
    Assert-ImportReportContainsImportMethod $TextureFormatImportReport "UAssetImportTask"
    $TextureFormatObserveArgs = @("observe", "--timeout-seconds", "900")
    foreach ($Fixture in $TextureFormatFixtures) {
        $TextureFormatObserveArgs += @("--asset", $Fixture.Asset)
    }
    $TextureFormatObservationReport = Invoke-CodexUefnReport $TextureFormatObserveArgs
    Assert-ObservationReport $TextureFormatObservationReport @("texture_source_preview")
    Assert-TextureFormatObservation $TextureFormatObservationReport @($TextureFormatFixtures | ForEach-Object { $_.Asset })

    $StaticAssetPath = "/Game/CodexAutomationImportRegression/Obj/GeneratedGrid"
    $StaticQuarantineMetadata = Invoke-QuarantineAdd @("--file", ".\test-assets\GeneratedGrid.obj", "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $StaticQuarantineMetadata ".obj"
    $StaticImportReport = Invoke-CodexUefnReport @("import", "--file", ".\test-assets\GeneratedGrid.obj", "--dest", "/Game/CodexAutomationImportRegression/Obj", "--replace-existing")
    Assert-ImportReportQuarantineMetadata $StaticImportReport
    # Reimport preserves some existing static mesh build settings; the repair command is the validation gate for this mesh.
    Invoke-CodexUefn "repair-static-mesh" "--asset" $StaticAssetPath "--clear-simple-collision" "--add-box-collision" "--collision-complexity" "simple-and-complex" "--lightmap-coordinate-index" "1" "--lightmap-resolution" "64" "--generate-lightmap-uvs" "--lod-count" "2" "--lod-percent-triangles" "1,0.5" "--lod-screen-sizes" "1,0.5"
    $StaticObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $StaticAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $StaticObservationReport @("static_mesh_projection", "static_mesh_material_slot_projection", "static_mesh_uv", "static_mesh_lod_projection", "static_mesh_normals_tangents", "static_mesh_simple_collision_projection")
    Assert-StaticMeshMaterialSlotObservation $StaticObservationReport
    Assert-StaticMeshTopologyObservation $StaticObservationReport
    Assert-StaticMeshUvLightmapObservation $StaticObservationReport
    $StaticPlanPacket = Invoke-CodexUefnPacket @("plan", "--asset", $StaticAssetPath, "--conflict", "skip")
    $StaticProvenanceRecord = Assert-PlanProvenanceGatePassed $StaticPlanPacket $StaticAssetPath
    Invoke-CodexUefn "approve" "--packet" $StaticPlanPacket
    $StaticProvenanceBackup = "$StaticProvenanceRecord.smoke-missing-provenance-$RunSuffix.bak"
    Move-Item -LiteralPath $StaticProvenanceRecord -Destination $StaticProvenanceBackup
    try {
        $MissingProvenancePacket = Invoke-CodexUefnPacket @("plan", "--asset", $StaticAssetPath, "--conflict", "skip")
        Assert-PlanProvenanceGateFailed $MissingProvenancePacket "provenance.record_missing"
        $StaleExportOutput = Invoke-CodexUefnCaptureFailure @("export", "--packet", $StaticPlanPacket)
        if (($StaleExportOutput -join "`n") -notmatch "provenanceRecordExists changed") {
            throw "Stale approved export did not report provenanceRecordExists changed after provenance record was removed."
        }
    }
    finally {
        if (Test-Path -LiteralPath $StaticProvenanceBackup) {
            Move-Item -LiteralPath $StaticProvenanceBackup -Destination $StaticProvenanceRecord -Force
        }
    }

    $FbxStaticFixture = ".\test-assets\BlenderCube.fbx"
    $FbxStaticQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxStaticFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxStaticQuarantineMetadata ".fbx"
    $FbxStaticImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxStaticFixture, "--dest", "$FbxImportRoot/Static", "--kind", "static-mesh", "--replace-existing")
    Assert-ImportReportQuarantineMetadata $FbxStaticImportReport
    Assert-ImportReportContainsDomain $FbxStaticImportReport @("static_meshes") "static_mesh"

    $GlbImportRoot = "/Game/CodexAutomationImportRegression/GltfSmoke_$RunSuffix"
    $GlbFixture = ".\test-assets\CodexTriangle.glb"
    $GlbQuarantineMetadata = Invoke-QuarantineAdd @("--file", $GlbFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $GlbQuarantineMetadata ".glb"
    $GlbImportReport = Invoke-CodexUefnReport @("import", "--file", $GlbFixture, "--dest", $GlbImportRoot, "--replace-existing")
    Assert-ImportReportQuarantineMetadata $GlbImportReport
    Assert-ImportReportContainsDomain $GlbImportReport @("static_meshes") "auto"
    Assert-ImportReportContainsImportMethod $GlbImportReport "UAssetImportTask"
    $GlbAssetPath = Get-ImportedAssetPackageByDomain $GlbImportReport "static_meshes"
    $GlbObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $GlbAssetPath, "--timeout-seconds", "300")
    Assert-ObservationReport $GlbObservationReport @("static_mesh_projection", "static_mesh_material_slot_projection", "static_mesh_lod_projection")

    $GltfSidecarFixture = ".\test-assets\CodexTriangle.gltf"
    Assert-GltfSidecarFixture $GltfSidecarFixture "CodexTriangle.bin"
    $GltfSidecarQuarantineMetadata = Invoke-QuarantineAdd @("--file", $GltfSidecarFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $GltfSidecarQuarantineMetadata ".gltf"
    Assert-QuarantineStoredSidecarCopied $GltfSidecarQuarantineMetadata "CodexTriangle.bin"
    $GltfSidecarImportReport = Invoke-CodexUefnReport @("import", "--file", $GltfSidecarFixture, "--dest", "$GlbImportRoot/Sidecar", "--replace-existing")
    Assert-ImportReportQuarantineMetadata $GltfSidecarImportReport
    Assert-ImportReportContainsDomain $GltfSidecarImportReport @("static_meshes") "auto"
    Assert-ImportReportContainsImportMethod $GltfSidecarImportReport "UAssetImportTask"
    $GltfSidecarAssetPath = Get-ImportedAssetPackageByDomain $GltfSidecarImportReport "static_meshes"
    $GltfSidecarObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $GltfSidecarAssetPath, "--timeout-seconds", "300")
    Assert-ObservationReport $GltfSidecarObservationReport @("static_mesh_projection", "static_mesh_material_slot_projection", "static_mesh_lod_projection")

    $AlembicFixture = ".\test-assets\CodexTriangle.abc"
    $AlembicFixturePath = Join-Path $RepoRoot "test-assets\CodexTriangle.abc"
    if (-not (Test-Path -LiteralPath $AlembicFixturePath)) {
        & (Join-Path $PSScriptRoot "generate-alembic-fixture.ps1") -OutputPath $AlembicFixturePath | Out-Host
    }
    if (-not (Test-Path -LiteralPath $AlembicFixturePath)) {
        throw "Alembic fixture was not generated: $AlembicFixturePath"
    }

    $AlembicImportRoot = "/Game/CodexAutomationImportRegression/AlembicSmoke_$RunSuffix"
    $AlembicQuarantineMetadata = Invoke-QuarantineAdd @("--file", $AlembicFixture, "--source-url", "local-generated://scripts/GenerateAlembicFixture.cpp", "--license", "internal-test")
    Assert-QuarantineImportEligible $AlembicQuarantineMetadata ".abc"
    Assert-QuarantineDependencyModel $AlembicQuarantineMetadata "single_file_or_embedded_dependencies"
    $AlembicImportReport = Invoke-CodexUefnReport @("import", "--file", $AlembicFixture, "--dest", $AlembicImportRoot, "--kind", "auto", "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $AlembicImportReport
    Assert-ImportReportContainsDomain $AlembicImportReport @("static_meshes") "auto"
    Assert-ImportReportContainsImportMethod $AlembicImportReport "UAssetImportTask"
    $AlembicAssetPath = Get-ImportedAssetPackageByDomain $AlembicImportReport "static_meshes"
    Invoke-CodexUefn "repair-static-mesh" "--asset" $AlembicAssetPath "--clear-simple-collision" "--add-box-collision" "--collision-complexity" "simple-and-complex" "--lightmap-coordinate-index" "1" "--lightmap-resolution" "64" "--generate-lightmap-uvs" "--timeout-seconds" "900"
    $AlembicObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AlembicAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $AlembicObservationReport @("static_mesh_projection", "static_mesh_material_slot_projection", "static_mesh_lod_projection", "static_mesh_uv", "static_mesh_simple_collision_projection")
    Assert-StaticMeshMaterialSlotObservation $AlembicObservationReport
    Assert-StaticMeshTopologyObservation $AlembicObservationReport
    Assert-StaticMeshUvLightmapObservation $AlembicObservationReport
    $AlembicPlanPacket = Invoke-CodexUefnPacket @("plan", "--asset", $AlembicAssetPath, "--conflict", "skip")
    Assert-PlanProvenanceGatePassed $AlembicPlanPacket $AlembicAssetPath | Out-Null

    $BlockedQuarantineMetadata = Invoke-QuarantineAdd @("--file", ".\test-assets\CodexBlockedScript.ps1")
    Assert-QuarantineBlockedMetadata $BlockedQuarantineMetadata ".ps1" "quarantine.executable_or_script_extension"
    $BlockedOutput = Invoke-CodexUefnCaptureFailure @("import", "--file", ".\test-assets\CodexBlockedScript.ps1", "--dest", "/Game/CodexAutomationImportRegression/BlockedScript")
    $BlockedReport = ($BlockedOutput | ForEach-Object { $_.ToString().Trim() } | Select-String -Pattern "\.codexuefn[\\/]+reports[\\/]+ImportAssetsPreflight-.+\.json" | Select-Object -Last 1).Matches.Value
    if (-not $BlockedReport) {
        throw "Could not find blocked import preflight report path"
    }
    if (-not [System.IO.Path]::IsPathRooted($BlockedReport)) {
        $BlockedReport = Join-Path $RepoRoot $BlockedReport
    }
    Assert-ImportPreflightBlockedReport $BlockedReport

    $UsdImportRoot = "/Game/CodexAutomationImportRegression/UsdSmoke_$RunSuffix"
    $UsdFixture = ".\test-assets\CodexTriangle.usda"
    $UsdQuarantineMetadata = Invoke-QuarantineAdd @("--file", $UsdFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $UsdQuarantineMetadata ".usda"
    Assert-QuarantineDependencyModel $UsdQuarantineMetadata "usd_text_asset_path_sidecar_scan"
    $UsdImportReport = Invoke-CodexUefnReport @("import", "--file", $UsdFixture, "--dest", $UsdImportRoot, "--kind", "auto", "--replace-existing", "--timeout-seconds", "900")
    Assert-ImportReportQuarantineMetadata $UsdImportReport
    Assert-ImportReportContainsDomain $UsdImportReport @("static_meshes") "auto"
    Assert-ImportReportContainsImportMethod $UsdImportReport "UAssetImportTask"
    $UsdAssetPath = Get-ImportedAssetPackageByDomain $UsdImportReport "static_meshes"
    $UsdObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $UsdAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $UsdObservationReport @("static_mesh_projection", "static_mesh_material_slot_projection", "static_mesh_lod_projection")
    $UsdPlanPacket = Invoke-CodexUefnPacket @("plan", "--asset", $UsdAssetPath, "--conflict", "skip")
    Assert-PlanProvenanceGatePassed $UsdPlanPacket $UsdAssetPath | Out-Null

    $UsdBinaryFixtures = @(
        @{ File = ".\test-assets\CodexTriangle.usdc"; Extension = ".usdc"; Root = "$UsdImportRoot/Binary" },
        @{ File = ".\test-assets\CodexTriangle.usdz"; Extension = ".usdz"; Root = "$UsdImportRoot/Zip" }
    )
    foreach ($Fixture in $UsdBinaryFixtures) {
        $FixturePath = Join-Path $RepoRoot $Fixture.File
        if (-not (Test-Path -LiteralPath $FixturePath)) {
            throw "USD binary/container fixture is missing: $($Fixture.File)"
        }

        $UsdBinaryQuarantineMetadata = Invoke-QuarantineAdd @("--file", $Fixture.File, "--source-url", "local-fixture", "--license", "internal-test")
        Assert-QuarantineImportEligible $UsdBinaryQuarantineMetadata $Fixture.Extension
        Assert-QuarantineDependencyModel $UsdBinaryQuarantineMetadata "single_file_or_embedded_dependencies"
        $UsdBinaryImportReport = Invoke-CodexUefnReport @("import", "--file", $Fixture.File, "--dest", $Fixture.Root, "--kind", "auto", "--replace-existing", "--timeout-seconds", "900")
        Assert-ImportReportQuarantineMetadata $UsdBinaryImportReport
        Assert-ImportReportContainsDomain $UsdBinaryImportReport @("static_meshes") "auto"
        Assert-ImportReportContainsImportMethod $UsdBinaryImportReport "UAssetImportTask"
        $UsdBinaryAssetPath = Get-ImportedAssetPackageByDomain $UsdBinaryImportReport "static_meshes"
        $UsdBinaryObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $UsdBinaryAssetPath, "--timeout-seconds", "900")
        Assert-ObservationReport $UsdBinaryObservationReport @("static_mesh_projection", "static_mesh_material_slot_projection", "static_mesh_lod_projection")
        $UsdBinaryPlanPacket = Invoke-CodexUefnPacket @("plan", "--asset", $UsdBinaryAssetPath, "--conflict", "skip")
        Assert-PlanProvenanceGatePassed $UsdBinaryPlanPacket $UsdBinaryAssetPath | Out-Null
    }

    $AudioFixture = ".\test-assets\SW_CodexSmokeTone.wav"
    Ensure-TestToneWav (Join-Path $RepoRoot $AudioFixture)
    Ensure-TestToneAudioFormatFixtures (Join-Path $RepoRoot $AudioFixture)
    $AudioQuarantineMetadata = Invoke-QuarantineAdd @("--file", $AudioFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $AudioQuarantineMetadata ".wav"
    $AudioAssetPath = "/Game/CodexAutomationImportRegression/Audio/SW_CodexSmokeTone"
    $AudioImportReport = Invoke-CodexUefnReport @("import", "--file", $AudioFixture, "--dest", "/Game/CodexAutomationImportRegression/Audio", "--replace-existing")
    Assert-ImportReportQuarantineMetadata $AudioImportReport
    Assert-ImportReportContainsDomain $AudioImportReport @("audio") "auto"
    Assert-ImportReportContainsImportMethod $AudioImportReport "UAssetImportTask"
    $AudioObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AudioAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $AudioObservationReport @("sound_waveform_preview", "sound_spectrogram_preview")
    Assert-AudioFormatObservation $AudioObservationReport @($AudioAssetPath)
    $AudioPlanPacket = Invoke-CodexUefnPacket @("plan", "--asset", $AudioAssetPath, "--conflict", "skip")
    Assert-PlanProvenanceGatePassed $AudioPlanPacket $AudioAssetPath | Out-Null

    $AudioFormatRoot = "/Game/CodexAutomationImportRegression/AudioFormats_$RunSuffix"
    $AudioFormatFixtures = @(
        @{ File = ".\test-assets\SW_CodexSmokeToneOgg.ogg"; Extension = ".ogg"; Asset = "$AudioFormatRoot/SW_CodexSmokeToneOgg" },
        @{ File = ".\test-assets\SW_CodexSmokeToneFlac.flac"; Extension = ".flac"; Asset = "$AudioFormatRoot/SW_CodexSmokeToneFlac" },
        @{ File = ".\test-assets\SW_CodexSmokeToneAiff.aiff"; Extension = ".aiff"; Asset = "$AudioFormatRoot/SW_CodexSmokeToneAiff" }
    )
    $AudioFormatImportArgs = @("import", "--dest", $AudioFormatRoot, "--replace-existing", "--timeout-seconds", "900")
    foreach ($Fixture in $AudioFormatFixtures) {
        $FormatMetadata = Invoke-QuarantineAdd @("--file", $Fixture.File, "--source-url", "local-fixture", "--license", "internal-test")
        Assert-QuarantineImportEligible $FormatMetadata $Fixture.Extension
        $AudioFormatImportArgs += @("--file", $Fixture.File)
    }
    $AudioFormatImportReport = Invoke-CodexUefnReport $AudioFormatImportArgs
    Assert-ImportReportQuarantineMetadata $AudioFormatImportReport
    Assert-ImportReportContainsDomain $AudioFormatImportReport @("audio") "auto"
    Assert-ImportReportContainsImportMethod $AudioFormatImportReport "UAssetImportTask"
    $AudioFormatObserveArgs = @("observe", "--timeout-seconds", "900")
    foreach ($Fixture in $AudioFormatFixtures) {
        $AudioFormatObserveArgs += @("--asset", $Fixture.Asset)
    }
    $AudioFormatObservationReport = Invoke-CodexUefnReport $AudioFormatObserveArgs
    Assert-ObservationReport $AudioFormatObservationReport @("sound_waveform_preview", "sound_spectrogram_preview")
    Assert-AudioFormatObservation $AudioFormatObservationReport @($AudioFormatFixtures | ForEach-Object { $_.Asset })

    foreach ($CollisionFixture in @(".\test-assets\SW_CodexSmokeTone.ogg", ".\test-assets\SW_CodexSmokeTone.flac")) {
        $CollisionMetadata = Invoke-QuarantineAdd @("--file", $CollisionFixture, "--source-url", "local-fixture", "--license", "internal-test")
        Assert-QuarantineImportEligible $CollisionMetadata ([System.IO.Path]::GetExtension($CollisionFixture))
    }
    $AudioDuplicateRoot = "/Game/CodexAutomationImportRegression/AudioDuplicate_$RunSuffix"
    $AudioDuplicateReport = Invoke-CodexUefnReportFailure @("import", "--dest", $AudioDuplicateRoot, "--replace-existing", "--timeout-seconds", "900", "--file", ".\test-assets\SW_CodexSmokeTone.ogg", "--file", ".\test-assets\SW_CodexSmokeTone.flac")
    Assert-ImportReportFailedWithIssue $AudioDuplicateReport "import.duplicate_destination_in_request"

    $FbxSkeletalFixture = ".\test-assets\AnimatedCharacter.fbx"
    $FbxSkeletalDest = "$FbxImportRoot/AnimatedCharacter"
    $FbxAnimationDest = "$FbxImportRoot/Animation"
    $SkeletalAssetPath = "$FbxSkeletalDest/AnimatedCharacter"
    $SkeletonAssetPath = "$FbxSkeletalDest/AnimatedCharacter_Skeleton"
    $AnimationAssetPath = "$FbxAnimationDest/AnimatedCharacter"
    $FbxSkeletalQuarantineMetadata = Invoke-QuarantineAdd @("--file", $FbxSkeletalFixture, "--source-url", "local-fixture", "--license", "internal-test")
    Assert-QuarantineImportEligible $FbxSkeletalQuarantineMetadata ".fbx"
    $FbxSkeletalImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxSkeletalDest, "--kind", "skeletal-mesh", "--replace-existing")
    Assert-ImportReportQuarantineMetadata $FbxSkeletalImportReport
    Assert-ImportReportContainsDomain $FbxSkeletalImportReport @("skeletal_meshes") "skeletal_mesh"
    $FbxAnimationImportReport = Invoke-CodexUefnReport @("import", "--file", $FbxSkeletalFixture, "--dest", $FbxAnimationDest, "--kind", "animation", "--skeleton", $SkeletonAssetPath, "--replace-existing")
    Assert-ImportReportQuarantineMetadata $FbxAnimationImportReport
    Assert-ImportReportContainsDomain $FbxAnimationImportReport @("animations") "animation"

    $SkeletalObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $SkeletalAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $SkeletalObservationReport @("skeletal_reference_skeleton_projection", "skeletal_skin_weight_histogram", "skeletal_skin_weight_projection")
    Assert-SkeletalMeshObservation $SkeletalObservationReport

    $AnimationObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AnimationAssetPath, "--timeout-seconds", "900")
    Assert-ObservationReport $AnimationObservationReport @("animation_pose_skeleton_projection", "animation_skinned_mesh_projection")
    Assert-AnimationSkinnedShadedObservation $AnimationObservationReport
    $LiveAnimationObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AnimationAssetPath, "--runtime", "editor", "--timeout-seconds", "420")
    Assert-ObservationReport $LiveAnimationObservationReport @("animation_editor_thumbnail_render", "animation_lit_preview_scene_frame")
    Assert-LiveAnimationThumbnailObservation $LiveAnimationObservationReport

    $WidgetValidationReport = Invoke-CodexUefnReport @("author-widget", "--path", $WidgetPath, "--text", "Codex Ready", "--with-controller-buttons", "--with-menu-animation", "--primary-label", "Accept", "--secondary-label", "Back", "--replace-existing")
    Assert-WidgetControllerNavigationValidation $WidgetValidationReport
    Assert-WidgetMenuAnimationValidation $WidgetValidationReport
    Remove-Item Env:\CODEX_ENABLE_WIDGET_PIE_VIEWPORT_PROBE -ErrorAction SilentlyContinue
    $WidgetObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $WidgetPath, "--runtime", "editor", "--timeout-seconds", "420")
    Assert-ObservationReport $WidgetObservationReport @("widget_umg_render", "widget_animation_state_render")
    Assert-WidgetRuntimeNavigationObservation $WidgetObservationReport
    Assert-WidgetAnimatedStateObservation $WidgetObservationReport
    Invoke-CodexUefn "author-niagara-system" "--path" $NiagaraPath "--emitter-mode" "stateless-sprite" "--emitter-name" "CodexRegressionSprite" "--replace-existing" "--runtime" "editor" "--timeout-seconds" "900"
    Invoke-CodexUefn "author-control-rig" "--path" $ControlRigPath "--source" $SkeletalAssetPath "--replace-existing"
    $NiagaraObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $NiagaraPath, "--runtime", "editor", "--timeout-seconds", "900")
    Assert-ObservationReport $NiagaraObservationReport @("niagara_system_summary", "niagara_lit_preview_scene_frame")
    Assert-NiagaraLiveObservation $NiagaraObservationReport
    $ControlRigObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $ControlRigPath, "--timeout-seconds", "900")
    Assert-ObservationReport $ControlRigObservationReport @("control_rig_hierarchy_projection", "control_rig_runtime_pose_projection")
    Assert-ControlRigGoldenPoseObservation $ControlRigObservationReport

    if ($IncludeLiveMaterialAuthoring) {
        $MaterialRoot = "/Game/CodexAutomationAuthoring/LiveMaterialSmoke_$RunSuffix"
        $MaterialPath = "$MaterialRoot/M_CodexSmoke_$RunSuffix"
        $MaterialInstancePath = "$MaterialRoot/MI_CodexSmoke_$RunSuffix"
        $AdvancedMaterialPath = "$MaterialRoot/M_CodexTranslucent_$RunSuffix"
        $AdvancedMaterialInstancePath = "$MaterialRoot/MI_CodexTranslucent_$RunSuffix"
        $OrmMaterialPath = "$MaterialRoot/M_CodexOrmWpo_$RunSuffix"
        $OrmMaterialInstancePath = "$MaterialRoot/MI_CodexOrmWpo_$RunSuffix"
        $MaterialTextureRoot = "/Game/CodexAutomationMaterialSmoke"
        $BaseColorTexturePath = "$MaterialTextureRoot/CodexBaseColor"
        $NormalTexturePath = "$MaterialTextureRoot/CodexFlatNormal"
        $OrmTextureRoot = "$MaterialTextureRoot/Orm_$RunSuffix"
        $OrmTexturePath = "$OrmTextureRoot/CodexBaseColor"

        $MaterialBaseQuarantineMetadata = Invoke-QuarantineAdd @("--file", ".\test-assets\CodexBaseColor.png", "--source-url", "local-fixture", "--license", "internal-test")
        $MaterialNormalQuarantineMetadata = Invoke-QuarantineAdd @("--file", ".\test-assets\CodexFlatNormal.png", "--source-url", "local-fixture", "--license", "internal-test")
        Assert-QuarantineImportEligible $MaterialBaseQuarantineMetadata ".png"
        Assert-QuarantineImportEligible $MaterialNormalQuarantineMetadata ".png"
        $MaterialBaseImportReport = Invoke-CodexUefnReport @("import", "--file", ".\test-assets\CodexBaseColor.png", "--dest", $MaterialTextureRoot, "--replace-existing")
        $MaterialNormalImportReport = Invoke-CodexUefnReport @("import", "--file", ".\test-assets\CodexFlatNormal.png", "--dest", $MaterialTextureRoot, "--replace-existing")
        $OrmTextureImportReport = Invoke-CodexUefnReport @("import", "--file", ".\test-assets\CodexBaseColor.png", "--dest", $OrmTextureRoot, "--replace-existing")
        Assert-ImportReportQuarantineMetadata $MaterialBaseImportReport
        Assert-ImportReportQuarantineMetadata $MaterialNormalImportReport
        Assert-ImportReportQuarantineMetadata $OrmTextureImportReport
        Invoke-CodexUefn "repair-texture" "--asset" $NormalTexturePath "--normal-map"
        Invoke-CodexUefn "repair-texture" "--asset" $OrmTexturePath "--compression" "masks" "--srgb" "false" "--lod-group" "world" "--mip-gen-settings" "from-texture-group"

        Invoke-CodexUefn "author-material" "--path" $MaterialPath "--base-color" "0.8,0.8,0.8,1" "--roughness" "0.35" "--metallic" "0.05" "--base-color-texture" $BaseColorTexturePath "--normal-texture" $NormalTexturePath "--replace-existing" "--runtime" "editor" "--timeout-seconds" "420"
        Invoke-CodexUefn "author-material-instance" "--path" $MaterialInstancePath "--parent" $MaterialPath "--base-color" "1,0.4,0.1,1" "--roughness" "0.2" "--metallic" "0" "--texture" "BaseColorTexture=$BaseColorTexturePath" "--texture" "NormalTexture=$NormalTexturePath" "--replace-existing" "--runtime" "editor" "--timeout-seconds" "420"
        Invoke-CodexUefn "plan" "--asset" $MaterialInstancePath "--runtime" "editor" "--conflict" "skip" "--timeout-seconds" "420"
        $MaterialObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $MaterialInstancePath, "--runtime", "editor", "--timeout-seconds", "420")
        Assert-ObservationReport $MaterialObservationReport @("material_graph_summary", "material_preview_thumbnail", "material_preview_scene_render", "material_instance_parameter_summary", "material_instance_parent_preview_comparison")
        Assert-LiveMaterialPreviewSceneObservation $MaterialObservationReport

        Invoke-CodexUefn "author-material" "--path" $AdvancedMaterialPath "--base-color" "0.1,0.25,0.45,1" "--roughness" "0.18" "--metallic" "0" "--emissive-color" "0.2,0.7,1,1" "--opacity" "0.55" "--replace-existing" "--runtime" "editor" "--timeout-seconds" "420"
        Invoke-CodexUefn "author-material-instance" "--path" $AdvancedMaterialInstancePath "--parent" $AdvancedMaterialPath "--base-color" "0.8,0.2,0.1,1" "--roughness" "0.25" "--metallic" "0" "--emissive-color" "1,0.3,0.05,1" "--opacity" "0.35" "--replace-existing" "--runtime" "editor" "--timeout-seconds" "420"
        Invoke-CodexUefn "plan" "--asset" $AdvancedMaterialInstancePath "--runtime" "editor" "--conflict" "skip" "--timeout-seconds" "420"
        $AdvancedMaterialObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $AdvancedMaterialInstancePath, "--runtime", "editor", "--timeout-seconds", "420")
        Assert-ObservationReport $AdvancedMaterialObservationReport @("material_graph_summary", "material_preview_thumbnail", "material_preview_scene_render", "material_instance_parameter_summary", "material_instance_parent_preview_comparison")
        Assert-LiveMaterialPreviewSceneObservation $AdvancedMaterialObservationReport

        Invoke-CodexUefn "author-material" "--path" $OrmMaterialPath "--base-color" "0.35,0.55,0.8,1" "--roughness" "0.5" "--metallic" "0" "--orm-texture" $OrmTexturePath "--world-position-offset" "0,0,0.02" "--replace-existing" "--runtime" "editor" "--timeout-seconds" "420"
        Invoke-CodexUefn "author-material-instance" "--path" $OrmMaterialInstancePath "--parent" $OrmMaterialPath "--base-color" "0.45,0.65,0.95,1" "--orm-texture" $OrmTexturePath "--world-position-offset" "0,0,0.04" "--replace-existing" "--runtime" "editor" "--timeout-seconds" "420"
        Invoke-CodexUefn "plan" "--asset" $OrmMaterialInstancePath "--runtime" "editor" "--conflict" "skip" "--timeout-seconds" "420"
        $OrmMaterialObservationReport = Invoke-CodexUefnReport @("observe", "--asset", $OrmMaterialInstancePath, "--runtime", "editor", "--timeout-seconds", "420")
        Assert-ObservationReport $OrmMaterialObservationReport @("material_graph_summary", "material_preview_thumbnail", "material_preview_scene_render", "material_instance_parameter_summary", "material_instance_parent_preview_comparison")
        Assert-LiveMaterialPreviewSceneObservation $OrmMaterialObservationReport
    }

    if ($IncludeMaterialFunctionGate) {
        Invoke-MaterialFunctionReloadGate $RunSuffix
    }

    if ($IncludeUefnExportRollback) {
        $PlanOutput = Invoke-CodexUefnCapture @(
            "plan",
            "--asset", $WidgetPath,
            "--asset", $NiagaraPath,
            "--asset", $ControlRigPath,
            "--asset", $UsdAssetPath,
            "--conflict", "skip"
        )
        $PacketPath = ($PlanOutput | Where-Object { $_ -match "\\.codexuefn\\packets\\.*\.json$" } | Select-Object -Last 1).ToString()
        if (-not $PacketPath) {
            throw "Could not find packet path in plan output."
        }

        Invoke-CodexUefn "approve" "--packet" $PacketPath
        $ExportOutput = Invoke-CodexUefnCapture @("export", "--packet", $PacketPath)
        $RollbackLine = ($ExportOutput | Where-Object { $_ -like "Rollback manifest:*" } | Select-Object -Last 1).ToString()
        $RollbackPath = $RollbackLine -replace "^Rollback manifest:\s*", ""
        if (-not $RollbackPath) {
            throw "Could not find rollback manifest in export output."
        }

        Invoke-CodexUefn "rollback" "--manifest" $RollbackPath
    }

    Assert-NoNewUnrealCrashes "final smoke audit"
    Write-UnrealCrashAuditReport "passed" "completed" @()
}
catch {
    try {
        $NewOrChangedCrashes = @()
        if ($null -ne $script:UnrealCrashBaseline) {
            $NewOrChangedCrashes = Get-NewOrChangedUnrealCrashes $script:UnrealCrashBaseline (Get-UnrealCrashSnapshot)
        }
        Write-UnrealCrashAuditReport "failed" $_.Exception.Message $NewOrChangedCrashes
    }
    catch {
        Write-Warning "Failed to write crash audit report: $($_.Exception.Message)"
    }
    throw
}
finally {
    Pop-Location
}
