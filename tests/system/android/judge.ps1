# Judges the JUnit results of the Android sample module (:sample) from outside: ST-22, 23, 24, 30.
# Reads only the JUnit XML that Gradle writes, and the module's sources for ST-30.
param(
    [Parameter(Mandatory)] [string]$Root,
    [switch]$WithDevice
)

$ErrorActionPreference = 'Stop'
$script:failures = @()

function Test-Expect([bool]$Condition, [string]$Message) {
    if ($Condition) { Write-Host "  ok   $Message" } else { Write-Host "  FAIL $Message"; $script:failures += $Message }
}

function Read-Cases([string]$Directory) {
    $reports = @(Get-ChildItem $Directory -Recurse -Filter 'TEST-*.xml' -ErrorAction SilentlyContinue)
    $cases = @()
    foreach ($report in $reports) {
        $xml = [xml](Get-Content -Encoding UTF8 $report.FullName)
        foreach ($case in $xml.SelectNodes('//testcase')) {
            if ($case.classname -ne 'dev.kiotty.sample.SampleNativeTests') { continue }
            $failure = $case.SelectSingleNode('failure')
            $cases += [pscustomobject]@{
                Name = $case.name
                Failed = $null -ne $failure
                Text = if ($failure) { $failure.InnerText } else { '' }
            }
        }
    }
    return ,$cases
}

# The message and the first stack line without directories and indentation: the device's result reporter
# strips leading spaces of each line, the local JVM's does not.
function Get-Message([string]$Text) {
    $lines = @($Text -split "`r?`n" | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne '' })
    $first = $lines[0..([Math]::Min(4, $lines.Count) - 1)] -join "`n"
    return $first -replace ' at [^\n]*[\\/]', ' at '
}

$source = Join-Path $Root 'tests\system\android\sample_tests.cpp'
$criteriaLine = (Select-String -Path $source -Pattern '"합이 4다."' -Encoding UTF8).LineNumber
$expectedNames = @(
    'ST_ANDROID_01 첫 TEST가 성공한다.', 'ST_ANDROID_02 둘째 TEST가 성공한다.', 'ST_ANDROID_03 STEP 2에서 실패한다.',
    'ST_ANDROID_04 범위 안에 있다.', 'ST_ANDROID_05 환경을 넘긴다.', 'ST_ANDROID_06 환경을 받아 쓴다.', 'ST_ANDROID_07 거짓에서 실패한다.')

function Test-Results([string]$Label, $Cases) {
    Write-Host "$Label"
    Test-Expect ($Cases.Count -eq 7) "$Label has 7 JUnit tests (found $($Cases.Count))"
    $names = @($Cases | ForEach-Object Name | Sort-Object)
    Test-Expect ((Compare-Object $names ($expectedNames | Sort-Object)).Count -eq 0) "$Label test names are the TEST IDs with summaries"
    $failed = @($Cases | Where-Object Failed | ForEach-Object { ($_.Name -split ' ')[0] } | Sort-Object)
    Test-Expect (($failed -join ',') -eq 'ST_ANDROID_03,ST_ANDROID_07') "$Label failures are ST_ANDROID_03 and ST_ANDROID_07 (found $($failed -join ','))"
    $step = $Cases | Where-Object { $_.Name -like 'ST_ANDROID_03 *' }
    if ($step) {
        Test-Expect ($step.Text.Contains('STEP 2 "계산한다."')) "$Label failure shows the STEP number and description"
        Test-Expect ($step.Text.Contains('CRITERIA 1 IS_EQUAL "합이 4다."')) "$Label failure shows the CRITERIA description"
        Test-Expect ($step.Text.Contains('expected=4 actual=3')) "$Label failure shows expected 4 and actual 3"
        Test-Expect ($step.Text -match "at kiotty\.ST_ANDROID_03\(sample_tests\.cpp:$criteriaLine\)") "$Label stack trace has sample_tests.cpp:$criteriaLine"
    }
}

$unitDirectory = Join-Path $Root 'android\sample\build\test-results\testDebugUnitTest'
$unit = Read-Cases $unitDirectory
Test-Results 'ST-24 local JVM (testDebugUnitTest)' $unit

if ($WithDevice) {
    $deviceDirectory = Join-Path $Root 'android\sample\build\outputs\androidTest-results\connected'
    $device = Read-Cases $deviceDirectory
    Test-Results 'ST-22/23 device (connectedDebugAndroidTest)' $device
    Write-Host 'ST-24 local JVM equals device'
    $unitView = @($unit | Sort-Object Name | ForEach-Object { "$($_.Name)|$($_.Failed)|$(Get-Message $_.Text)" })
    $deviceView = @($device | Sort-Object Name | ForEach-Object { "$($_.Name)|$($_.Failed)|$(Get-Message $_.Text)" })
    Test-Expect ((Compare-Object $unitView $deviceView).Count -eq 0) 'same tests, results and failure messages on the local JVM and the device'
} else {
    Write-Host 'ST-22/23 device: SKIPPED (no device)'
}

Write-Host 'ST-30 four pieces only'
$userFiles = @(Get-ChildItem (Join-Path $Root 'android\sample\src') -Recurse -File) + @(Get-Item $source)
$glue = @($userFiles | Select-String -Pattern 'JNIEXPORT|JNIEnv|external fun|loadLibrary|RegisterNatives' -Encoding UTF8)
Test-Expect ($glue.Count -eq 0) "no JNI or library loading code in the sample module ($($glue.Count) found)"
$define = @(Select-String -Path $source -Pattern '^#define KT_ENABLE_JNI' -Encoding UTF8)
Test-Expect ($define.Count -eq 1) 'one KT_ENABLE_JNI'
$classes = @($userFiles | Where-Object Extension -eq '.kt' | Select-String -Pattern '^class ' -Encoding UTF8)
Test-Expect (@($classes | Where-Object { $_.Line -ne 'class SampleNativeTests' }).Count -eq 0) 'the Kotlin side is the empty class SampleNativeTests'

if ($script:failures.Count -gt 0) { Write-Host "android system checks: $($script:failures.Count) failed"; exit 1 }
Write-Host 'android system checks: all passed'
