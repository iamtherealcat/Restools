# Builds Restools from the command line: ./build.ps1 [-Configuration Debug] [-Test]
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio 2022 or newer with "Desktop development with C++".' }
$msbuild = & $vswhere -latest -products '*' -version '[17.0,99.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Visual Studio has no C++ compiler yet: add "Desktop development with C++" in its installer.' }
& $msbuild (Join-Path $PSScriptRoot 'Restools.sln') /nologo /m /verbosity:minimal /p:Platform=x64 "/p:Configuration=$Configuration"
if ($LASTEXITCODE) { throw 'The build failed.' }
$app = Join-Path $PSScriptRoot "bin\$Configuration\Restools.exe"
Write-Host "Program: $app"
if ($Test) {
    # 6000 frames of random clicks, drags and keys, without a window
    $process = Start-Process -FilePath $app -ArgumentList '--selftest', '6000' -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode) { throw "The self test ended with $($process.ExitCode)." }
    Write-Host 'Self test passed.'
}
