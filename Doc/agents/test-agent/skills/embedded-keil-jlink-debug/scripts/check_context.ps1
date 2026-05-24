param(
    [string]$Workspace = (Get-Location).Path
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

$workspaceAbs = (Resolve-Path -LiteralPath $Workspace).Path
$projects = @(Get-ChildItem -Path $workspaceAbs -Recurse -File -Filter '*.uvprojx')

if ($projects.Count -eq 0) {
    Write-Host '[ERROR] No .uvprojx file found in workspace.'
    exit 2
}

Write-Host "[INFO] Detected Keil project(s):"
$projects | ForEach-Object { Write-Host "  - $($_.FullName)" }

$docPaths = @(
    (Join-Path $workspaceAbs 'CLAUDE.md')
    (Join-Path $workspaceAbs 'AGENT.md')
)
$existingDocs = @($docPaths | Where-Object { Test-Path -LiteralPath $_ })

$config = @{}
foreach ($doc in $existingDocs) {
    $kv = Read-KeyValuesFromMarkdown -Path $doc
    foreach ($k in $kv.Keys) {
        $config[$k] = $kv[$k]
    }
}

if ($existingDocs.Count -eq 0) {
    Write-Host '[WARN] Neither CLAUDE.md nor AGENT.md exists in workspace root.'
}

$requiredKeys = @('KEIL_UV4', 'SEGGER_DIR', 'TARGET_DEVICE')
$missing = @()
foreach ($k in $requiredKeys) {
    if (-not $config.ContainsKey($k) -or [string]::IsNullOrWhiteSpace($config[$k])) {
        $missing += $k
    }
}

if ($missing.Count -gt 0 -or $existingDocs.Count -eq 0) {
    Write-Host ''
    Write-Host '[ACTION] Add the following lines to workspace CLAUDE.md or AGENT.md:'
    Write-Host 'KEIL_UV4=D:/Keil_v5/UV4/UV4.exe'
    Write-Host 'SEGGER_DIR=D:/SEGGER/JLink_V798f'
    Write-Host 'SEGGER_RTT_VIEWER=D:/SEGGER/JLink_V798f/JLinkRTTViewer.exe'
    Write-Host 'TARGET_DEVICE=GD32F303CC'
    Write-Host 'UVPROJX=User/PPPoE.uvprojx'
    Write-Host 'UV_TARGET=PPPoE'
    Write-Host 'JLINK_IF=swd'
    Write-Host 'JLINK_SPEED=4000'
    Write-Host 'RTT_CHANNEL=0'
    Write-Host 'RTT_DEFAULT_SEC=90'
    Write-Host '# JLINK_SN=580000000'
    Write-Host ''
}

if ($missing.Count -gt 0) {
    Write-Host "[ERROR] Missing required key(s): $($missing -join ', ')"
    exit 2
}

if ($existingDocs.Count -eq 0) {
    exit 2
}

Write-Host '[OK] Required key(s) exist in CLAUDE.md/AGENT.md.'
exit 0
