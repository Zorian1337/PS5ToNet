[CmdletBinding()]
param(
    [string[]]$InputPaths,
    [string]$InputDirectory,
    [string]$ResumeManifest,
    [string]$ManifestPath,
    [string]$GhidraSupport = 'D:\ghildra\ghidra_12.1.3_PUBLIC\support',
    [string]$Workspace,
    [ValidateRange(1,8)][int]$MaxParallel = 2,
    [ValidateRange(1,64)][int]$MaxCpu = 4,
    [ValidateSet('auto','serial','parallel')][string]$DecompileStrategy = 'auto',
    [switch]$Deep,
    [switch]$IncludeAllFiles,
    [switch]$Status,
    [switch]$Worker
)

$ErrorActionPreference = 'Stop'
$scriptDirectory = Split-Path -Parent $MyInvocation.MyCommand.Path
$singleRunner = Join-Path $scriptDirectory 'run-ghidra-checkpoint.ps1'
if ([string]::IsNullOrWhiteSpace($Workspace)) { $Workspace = Split-Path -Parent (Split-Path -Parent $scriptDirectory) }
$Workspace = [IO.Path]::GetFullPath($Workspace)

function Save-Manifest($Data, [string]$Path) {
    $temp = $Path + '.tmp'
    $Data | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath $temp -Encoding UTF8
    Move-Item -LiteralPath $temp -Destination $Path -Force
}

function Get-CandidateFiles([string]$Directory) {
    $all = Get-ChildItem -LiteralPath $Directory -File -Recurse
    if ($IncludeAllFiles) { return $all }
    return $all | Where-Object { $_.Extension -match '^\.(elf|sprx|prx|bin|exe|dll|so|dylib|o|ko|a|lib|sys|drv|axf|out|macho|wasm|dex|class|rom)$' }
}

if ($Status) {
    if (-not $ManifestPath) { throw '-Status requires -ManifestPath.' }
    Get-Content -Raw -LiteralPath $ManifestPath
    exit 0
}

if (-not $Worker) {
    if ($ResumeManifest) {
        $ManifestPath = (Resolve-Path -LiteralPath $ResumeManifest).Path
        $manifest = Get-Content -Raw -LiteralPath $ManifestPath | ConvertFrom-Json
        if ($PSBoundParameters.ContainsKey('MaxCpu') -or -not $manifest.max_cpu) { $manifest.max_cpu = $MaxCpu }
        if ($PSBoundParameters.ContainsKey('Deep') -or $null -eq $manifest.deep) { $manifest.deep = [bool]$Deep }
        if ($PSBoundParameters.ContainsKey('DecompileStrategy') -or -not $manifest.decompile_strategy) { $manifest.decompile_strategy = $DecompileStrategy }
        if ($manifest.manager_pid -and (Get-Process -Id ([int]$manifest.manager_pid) -ErrorAction SilentlyContinue)) {
            [pscustomobject]@{ status='already-running'; manager_pid=$manifest.manager_pid; manifest=$ManifestPath } | ConvertTo-Json
            exit 0
        }
        foreach ($item in $manifest.items) {
            if ($item.status -eq 'running' -and -not (Get-Process -Id ([int]$item.worker_pid) -ErrorAction SilentlyContinue)) {
                $progressPath = Join-Path $item.output 'progress.json'
                $state = if (Test-Path -LiteralPath $progressPath) { (Get-Content -Raw -LiteralPath $progressPath | ConvertFrom-Json).state } else { 'no-checkpoint' }
                if ($state -in @('complete','complete-with-failures')) { $item.status = $state }
                elseif ($state -eq 'inventory-complete' -and -not $manifest.deep) { $item.status = 'inventory-complete' }
                else { $item.status = 'queued'; $item.last_state = $state }
                $item.worker_pid = $null
            }
            elseif ($item.status -eq 'resume-ready') { $item.status = 'queued' }
        }
        $manifest.max_parallel = $MaxParallel
        if ($PSBoundParameters.ContainsKey('MaxCpu') -or -not $manifest.max_cpu) { $manifest.max_cpu = $MaxCpu }
        if ($PSBoundParameters.ContainsKey('Deep') -or $null -eq $manifest.deep) { $manifest.deep = [bool]$Deep }
        if ($PSBoundParameters.ContainsKey('DecompileStrategy') -or -not $manifest.decompile_strategy) { $manifest.decompile_strategy = $DecompileStrategy }
        $manifest.state = 'queued'
        Save-Manifest $manifest $ManifestPath
    }
    else {
        $files = [Collections.Generic.List[string]]::new()
        foreach ($inputPath in $InputPaths) {
            $resolved = Resolve-Path -LiteralPath $inputPath
            foreach ($entry in $resolved) {
                if (Test-Path -LiteralPath $entry.Path -PathType Container) {
                    Get-CandidateFiles $entry.Path | ForEach-Object { $files.Add($_.FullName) }
                } else { $files.Add($entry.Path) }
            }
        }
        if ($InputDirectory) {
            $directory = (Resolve-Path -LiteralPath $InputDirectory).Path
            Get-CandidateFiles $directory | ForEach-Object { $files.Add($_.FullName) }
        }
        if ($files.Count -eq 0) { throw 'Provide -InputPaths and/or -InputDirectory with supported executable files.' }
        $items = [Collections.Generic.List[object]]::new()
        $seen = @{}
        foreach ($file in $files) {
            $full = (Resolve-Path -LiteralPath $file).Path
            $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $full).Hash.ToLowerInvariant()
            if ($seen.ContainsKey($hash)) { continue }
            $seen[$hash] = $true
            $safe = [regex]::Replace([IO.Path]::GetFileName($full), '[^A-Za-z0-9_.-]', '_')
            $key = $safe + '-' + $hash.Substring(0,12)
            $output = Join-Path $Workspace (Join-Path 'rea-work' (Join-Path $key 'export'))
            $items.Add([pscustomobject]@{ path=$full; sha256=$hash; key=$key; output=$output; status='queued'; worker_pid=$null; attempts=0; last_state=$null })
        }
        $batchDir = Join-Path $Workspace 'rea-work\batches'
        New-Item -ItemType Directory -Force -Path $batchDir | Out-Null
        $batchId = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
        $ManifestPath = Join-Path $batchDir ($batchId + '.json')
        $manifest = [pscustomobject]@{ schema=1; batch_id=$batchId; created=(Get-Date).ToString('o'); state='queued'; manager_pid=$null; max_parallel=$MaxParallel; max_cpu=$MaxCpu; decompile_strategy=$DecompileStrategy; deep=[bool]$Deep; workspace=$Workspace; ghidra_support=$GhidraSupport; items=@($items.ToArray()) }
        Save-Manifest $manifest $ManifestPath
    }

    $outLog = $ManifestPath + '.stdout.log'
    $errLog = $ManifestPath + '.stderr.log'
    $arguments = @('-NoProfile','-ExecutionPolicy','Bypass','-File',"`"$($MyInvocation.MyCommand.Path)`"",'-Worker','-ManifestPath',"`"$ManifestPath`"",'-Workspace',"`"$Workspace`"",'-GhidraSupport',"`"$GhidraSupport`"",'-MaxParallel',"$MaxParallel",'-MaxCpu',"$MaxCpu",'-DecompileStrategy',$DecompileStrategy)
    if ($Deep) { $arguments += '-Deep' }
    $manager = Start-Process -FilePath 'powershell.exe' -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput $outLog -RedirectStandardError $errLog
    $manifest.manager_pid = $manager.Id
    $manifest.state = 'running'
    Save-Manifest $manifest $ManifestPath
    [pscustomobject]@{ manager_pid=$manager.Id; manifest=$ManifestPath; item_count=$manifest.items.Count; max_parallel=$MaxParallel } | ConvertTo-Json
    exit 0
}

Start-Sleep -Milliseconds 700
$ManifestPath = (Resolve-Path -LiteralPath $ManifestPath).Path
$manifestLock = $ManifestPath + '.manager.lock'
try { $lockStream = [IO.File]::Open($manifestLock,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None) }
catch { throw "A scheduler already owns this batch manifest: $ManifestPath" }
try {
    while ($true) {
        $manifest = Get-Content -Raw -LiteralPath $ManifestPath | ConvertFrom-Json
        $active = 0
        foreach ($item in $manifest.items) {
            if ($item.status -ne 'running') { continue }
            if (Get-Process -Id ([int]$item.worker_pid) -ErrorAction SilentlyContinue) { $active++; continue }
            $progressPath = Join-Path $item.output 'progress.json'
            $state = if (Test-Path -LiteralPath $progressPath) { (Get-Content -Raw -LiteralPath $progressPath | ConvertFrom-Json).state } else { 'no-checkpoint' }
            if ($state -in @('complete','complete-with-failures')) { $item.status = $state }
            elseif ($state -eq 'inventory-complete' -and -not $manifest.deep) { $item.status = 'inventory-complete' }
            else { $item.status = 'resume-ready'; $item.last_state = $state }
            $item.worker_pid = $null
        }

        foreach ($item in $manifest.items) {
            if ($active -ge [int]$manifest.max_parallel) { break }
            if ($item.status -ne 'queued') { continue }
            $runnerArgs = @('-NoProfile','-ExecutionPolicy','Bypass','-File',$singleRunner,'-BinaryPath',$item.path,'-GhidraSupport',$manifest.ghidra_support,'-Workspace',$manifest.workspace,'-MaxCpu',[string]$manifest.max_cpu,'-DecompileStrategy',[string]$manifest.decompile_strategy)
            if ($manifest.deep) { $runnerArgs += '-Deep' }
            $launchText = & powershell.exe @runnerArgs 2>&1 | Out-String
            try { $launch = $launchText | ConvertFrom-Json }
            catch { $item.status='needs-attention'; $item.last_state=$launchText; continue }
            if ($launch.status -eq 'already-complete') { $item.status='complete'; continue }
            if ($launch.status -eq 'already-inventory-complete') { $item.status='inventory-complete'; continue }
            if ($launch.pid) {
                $item.worker_pid = [int]$launch.pid
                $item.status = 'running'
                $item.attempts = [int]$item.attempts + 1
                $active++
            } else { $item.status='needs-attention'; $item.last_state=$launchText }
        }

        $unfinished = @($manifest.items | Where-Object { $_.status -in @('queued','running') }).Count
        if ($unfinished -eq 0) {
            $manifest.state = if (@($manifest.items | Where-Object { $_.status -in @('resume-ready','needs-attention') }).Count -gt 0) { 'paused-resumable' } else { 'complete' }
            Save-Manifest $manifest $ManifestPath
            break
        }
        $manifest.state = 'running'
        Save-Manifest $manifest $ManifestPath
        Start-Sleep -Seconds 10
    }
} finally {
    if ($lockStream) { $lockStream.Dispose() }
}
