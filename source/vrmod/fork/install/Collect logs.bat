@echo off
rem Enshrouded VR: puts the mod's logs into one zip on your Desktop, to attach to a problem report.
rem It only reads the logs folders next to this file and writes the zip; it changes nothing else.
setlocal
set "HERE=%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$here = $env:HERE.TrimEnd('\');" ^
  "$stamp = Get-Date -Format 'yyyyMMdd-HHmmss';" ^
  "$tmp = Join-Path $env:TEMP ('EnshroudedVR-logs-' + $stamp);" ^
  "New-Item -ItemType Directory -Force -Path $tmp | Out-Null;" ^
  "foreach ($d in 'logs','vrlab_logs') { $src = Join-Path $here $d; if (Test-Path -LiteralPath $src) { Get-ChildItem -LiteralPath $src -File -Recurse | Where-Object { ($_.Extension -in '.log','.txt') -and $_.Length -lt 50MB } | ForEach-Object { $rel = $_.FullName.Substring($here.Length + 1); $to = Join-Path $tmp $rel; New-Item -ItemType Directory -Force -Path (Split-Path $to) | Out-Null; Copy-Item -LiteralPath $_.FullName $to } } };" ^
  "foreach ($f in 'EnshroudedVR.ini','version.txt') { $p = Join-Path $here $f; if (Test-Path -LiteralPath $p) { Copy-Item -LiteralPath $p $tmp } };" ^
  "$zip = Join-Path ([Environment]::GetFolderPath('Desktop')) ('EnshroudedVR-logs-' + $stamp + '.zip');" ^
  "Compress-Archive -Path (Join-Path $tmp '*') -DestinationPath $zip -Force;" ^
  "Remove-Item -LiteralPath $tmp -Recurse -Force;" ^
  "Write-Host ('Saved: ' + $zip)"
echo.
pause
