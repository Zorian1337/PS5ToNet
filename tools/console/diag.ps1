<#
.SYNOPSIS
Check which PS5 link is reachable and which console services are open.

.DESCRIPTION
Pings the wired and wireless addresses and probes the payload loader, klog and
FTP ports. Read-only. Use this before injecting to confirm the console is up and
which link is active.

.EXAMPLE
pwsh -File tools/console/diag.ps1

.EXAMPLE
pwsh -File tools/console/diag.ps1 -Link wired
#>
[CmdletBinding()]
param(
    [ValidateSet('auto', 'wired', 'wireless')] [string]$Link = 'auto',
    [string]$HostName
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'common.ps1')

$links = @(
    [pscustomobject]@{ Name = 'wired'; Host = $script:Ps5Defaults.Wired },
    [pscustomobject]@{ Name = 'wireless'; Host = $script:Ps5Defaults.Wireless }
)
if ($HostName) {
    $links = @([pscustomobject]@{ Name = 'custom'; Host = $HostName })
} elseif ($Link -ne 'auto') {
    $links = @($links | Where-Object { $_.Name -eq $Link })
}

$services = @(
    [pscustomobject]@{ Name = 'payload'; Port = $script:Ps5Defaults.PayloadPort },
    [pscustomobject]@{ Name = 'klog'; Port = $script:Ps5Defaults.KlogPort },
    [pscustomobject]@{ Name = 'ftp'; Port = $script:Ps5Defaults.FtpPort }
)

foreach ($entry in $links) {
    $ping = Test-Connection -ComputerName $entry.Host -Count 1 -Quiet -ErrorAction SilentlyContinue
    Write-Host ("{0,-9} {1,-16} ping={2}" -f $entry.Name, $entry.Host, $(if ($ping) { 'ok' } else { 'no' })) -ForegroundColor Cyan
    foreach ($service in $services) {
        $open = Test-Ps5Tcp -HostName $entry.Host -Port $service.Port
        $state = if ($open) { 'open' } else { 'closed/filtered' }
        $color = if ($open) { 'Green' } else { 'DarkGray' }
        Write-Host ("           {0,-8} tcp/{1,-5} {2}" -f $service.Name, $service.Port, $state) -ForegroundColor $color
    }
}
