[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string[]]$InputPaths,
    [string]$GhidraSupport = 'D:\ghildra\ghidra_12.1.3_PUBLIC\support',
    [string]$Workspace,
    [ValidateRange(1,64)][int]$MaxCpu = 4,
    [ValidateSet('auto','serial','parallel')][string]$DecompileStrategy = 'auto',
    [switch]$Deep
)

# Analyze several distinct binaries in one Ghidra JVM. Analyzer settings remain
# full; the optimization is amortizing JVM/project startup and Ghidra setup.
$ErrorActionPreference = 'Stop'
$scriptDirectory = Split-Path -Parent $MyInvocation.MyCommand.Path
if ([string]::IsNullOrWhiteSpace($Workspace)) { $Workspace = Split-Path -Parent (Split-Path -Parent $scriptDirectory) }
$Workspace = [IO.Path]::GetFullPath($Workspace)
$analyzeHeadless = Join-Path $GhidraSupport 'analyzeHeadless.bat'
foreach ($required in @($analyzeHeadless,(Join-Path $scriptDirectory 'ExportReaCheckpoint.java'),(Join-Path $scriptDirectory 'SetAnalysisProfile.java'))) {
    if (-not (Test-Path -LiteralPath $required)) { throw "Required Ghidra file not found: $required" }
}

$files = [Collections.Generic.List[object]]::new()
$seenHash = @{}
$seenName = @{}
foreach ($path in $InputPaths) {
    $resolved = (Resolve-Path -LiteralPath $path).Path
    if (Test-Path -LiteralPath $resolved -PathType Container) { throw "Pass files, not directories: $resolved" }
    $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $resolved).Hash.ToLowerInvariant()
    if ($seenHash.ContainsKey($hash)) { continue }
    $name = [IO.Path]::GetFileName($resolved)
    if ($seenName.ContainsKey($name)) { throw "Duplicate basename '$name'; Ghidra's per-file manifest requires unique program names." }
    $seenHash[$hash] = $true; $seenName[$name] = $true
    $files.Add([pscustomobject]@{ path=$resolved; name=$name; sha256=$hash })
}
if ($files.Count -eq 0) { throw 'Provide at least one unique input file.' }

$batchId = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$batchRoot = Join-Path $Workspace (Join-Path 'rea-work\multiimport' $batchId)
$stage = Join-Path $batchRoot 'inputs'
$exports = Join-Path $batchRoot 'outputs'
$projectDir = Join-Path $batchRoot 'projects'
$profile = Join-Path $batchRoot 'profile'
$log = Join-Path $batchRoot 'ghidra.log'
New-Item -ItemType Directory -Force -Path $stage,$exports,$projectDir,$profile | Out-Null
$manifest = Join-Path $batchRoot 'outputs.tsv'
$rows = foreach ($file in $files) {
    $destination = Join-Path $stage $file.name
    Copy-Item -LiteralPath $file.path -Destination $destination
    $output = Join-Path $exports ($file.name + '-' + $file.sha256.Substring(0,12))
    New-Item -ItemType Directory -Force -Path $output | Out-Null
    "$($file.name)`t$($file.sha256)`t$($output -replace '\\','/')"
}
Set-Content -LiteralPath $manifest -Value $rows -Encoding UTF8
$projectName = 'multiimport-' + $batchId
$mode = if ($Deep) { 'deep' } else { 'inventory' }
$ghidraArgs = @($projectDir,$projectName,'-import',$stage,'-recursive','-max-cpu',"$MaxCpu",'-scriptPath',$scriptDirectory,'-preScript','SetAnalysisProfile.java','full','-postScript','ExportReaCheckpoint.java','batch',$manifest,$mode,"$MaxCpu",$DecompileStrategy)
$watch = [Diagnostics.Stopwatch]::StartNew()
$oldHome=$env:USERPROFILE; $oldApp=$env:APPDATA; $oldLocal=$env:LOCALAPPDATA
try {
    $env:USERPROFILE=$profile; $env:APPDATA=Join-Path $profile 'AppData\Roaming'; $env:LOCALAPPDATA=Join-Path $profile 'AppData\Local'
    New-Item -ItemType Directory -Force -Path $env:APPDATA,$env:LOCALAPPDATA | Out-Null
    & $analyzeHeadless @ghidraArgs *> $log
    $exitCode=$LASTEXITCODE
} finally { $watch.Stop(); $env:USERPROFILE=$oldHome; $env:APPDATA=$oldApp; $env:LOCALAPPDATA=$oldLocal }
$results = foreach ($file in $files) {
    $out = Join-Path $exports ($file.name + '-' + $file.sha256.Substring(0,12))
    $progressPath = Join-Path $out 'progress.json'
    $progress = if (Test-Path -LiteralPath $progressPath) { Get-Content -Raw -LiteralPath $progressPath | ConvertFrom-Json } else { $null }
    [pscustomobject]@{ input=$file.path; sha256=$file.sha256; state=$progress.state; functions=$progress.total_functions; failed=$progress.failed_functions; output=$out }
}
$result = [pscustomobject]@{ exit_code=$exitCode; elapsed_seconds=[Math]::Round($watch.Elapsed.TotalSeconds,3); analyzer_profile='full'; mode=$mode; max_cpu=$MaxCpu; decompile_strategy=$DecompileStrategy; batch_root=$batchRoot; log=$log; results=@($results) }
$result | ConvertTo-Json -Depth 6
if ($exitCode -ne 0 -or @($results | Where-Object {$_.state -notin @('inventory-complete','complete','complete-with-failures')}).Count -gt 0) { exit 1 }
