<#
.SYNOPSIS
Stream the PS5 kernel log and keep the lines relevant to this payload.

.DESCRIPTION
Connects to the console klog service (default TCP 3232) and prints matching
lines. Use -All for the unfiltered stream. Use -DurationSeconds for a bounded,
non-interactive capture (suitable for an automated debug loop) and -OutFile to
persist the matched lines. Reconnects on disconnect unless -NoReconnect.

.PARAMETER Link
auto (default), wired (192.168.68.2) or wireless (192.168.68.7).

.PARAMETER Udp
Listen on the local klog port instead of connecting over TCP. Use this if your
klog server pushes UDP datagrams to the workstation.

.PARAMETER Match
Regex patterns to keep. Defaults cover udpvoice/probe/error/panic text.

.EXAMPLE
pwsh -File tools/console/watch-klog.ps1 -Link wired

.EXAMPLE
pwsh -File tools/console/watch-klog.ps1 -DurationSeconds 20 -OutFile logs/klog.txt
#>
[CmdletBinding()]
param(
    [ValidateSet('auto', 'wired', 'wireless')] [string]$Link = 'auto',
    [string]$HostName,
    [int]$Port = 0,
    [switch]$Udp,
    [switch]$All,
    [string[]]$Match = @(
        'udpvoice', 'party_unlock', 'probe\.', 'ERROR', 'FAIL', 'panic',
        'fault', 'segv', 'abort', 'assert', 'ScePartyDaemon', 'SceShellUI'
    ),
    [int]$DurationSeconds = 0,
    [string]$OutFile,
    [switch]$NoReconnect,
    [int]$ReconnectDelayMs = 2000
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'common.ps1')

if ($Port -le 0) { $Port = Get-Ps5Default 'KlogPort' }
$target = Resolve-Ps5Host -Link $Link -HostName $HostName -ProbePort $Port

$writer = $null
if ($OutFile) {
    $parent = Split-Path -Parent $OutFile
    if ($parent) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
    $writer = [System.IO.StreamWriter]::new($OutFile, $false, [System.Text.UTF8Encoding]::new($false))
    $writer.AutoFlush = $true
    $writer.WriteLine("# klog capture {0} host={1} port={2} udp={3}" -f (Get-Date).ToString('o'), $target, $Port, [bool]$Udp)
}

$script:LineCount = 0
$script:MatchCount = 0

function Test-KlogLine {
    param([string]$Line)
    if ($All) { return $true }
    foreach ($pattern in $Match) {
        if ($Line -match $pattern) { return $true }
    }
    return $false
}

function Write-KlogLine {
    param([string]$Line)
    $script:LineCount++
    if (-not (Test-KlogLine -Line $Line)) { return }
    $script:MatchCount++
    $formatted = '[{0}] {1}' -f (Get-Date).ToString('HH:mm:ss.fff'), $Line
    Write-Host $formatted
    if ($writer) { $writer.WriteLine($formatted) }
}

# Emit complete lines and return the trailing partial line.
function Split-KlogChunk {
    param([string]$Text)
    $parts = $Text -split "`n"
    $partial = $parts[-1]
    if ($parts.Count -gt 1) {
        for ($i = 0; $i -lt $parts.Count - 1; $i++) {
            Write-KlogLine -Line ($parts[$i].TrimEnd("`r"))
        }
    }
    return $partial
}

$deadline = if ($DurationSeconds -gt 0) { (Get-Date).AddSeconds($DurationSeconds) } else { $null }
$exhausted = { $deadline -and ((Get-Date) -ge $deadline) }

try {
    if ($Udp) {
        $udp = [System.Net.Sockets.UdpClient]::new($Port)
        $udp.Client.ReceiveTimeout = 1000
        $endpoint = [System.Net.IPEndPoint]::new([System.Net.IPAddress]::Any, 0)
        $partial = ''
        try {
            while (-not (& $exhausted)) {
                try {
                    $data = $udp.Receive([ref]$endpoint)
                } catch [System.Net.Sockets.SocketException] {
                    continue
                }
                if (-not $data -or $data.Length -eq 0) { continue }
                $text = $partial + [System.Text.Encoding]::UTF8.GetString($data)
                $partial = Split-KlogChunk -Text $text
            }
        } finally {
            $udp.Dispose()
        }
    } else {
        while (-not (& $exhausted)) {
            $client = $null
            try {
                $client = Connect-Ps5Tcp -HostName $target -Port $Port -TimeoutMs 4000
                $stream = $client.GetStream()
                $stream.ReadTimeout = 1000
                $buffer = New-Object byte[] 8192
                $partial = ''
                while (-not (& $exhausted)) {
                    try {
                        $read = $stream.Read($buffer, 0, $buffer.Length)
                    } catch [System.IO.IOException] {
                        $inner = $_.Exception.InnerException
                        if ($inner -is [System.Net.Sockets.SocketException] -and
                            ($inner.SocketErrorCode -eq [System.Net.Sockets.SocketError]::TimedOut -or
                             $inner.SocketErrorCode -eq [System.Net.Sockets.SocketError]::WouldBlock)) {
                            continue
                        }
                        break
                    }
                    if ($read -le 0) { break }
                    $text = $partial + [System.Text.Encoding]::UTF8.GetString($buffer, 0, $read)
                    $partial = Split-KlogChunk -Text $text
                }
            } catch {
                Write-Warning "klog: $($_.Exception.Message)"
            } finally {
                if ($client) { $client.Dispose() }
            }
            if (& $exhausted) { break }
            if ($NoReconnect) { break }
            Start-Sleep -Milliseconds $ReconnectDelayMs
        }
    }
} finally {
    if ($writer) {
        $writer.WriteLine("# end {0} lines={1} matched={2}" -f (Get-Date).ToString('o'), $script:LineCount, $script:MatchCount)
        $writer.Dispose()
    }
}

Write-Host ("klog: {0} line(s), {1} matched." -f $script:LineCount, $script:MatchCount) -ForegroundColor DarkGray
