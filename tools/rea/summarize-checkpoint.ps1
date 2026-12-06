[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$ExportDirectory,
    [string]$Pattern = '(?i)party|message|chat|voice|discord|session|presence|friend|invite|notification|login|server|https?://|wss?://|token|endpoint',
    [int]$MaxRows = 120,
    [switch]$IncludePseudocode
)

$ErrorActionPreference = 'Stop'
$ExportDirectory = (Resolve-Path -LiteralPath $ExportDirectory).Path
$summaryPath = Join-Path $ExportDirectory 'focused-summary.md'
$stringMatches = [Collections.Generic.List[object]]::new()
$matchingAddresses = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$stringsPath = Join-Path $ExportDirectory 'strings.tsv'
$xrefPath = Join-Path $ExportDirectory 'string_xrefs.tsv'
$proceduresPath = Join-Path $ExportDirectory 'procedures.tsv'
$callsPath = Join-Path $ExportDirectory 'calls.tsv'

if (Test-Path -LiteralPath $stringsPath) {
    foreach ($line in (Get-Content -LiteralPath $stringsPath | Select-Object -Skip 1)) {
        $c = $line -split "`t",4
        if ($c.Count -ge 4 -and $c[3] -match $Pattern) {
            $null = $matchingAddresses.Add($c[0])
            $stringMatches.Add([pscustomobject]@{address=$c[0];kind='string';value=$c[3]})
        }
    }
}
$lines = [Collections.Generic.List[string]]::new()
$artifactSha = (Get-Content -Raw (Join-Path $ExportDirectory 'artifact.sha256')).Trim()
$inventoryCount = if (Test-Path -LiteralPath $proceduresPath) { (Get-Content -LiteralPath $proceduresPath | Measure-Object -Line).Lines - 1 } else { 0 }
$lines.Add('# Focused static-analysis summary')
$lines.Add('')
$lines.Add("- Export directory: ``$ExportDirectory``")
$lines.Add("- Artifact SHA-256: ``$artifactSha``")
$lines.Add("- Pattern-matching strings: $($stringMatches.Count); procedure inventory rows: $inventoryCount")
$lines.Add("- Filter: ``$Pattern``")
$lines.Add('')
$lines.Add('## Matching strings')
$lines.Add('')
foreach ($m in ($stringMatches | Select-Object -First $MaxRows)) { $lines.Add("- ``$($m.address)`` — $($m.value)") }
if ($stringMatches.Count -eq 0) { $lines.Add('- No matches in the exported Ghidra-defined string inventory.') }

$xrefRows = @()
if (Test-Path -LiteralPath $xrefPath) {
    foreach ($line in (Get-Content -LiteralPath $xrefPath | Select-Object -Skip 1)) {
        $c = $line -split "`t",5
        if ($c.Count -ge 5 -and $matchingAddresses.Contains($c[0])) { $xrefRows += $c }
    }
}
$callerEntries = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$sourceAddresses = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($x in $xrefRows) { if ($x[2]) { $null=$callerEntries.Add($x[2]) }; if ($x[1]) { $null=$sourceAddresses.Add($x[1]) } }
$lines.Add('')
$lines.Add('## Cross-references to matching strings')
$lines.Add('')
foreach ($x in ($xrefRows | Select-Object -First $MaxRows)) { $lines.Add("- ``$($x[0])`` from ``$($x[1])`` in ``$($x[3])`` (function ``$($x[2])``; $($x[4]))") }
if ($xrefRows.Count -eq 0) { $lines.Add('- No recorded references for matching strings; indirect/data-pointer use may be unresolved.') }

$procRows = @()
if (Test-Path -LiteralPath $proceduresPath) {
    foreach ($line in (Get-Content -LiteralPath $proceduresPath | Select-Object -Skip 1)) {
        $c = $line -split "`t",5
        if ($c.Count -ge 5 -and ($c[1] -match $Pattern -or $callerEntries.Contains($c[0]))) { $procRows += $c }
    }
}
$lines.Add('')
$lines.Add('## Candidate procedures')
$lines.Add('')
foreach ($p in ($procRows | Select-Object -First $MaxRows)) { $lines.Add("- ``$($p[0])`` ``$($p[1])`` — external=$($p[2]), thunk=$($p[3]), body-bytes=$($p[4])") }
if ($procRows.Count -eq 0) { $lines.Add('- No procedure names matched; use string cross-reference callers and inspect selected addresses.') }

$callRows = @()
if (Test-Path -LiteralPath $callsPath) {
    foreach ($line in (Get-Content -LiteralPath $callsPath | Select-Object -Skip 1)) {
        $c = $line -split "`t",7
        if ($c.Count -ge 7 -and ($c[1] -match $Pattern -or $c[5] -match $Pattern -or $sourceAddresses.Contains($c[2]))) { $callRows += $c }
    }
}
$lines.Add('')
$lines.Add('## Related call edges')
$lines.Add('')
foreach ($c in ($callRows | Select-Object -First $MaxRows)) { $lines.Add("- ``$($c[0])`` ``$($c[1])`` -> ``$($c[4])`` ``$($c[5])`` at ``$($c[2])`` ($($c[6]))") }
if ($callRows.Count -eq 0) { $lines.Add('- No matching resolved call edges. Unresolved indirect calls are not represented.') }

if ($IncludePseudocode) {
    $lines.Add('')
    $lines.Add('## Bounded pseudocode excerpts')
    $lines.Add('')
    foreach ($p in ($procRows | Select-Object -First ([Math]::Min(12,$MaxRows)))) {
        $codePath = Join-Path (Join-Path $ExportDirectory 'functions') ($p[0].Replace(':','_').Replace(' ','_') + '.c')
        if (Test-Path -LiteralPath $codePath) {
            $code = Get-Content -Raw -LiteralPath $codePath
            $lines.Add("### ``$($p[0])`` ``$($p[1])``")
            $lines.Add('')
            $lines.Add('```c')
            $lines.Add($code.Substring(0,[Math]::Min(4000,$code.Length)))
            $lines.Add('```')
            $lines.Add('')
        }
    }
}
$lines.Add('')
$lines.Add('## Evidence limits')
$lines.Add('')
$lines.Add('- This is a pattern-filtered view of static exports, not a complete behavioral or protocol analysis.')
$lines.Add('- Ghidra-defined strings can omit packed or undefined text; unresolved indirect calls and data flows remain unknown.')
$lines.Add('- Decompiler output is not source code. Validate important claims in the persistent project and, when available, REA function dossiers.')
Set-Content -LiteralPath $summaryPath -Value ($lines -join "`n") -Encoding UTF8
Write-Output $summaryPath
