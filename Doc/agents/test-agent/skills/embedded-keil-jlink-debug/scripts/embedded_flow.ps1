param(
    [string]$Workspace = (Get-Location).Path,
    [ValidateSet('build','build-flash','build-flash-rtt-viewer','build-flash-rtt-logger','rtt-viewer','rtt-logger')]
    [string]$Mode = 'build-flash-rtt-viewer',
    [string]$ProjectPath,
    [string]$TargetName,
    [string]$KeilUv4,
    [string]$SeggerDir,
    [string]$RttViewer,
    [string]$Device,
    [string]$Interface,
    [int]$Speed,
    [int]$RttChannel,
    [string]$UsbSN,
    [string]$OutputDir = '.codex-embedded',
    [string]$RttLogFile,
    [int]$RttDurationSec,
    [string]$DebugGoal,
    [int]$RttMinSec = 15,
    [int]$RttMaxSec = 600,
    [switch]$DryRun
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Read-KeyValuesFromMarkdown {
    param([string]$Path)

    $map = @{}
    if (-not (Test-Path -LiteralPath $Path)) {
        return $map
    }

    Get-Content -LiteralPath $Path | ForEach-Object {
        if ($_ -match '^\s*([A-Z0-9_]+)\s*=\s*(.+?)\s*$') {
            $map[$matches[1]] = $matches[2].Trim()
        }
    }
    return $map
}

function Select-FirstProject {
    param([string]$WorkspacePath)
    $found = @(Get-ChildItem -Path $WorkspacePath -Recurse -File -Filter '*.uvprojx')
    if ($found.Count -eq 0) {
        throw 'No .uvprojx file found in workspace. Set UVPROJX or -ProjectPath.'
    }
    return $found[0].FullName
}

function Get-TargetMeta {
    param(
        [string]$UvprojxPath,
        [string]$PreferredTarget
    )

    [xml]$xml = Get-Content -LiteralPath $UvprojxPath -Raw
    $targets = @($xml.Project.Targets.Target)
    if ($targets.Count -eq 0) {
        throw "No target found in $UvprojxPath"
    }

    $targetNode = $null
    if (-not [string]::IsNullOrWhiteSpace($PreferredTarget)) {
        $targetNode = $targets | Where-Object { $_.TargetName -eq $PreferredTarget } | Select-Object -First 1
        if ($null -eq $targetNode) {
            throw "Target '$PreferredTarget' not found in $UvprojxPath"
        }
    } else {
        $targetNode = $targets[0]
    }

    $resolvedTarget = [string]$targetNode.TargetName
    $outputName = [string]$targetNode.TargetOption.TargetCommonOption.OutputName
    if ([string]::IsNullOrWhiteSpace($outputName)) {
        $outputName = [System.IO.Path]::GetFileNameWithoutExtension($UvprojxPath)
    }

    $outputDirectory = [string]$targetNode.TargetOption.TargetCommonOption.OutputDirectory
    if ([string]::IsNullOrWhiteSpace($outputDirectory)) {
        $outputDirectory = 'Objects'
    }

    return [PSCustomObject]@{
        TargetName = $resolvedTarget
        OutputName = $outputName
        OutputDirectory = $outputDirectory
    }
}

function Invoke-Tool {
    param(
        [string]$Exe,
        [string[]]$ArgumentList
    )
    Write-Host ">> $Exe $($ArgumentList -join ' ')"
    if ($DryRun) {
        return 0
    }
    & $Exe @ArgumentList
    if (Test-Path variable:LASTEXITCODE) {
        return [int]$LASTEXITCODE
    }
    return 0
}

function Get-EstimatedRttDurationSec {
    param([string]$Goal)

    if ([string]::IsNullOrWhiteSpace($Goal)) {
        return 60
    }

    $g = $Goal.ToLowerInvariant()
    if ($g -match 'boot|startup|reset|init') { return 20 }
    if ($g -match 'network|attach|register|cereg|creg|cgreg') { return 90 }
    if ($g -match 'mqtt|http|tcp|udp|socket|dns|upload|cloud') { return 120 }
    if ($g -match 'ota|upgrade|firmware') { return 300 }
    if ($g -match 'sleep|wakeup|low.?power') { return 180 }

    return 60
}

function Clamp-Int {
    param(
        [int]$Value,
        [int]$Min,
        [int]$Max
    )

    if ($Value -lt $Min) { return $Min }
    if ($Value -gt $Max) { return $Max }
    return $Value
}

$workspaceAbs = (Resolve-Path -LiteralPath $Workspace).Path
$outAbs = Join-Path $workspaceAbs $OutputDir
New-Item -ItemType Directory -Path $outAbs -Force | Out-Null

$docConfig = @{}
$docs = @(
    (Join-Path $workspaceAbs 'CLAUDE.md')
    (Join-Path $workspaceAbs 'AGENT.md')
)
foreach ($doc in $docs) {
    $vals = Read-KeyValuesFromMarkdown -Path $doc
    foreach ($k in $vals.Keys) {
        $docConfig[$k] = $vals[$k]
    }
}

if ([string]::IsNullOrWhiteSpace($KeilUv4)) { $KeilUv4 = if ($docConfig.ContainsKey('KEIL_UV4')) { $docConfig['KEIL_UV4'] } else { 'D:/Keil_v5/UV4/UV4.exe' } }
if ([string]::IsNullOrWhiteSpace($SeggerDir)) { $SeggerDir = if ($docConfig.ContainsKey('SEGGER_DIR')) { $docConfig['SEGGER_DIR'] } else { 'D:/SEGGER/JLink_V798f' } }
if ([string]::IsNullOrWhiteSpace($RttViewer)) { $RttViewer = if ($docConfig.ContainsKey('SEGGER_RTT_VIEWER')) { $docConfig['SEGGER_RTT_VIEWER'] } else { (Join-Path $SeggerDir 'JLinkRTTViewer.exe') } }
if ([string]::IsNullOrWhiteSpace($Device)) { $Device = if ($docConfig.ContainsKey('TARGET_DEVICE')) { $docConfig['TARGET_DEVICE'] } else { 'GD32F303CC' } }
if ([string]::IsNullOrWhiteSpace($Interface)) { $Interface = if ($docConfig.ContainsKey('JLINK_IF')) { $docConfig['JLINK_IF'] } else { 'swd' } }
if ($PSBoundParameters.ContainsKey('Speed') -eq $false) { $Speed = if ($docConfig.ContainsKey('JLINK_SPEED')) { [int]$docConfig['JLINK_SPEED'] } else { 4000 } }
if ($PSBoundParameters.ContainsKey('RttChannel') -eq $false) { $RttChannel = if ($docConfig.ContainsKey('RTT_CHANNEL')) { [int]$docConfig['RTT_CHANNEL'] } else { 0 } }
if ($PSBoundParameters.ContainsKey('RttDurationSec') -eq $false) {
    if ($docConfig.ContainsKey('RTT_DEFAULT_SEC')) {
        $RttDurationSec = [int]$docConfig['RTT_DEFAULT_SEC']
    } else {
        $RttDurationSec = 0
    }
}
if ([string]::IsNullOrWhiteSpace($UsbSN) -and $docConfig.ContainsKey('JLINK_SN')) { $UsbSN = $docConfig['JLINK_SN'] }

if ([string]::IsNullOrWhiteSpace($ProjectPath)) {
    if ($docConfig.ContainsKey('UVPROJX')) {
        $ProjectPath = Join-Path $workspaceAbs $docConfig['UVPROJX']
    } else {
        $ProjectPath = Select-FirstProject -WorkspacePath $workspaceAbs
    }
}
$projectAbs = (Resolve-Path -LiteralPath $ProjectPath).Path

if (-not (Test-Path -LiteralPath $KeilUv4)) { throw "Keil executable not found: $KeilUv4" }
if (-not (Test-Path -LiteralPath $RttViewer)) { throw "RTT viewer executable not found: $RttViewer" }
$rttLogger = Join-Path $SeggerDir 'JLinkRTTLogger.exe'
if (-not (Test-Path -LiteralPath $rttLogger)) { throw "RTT logger executable not found: $rttLogger" }

if ([string]::IsNullOrWhiteSpace($TargetName)) {
    if ($docConfig.ContainsKey('UV_TARGET')) {
        $TargetName = $docConfig['UV_TARGET']
    }
}
$targetMeta = Get-TargetMeta -UvprojxPath $projectAbs -PreferredTarget $TargetName
$TargetName = $targetMeta.TargetName

$outputDirRaw = $targetMeta.OutputDirectory -replace '^\.\\', ''
$projectDir = Split-Path -Parent $projectAbs
$buildHtml = Join-Path (Join-Path $projectDir $outputDirRaw) ($targetMeta.OutputName + '.build_log.htm')

$buildLog = Join-Path $outAbs 'build.log'
$flashLog = Join-Path $outAbs 'flash.log'
if ([string]::IsNullOrWhiteSpace($RttLogFile)) {
    $RttLogFile = Join-Path $outAbs ('rtt-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.log')
}

$runBuild = $Mode -in @('build','build-flash','build-flash-rtt-viewer','build-flash-rtt-logger')
$runFlash = $Mode -in @('build-flash','build-flash-rtt-viewer','build-flash-rtt-logger')
$runViewer = $Mode -in @('build-flash-rtt-viewer','rtt-viewer')
$runLogger = $Mode -in @('build-flash-rtt-logger','rtt-logger')

$effectiveRttDurationSec = $RttDurationSec
if ($effectiveRttDurationSec -le 0) {
    $effectiveRttDurationSec = Get-EstimatedRttDurationSec -Goal $DebugGoal
}
$effectiveRttDurationSec = Clamp-Int -Value $effectiveRttDurationSec -Min $RttMinSec -Max $RttMaxSec

Write-Host '[INFO] Effective settings:'
Write-Host "  Project  : $projectAbs"
Write-Host "  Target   : $TargetName"
Write-Host "  Device   : $Device"
Write-Host "  Interface: $Interface"
Write-Host "  Speed    : $Speed"
Write-Host "  Mode     : $Mode"
Write-Host "  Logs dir : $outAbs"
Write-Host "  RTT sec  : $effectiveRttDurationSec"
Write-Host "  DryRun   : $DryRun"

if ($runBuild) {
    $code = Invoke-Tool -Exe $KeilUv4 -ArgumentList @('-j0','-b',$projectAbs,"-t$TargetName",("-o$buildLog"))
    if ($code -gt 1) {
        throw "Build failed with exit code $code. See $buildLog"
    }
    Write-Host "[OK] Build completed with exit code $code"
    Write-Host "[INFO] Build log text: $buildLog"
    if (Test-Path -LiteralPath $buildHtml) {
        Write-Host "[INFO] Build log html: $buildHtml"
    }
}

if ($runFlash) {
    $code = Invoke-Tool -Exe $KeilUv4 -ArgumentList @('-j0','-f',$projectAbs,"-t$TargetName",("-o$flashLog"))
    if ($code -gt 1) {
        throw "Flash failed with exit code $code. See $flashLog"
    }
    if ((-not $DryRun) -and (Test-Path -LiteralPath $flashLog)) {
        $flashText = Get-Content -LiteralPath $flashLog -Raw
        if ($flashText -match '(?im)Flash Download failed|^Error:') {
            throw "Flash log indicates download failure. See $flashLog"
        }
    }
    Write-Host "[OK] Flash completed with exit code $code"
    Write-Host "[INFO] Flash log text: $flashLog"
}

if ($runViewer) {
    $viewerArgs = @('--autoconnect','--connection','usb','--device',$Device,'--interface',$Interface,'--speed',"$Speed")
    if (-not [string]::IsNullOrWhiteSpace($UsbSN)) {
        $viewerArgs += @('-usb', $UsbSN)
    }
    Write-Host ">> Start-Process $RttViewer $($viewerArgs -join ' ')"
    if (-not $DryRun) {
        Start-Process -FilePath $RttViewer -ArgumentList $viewerArgs | Out-Null
        Write-Host '[OK] RTT Viewer launched.'
    }
}

if ($runLogger) {
    $ifUpper = $Interface.ToUpperInvariant()
    $loggerArgs = @('-Device',$Device,'-If',$ifUpper,'-Speed',"$Speed",'-RTTChannel',"$RttChannel")
    if (-not [string]::IsNullOrWhiteSpace($UsbSN)) {
        $loggerArgs += @('-USB', $UsbSN)
    }
    $loggerArgs += $RttLogFile
    Write-Host "[INFO] RTT logger output file: $RttLogFile"
    Write-Host "[INFO] RTT capture duration: $effectiveRttDurationSec second(s)"
    Write-Host ">> $rttLogger $($loggerArgs -join ' ')"
    if (-not $DryRun) {
        $proc = Start-Process -FilePath $rttLogger -ArgumentList $loggerArgs -PassThru -WindowStyle Hidden
        $deadline = (Get-Date).AddSeconds($effectiveRttDurationSec)
        while ((Get-Date) -lt $deadline -and -not $proc.HasExited) {
            Start-Sleep -Milliseconds 500
        }
        if (-not $proc.HasExited) {
            Stop-Process -Id $proc.Id -Force
            Write-Host '[INFO] RTT logger stopped after requested duration.'
        } elseif ($proc.ExitCode -ne 0) {
            throw "RTT logger exited early with code $($proc.ExitCode)"
        }
        if (Test-Path -LiteralPath $RttLogFile) {
            Write-Host '[INFO] RTT log tail (last 20 lines):'
            Get-Content -LiteralPath $RttLogFile -Tail 20
        } else {
            throw "RTT log file not created: $RttLogFile"
        }
    }
}

Write-Host '[DONE] Flow completed.'
