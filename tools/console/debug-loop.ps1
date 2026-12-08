<#
.SYNOPSIS
One-command debug loop: build, inject, capture klog, pull console logs, extract errors.

.DESCRIPTION
Composes the other console tools into a bounded, non-interactive run so an agent
or developer can inspect a real failure without manually coordinating terminals.
Everything is written under logs/<timestamp>/ (gitignored):

  summary.txt      high-level status + extracted likely errors
  build.txt        build output (when -Build)
  inject.txt       injection result
  klog.txt         filtered kernel log
  klog-console.txt full captured console output
  ftp.txt          FTP download output
  remote/          downloaded on-console logs and config

.EXAMPLE
pwsh -File tools/console/debug-loop.ps1 -Build -Link wired

.EXAMPLE
pwsh -File tools/console/debug-loop.ps1 -NoInject -KlogSeconds 30

.EXAMPLE
pwsh -File tools/console/debug-loop.ps1 -Build -All -KlogSeconds 20
#>
[CmdletBinding()]
param(
    [ValidateSet('auto', 'wired', 'wireless')] [string]$Link = 'auto',
    [string]$HostName,
    [switch]$Build,
    [switch]$CleanBuild,
    [switch]$NoInject,
    [string]$Payload,
    [int]$KlogSeconds = 15,
    [switch]$Udp,
    [switch]$All,
    [string[]]$Match,
    [string[]]$RemotePath,
    [switch]$SkipFtp,
    [string]$OutDir
)

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'common.ps1')

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot "logs\$stamp" }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$summary = [System.Collections.Generic.List[string]]::new()
function Add-Summary {
    param([string]$Text)
    $summary.Add($Text)
    Write-Host $Text
}

Add-Summary ("# PS5ToNet debug loop {0}" -f (Get-Date).ToString('o'))
Add-Summary ("repo={0}" -f $RepoRoot)
Add-Summary ("out={0}" -f $OutDir)

$target = Resolve-Ps5Host -Link $Link -HostName $HostName
Add-Summary ("target={0} link={1}" -f $target, $Link)

if ($Build) {
    $buildLog = Join-Path $OutDir 'build.txt'
    $buildParams = @{ Distro = 'Debian' }
    if ($CleanBuild) { $buildParams.Clean = $true }
    try {
        & (Join-Path $PSScriptRoot 'build-payload.ps1') @buildParams 2>&1 |
            Tee-Object -FilePath $buildLog | Out-Host
        Add-Summary 'build=ok'
        $Payload = Join-Path $RepoRoot 'out\ps5_udpvoice.elf'
    } catch {
        Add-Summary ("build=FAIL {0}" -f $_.Exception.Message)
    }
}

$injectLog = Join-Path $OutDir 'inject.txt'
if (-not $NoInject) {
    try {
        $elf = Find-Ps5Payload -Payload $Payload -RepoRoot $RepoRoot
        $port = Get-Ps5Default 'PayloadPort'
        $result = Send-Ps5Payload -HostName $target -Port $port -PayloadPath $elf -WaitResponse
        $message = "inject=ok bytes=$($result.Bytes) response=$($result.Response.Trim())"
        Add-Summary $message
        Set-Content -LiteralPath $injectLog -Value $message -Encoding UTF8
    } catch {
        $message = "inject=FAIL $($_.Exception.Message)"
        Add-Summary $message
        Set-Content -LiteralPath $injectLog -Value $message -Encoding UTF8
    }
} else {
    Add-Summary 'inject=skipped'
}

$klogLog = Join-Path $OutDir 'klog.txt'
$klogParams = @{
    Link            = $Link
    HostName        = $target
    DurationSeconds = $KlogSeconds
    OutFile         = $klogLog
    Udp             = $Udp
    All             = $All
}
if ($Match) { $klogParams.Match = $Match }
try {
    & (Join-Path $PSScriptRoot 'watch-klog.ps1') @klogParams 2>&1 |
        Tee-Object -FilePath (Join-Path $OutDir 'klog-console.txt') | Out-Host
    Add-Summary 'klog=ok'
} catch {
    Add-Summary ("klog=FAIL {0}" -f $_.Exception.Message)
}

$remoteDir = Join-Path $OutDir 'remote'
if (-not $SkipFtp) {
    $ftpParams = @{ Link = $Link; HostName = $target; OutDir = $remoteDir }
    if ($RemotePath) { $ftpParams.RemotePath = $RemotePath }
    try {
        & (Join-Path $PSScriptRoot 'pull-logs.ps1') @ftpParams 2>&1 |
            Tee-Object -FilePath (Join-Path $OutDir 'ftp.txt') | Out-Host
        Add-Summary 'ftp=ok'
    } catch {
        Add-Summary ("ftp=FAIL {0}" -f $_.Exception.Message)
    }
} else {
    Add-Summary 'ftp=skipped'
}

# Extract likely failures from the captured klog and downloaded logs.
$patterns = @(
    'ERROR', 'FAIL', 'panic', 'fault', 'segv', 'abort', 'assert',
    'unsupported firmware', 'not found', 'not mapped', 'implausible',
    'already patched', 'Exception'
)
$sources = @()
if (Test-Path -LiteralPath $klogLog) { $sources += $klogLog }
if (Test-Path -LiteralPath $remoteDir) {
    $sources += (Get-ChildItem -LiteralPath $remoteDir -File -Recurse | Select-Object -ExpandProperty FullName)
}

$errorLines = @()
foreach ($source in $sources) {
    foreach ($line in (Get-Content -LiteralPath $source -ErrorAction SilentlyContinue)) {
        foreach ($pattern in $patterns) {
            if ($line -match $pattern) {
                $errorLines += ('{0}: {1}' -f (Split-Path $source -Leaf), $line)
                break
            }
        }
    }
}
$errorLines = @($errorLines | Select-Object -Unique)

Add-Summary ''
Add-Summary ("## likely errors ({0})" -f $errorLines.Count)
foreach ($line in ($errorLines | Select-Object -Last 100)) { Add-Summary $line }

$summaryPath = Join-Path $OutDir 'summary.txt'
$summary | Set-Content -LiteralPath $summaryPath -Encoding UTF8
Write-Host ''
Write-Host ("Summary: {0}" -f $summaryPath) -ForegroundColor Cyan
Write-Host ("Artifacts: {0}" -f $OutDir) -ForegroundColor Cyan
