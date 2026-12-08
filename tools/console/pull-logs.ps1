<#
.SYNOPSIS
Download payload logs and config from the console over FTP.

.DESCRIPTION
Uses curl.exe (shipped with Windows 10+) to fetch files from the console FTP
server (default port 2121). Defaults to /data/ps5_udpvoice.log and
/data/ps5_udpvoice.ini. Set PS5_FTP_USER / PS5_FTP_PASS in your shell if the
console does not allow anonymous login. Downloads go to a gitignored logs/
directory and may contain local paths; do not commit them.

.PARAMETER RemotePath
One or more absolute remote paths to download.

.PARAMETER List
List /data/ on the console instead of downloading.

.EXAMPLE
pwsh -File tools/console/pull-logs.ps1 -Link wired

.EXAMPLE
pwsh -File tools/console/pull-logs.ps1 -List

.EXAMPLE
$env:PS5_FTP_USER='user'; $env:PS5_FTP_PASS='pass'
pwsh -File tools/console/pull-logs.ps1 -RemotePath /data/ps5_udpvoice.log
#>
[CmdletBinding()]
param(
    [ValidateSet('auto', 'wired', 'wireless')] [string]$Link = 'auto',
    [string]$HostName,
    [int]$Port = 0,
    [string[]]$RemotePath = @(),
    [string]$OutDir,
    [string]$User,
    [string]$Pass,
    [switch]$List,
    [string]$FtpMethod = 'nocwd',
    [int]$TimeoutSec = 20
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'common.ps1')

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if ($Port -le 0) { $Port = Get-Ps5Default 'FtpPort' }
if ($RemotePath.Count -eq 0) {
    $RemotePath = @((Get-Ps5Default 'RemoteLog'), (Get-Ps5Default 'RemoteConfig'))
}
$target = Resolve-Ps5Host -Link $Link -HostName $HostName -ProbePort $Port

if ($List) {
    Write-Host "Listing ftp://${target}:$Port/data/" -ForegroundColor Cyan
    $listing = Get-Ps5FtpListing -HostName $target -Port $Port -RemotePath '/data/' -User $User -Pass $Pass -TimeoutSec $TimeoutSec
    $listing | ForEach-Object { Write-Host $_ }
    return
}

if (-not $OutDir) { $OutDir = Join-Path $RepoRoot 'logs' }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$ok = 0
$fail = 0
foreach ($remote in $RemotePath) {
    $leaf = Split-Path $remote -Leaf
    if (-not $leaf) { $leaf = 'download' }
    $local = Join-Path $OutDir "$stamp-$leaf"
    try {
        [void](Get-Ps5FtpFile -HostName $target -Port $Port -RemotePath $remote -LocalPath $local -User $User -Pass $Pass -FtpMethod $FtpMethod -TimeoutSec $TimeoutSec)
        Write-Host "Saved $local" -ForegroundColor Green
        $ok++
    } catch {
        Write-Warning $_.Exception.Message
        $fail++
    }
}

if ($fail -gt 0 -and $ok -eq 0) { throw "All FTP downloads failed ($fail)." }
if ($fail -gt 0) { Write-Warning "$fail of $($ok + $fail) FTP download(s) failed." }
