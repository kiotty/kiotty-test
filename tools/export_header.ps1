param(
    [Parameter(Mandatory = $true)][string]$Prefix,
    [Parameter(Mandatory = $true)][string]$Output,
    [string]$InputHeader = ''
)

function Stop-Export([int]$Code, [string]$Message) {
    [Console]::Error.WriteLine("error: $Message")
    exit $Code
}

if ($InputHeader -eq '') {
    $InputHeader = Join-Path $PSScriptRoot '..\include\kiotty_test.hpp'
}
$location = (Get-Location).Path
$inputPath = [System.IO.Path]::GetFullPath([System.IO.Path]::Combine($location, $InputHeader))
$outputPath = [System.IO.Path]::GetFullPath([System.IO.Path]::Combine($location, $Output))

$name = $Prefix.TrimEnd('_')
if ($name -cnotmatch '^[A-Za-z][A-Za-z0-9]*$') {
    Stop-Export 2 "prefix must start with a letter and contain only letters and digits: $Prefix"
}
$lower = $name.ToLowerInvariant()
$upper = $name.ToUpperInvariant()

if (-not (Test-Path -LiteralPath $inputPath -PathType Leaf)) {
    Stop-Export 2 "input header not found: $InputHeader"
}
$directory = Split-Path -Parent $inputPath
$file = Split-Path -Leaf $inputPath

$tag = git -C $directory describe --exact-match --tags HEAD 2>$null
if ($LASTEXITCODE -ne 0) { Stop-Export 1 'HEAD is not on a git tag' }
if ("$tag" -notmatch '^v?\d+\.\d+\.\d+$') { Stop-Export 1 "tag is not a version: $tag" }
git -C $directory ls-files --error-unmatch -- $file 2>$null | Out-Null
if ($LASTEXITCODE -ne 0) { Stop-Export 1 "input header is not tracked by git: $InputHeader" }
git -C $directory diff --quiet HEAD -- $file
if ($LASTEXITCODE -ne 0) { Stop-Export 1 "input header differs from tag ${tag}: $InputHeader" }

$encoding = New-Object System.Text.UTF8Encoding($false)
$text = [System.IO.File]::ReadAllText($inputPath, $encoding)
$text = $text.Replace("`r`n", "`n")
$edge = '(?<![A-Za-z0-9])'
$text = $text -creplace "${edge}KT_", "${upper}_"
$text = $text -creplace "${edge}kt_", "${lower}_"
$text = $text -creplace "${edge}kt(?![A-Za-z0-9_])", $lower
$text = $text.Replace('kiotty-test', "$lower-test").Replace('kiotty_test.hpp', "${lower}_test.hpp")

if (($lower -cne 'kt') -and ($text -cmatch "${edge}(KT_|kt_|kt(?![A-Za-z0-9_]))")) {
    Stop-Export 1 'some kt names were left unreplaced'
}
if (($lower -cne 'kiotty') -and ($text -cmatch 'kiotty-test|kiotty_test\.hpp')) {
    Stop-Export 1 'some kiotty-test names were left unreplaced'
}
[System.IO.File]::WriteAllText($outputPath, $text, $encoding)
Write-Output "$outputPath ($tag, prefix ${upper}_)"
