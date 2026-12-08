<#
.SYNOPSIS
Send a PS5 payload ELF to the console's payload loader (default TCP 9021).

.DESCRIPTION
Reads the ELF and writes it to the loader socket. This is the same mechanism as
the SDK's prospero-deploy, without needing WSL/socat. Only inject builds you
trust; the payload runs with kernel privileges on the console.

.PARAMETER Payload
Path to ps5_udpvoice.elf. Defaults to out/, build/, or the repo root.

.PARAMETER Link
auto (default), wired (192.168.68.2) or wireless (192.168.68.7).

.PARAMETER HostName
Override the console address.

.PARAMETER Port
Override the loader port (default 9021).

.PARAMETER WaitResponse
Read any loader response for ResponseTimeoutMs before closing.

.EXAMPLE
pwsh -File tools/console/inject-payload.ps1 -Link wired

.EXAMPLE
pwsh -File tools/console/inject-payload.ps1 -Payload out/ps5_udpvoice.elf -WaitResponse
#>
[CmdletBinding()]
param(
    [string]$Payload,
    [ValidateSet('auto', 'wired', 'wireless')] [string]$Link = 'auto',
    [string]$HostName,
    [int]$Port = 0,
    [switch]$WaitResponse,
    [int]$ResponseTimeoutMs = 3000
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'common.ps1')

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if ($Port -le 0) { $Port = Get-Ps5Default 'PayloadPort' }
$target = Resolve-Ps5Host -Link $Link -HostName $HostName -ProbePort $Port
$elf = Find-Ps5Payload -Payload $Payload -RepoRoot $RepoRoot

Write-Host ("Injecting {0} -> {1}:{2}" -f $elf, $target, $Port) -ForegroundColor Cyan
$result = Send-Ps5Payload -HostName $target -Port $Port -PayloadPath $elf -WaitResponse:$WaitResponse -ResponseTimeoutMs $ResponseTimeoutMs
Write-Host ("Payload sent ({0} bytes)." -f $result.Bytes) -ForegroundColor Green
if ($WaitResponse) {
    if ($result.Response) {
        Write-Host '--- loader response ---' -ForegroundColor DarkGray
        Write-Host $result.Response
    } else {
        Write-Host '(no response; the loader may not echo)' -ForegroundColor DarkGray
    }
}
