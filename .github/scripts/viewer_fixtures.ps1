# Builds the viewer fixture programs (DSN-67) and runs them into build/viewer/fixtures, like the build skill.
param([Parameter(Mandatory = $true)][string]$MingwBin)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '../..')
$directory = Join-Path $root 'build/viewer/fixtures'
New-Item -ItemType Directory -Force $directory | Out-Null
$env:PATH = "$MingwBin;$env:PATH"
$expected = @{ passed = 0; failed = 1; running = 3; suites = 0; kept = 1; filters = 1; cases = 1 }
$extra = @{ kept = '--keep-values' }
foreach ($name in $expected.Keys) {
    $program = Join-Path $directory "$name.exe"
    $source = Join-Path $root "app/viewer/fixtures/$name.cpp"
    g++ -std=c++17 -O2 -Wall -Wextra -Werror -I (Join-Path $root 'include') $source -o $program
    if ($LASTEXITCODE -ne 0) { throw "fixture $name build failed" }
    $output = Join-Path $directory $name
    cmd /c "`"$program`" --list > `"$output.list.txt`""
    if ($LASTEXITCODE -ne 0) { throw "fixture $name list failed" }
    Remove-Item -Force -ErrorAction SilentlyContinue "$output.ktf"
    cmd /c "`"$program`" --output `"$output.ktf`" $($extra[$name]) > `"$output.report.txt`""
    if ($LASTEXITCODE -ne $expected[$name]) { throw "fixture $name ended with $LASTEXITCODE" }
}
"KIOTTY_VIEWER_FIXTURES=$directory" | Out-File -Append -Encoding utf8 $env:GITHUB_ENV
exit 0
