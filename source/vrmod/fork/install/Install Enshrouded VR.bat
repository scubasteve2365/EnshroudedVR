<# : batch part. This file is both a bat file and a PowerShell script.
@echo off
setlocal
set "EVR_BAT=%~f0"
set "EVR_A1=%~1"
set "EVR_A2=%~2"
powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-Expression ([IO.File]::ReadAllText($env:EVR_BAT))"
set "EVR_CODE=%ERRORLEVEL%"
if not defined EVR_NOPAUSE pause
exit /b %EVR_CODE%
#>
# Enshrouded VR installer (scubasteve2365 fork). Copies the mod (dinput8.dll, the settings program and the EnshroudedVR
# folder) into the game's folder, or takes it out again. Based on the Rift Apart VR installer (MIT, scubasteve2365).
# Double-click and type 1 to install or 2 to uninstall. From a command prompt: uninstall, or the game folder in quotes.
$ErrorActionPreference = 'Stop'
$here = Split-Path -LiteralPath $env:EVR_BAT
# The mod's files sit in a files folder beside this bat.
$filesDir = Join-Path $here 'files'
if (-not (Test-Path -LiteralPath $filesDir)) { $filesDir = $here }
$files = 'dinput8.dll', 'Enshrouded VR setting.exe'
$modFolder = 'EnshroudedVR'
# Kept when installing over an earlier version, and left behind by uninstall: the player's settings and the logs.
$keep = 'EnshroudedVR.ini'
$vcUrl = 'https://aka.ms/vs/17/release/vc_redist.x64.exe'
$appId = '1203620'

function Test-VcRuntime {
    $key = Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64' -ErrorAction SilentlyContinue
    if ($key -and $key.Installed -eq 1) { return $true }
    return (Test-Path -LiteralPath (Join-Path $env:WINDIR 'System32\vcruntime140_1.dll'))
}
$uninstall = $env:EVR_A1 -ieq 'uninstall'
$given = if ($uninstall) { $env:EVR_A2 } else { $env:EVR_A1 }
if (-not $env:EVR_A1) {
    Write-Host 'Enshrouded VR'
    Write-Host ''
    Write-Host '  1  Install or update'
    Write-Host '  2  Uninstall'
    Write-Host ''
    $choice = Read-Host 'Type 1 or 2 and press Enter'
    if ($choice -eq '2') { $uninstall = $true } elseif ($choice -ne '1') { Write-Host 'Nothing done.'; exit 0 }
}

# The mod's own loader (this fork's or momotori's) holds this wide text; another mod's dinput8.dll does not.
function Test-OurLoader([string]$path) {
    $text = [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($path))
    $mark = [Text.Encoding]::GetEncoding(28591).GetString([Text.Encoding]::Unicode.GetBytes('EnshroudedVR'))
    return $text.Contains($mark)
}
# At a VR start the mod changes a few of the game's own settings (V-Sync, HDR, frame limit, bloom, SSAO, window) and notes what
# they were. Uninstall puts back those that still hold the mod's value.
function Restore-GameSettings([string]$mod) {
    $record = Join-Path $mod 'render-settings-before-vr.txt'
    if (-not (Test-Path -LiteralPath $record)) { return }
    $saved = $env:EVR_SAVED_GAMES
    if (-not $saved) { $saved = (Get-ItemProperty -LiteralPath 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\User Shell Folders' -ErrorAction SilentlyContinue).'{4C5C32FF-BB9D-43B0-B5B4-2D72E54EAAA4}' }
    if (-not $saved) { $saved = Join-Path $env:USERPROFILE 'Saved Games' }
    $saved = [Environment]::ExpandEnvironmentVariables($saved)
    $settings = Join-Path $saved 'keen games\Enshrouded\local_settings.json'
    if (-not (Test-Path -LiteralPath $settings)) { return }
    $lines = [IO.File]::ReadAllLines($record)
    if ($lines.Count -lt 1 -or $lines[0].Trim() -ne 'EVR_RENDER_SETTINGS_1') { return }
    $text = [IO.File]::ReadAllText($settings)
    $before = $text
    foreach ($line in $lines[1..($lines.Count)]) {
        if ($line -notmatch '^(\w+) (\w+) (\w+)\s*$') { continue }
        $name, $old, $new = $Matches[1], $Matches[2], $Matches[3]
        if ($old -ceq $new) { continue }
        if ($old -match '^(m?\d+)x(m?\d+)$') {
            $ox, $oy = $Matches[1].Replace('m', '-'), $Matches[2].Replace('m', '-')
            if ($new -notmatch '^(m?\d+)x(m?\d+)$') { continue }
            $nx, $ny = $Matches[1].Replace('m', '-'), $Matches[2].Replace('m', '-')
            $find = '("' + $name + '"\s*:\s*\{\s*"x"\s*:\s*)' + $nx + '(\s*,\s*"y"\s*:\s*)' + $ny + '(?=\s*\})'
            $put = '${1}' + $ox + '${2}' + $oy
        } else {
            $find = '("' + $name + '"\s*:\s*"?)' + $new + '(?![\w.])'
            $put = '${1}' + $old
        }
        if ([regex]::Matches($text, $find).Count -eq 1) { $text = [regex]::Replace($text, $find, $put) }
    }
    if ($text -cne $before) {
        [IO.File]::WriteAllText($settings, $text, (New-Object Text.UTF8Encoding $false))
        Write-Host "Put the game's own display settings back"
    }
}

function Find-Game {
    $steam = $null
    foreach ($key in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam') {
        $item = Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue
        if ($item) {
            if ($item.SteamPath) { $steam = $item.SteamPath; break }
            if ($item.InstallPath) { $steam = $item.InstallPath; break }
        }
    }
    if (-not $steam) { return $null }
    $libraries = @($steam)
    $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
    if (Test-Path -LiteralPath $vdf) {
        foreach ($match in [regex]::Matches([IO.File]::ReadAllText($vdf), '"path"\s+"([^"]+)"')) {
            $libraries += $match.Groups[1].Value -replace '\\\\', '\'
        }
    }
    foreach ($library in $libraries) {
        $manifest = Join-Path $library "steamapps\appmanifest_$appId.acf"
        if (Test-Path -LiteralPath $manifest) {
            $name = [regex]::Match([IO.File]::ReadAllText($manifest), '"installdir"\s+"([^"]+)"').Groups[1].Value
            $folder = Join-Path $library "steamapps\common\$name"
            if (Test-Path -LiteralPath (Join-Path $folder 'enshrouded.exe')) { return $folder }
        }
    }
    return $null
}

try {
    Write-Host 'Enshrouded VR'
    Write-Host ''
    $game = if ($given) { $given } else { Find-Game }
    if (-not $game -or -not (Test-Path -LiteralPath (Join-Path $game 'enshrouded.exe'))) {
        Write-Host 'Could not find Enshrouded.'
        Write-Host 'Run this from a command prompt with the game folder in double quotes after its name.'
        exit 2
    }
    Write-Host "Game folder: $game"
    if (Get-Process -Name 'enshrouded' -ErrorAction SilentlyContinue) {
        Write-Host 'The game is running. Close it and try again.'
        exit 3
    }
    $marker = Join-Path $game 'EnshroudedVR.installed'
    $modTarget = Join-Path $game $modFolder
    if ($uninstall) {
        Restore-GameSettings $modTarget
        foreach ($file in $files) {
            $target = Join-Path $game $file
            if (Test-Path -LiteralPath $target) {
                if ($file -eq 'dinput8.dll' -and -not (Test-OurLoader $target)) { Write-Host "Left $file alone: it is not this mod's"; continue }
                Remove-Item -LiteralPath $target -Force
                Write-Host "Removed $file"
            }
            # another mod's file: dinput8_chain.dll, or .before-vr from this mod's first test builds
            foreach ($saved in @(($target -replace '\.dll$', '_chain.dll'), "$target.before-vr")) {
                if ($saved -ne $target -and -not (Test-Path -LiteralPath $target) -and (Test-Path -LiteralPath $saved)) {
                    Move-Item -LiteralPath $saved $target -Force
                    Write-Host "Put back the earlier $file"
                }
            }
        }
        if (Test-Path -LiteralPath $modTarget) {
            # everything of the mod's folder except the settings and the logs
            foreach ($item in Get-ChildItem -LiteralPath $modTarget -Force) {
                if ($item.Name -ieq $keep -or $item.Name -ieq 'logs') { continue }
                Remove-Item -LiteralPath $item.FullName -Recurse -Force
            }
            Write-Host "Removed the $modFolder folder's files (your settings and logs are still in it)"
        }
        if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
        Write-Host ''
        Write-Host 'Removed. The game plays as before.'
        exit 0
    }
    foreach ($file in $files) {
        if (-not (Test-Path -LiteralPath (Join-Path $filesDir $file))) {
            Write-Host "$file is missing. Keep this bat next to the files folder from the zip."
            exit 4
        }
    }
    $source = Join-Path $filesDir $modFolder
    # Files from a downloaded zip carry a "came from the internet" mark; take it off before they are copied.
    Get-ChildItem -LiteralPath $filesDir -Recurse -File -ErrorAction SilentlyContinue | Unblock-File -ErrorAction SilentlyContinue
    if (-not (Test-Path -LiteralPath $source)) {
        Write-Host "The $modFolder folder is missing from the files folder. Unzip the whole download again."
        exit 4
    }
    foreach ($file in $files) {
        $target = Join-Path $game $file
        # Another mod's dinput8.dll (ReShade, an ASI loader) keeps working: it becomes dinput8_chain.dll and this mod loads it.
        if ($file -eq 'dinput8.dll') {
            $chain = Join-Path $game 'dinput8_chain.dll'
            $old = "$target.before-vr"   # set aside by this mod's first test builds
            if ((Test-Path -LiteralPath $old) -and -not (Test-Path -LiteralPath $chain) -and -not (Test-OurLoader $old)) { Move-Item -LiteralPath $old $chain }
            if ((Test-Path -LiteralPath $target) -and -not (Test-OurLoader $target)) {
                if (Test-Path -LiteralPath $chain) {
                    Write-Host 'Both dinput8.dll and dinput8_chain.dll belong to other mods. Nothing was changed.'
                    Write-Host 'Move one of them out of the game folder, then run this again.'
                    exit 6
                }
                Move-Item -LiteralPath $target $chain
                Write-Host "Another mod's dinput8.dll was found. It is now dinput8_chain.dll and still loads."
            }
        }
        Copy-Item -LiteralPath (Join-Path $filesDir $file) $target -Force
        if ((Get-FileHash -LiteralPath (Join-Path $filesDir $file) -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash) {
            Write-Host "$file did not copy correctly."
            exit 5
        }
        Write-Host "Installed $file"
    }
    # The mod's folder: copied whole, every file checked. The player's settings file is kept when it is already there.
    $kept = $false
    foreach ($item in Get-ChildItem -LiteralPath $source -Recurse -File) {
        $relative = $item.FullName.Substring($source.Length).TrimStart('\')
        $target = Join-Path $modTarget $relative
        if ($relative -ieq $keep -and (Test-Path -LiteralPath $target)) { $kept = $true; continue }
        New-Item -ItemType Directory -Force -Path (Split-Path -LiteralPath $target) | Out-Null
        Copy-Item -LiteralPath $item.FullName $target -Force
        if ((Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash) {
            Write-Host "$modFolder\$relative did not copy correctly."
            exit 5
        }
    }
    # Files earlier test builds had and this one does not.
    foreach ($gone in 'data\shadow_receiver.spv', 'data\gi_probe.spv', 'data\shaders.txt') {
        $path = Join-Path $modTarget $gone
        if (-not (Test-Path -LiteralPath (Join-Path $source $gone)) -and (Test-Path -LiteralPath $path)) { Remove-Item -LiteralPath $path -Force }
    }
    Write-Host "Installed the $modFolder folder"
    if ($kept) { Write-Host "Kept your settings ($modFolder\$keep)" }
    Set-Content -LiteralPath $marker -Value 'Enshrouded VR is installed here.'
    # The mod's DLLs use Microsoft's Visual C++ runtime (most PCs with games have it).
    if (-not (Test-VcRuntime)) {
        Write-Host ''
        Write-Host "Microsoft's Visual C++ runtime (x64) is not installed. The mod needs it."
        $answer = Read-Host 'Download and install it from Microsoft now? (Y/N)'
        if ($answer -match '^[Yy]') {
            $setup = Join-Path $env:TEMP 'vc_redist.x64.exe'
            try {
                Invoke-WebRequest -Uri $vcUrl -OutFile $setup -UseBasicParsing
                Start-Process -FilePath $setup -ArgumentList '/install', '/passive', '/norestart' -Wait
                if (Test-VcRuntime) { Write-Host 'Visual C++ runtime installed.' } else { Write-Host "It did not install. You can get it here: $vcUrl" }
            } catch {
                Write-Host "The download failed. You can get it here: $vcUrl"
            }
        } else {
            Write-Host "You can install it later from: $vcUrl"
        }
    }
    # Warnings: no OpenXR runtime set, Smart App Control on.
    $runtime = $null
    try { $runtime = (Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Khronos\OpenXR\1' -Name ActiveRuntime -ErrorAction Stop).ActiveRuntime } catch { }
    Write-Host ''
    if (-not $runtime) {
        Write-Host 'Warning: no OpenXR runtime is set on this PC, so VR cannot start.'
        Write-Host 'Start SteamVR and choose Settings > OpenXR > Set SteamVR as OpenXR Runtime (or set Virtual Desktop in its streamer app).'
    } elseif (-not (Test-Path -LiteralPath $runtime)) {
        Write-Host "Warning: the OpenXR runtime this PC names is missing: $runtime"
        Write-Host 'Set your headset software as the OpenXR runtime again (SteamVR: Settings > OpenXR).'
    } else {
        Write-Host "OpenXR runtime: $runtime"
    }
    $sac = $null
    try { $sac = (Get-ItemProperty -LiteralPath 'HKLM:\SYSTEM\CurrentControlSet\Control\CI\Policy' -Name VerifiedAndReputablePolicyState -ErrorAction Stop).VerifiedAndReputablePolicyState } catch { }
    if ($sac -eq 1 -or $sac -eq 2) {
        Write-Host 'Warning: Windows Smart App Control is on. It can block the mod''s files because they are not signed.'
        Write-Host 'If the game starts without VR, check Windows Security > App & browser control > Smart App Control.'
    }
    Write-Host ''
    Write-Host 'Done. Start your headset and its runtime (SteamVR or Virtual Desktop), then start Enshrouded from Steam.'
    Write-Host 'In the game, hold both thumbsticks for half a second (or press Insert) for the VR menu.'
    exit 0
} catch {
    Write-Host "Something went wrong: $_"
    exit 1
}
