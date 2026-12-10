# Writes build/viewer/version.json from the x.y.z line of README.md, like the build skill (PRULE-006).
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '../..')
$line = Get-Content -Encoding UTF8 (Join-Path $root 'README.md') | Where-Object { $_ -match '^\d+\.\d+\.\d+$' } | Select-Object -First 1
if (-not $line) { throw 'No version line (x.y.z) in README.md' }
$directory = Join-Path $root 'build/viewer'
New-Item -ItemType Directory -Force $directory | Out-Null
Set-Content -Path (Join-Path $directory 'version.json') -Value ('{"version":"' + $line + '"}') -Encoding ASCII
Write-Host "viewer version $line"
