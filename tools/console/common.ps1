# Shared defaults and helpers for PS5ToNet console tooling.
#
# Reusable across payload projects: override hosts, ports, payload path and
# remote log paths with parameters. No credentials are stored here; FTP
# credentials, if the console does not allow anonymous login, come from the
# PS5_FTP_USER / PS5_FTP_PASS environment variables in your own shell.

$script:Ps5Defaults = [ordered]@{
    Wireless     = '192.168.68.7'
    Wired        = '192.168.68.2'
    PayloadPort  = 9021
    KlogPort     = 3232
    FtpPort      = 2121
    RemoteLog    = '/data/ps5_udpvoice.log'
    RemoteConfig = '/data/ps5_udpvoice.ini'
}

function Get-Ps5Default {
    param([Parameter(Mandatory)] [string]$Name)
    return $script:Ps5Defaults[$Name]
}

function Test-Ps5Tcp {
    param(
        [Parameter(Mandatory)] [string]$HostName,
        [Parameter(Mandatory)] [int]$Port,
        [int]$TimeoutMs = 1500
    )
    $client = [System.Net.Sockets.TcpClient]::new()
    try {
        $task = $client.ConnectAsync($HostName, $Port)
        if (-not $task.Wait($TimeoutMs)) { return $false }
        return $client.Connected
    } catch {
        return $false
    } finally {
        $client.Dispose()
    }
}

function Connect-Ps5Tcp {
    param(
        [Parameter(Mandatory)] [string]$HostName,
        [Parameter(Mandatory)] [int]$Port,
        [int]$TimeoutMs = 5000
    )
    $client = [System.Net.Sockets.TcpClient]::new()
    $task = $client.ConnectAsync($HostName, $Port)
    if (-not $task.Wait($TimeoutMs)) {
        $client.Dispose()
        throw "Timed out connecting to ${HostName}:$Port"
    }
    return $client
}

# Resolve the console address. 'auto' prefers the wired link when its payload
# port answers, otherwise the wireless address.
function Resolve-Ps5Host {
    param(
        [ValidateSet('auto', 'wired', 'wireless')] [string]$Link = 'auto',
        [string]$HostName,
        [int]$ProbePort = 0
    )
    if ($HostName) { return $HostName }
    if ($Link -eq 'wired') { return $script:Ps5Defaults.Wired }
    if ($Link -eq 'wireless') { return $script:Ps5Defaults.Wireless }

    $port = if ($ProbePort -gt 0) { $ProbePort } else { $script:Ps5Defaults.PayloadPort }
    if (Test-Ps5Tcp -HostName $script:Ps5Defaults.Wired -Port $port) { return $script:Ps5Defaults.Wired }
    if (Test-Ps5Tcp -HostName $script:Ps5Defaults.Wireless -Port $port) { return $script:Ps5Defaults.Wireless }
    return $script:Ps5Defaults.Wired
}

function Find-Ps5Payload {
    param(
        [string]$Payload,
        [Parameter(Mandatory)] [string]$RepoRoot
    )
    if ($Payload) {
        if (-not (Test-Path -LiteralPath $Payload)) { throw "Payload not found: $Payload" }
        return (Resolve-Path -LiteralPath $Payload).Path
    }
    $candidates = @(
        (Join-Path $RepoRoot 'out\ps5_udpvoice.elf'),
        (Join-Path $RepoRoot 'build\ps5_udpvoice.elf'),
        (Join-Path $RepoRoot 'ps5_udpvoice.elf')
    )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return (Resolve-Path -LiteralPath $candidate).Path
        }
    }
    throw "No payload ELF found. Build one or pass -Payload <path>. Checked: $($candidates -join ', ')"
}

# Send a payload ELF to a loader socket. Returns a small result object.
function Send-Ps5Payload {
    param(
        [Parameter(Mandatory)] [string]$HostName,
        [Parameter(Mandatory)] [int]$Port,
        [Parameter(Mandatory)] [string]$PayloadPath,
        [int]$ConnectTimeoutMs = 5000,
        [switch]$WaitResponse,
        [int]$ResponseTimeoutMs = 3000
    )
    $bytes = [System.IO.File]::ReadAllBytes($PayloadPath)
    $client = Connect-Ps5Tcp -HostName $HostName -Port $Port -TimeoutMs $ConnectTimeoutMs
    try {
        $stream = $client.GetStream()
        $stream.Write($bytes, 0, $bytes.Length)
        $stream.Flush()
        try { $client.Client.Shutdown([System.Net.Sockets.SocketShutdown]::Send) } catch { }

        $response = ''
        if ($WaitResponse) {
            $client.ReceiveTimeout = $ResponseTimeoutMs
            $buffer = New-Object byte[] 4096
            $text = [System.Text.StringBuilder]::new()
            $deadline = (Get-Date).AddMilliseconds($ResponseTimeoutMs)
            while ((Get-Date) -lt $deadline) {
                try {
                    $read = $stream.Read($buffer, 0, $buffer.Length)
                    if ($read -le 0) { break }
                    [void]$text.Append([System.Text.Encoding]::UTF8.GetString($buffer, 0, $read))
                } catch {
                    break
                }
            }
            $response = $text.ToString()
        }

        return [pscustomobject]@{
            Host     = $HostName
            Port     = $Port
            Bytes    = $bytes.Length
            Response = $response
        }
    } finally {
        $client.Dispose()
    }
}

function Get-Ps5FtpUser {
    if ($env:PS5_FTP_USER) { return $env:PS5_FTP_USER }
    return 'anonymous'
}

function Get-Ps5FtpPass {
    if ($null -ne $env:PS5_FTP_PASS) { return $env:PS5_FTP_PASS }
    return ''
}

function Invoke-Ps5Curl {
    param([Parameter(Mandatory)] [string[]]$Arguments)
    $curl = Get-Command curl.exe -ErrorAction SilentlyContinue
    if (-not $curl) { throw 'curl.exe not found. Windows 10+ ships it in System32.' }
    & $curl.Source @Arguments
    return $LASTEXITCODE
}

function Get-Ps5FtpFile {
    param(
        [Parameter(Mandatory)] [string]$HostName,
        [Parameter(Mandatory)] [int]$Port,
        [Parameter(Mandatory)] [string]$RemotePath,
        [Parameter(Mandatory)] [string]$LocalPath,
        [string]$User,
        [string]$Pass,
        [string]$FtpMethod = 'nocwd',
        [int]$TimeoutSec = 20
    )
    if (-not $User) { $User = Get-Ps5FtpUser }
    if ($null -eq $Pass) { $Pass = Get-Ps5FtpPass }
    $parent = Split-Path -Parent $LocalPath
    if ($parent) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }

    $url = "ftp://${HostName}:$Port$RemotePath"
    $code = Invoke-Ps5Curl -Arguments @(
        '--silent', '--show-error', '--fail',
        '--connect-timeout', "$TimeoutSec",
        '--max-time', "$($TimeoutSec * 2)",
        '--ftp-method', $FtpMethod,
        '--user', "${User}:${Pass}",
        '--output', $LocalPath,
        $url
    )
    if ($code -ne 0) { throw "FTP download failed (curl exit $code): $url" }
    return $LocalPath
}

function Get-Ps5FtpListing {
    param(
        [Parameter(Mandatory)] [string]$HostName,
        [Parameter(Mandatory)] [int]$Port,
        [string]$RemotePath = '/data/',
        [string]$User,
        [string]$Pass,
        [int]$TimeoutSec = 15
    )
    if (-not $User) { $User = Get-Ps5FtpUser }
    if ($null -eq $Pass) { $Pass = Get-Ps5FtpPass }
    $url = "ftp://${HostName}:$Port$RemotePath"
    $curl = (Get-Command curl.exe).Source
    return (& $curl '--silent' '--show-error' '--connect-timeout' "$TimeoutSec" '--max-time' "$($TimeoutSec * 2)" '--ftp-method' 'nocwd' '--user' "${User}:${Pass}" $url 2>&1)
}
