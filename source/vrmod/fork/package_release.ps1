# Fork (scubasteve2365): lays out a player download from the staged package (run stage_package.ps1 first, without -LabIni).
#   powershell -ExecutionPolicy Bypass -File source\vrmod\fork\package_release.ps1 [-Zip]
# Writes <repo>\release\EnshroudedVR-<fork version>\ : "Install Enshrouded VR.bat", README.txt, THIRD-PARTY-NOTICES.txt, licences\ and files\ (the game
# folder's part: dinput8.dll, the settings program, the EnshroudedVR folder). -Zip also makes the zip beside it; only
# for a release (lab rule: no release zip before he has tested a build).
param([switch]$Zip)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$stage = Join-Path $repo 'stage'
if (Test-Path -LiteralPath (Join-Path $stage 'EnshroudedVR\EnshroudedVR.ini')) { throw 'the stage has the lab ini: stage again without -LabIni' }
$version = [regex]::Match([IO.File]::ReadAllText((Join-Path $PSScriptRoot 'fork_version.hpp')), 'kVersion = "([^"]+)"').Groups[1].Value
$out = Join-Path $repo "release\EnshroudedVR-$version"
if (Test-Path -LiteralPath $out) { Remove-Item -LiteralPath $out -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $out 'files') | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install\Install Enshrouded VR.bat') -Destination $out
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install\README.txt') -Destination $out
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install\THIRD-PARTY-NOTICES.txt') -Destination $out
Copy-Item -LiteralPath (Join-Path $stage 'EnshroudedVR\licenses') -Destination (Join-Path $out 'licences') -Recurse
foreach ($item in Get-ChildItem -LiteralPath $stage) { Copy-Item -LiteralPath $item.FullName -Destination (Join-Path $out 'files') -Recurse }
Write-Host "release folder: $out"
if ($Zip) {
    $zipPath = "$out.zip"
    if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
    Compress-Archive -LiteralPath $out -DestinationPath $zipPath
    Write-Host "zip: $zipPath"
}
