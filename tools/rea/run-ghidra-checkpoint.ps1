[CmdletBinding()]
param(
    [string]$BinaryPath = 'D:\ghildra\projects\SceDiscord.rep\other\12.20\SceShellCore.elf',
    [string]$GhidraSupport = 'D:\ghildra\ghidra_12.1.3_PUBLIC\support',
    [string]$Workspace,
    [ValidateRange(1,64)][int]$MaxCpu = 4,
    [ValidateSet('auto','serial','parallel')][string]$DecompileStrategy = 'auto',
    [switch]$Deep,
    [switch]$SkipFastTriage,
    [switch]$FastOnly,
    [switch]$Worker,
    [switch]$Status
)

$ErrorActionPreference = 'Stop'
$scriptDirectory = Split-Path -Parent $PSCommandPath
if ([string]::IsNullOrWhiteSpace($Workspace)) { $Workspace = Split-Path -Parent (Split-Path -Parent $scriptDirectory) }
$Workspace = [IO.Path]::GetFullPath($Workspace)
$BinaryPath = (Resolve-Path -LiteralPath $BinaryPath).Path
$analyzeHeadless = Join-Path $GhidraSupport 'analyzeHeadless.bat'
$scriptPath = Join-Path $scriptDirectory 'ExportReaCheckpoint.java'
if (-not (Test-Path -LiteralPath $analyzeHeadless)) { throw "Ghidra headless launcher not found: $analyzeHeadless" }
if (-not (Test-Path -LiteralPath $scriptPath)) { throw "Ghidra export script not found: $scriptPath" }
if ($FastOnly -and $SkipFastTriage) { throw '-FastOnly cannot be combined with -SkipFastTriage.' }
$analysisProfile = 'full'
$stream = [IO.File]::OpenRead($BinaryPath)
$shaProvider = [Security.Cryptography.SHA256]::Create()
try { $hash = [BitConverter]::ToString($shaProvider.ComputeHash($stream)).Replace('-', '').ToLowerInvariant() } finally { $stream.Dispose(); $shaProvider.Dispose() }
$baseName = [IO.Path]::GetFileName($BinaryPath)
$safeName = [regex]::Replace($baseName, '[^A-Za-z0-9_.-]', '_')
$root = Join-Path $Workspace (Join-Path 'rea-work' (Join-Path ($safeName + '-' + $hash.Substring(0, 12)) 'export'))
$projectDir = Join-Path $Workspace (Join-Path 'rea-work' 'ghidra-projects')
$projectName = $safeName + '-' + $hash.Substring(0, 12)
$ghidraProfile = Join-Path $Workspace (Join-Path 'rea-work' (Join-Path 'ghidra-user-profiles' $projectName))
$logDir = Join-Path $Workspace (Join-Path 'rea-work' 'logs')
$log = Join-Path $logDir ($projectName + '.log')
$projectFile = Join-Path $projectDir ($projectName + '.gpr')
$completeMarker = Join-Path $root 'progress.json'
$workerLockPath = Join-Path $projectDir ($projectName + '.worker.lock')

if ($Status) {
    $progress = if (Test-Path -LiteralPath $completeMarker) { Get-Content -Raw -LiteralPath $completeMarker | ConvertFrom-Json } else { $null }
    $pidFile = Join-Path $root 'worker.pid'
    $workerPid = if (Test-Path -LiteralPath $pidFile) { [int](Get-Content -Raw -LiteralPath $pidFile) } else { 0 }
    $running = $false
    if ($workerPid -gt 0) { $running = [bool](Get-Process -Id $workerPid -ErrorAction SilentlyContinue) }
    $projectLock = Test-Path -LiteralPath ($projectFile + '.lock')
    $customLock = Test-Path -LiteralPath $workerLockPath
    $logInfo = if (Test-Path -LiteralPath $log) { Get-Item -LiteralPath $log | Select-Object Length,LastWriteTime } else { $null }
    [pscustomobject]@{ progress = $progress; workerPid = $workerPid; workerRunning = $running; sha256 = $hash; input = $BinaryPath; log = $log; logInfo = $logInfo; output = $root; projectExists = (Test-Path -LiteralPath $projectFile); projectLockPresent = $projectLock; customWorkerLockPresent = $customLock } | ConvertTo-Json -Depth 5
    exit 0
}

if (-not $Worker) {
    New-Item -ItemType Directory -Force -Path $logDir,$projectDir,$root | Out-Null
    if (Test-Path -LiteralPath $completeMarker) {
        $prior = Get-Content -Raw -LiteralPath $completeMarker | ConvertFrom-Json
        if (-not $FastOnly -and $prior.state -in @('complete','complete-with-failures')) {
            [pscustomobject]@{ status='already-complete'; progress=$prior; sha256=$hash; output=$root } | ConvertTo-Json -Depth 5
            exit 0
        }
        if (-not $FastOnly -and $prior.state -eq 'inventory-complete' -and -not $Deep) {
            [pscustomobject]@{ status='already-inventory-complete'; progress=$prior; sha256=$hash; output=$root } | ConvertTo-Json -Depth 5
            exit 0
        }
        $existingPidPath = Join-Path $root 'worker.pid'
        $existingPid = if (Test-Path -LiteralPath $existingPidPath) { [int](Get-Content -Raw -LiteralPath $existingPidPath) } else { 0 }
        if (-not $FastOnly -and $existingPid -gt 0 -and (Get-Process -Id $existingPid -ErrorAction SilentlyContinue)) {
            [pscustomobject]@{ status='already-running'; pid=$existingPid; progress=$prior; sha256=$hash; output=$root } | ConvertTo-Json -Depth 5
            exit 0
        }
    }
    $triageDirectory = Join-Path $root 'fast-triage'
    $triageSummary = Join-Path $triageDirectory 'summary.json'
    if (-not $SkipFastTriage -and -not (Test-Path -LiteralPath $triageSummary)) {
        $triageScript = Join-Path $scriptDirectory 'fast_binary_triage.py'
        $python = Get-Command python.exe -ErrorAction SilentlyContinue
        if (-not $python) { $python = Get-Command python -ErrorAction SilentlyContinue }
        if (-not $python) { throw 'Python 3 is required for the fast triage stage; install Python or pass -SkipFastTriage.' }
        New-Item -ItemType Directory -Force -Path $triageDirectory | Out-Null
        $triageWatch = [Diagnostics.Stopwatch]::StartNew()
        & $python.Source $triageScript $BinaryPath --out $triageDirectory *> (Join-Path $triageDirectory 'triage.log')
        $triageExit = $LASTEXITCODE
        $triageWatch.Stop()
        if ($triageExit -ne 0 -or -not (Test-Path -LiteralPath $triageSummary)) { throw "Fast triage failed (exit=$triageExit); see $(Join-Path $triageDirectory 'triage.log')" }
        Set-Content -LiteralPath (Join-Path $triageDirectory 'elapsed-seconds.txt') -Value ([Math]::Round($triageWatch.Elapsed.TotalSeconds,3)) -NoNewline
    }
    if ($FastOnly) {
        $summary = if (Test-Path -LiteralPath $triageSummary) { Get-Content -LiteralPath $triageSummary -Raw | ConvertFrom-Json } else { $null }
        [pscustomobject]@{ status='fast-triage-complete'; sha256=$hash; input=$BinaryPath; triage=$triageSummary; summary=$summary } | ConvertTo-Json -Depth 6
        exit 0
    }
    Set-Content -LiteralPath (Join-Path $root 'analysis-profile.txt') -Value $analysisProfile -NoNewline
    $state = if (Test-Path -LiteralPath $completeMarker) { (Get-Content -Raw -LiteralPath $completeMarker | ConvertFrom-Json).state } else { 'queued' }
    Set-Content -LiteralPath $completeMarker -Value (@{ state='launching'; previous_state=$state; input_sha256=$hash; input=$BinaryPath; started=(Get-Date).ToString('o') } | ConvertTo-Json) -NoNewline
    $workerArguments = @('-NoProfile','-ExecutionPolicy','Bypass','-File',"`"$($PSCommandPath)`"",'-Worker','-BinaryPath',"`"$BinaryPath`"",'-GhidraSupport',"`"$GhidraSupport`"",'-Workspace',"`"$Workspace`"",'-MaxCpu',"$MaxCpu")
    $workerArguments += @('-DecompileStrategy',$DecompileStrategy)
    if ($Deep) { $workerArguments += '-Deep' }
    $workerOut = Join-Path $logDir ($projectName + '.launcher.stdout.log')
    $workerErr = Join-Path $logDir ($projectName + '.launcher.stderr.log')
    $proc = Start-Process -FilePath 'powershell.exe' -ArgumentList $workerArguments -WindowStyle Hidden -PassThru -WorkingDirectory $Workspace -RedirectStandardOutput $workerOut -RedirectStandardError $workerErr
    New-Item -ItemType Directory -Force -Path $root | Out-Null
    Set-Content -LiteralPath (Join-Path $root 'worker.pid') -Value $proc.Id -NoNewline
    Set-Content -LiteralPath $completeMarker -Value (@{ state='launched'; previous_state=$state; input_sha256=$hash; input=$BinaryPath; started=(Get-Date).ToString('o'); worker_pid=$proc.Id } | ConvertTo-Json) -NoNewline
    $triageResultPath = $null
    $triageElapsed = $null
    if (Test-Path -LiteralPath $triageSummary) { $triageResultPath = $triageSummary }
    $triageElapsedPath = Join-Path $triageDirectory 'elapsed-seconds.txt'
    if (Test-Path -LiteralPath $triageElapsedPath) { $triageElapsed = Get-Content -Raw $triageElapsedPath }
    [pscustomobject]@{ pid = $proc.Id; input = $BinaryPath; sha256 = $hash; log = $log; launcherErrorLog = $workerErr; output = $root; project = (Join-Path $projectDir $projectName); fastTriage=$triageResultPath; fastTriageSeconds=$triageElapsed } | ConvertTo-Json
    exit 0
}

New-Item -ItemType Directory -Force -Path $logDir,$projectDir,$root,(Join-Path $root 'functions'),$ghidraProfile | Out-Null
$lockPath = $workerLockPath
try { $lockStream = [IO.File]::Open($lockPath,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None) }
catch { throw "Another worker holds the project lock ($lockPath). Check -Status and wait for that process before resuming." }
try {
$importMarker = Join-Path $root 'ghidra-import.ok'
if (Test-Path -LiteralPath $importMarker) {
    $mode = @('-process', $baseName)
} else {
    $mode = @('-import', $BinaryPath)
}
$exportMode = if ($Deep) { 'deep' } else { 'inventory' }
$ghidraArgs = @($projectDir,$projectName) + $mode + @('-max-cpu',"$MaxCpu",'-scriptPath',$scriptDirectory)
$ghidraArgs += @('-preScript','SetAnalysisProfile.java',$analysisProfile)
$ghidraArgs += @('-postScript','ExportReaCheckpoint.java',$root,$hash,$exportMode,"$MaxCpu",$DecompileStrategy)
"[$(Get-Date -Format o)] START sha256=$hash mode=$($mode[0]) input=$BinaryPath" | Add-Content -LiteralPath $log
$oldUserProfile = $env:USERPROFILE
$oldAppData = $env:APPDATA
$oldLocalAppData = $env:LOCALAPPDATA
try {
    $env:USERPROFILE = $ghidraProfile
    $env:APPDATA = Join-Path $ghidraProfile 'AppData\Roaming'
    $env:LOCALAPPDATA = Join-Path $ghidraProfile 'AppData\Local'
    New-Item -ItemType Directory -Force -Path $env:APPDATA,$env:LOCALAPPDATA | Out-Null
    $oldErrorAction = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    & $analyzeHeadless @ghidraArgs >> $log 2>&1
    $exitCode = $LASTEXITCODE
    $ErrorActionPreference = $oldErrorAction
} finally {
    $env:USERPROFILE = $oldUserProfile
    $env:APPDATA = $oldAppData
    $env:LOCALAPPDATA = $oldLocalAppData
}
"[$(Get-Date -Format o)] EXIT code=$exitCode" | Add-Content -LiteralPath $log
$logText = (Get-Content -LiteralPath $log -Raw) -replace [char]0, ''
if ($logText -match 'REPORT: Import succeeded') { Set-Content -LiteralPath $importMarker -Value $hash -NoNewline }
$progressAfterRun = if (Test-Path -LiteralPath $completeMarker) { Get-Content -Raw -LiteralPath $completeMarker | ConvertFrom-Json } else { $null }
if ($progressAfterRun -and $progressAfterRun.state -in @('launching','launched','inventory-exporting','decompiling')) {
    Set-Content -LiteralPath $completeMarker -Value (@{ state='failed'; input_sha256=$hash; input=$BinaryPath; exit_code=$exitCode; reason='Ghidra exited before writing an exporter checkpoint; inspect the log and resume.'; updated=(Get-Date).ToString('o') } | ConvertTo-Json) -NoNewline
}
exit $exitCode
} finally {
    if ($lockStream) { $lockStream.Dispose() }
}
