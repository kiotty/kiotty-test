param(
    [ValidateSet('mingw', 'msvc', 'android-arm64', 'android-armv7', 'android-gradle', 'system-android', 'export', 'viewer', 'viewer-android', 'all')]
    [string]$Toolchain = 'all',
    [switch]$NoRun,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$SdkRoot = if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { Join-Path $env:LOCALAPPDATA 'Android\Sdk' }
$CMakeBin = Join-Path $SdkRoot 'cmake\3.22.1\bin'
$NdkRoot = if ($env:ANDROID_NDK_ROOT) { $env:ANDROID_NDK_ROOT } else { Join-Path $SdkRoot 'ndk\28.2.13676358' }
$MingwBin = if ($env:MINGW_BIN) { $env:MINGW_BIN } else { 'C:\msys64\mingw64\bin' }
$Adb = Join-Path $SdkRoot 'platform-tools\adb.exe'
$DeviceRoot = '/data/local/tmp/kiotty_test'
$StudioJava = Get-ChildItem (Join-Path $env:ProgramFiles 'Android') -Directory -Filter 'Android Studio*' -ErrorAction SilentlyContinue |
    ForEach-Object { Join-Path $_.FullName 'jbr' } |
    Where-Object { Test-Path (Join-Path $_ 'lib\jvm.cfg') } |
    Select-Object -First 1

function Assert-Path([string]$Path, [string]$What) {
    if (-not (Test-Path $Path)) { throw "$What not found: $Path" }
}

function Invoke-Native([string]$Description, [scriptblock]$Command) {
    & $Command
    if ($LASTEXITCODE -ne 0) { throw "$Description failed with exit code $LASTEXITCODE" }
}

function Get-BuildDirectory([string]$Name) {
    $directory = Join-Path $Root "build\$Name"
    if ($Clean -and (Test-Path $directory)) { Remove-Item -Recurse -Force $directory }
    return $directory
}

function Get-CheckNames([string]$BuildDirectory) {
    $listing = & (Join-Path $CMakeBin 'ctest.exe') --test-dir $BuildDirectory -N
    $names = @($listing | Select-String -Pattern 'Test\s+#\d+:\s+(\S+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
    return @($names | Where-Object { -not $_.StartsWith('compile_') -and -not $_.StartsWith('ST-') })
}

function Build-Mingw {
    Assert-Path (Join-Path $MingwBin 'g++.exe') 'MinGW g++'
    $directory = Get-BuildDirectory 'mingw'
    $saved = $env:PATH
    $env:PATH = "$MingwBin;$CMakeBin;$env:PATH"
    try {
        Invoke-Native 'mingw configure' { cmake -S $Root -B $directory -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release }
        Invoke-Native 'mingw build' { cmake --build $directory }
        if (-not $NoRun) { Invoke-Native 'mingw checks' { ctest --test-dir $directory --output-on-failure } }
    } finally {
        $env:PATH = $saved
    }
}

function Find-VcVars {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    Assert-Path $vswhere 'vswhere'
    $installation = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $vcvars = Join-Path $installation 'VC\Auxiliary\Build\vcvars64.bat'
    Assert-Path $vcvars 'vcvars64.bat'
    return $vcvars
}

function Build-Msvc {
    $vcvars = Find-VcVars
    $directory = Get-BuildDirectory 'msvc'
    $installer = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer'
    $steps = @(
        "set `"PATH=$installer;%PATH%`"",
        "call `"$vcvars`" >nul",
        "where cl >nul",
        "set `"PATH=$CMakeBin;%PATH%`"",
        "cmake -S `"$Root`" -B `"$directory`" -G Ninja -DCMAKE_CXX_COMPILER=cl -DCMAKE_BUILD_TYPE=Release",
        "cmake --build `"$directory`""
    )
    if (-not $NoRun) { $steps += "ctest --test-dir `"$directory`" --output-on-failure" }
    New-Item -ItemType Directory -Force $directory | Out-Null
    $batch = Join-Path $directory 'build_msvc.bat'
    $lines = @('@echo off') + ($steps | ForEach-Object { "$_ || exit /b 1" })
    Set-Content -Path $batch -Value $lines -Encoding ASCII
    Invoke-Native 'msvc build' { cmd /c $batch }
}

function Find-AsanRuntime([string]$Architecture) {
    $pattern = Join-Path $NdkRoot "toolchains\llvm\prebuilt\windows-x86_64\lib\clang\*\lib\linux\libclang_rt.asan-$Architecture-android.so"
    $runtime = Get-ChildItem $pattern | Select-Object -First 1
    if ($null -eq $runtime) { throw "ASan runtime not found: $pattern" }
    return $runtime.FullName
}

function Build-Android([string]$Name, [string]$Abi, [string]$Architecture) {
    Assert-Path $NdkRoot 'Android NDK'
    $directory = Get-BuildDirectory $Name
    $saved = $env:PATH
    $env:PATH = "$CMakeBin;$env:PATH"
    try {
        $toolchainFile = Join-Path $NdkRoot 'build\cmake\android.toolchain.cmake'
        Invoke-Native "$Name configure" { cmake -S $Root -B $directory -G Ninja "-DCMAKE_TOOLCHAIN_FILE=$toolchainFile" "-DANDROID_ABI=$Abi" -DANDROID_PLATFORM=android-26 -DCMAKE_BUILD_TYPE=Release }
        Invoke-Native "$Name build" { cmake --build $directory }
        if ($NoRun) { return }
        Invoke-Native "$Name compile checks" { ctest --test-dir $directory -R '^compile_' --output-on-failure }
        Assert-Path $Adb 'adb'
        $target = "$DeviceRoot/$Name"
        Invoke-Native 'adb prepare' { & $Adb shell "rm -rf $target && mkdir -p $target" }
        Invoke-Native 'adb push runtime' { & $Adb push (Find-AsanRuntime $Architecture) "$target/" | Out-Null }
        $failed = @()
        foreach ($check in (Get-CheckNames $directory)) {
            Invoke-Native "adb push $check" { & $Adb push (Join-Path $directory "tests\unit\$check") "$target/" | Out-Null }
            & $Adb shell "cd $target && chmod 755 $check && LD_LIBRARY_PATH=. ./$check"
            if ($LASTEXITCODE -ne 0) { $failed += $check }
        }
        if ($failed.Count -gt 0) { throw "$Name checks failed: $($failed -join ', ')" }
    } finally {
        $env:PATH = $saved
    }
}

function Find-JniInclude {
    if ($env:KIOTTY_JNI_INCLUDE) { return $env:KIOTTY_JNI_INCLUDE }
    $candidates = @(Get-ChildItem (Join-Path $env:ProgramFiles 'Microsoft\jdk-*\include\jni.h') -ErrorAction SilentlyContinue)
    $candidates += @(Get-ChildItem (Join-Path $env:ProgramFiles 'Java\*\include\jni.h') -ErrorAction SilentlyContinue)
    if ($candidates.Count -eq 0) { throw 'No JDK include directory with jni.h found. Set KIOTTY_JNI_INCLUDE.' }
    return $candidates[0].DirectoryName
}

function Build-AndroidGradle {
    Assert-Path (Join-Path $MingwBin 'g++.exe') 'MinGW g++'
    $javaHome = if ($env:KIOTTY_GRADLE_JAVA_HOME) { $env:KIOTTY_GRADLE_JAVA_HOME } else { $StudioJava }
    Assert-Path (Join-Path $javaHome 'bin\java.exe') 'Java for Gradle'
    $hostDirectory = Join-Path $Root 'build\android-host'
    $hostBuild = Get-BuildDirectory 'android-host-build'
    $jniInclude = (Find-JniInclude) -replace '\\', '/'
    $savedPath = $env:PATH
    $savedJava = $env:JAVA_HOME
    $savedAndroid = $env:ANDROID_HOME
    $env:PATH = "$MingwBin;$CMakeBin;$env:PATH"
    $env:JAVA_HOME = $javaHome
    $env:ANDROID_HOME = $SdkRoot
    try {
        Invoke-Native 'host JNI configure' { cmake -S (Join-Path $Root 'android\check\src\main\cpp') -B $hostBuild -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release "-DKIOTTY_JNI_INCLUDE_DIRECTORY=$jniInclude" "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=$hostDirectory" "-DCMAKE_LIBRARY_OUTPUT_DIRECTORY=$hostDirectory" }
        Invoke-Native 'host JNI build' { cmake --build $hostBuild }
        $tasks = @(':check:testDebugUnitTest')
        if (-not $NoRun) { $tasks += ':check:connectedDebugAndroidTest' }
        Push-Location (Join-Path $Root 'android')
        try {
            Invoke-Native 'gradle' { & .\gradlew.bat --offline "-Pkiotty.hostLibraryDirectory=$hostDirectory" @tasks }
        } finally {
            Pop-Location
        }
        foreach ($report in Get-ChildItem (Join-Path $Root 'android\check\build') -Recurse -Filter 'TEST-*.xml') {
            $suite = ([xml](Get-Content -Encoding UTF8 $report.FullName)).testsuite
            Write-Host "$($suite.name): tests=$($suite.tests) failures=$($suite.failures) errors=$($suite.errors) ($($report.Directory.Name))"
        }
    } finally {
        $env:PATH = $savedPath
        $env:JAVA_HOME = $savedJava
        $env:ANDROID_HOME = $savedAndroid
    }
}

# System tests of the Android forms (ST-22, 23, 24, 30): the :sample module is built like a user's module and its
# JUnit results are judged by tests/system/android/judge.ps1. Two of its seven TESTs fail on purpose, so Gradle's
# own exit code is not used. Without a device only the local JVM part runs.
function Build-SystemAndroid {
    Assert-Path (Join-Path $MingwBin 'g++.exe') 'MinGW g++'
    $javaHome = if ($env:KIOTTY_GRADLE_JAVA_HOME) { $env:KIOTTY_GRADLE_JAVA_HOME } else { $StudioJava }
    Assert-Path (Join-Path $javaHome 'bin\java.exe') 'Java for Gradle'
    $hostDirectory = Join-Path $Root 'build\android-host'
    $hostBuild = Get-BuildDirectory 'android-sample-host-build'
    $jniInclude = (Find-JniInclude) -replace '\\', '/'
    $hasDevice = (Test-Path $Adb) -and (@(& $Adb devices | Select-String -Pattern '\tdevice$').Count -gt 0)
    $savedPath = $env:PATH
    $savedJava = $env:JAVA_HOME
    $savedAndroid = $env:ANDROID_HOME
    $env:PATH = "$MingwBin;$CMakeBin;$env:PATH"
    $env:JAVA_HOME = $javaHome
    $env:ANDROID_HOME = $SdkRoot
    try {
        Invoke-Native 'sample host JNI configure' { cmake -S (Join-Path $Root 'android\sample\src\main\cpp') -B $hostBuild -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release "-DKIOTTY_JNI_INCLUDE_DIRECTORY=$jniInclude" "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=$hostDirectory" "-DCMAKE_LIBRARY_OUTPUT_DIRECTORY=$hostDirectory" }
        Invoke-Native 'sample host JNI build' { cmake --build $hostBuild }
        if ($NoRun) { return }
        $results = Join-Path $Root 'android\sample\build'
        foreach ($directory in @('test-results', 'outputs\androidTest-results')) {
            $path = Join-Path $results $directory
            if (Test-Path $path) { Remove-Item -Recurse -Force $path }
        }
        $tasks = @(':sample:testDebugUnitTest')
        if ($hasDevice) { $tasks += ':sample:connectedDebugAndroidTest' }
        Push-Location (Join-Path $Root 'android')
        try {
            & .\gradlew.bat --offline --continue "-Pkiotty.hostLibraryDirectory=$hostDirectory" @tasks
        } finally {
            Pop-Location
        }
        $judge = Join-Path $Root 'tests\system\android\judge.ps1'
        if ($hasDevice) {
            Invoke-Native 'android system checks' { powershell -NoProfile -ExecutionPolicy Bypass -File $judge -Root $Root -WithDevice }
        } else {
            Invoke-Native 'android system checks' { powershell -NoProfile -ExecutionPolicy Bypass -File $judge -Root $Root }
        }
    } finally {
        $env:PATH = $savedPath
        $env:JAVA_HOME = $savedJava
        $env:ANDROID_HOME = $savedAndroid
    }
}

function Build-Export {
    $workDirectory = Get-BuildDirectory 'export-check'
    Invoke-Native 'export check' { powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tests\unit\export_check.ps1') -Root $Root -WorkDirectory $workDirectory -MingwBin $MingwBin }
}

function Get-ProductVersion {
    $line = Get-Content -Encoding UTF8 (Join-Path $Root 'README.md') | Where-Object { $_ -match '^\d+\.\d+\.\d+$' } | Select-Object -First 1
    if (-not $line) { throw 'No version line (x.y.z) in README.md' }
    return $line
}

function Write-VersionConfig {
    $directory = Join-Path $Root 'build\viewer'
    New-Item -ItemType Directory -Force $directory | Out-Null
    $path = Join-Path $directory 'version.json'
    Set-Content -Path $path -Value ('{"version":"' + (Get-ProductVersion) + '"}') -Encoding ASCII
    return $path
}

function Invoke-InViewer([scriptblock]$Command) {
    Push-Location (Join-Path $Root 'app\viewer')
    try { & $Command } finally { Pop-Location }
}

# Fixture test files (DSN-67): each fixture program writes <name>.ktf, its stdout report and its --list output.
function New-ViewerFixtures {
    Assert-Path (Join-Path $MingwBin 'g++.exe') 'MinGW g++'
    $directory = Join-Path $Root 'build\viewer\fixtures'
    New-Item -ItemType Directory -Force $directory | Out-Null
    $env:PATH = "$MingwBin;$env:PATH"
    $expected = @{ passed = 0; failed = 1; running = 3; suites = 0; kept = 1; filters = 1; cases = 1 }
    $extra = @{ kept = '--keep-values' }
    foreach ($name in $expected.Keys) {
        $program = Join-Path $directory "$name.exe"
        $source = Join-Path $Root "app\viewer\fixtures\$name.cpp"
        Invoke-Native "fixture $name build" { g++ -std=c++17 -O2 -Wall -Wextra -Werror -I (Join-Path $Root 'include') $source -o $program }
        $output = Join-Path $directory $name
        Invoke-Native "fixture $name list" { cmd /c "`"$program`" --list > `"$output.list.txt`"" }
        Remove-Item -Force -ErrorAction SilentlyContinue "$output.ktf"
        cmd /c "`"$program`" --output `"$output.ktf`" $($extra[$name]) > `"$output.report.txt`""
        if ($LASTEXITCODE -ne $expected[$name]) { throw "fixture $name ended with $LASTEXITCODE" }
    }
    $env:KIOTTY_VIEWER_FIXTURES = $directory
}

# Viewer for Windows (DSN-65, 67): frontend tests, backend tests, release exe and NSIS installer.
function Build-Viewer {
    $config = Write-VersionConfig
    Invoke-InViewer {
        Invoke-Native 'viewer npm install' { npm install --no-audit --no-fund }
        if (-not $NoRun) { Invoke-Native 'viewer node tests' { npm test } }
        if (-not $NoRun) { New-ViewerFixtures }
        Push-Location 'src-tauri'
        try {
            if (-not $NoRun) { Invoke-Native 'viewer cargo tests' { cargo test } }
        } finally {
            Pop-Location
        }
        Invoke-Native 'viewer windows build' { npx tauri build --ci --config $config }
    }
    Write-Host "viewer: $(Join-Path $Root 'app\viewer\src-tauri\target\release\kiotty-test-viewer.exe')"
}

# Viewer for Android (DSN-66): arm64 and armv7 debug APK, installed and started when a device is connected.
function Build-ViewerAndroid {
    $javaHome = if ($env:KIOTTY_GRADLE_JAVA_HOME) { $env:KIOTTY_GRADLE_JAVA_HOME } else { $StudioJava }
    Assert-Path (Join-Path $javaHome 'lib\jvm.cfg') 'Java for Gradle'
    Assert-Path $NdkRoot 'Android NDK'
    $config = Write-VersionConfig
    $saved = @($env:JAVA_HOME, $env:ANDROID_HOME, $env:NDK_HOME)
    $env:JAVA_HOME = $javaHome
    $env:ANDROID_HOME = $SdkRoot
    $env:NDK_HOME = $NdkRoot
    try {
        Invoke-InViewer {
            Invoke-Native 'viewer npm install' { npm install --no-audit --no-fund }
            Invoke-Native 'viewer android build' { npx tauri android build --apk --target aarch64 --target armv7 --debug --ci --config $config }
        }
    } finally {
        $env:JAVA_HOME, $env:ANDROID_HOME, $env:NDK_HOME = $saved
    }
    $apk = Join-Path $Root 'app\viewer\src-tauri\gen\android\app\build\outputs\apk\universal\debug\app-universal-debug.apk'
    Write-Host "viewer apk: $apk"
    $hasDevice = (Test-Path $Adb) -and (@(& $Adb devices | Select-String -Pattern '\tdevice$').Count -gt 0)
    if ($NoRun -or -not $hasDevice) { return }
    Invoke-Native 'viewer install' { & $Adb install -r $apk }
    Invoke-Native 'viewer start' { & $Adb shell monkey -p dev.kiotty.viewer -c android.intent.category.LAUNCHER 1 }
}

Assert-Path (Join-Path $CMakeBin 'cmake.exe') 'CMake'
Assert-Path (Join-Path $CMakeBin 'ninja.exe') 'Ninja'

$selected = if ($Toolchain -eq 'all') { @('mingw', 'msvc', 'android-arm64', 'android-armv7', 'android-gradle', 'system-android', 'export', 'viewer') } else { @($Toolchain) }
foreach ($name in $selected) {
    Write-Host "=== $name"
    switch ($name) {
        'mingw' { Build-Mingw }
        'msvc' { Build-Msvc }
        'android-arm64' { Build-Android 'android-arm64' 'arm64-v8a' 'aarch64' }
        'android-armv7' { Build-Android 'android-armv7' 'armeabi-v7a' 'arm' }
        'android-gradle' { Build-AndroidGradle }
        'system-android' { Build-SystemAndroid }
        'export' { Build-Export }
        'viewer' { Build-Viewer }
        'viewer-android' { Build-ViewerAndroid }
    }
}
Write-Host "=== done: $($selected -join ', ')"
