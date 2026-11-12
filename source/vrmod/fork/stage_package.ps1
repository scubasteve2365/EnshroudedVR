# Fork (scubasteve2365): builds the mod package into <repo>\stage from our Release build, without momotori's
# unpublished folders. tools\pack_release.ps1 needs vrmod\output (the two replacement shaders) and writes data\profile
# with run_play_session.ps1, which needs vrmod\test_env; neither is in the public repo. So the shaders, shaders.txt and
# data\profile come from momotori's release zip of the same version, each file checked against the sha256 in his
# PACKAGE_MANIFEST.json. Everything else is ours. No Update-EnshroudedVR.ps1 (the update check is off in this fork).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File source\vrmod\fork\stage_package.ps1
#     [-Release <unzipped momotori release folder>] [-Version 0.9.22] [-LabIni]
#
# -LabIni also writes EnshroudedVR\EnshroudedVR.ini for lab runs: controller VR, third person, co-op sync off.
# The stage folder is emptied first. See FORK_NOTES.md.
param(
    [string]$Release = '',
    [ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version = '0.9.22',
    [switch]$LabIni
)
$ErrorActionPreference = 'Stop'
$mod = Split-Path $PSScriptRoot -Parent                # source\vrmod
$repo = Split-Path (Split-Path $mod -Parent) -Parent   # repo root
$refs = Join-Path (Split-Path $mod -Parent) 'references'
if (!$Release) { $Release = Join-Path $refs "momotori-release-$Version\unz" }
$stage = Join-Path $repo 'stage'
$evr = Join-Path $stage 'EnshroudedVR'
$bin = Join-Path $mod 'build\bin\Release'
$utf8 = New-Object Text.UTF8Encoding $false

function Sha([string]$p) { (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLower() }

# momotori's release: its manifest says what each file must hash to.
$theirManifest = Get-Content -LiteralPath (Join-Path $Release 'EnshroudedVR\PACKAGE_MANIFEST.json') -Raw | ConvertFrom-Json
if ($theirManifest.version -ne $Version) { throw "release folder is $($theirManifest.version), wanted $Version" }
$theirs = @{}
foreach ($f in $theirManifest.files) { $theirs[$f.path] = $f.sha256 }

# Our build outputs.
$hook = (Get-Content -LiteralPath (Join-Path $bin 'evr_view_resource_probe.json') -Raw | ConvertFrom-Json).library_path
$layer = (Get-Content -LiteralPath (Join-Path $bin 'evr_layer.json') -Raw | ConvertFrom-Json).layer.library_path
$ours = @($hook, $layer, (Join-Path $bin 'openxr_loader.dll'), (Join-Path $mod 'dist\dinput8.dll'), (Join-Path $mod 'dist\Enshrouded VR setting.exe'))
foreach ($f in $ours) { if (!(Test-Path -LiteralPath $f)) { throw "missing: $f (build Release first)" } }

if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
foreach ($d in @($stage, $evr, "$evr\bin", "$evr\data", "$evr\data\profile", "$evr\licenses")) { New-Item -ItemType Directory -Path $d | Out-Null }

Copy-Item -LiteralPath (Join-Path $mod 'dist\dinput8.dll') -Destination $stage
Copy-Item -LiteralPath (Join-Path $mod 'dist\Enshrouded VR setting.exe') -Destination $stage
Copy-Item -LiteralPath $hook -Destination "$evr\bin\evr_hooks.dll"
Copy-Item -LiteralPath $layer -Destination "$evr\bin\evr_diagnostic.dll"
Copy-Item -LiteralPath (Join-Path $bin 'openxr_loader.dll') -Destination "$evr\bin"
# The layer manifest names its library beside itself (as pack_release.ps1 does).
$lm = Get-Content -LiteralPath (Join-Path $bin 'evr_layer.json') -Raw | ConvertFrom-Json
$lm.layer.library_path = '.\evr_diagnostic.dll'; $lm.layer.description = 'Enshrouded VR MOD'
[IO.File]::WriteAllText("$evr\bin\evr_layer.json", ($lm | ConvertTo-Json -Depth 6), $utf8)

# From momotori's release, hash checked: the shaders, their list, the session profile.
$taken = @('EnshroudedVR/data/shadow_receiver.spv', 'EnshroudedVR/data/gi_probe.spv', 'EnshroudedVR/data/shaders.txt')
$taken += @($theirManifest.files | Where-Object { $_.path -like 'EnshroudedVR/data/profile/*' } | ForEach-Object { $_.path })
foreach ($rel in $taken) {
    $src = Join-Path $Release $rel.Replace('/', '\')
    if (!(Test-Path -LiteralPath $src)) { throw "release lacks $rel" }
    if ((Sha $src) -ne $theirs[$rel]) { throw "$rel does not match momotori's manifest" }
    Copy-Item -LiteralPath $src -Destination (Join-Path $stage $rel.Replace('/', '\'))
}
# shaders.txt names the hash the layer checks for each shader.
foreach ($line in (Get-Content -LiteralPath "$evr\data\shaders.txt")) {
    $name, $hash = $line.Split(' ')
    $file = if ($name -eq 'gi_probe') { 'gi_probe.spv' } else { "$name.spv" }
    if ((Sha "$evr\data\$file") -ne $hash) { throw "$file does not match shaders.txt" }
}

# Ours: defaults (Sync=0 in this fork), README, licences, version.
$defaults = Join-Path $mod 'config\EnshroudedVR.defaults.ini'
if (!(Select-String -LiteralPath $defaults -Pattern '^Sync=0\b' -Quiet)) { throw 'EnshroudedVR.defaults.ini must have Sync=0 in this fork' }
Copy-Item -LiteralPath $defaults -Destination $evr
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install\README.txt') -Destination "$evr\README.txt"   # the fork's, for players
Copy-Item -LiteralPath (Join-Path $mod 'package\README.txt') -Destination "$evr\README-momotori.txt"   # momotori's, with credit
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'LICENSE') -Destination "$evr\licenses\EnshroudedVR-fork-MIT.txt"   # the fork's additions
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install\THIRD-PARTY-NOTICES.txt') -Destination $evr   # RELEASE.md "Licences"
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install\Collect logs.bat') -Destination $evr   # logs into one zip for a report
Copy-Item -LiteralPath (Join-Path $refs 'OpenXR-SDK\LICENSE') -Destination "$evr\licenses\OpenXR-SDK-LICENSE.txt"
Copy-Item -LiteralPath (Join-Path $refs 'minhook\LICENSE.txt') -Destination "$evr\licenses\MinHook-LICENSE.txt"
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$build = Get-Content -LiteralPath (Join-Path $mod 'config\profiles\build26430625.json') -Raw | ConvertFrom-Json
# The fork's own version (fork/fork_version.hpp), shown in the menu too.
$forkVersion = [regex]::Match([IO.File]::ReadAllText((Join-Path $PSScriptRoot 'fork_version.hpp')), 'kVersion = "([^"]+)"').Groups[1].Value
if (-not $forkVersion) { throw 'fork version not found in fork_version.hpp' }
[IO.File]::WriteAllText("$evr\version.txt", "Enshrouded VR $forkVersion, based on momotori $Version (fork scubasteve2365/EnshroudedVR, staged $stamp; for the game build of enshrouded.exe $($build.exe_sha256.Substring(0,12)))`r`n", $utf8)

if ($LabIni) {
    # The lab's settings: controller VR in third person, co-op sync off. Built from the defaults, three values changed.
    $ini = [IO.File]::ReadAllText($defaults)
    $ini = [regex]::Replace($ini, '(?m)^VR=\d', 'VR=1')
    $ini = [regex]::Replace($ini, '(?m)^Style=\w+', 'Style=PadThird')
    $ini = [regex]::Replace($ini, '(?m)^Sync=\d', 'Sync=0')
    foreach ($want in @('(?m)^VR=1', '(?m)^Style=PadThird', '(?m)^Sync=0')) { if ($ini -notmatch $want) { throw "lab ini lacks $want" } }
    [IO.File]::WriteAllText("$evr\EnshroudedVR.ini", $ini, $utf8)
}

if (Test-Path -LiteralPath "$evr\Update-EnshroudedVR.ps1") { throw 'the updater must not be in the package' }
$files = @(Get-ChildItem -LiteralPath $stage -Recurse -File | ForEach-Object {
    [ordered]@{ path = $_.FullName.Substring($stage.Length + 1).Replace('\', '/'); bytes = $_.Length; sha256 = (Sha $_.FullName) } })
$manifest = [ordered]@{ name = 'Enshrouded VR MOD'; version = $Version; fork_version = $forkVersion; packed = $stamp; repository = 'scubasteve2365/EnshroudedVR'; game_exe_sha256 = $build.exe_sha256; files = $files }
[IO.File]::WriteAllText("$evr\PACKAGE_MANIFEST.json", ($manifest | ConvertTo-Json -Depth 5), $utf8)
foreach ($f in (Get-ChildItem -LiteralPath $stage -Recurse -File)) {
    # The READMEs credit momotori's repository by name; no other file may name it (the update check must never reach it).
    if ($f.Extension -in '.txt', '.json', '.ini' -and $f.Name -notlike 'README*' -and $f.Name -notlike 'THIRD-PARTY*' -and ([IO.File]::ReadAllText($f.FullName) -match 'momotori01/ENSHROUDED')) { throw "momotori's repository named in $($f.FullName)" }
}
"STAGE $stage : $($files.Count + 1) files"
$files | ForEach-Object { "$($_.sha256)  $($_.path)" }
