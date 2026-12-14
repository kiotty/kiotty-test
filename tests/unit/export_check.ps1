param(
    [Parameter(Mandatory = $true)][string]$Root,
    [Parameter(Mandatory = $true)][string]$WorkDirectory,
    [Parameter(Mandatory = $true)][string]$MingwBin
)

$ErrorActionPreference = 'Stop'
$script:passed = 0
$script:failed = 0

function Test-Expect([bool]$Condition, [string]$Description) {
    if ($Condition) {
        $script:passed += 1
    } else {
        $script:failed += 1
        Write-Host "FAIL: $Description"
    }
}

function Find-Shell {
    $directory = Split-Path -Parent (Get-Command git).Source
    while ($directory) {
        $shell = Join-Path $directory 'bin\sh.exe'
        if (Test-Path $shell) { return $shell }
        $directory = Split-Path -Parent $directory
    }
    throw 'sh.exe of Git for Windows not found'
}

$Shell = Find-Shell
$ShellScript = Join-Path $Root 'tools\export_header.sh'
$PowerShellScript = Join-Path $Root 'tools\export_header.ps1'

function Invoke-Git([string]$Repository) {
    $arguments = @('-C', $Repository, '-c', 'user.name=kiotty-check', '-c', 'user.email=check@kiotty.invalid', '-c', 'core.autocrlf=false') + $args
    & git @arguments 2>&1 | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' ') failed" }
}

function New-Repository([string]$Name) {
    $repository = Join-Path $WorkDirectory $Name
    if (Test-Path $repository) { Remove-Item -Recurse -Force $repository }
    New-Item -ItemType Directory -Force (Join-Path $repository 'include') | Out-Null
    Copy-Item (Join-Path $Root 'include\kiotty_test.hpp') (Join-Path $repository 'include\kiotty_test.hpp')
    Invoke-Git $repository init -q
    Invoke-Git $repository add include/kiotty_test.hpp
    Invoke-Git $repository commit -q -m header
    return $repository
}

function Invoke-ShellExport([string]$Prefix, [string]$Output, [string]$InputHeader) {
    $errorFile = Join-Path $WorkDirectory 'sh_error.txt'
    $process = Start-Process -FilePath $Shell -ArgumentList @(($ShellScript -replace '\\', '/'), $Prefix, ($Output -replace '\\', '/'), ($InputHeader -replace '\\', '/')) -NoNewWindow -Wait -PassThru -RedirectStandardError $errorFile -RedirectStandardOutput (Join-Path $WorkDirectory 'sh_output.txt')
    return @{ Code = $process.ExitCode; Error = (Get-Content -Raw $errorFile) }
}

function Invoke-PowerShellExport([string]$Prefix, [string]$Output, [string]$InputHeader) {
    $errorFile = Join-Path $WorkDirectory 'ps_error.txt'
    $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $PowerShellScript, '-Prefix', $Prefix, '-Output', $Output, '-InputHeader', $InputHeader)
    $process = Start-Process -FilePath 'powershell.exe' -ArgumentList $arguments -NoNewWindow -Wait -PassThru -RedirectStandardError $errorFile -RedirectStandardOutput (Join-Path $WorkDirectory 'ps_output.txt')
    return @{ Code = $process.ExitCode; Error = (Get-Content -Raw $errorFile) }
}

function Test-Failure([string]$Repository, [string]$Prefix, [int]$Code, [string]$Reason, [string]$Case) {
    $header = Join-Path $Repository 'include\kiotty_test.hpp'
    foreach ($kind in @('sh', 'ps1')) {
        $output = Join-Path $WorkDirectory "failure_$kind.hpp"
        if (Test-Path $output) { Remove-Item -Force $output }
        $result = if ($kind -eq 'sh') { Invoke-ShellExport $Prefix $output $header } else { Invoke-PowerShellExport $Prefix $output $header }
        Test-Expect ($result.Code -eq $Code) "$Case ($kind): exit code $($result.Code), expected $Code"
        Test-Expect ("$($result.Error)" -match [regex]::Escape($Reason)) "$Case ($kind): reason '$Reason' in '$($result.Error)'"
        Test-Expect (-not (Test-Path $output)) "$Case ($kind): no output file"
    }
}

New-Item -ItemType Directory -Force $WorkDirectory | Out-Null

$untagged = New-Repository 'untagged'
Test-Failure $untagged 'acme' 1 'HEAD is not on a git tag' 'no tag'

$nightly = New-Repository 'nightly'
Invoke-Git $nightly tag nightly
Test-Failure $nightly 'acme' 1 'tag is not a version: nightly' 'nightly tag'

$modified = New-Repository 'modified'
Invoke-Git $modified tag v0.1.0
Add-Content -Path (Join-Path $modified 'include\kiotty_test.hpp') -Value '// changed after the tag' -Encoding ASCII
Test-Failure $modified 'acme' 1 'input header differs from tag v0.1.0' 'header modified after tag'

$released = New-Repository 'released'
Invoke-Git $released tag v0.1.0
Test-Failure $released '9abc' 2 'prefix must start with a letter' 'prefix 9abc'
Test-Failure $released 'ac-me' 2 'prefix must start with a letter' 'prefix ac-me'

$header = Join-Path $released 'include\kiotty_test.hpp'
$outputs = @()
foreach ($prefix in @('acme', 'ACME_', 'Acme')) {
    $name = $prefix.TrimEnd('_')
    $shellOutput = Join-Path $WorkDirectory "sh_$name.hpp"
    $powerShellOutput = Join-Path $WorkDirectory "ps1_$name.hpp"
    $shellResult = Invoke-ShellExport $prefix $shellOutput $header
    $powerShellResult = Invoke-PowerShellExport $prefix $powerShellOutput $header
    Test-Expect ($shellResult.Code -eq 0) "sh $prefix succeeds: $($shellResult.Error)"
    Test-Expect ($powerShellResult.Code -eq 0) "ps1 $prefix succeeds: $($powerShellResult.Error)"
    $outputs += $shellOutput
    $outputs += $powerShellOutput
}
$reference = [System.IO.File]::ReadAllBytes($outputs[0])
foreach ($output in $outputs) {
    $bytes = [System.IO.File]::ReadAllBytes($output)
    Test-Expect (($bytes.Length -eq $reference.Length) -and (-not (Compare-Object $bytes $reference -SyncWindow 0))) "$output is byte-identical to $($outputs[0])"
    Test-Expect (-not ($bytes -contains 13)) "$output uses LF only"
}
$exported = [System.Text.Encoding]::UTF8.GetString($reference)
Test-Expect ($exported -cmatch 'namespace acme \{') 'namespace kt became acme'
Test-Expect ($exported -cmatch '#define ACME_TEST\(') 'KT_TEST became ACME_TEST'
Test-Expect ($exported -cmatch 'acme_meta\$a') 'section kt_meta became acme_meta'
Test-Expect (-not ($exported -cmatch '(?<![A-Za-z0-9])(KT_|kt_|kt(?![A-Za-z0-9_]))')) 'no kt name is left'
Test-Expect ($exported -cmatch 'Java_dev_kiotty_test_KiottyNative_list') 'JNI names are unchanged'
Test-Expect ($exported -cmatch 'KiottyTestRunner') 'the Kotlin runner name is unchanged'
Test-Expect (-not $exported.Contains('kiotty-test')) 'no kiotty-test is left'
Test-Expect (-not $exported.Contains('kiotty_test.hpp')) 'no kiotty_test.hpp is left'
Test-Expect ($exported.Contains('acme-test: ')) 'messages start with acme-test'
Test-Expect ($exported.Contains('acme_test.hpp')) 'comments name acme_test.hpp'
Test-Expect ($exported -cmatch 'acme_enum_name') 'kt_enum_name became acme_enum_name'

$linkDirectory = Join-Path $WorkDirectory 'link'
New-Item -ItemType Directory -Force $linkDirectory | Out-Null
Copy-Item $outputs[0] (Join-Path $linkDirectory 'acme_test.hpp')
$program = Join-Path $WorkDirectory 'prefix_link_check.exe'
$sources = @('prefix_check.cpp', 'prefix_kt_tests.cpp', 'prefix_acme_tests.cpp') | ForEach-Object { Join-Path $Root "tests\unit\$_" }
$compiler = Join-Path $MingwBin 'g++.exe'
$compileArguments = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', '-Wconversion', '-Wshadow', '-fno-exceptions', '-fno-rtti', '-static',
    '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
    "-I$(Join-Path $Root 'include')", "-I$(Join-Path $Root 'tests\unit')", "-I$linkDirectory", '-o', $program) + $sources
$savedPath = $env:PATH
$env:PATH = "$MingwBin;$env:PATH"
try {
    & $compiler @compileArguments
    Test-Expect ($LASTEXITCODE -eq 0) 'exported header links with the original header'
    if ($LASTEXITCODE -eq 0) {
        & $program
        Test-Expect ($LASTEXITCODE -eq 0) 'each runner runs only its own tests with the exported header'
    }
    $enumProgram = Join-Path $WorkDirectory 'export_enum_check.exe'
    $enumArguments = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', '-Wconversion', '-Wshadow', '-fno-exceptions', '-fno-rtti', '-static',
        "-I$linkDirectory", '-o', $enumProgram, (Join-Path $Root 'tests\unit\export_enum_check.cpp'))
    & $compiler @enumArguments
    Test-Expect ($LASTEXITCODE -eq 0) 'a program with only the exported header compiles'
    if ($LASTEXITCODE -eq 0) {
        $report = (& $enumProgram) -join "`n"
        Test-Expect ($LASTEXITCODE -eq 1) 'the enum comparison fails as intended'
        Test-Expect ($report.Contains('expected=BLUE(2) actual=RED(1)')) "acme_enum_name names the values: $report"
        $errorFile = Join-Path $WorkDirectory 'export_enum_error.txt'
        $process = Start-Process -FilePath $enumProgram -ArgumentList @('--x') -NoNewWindow -Wait -PassThru -RedirectStandardError $errorFile -RedirectStandardOutput (Join-Path $WorkDirectory 'export_enum_output.txt')
        $unknownError = Get-Content -Raw $errorFile
        Test-Expect ($process.ExitCode -eq 2) 'an unknown option is exit code 2'
        Test-Expect ("$unknownError".StartsWith('acme-test: ')) "the reason starts with acme-test: $unknownError"
    }
} finally {
    $env:PATH = $savedPath
}

Write-Host "export_check: $script:passed passed, $script:failed failed"
if ($script:failed -gt 0) { exit 1 }
exit 0
