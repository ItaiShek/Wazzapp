<#
.SYNOPSIS
  Builds a Wazzapp release: Release exe, tests (if present), installer.

.DESCRIPTION
      powershell -NoProfile -ExecutionPolicy Bypass -File tools\release.ps1 [-Iscc <path to ISCC.exe>]

  1. Configures and builds Release with CMake.
  2. Runs scratch\test.ps1 if it exists (it is git-ignored, so it may not).
  3. Compiles src\WazzappInstaller\WazzappInstaller.iss with Inno Setup 7.
  Stops at the first failure. Prints the two release files at the end.
#>
param([string]$Iscc)
$ErrorActionPreference = 'Stop'

$root      = Split-Path -Parent $PSScriptRoot
$srcDir    = Join-Path $root 'src\Wazzapp'
$build     = Join-Path $srcDir 'build'
$exe       = Join-Path $build 'Release\Wazzapp.exe'
$iss       = Join-Path $root 'src\WazzappInstaller\WazzappInstaller.iss'
$installer = Join-Path $root 'src\WazzappInstaller\Output\WazzappInstaller.exe'
$test      = Join-Path $root 'scratch\test.ps1'

function Step([string]$text) { Write-Host "`n=== $text" -ForegroundColor Cyan }
function Fail([string]$text) { Write-Host "`nRELEASE FAILED: $text" -ForegroundColor Red; exit 1 }

function Find-Iscc {
    if ($Iscc) {
        if (Test-Path -LiteralPath $Iscc) { return $Iscc }
        Fail "ISCC not found at -Iscc '$Iscc'"
    }
    $onPath = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }
    foreach ($key in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Inno Setup 7_is1',
                     'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Inno Setup 7_is1',
                     'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Inno Setup 7_is1') {
        $dir = (Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue).InstallLocation
        if ($dir -and (Test-Path (Join-Path $dir 'ISCC.exe'))) { return (Join-Path $dir 'ISCC.exe') }
    }
    foreach ($dir in "$env:ProgramFiles\Inno Setup 7", "${env:ProgramFiles(x86)}\Inno Setup 7") {
        if (Test-Path (Join-Path $dir 'ISCC.exe')) { return (Join-Path $dir 'ISCC.exe') }
    }
    Fail 'ISCC.exe (Inno Setup 7) not found. Install Inno Setup 7 or pass -Iscc <path>.'
}

$isccPath = Find-Iscc

Step 'Build Release'
& cmake -S $srcDir -B $build
if ($LASTEXITCODE -ne 0) { Fail 'CMake configure failed' }
& cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { Fail 'build failed' }

Step 'Tests'
if (Test-Path -LiteralPath $test) {
    # Without -NoBuild: test.ps1 then also checks a clean rebuild for compiler warnings.
    & powershell -NoProfile -ExecutionPolicy Bypass -File $test
    if ($LASTEXITCODE -ne 0) { Fail 'tests failed' }
}
else {
    Write-Warning "scratch\test.ps1 not found: tests were NOT run. Continuing."
}

Step "Installer ($isccPath)"
& $isccPath -q $iss
if ($LASTEXITCODE -ne 0) { Fail 'installer compile failed' }

$version = (Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
Write-Host "`nRelease $version ready:" -ForegroundColor Green
Write-Host "  Installer: $installer"
Write-Host "  Portable:  $exe"
