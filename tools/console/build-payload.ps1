<#
.SYNOPSIS
Build ps5_udpvoice.elf with the PS5 Payload SDK through WSL.

.DESCRIPTION
Runs CMake + Ninja inside WSL using the SDK's prospero-clang toolchain and
writes the ELF to out/ (gitignored) by default. This keeps generated build
output out of the repository.

.PARAMETER BuildDir
Windows path for the build tree. Defaults to <repo>/out.

.PARAMETER SdkDir
SDK root inside WSL. Defaults to /opt/ps-payload-sdk/ps5.

.PARAMETER Clean
Delete the build directory first.

.PARAMETER Distro
WSL distribution. Defaults to Debian.

.EXAMPLE
pwsh -File tools/console/build-payload.ps1

.EXAMPLE
pwsh -File tools/console/build-payload.ps1 -Clean
#>
[CmdletBinding()]
param(
    [string]$BuildDir,
    [string]$SdkDir = '/opt/ps-payload-sdk/ps5',
    [switch]$Clean,
    [string]$Distro = 'Debian'
)

$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $BuildDir) { $BuildDir = Join-Path $RepoRoot 'out' }
if ($Clean -and (Test-Path -LiteralPath $BuildDir)) {
    Remove-Item -LiteralPath $BuildDir -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

$repoWsl = ((& wsl -d $Distro -- wslpath -a "$RepoRoot") | Select-Object -First 1)
$buildWsl = ((& wsl -d $Distro -- wslpath -a "$BuildDir") | Select-Object -First 1)
if (-not $repoWsl -or -not $buildWsl) { throw 'Could not translate paths with wslpath.' }
$repoWsl = $repoWsl.Trim()
$buildWsl = $buildWsl.Trim()

$cc = "$SdkDir/bin/prospero-clang"
$cxx = "$SdkDir/bin/prospero-clang++"
$command = "cmake -S '$repoWsl' -B '$buildWsl' -G Ninja -DPS5_PAYLOAD_SDK='$SdkDir' -DCMAKE_C_COMPILER='$cc' -DCMAKE_CXX_COMPILER='$cxx' && cmake --build '$buildWsl'"

Write-Host "Building in WSL ($Distro): $BuildDir" -ForegroundColor Cyan
& wsl -d $Distro -- bash -lc $command
if ($LASTEXITCODE -ne 0) { throw "Build failed (exit $LASTEXITCODE)." }

$elf = Join-Path $BuildDir 'ps5_udpvoice.elf'
if (-not (Test-Path -LiteralPath $elf)) { throw "Build finished but $elf is missing." }
$size = (Get-Item -LiteralPath $elf).Length
Write-Host ("Built {0} ({1} bytes)." -f $elf, $size) -ForegroundColor Green
