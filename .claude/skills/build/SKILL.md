---
name: build
description: Build kiotty-test and run its self check programs (tests/) with MinGW, MSVC and the Android NDK (arm64, armv7 on a connected device), and build the GUI viewer (app/viewer) for Windows and Android. Use whenever code in include/, tests/ or app/viewer changes, or when asked to build or test this repository.
---

# Build kiotty-test

Run from the repository root in PowerShell:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .claude\skills\build\build.ps1 -Toolchain all
```

- `-Toolchain mingw|msvc|android-arm64|android-armv7|android-gradle|system-android|export|viewer|viewer-android|all` (default `all`; `all` includes `viewer` but not `viewer-android`)
- `mingw` and `msvc` run every CTest entry: unit checks (`tests/unit`) and system cases (`tests/system`, names `ST-xx-...`). Android device runs push only the unit check programs.
- `export` runs `tests/unit/export_check.ps1`: both `tools/export_header` scripts in temporary git repositories (failure cases, byte equality of six outputs) and links an exported `ACME_` header with the original using MinGW.
- `android-gradle` builds the host JNI DLL of `android/check` with MinGW into `build/android-host`, then runs Gradle `:check:testDebugUnitTest` (local JVM, host DLL) and `:check:connectedDebugAndroidTest` (device). `-NoRun` skips the device part. It prints one line per JUnit result file.
- `system-android` builds the host DLL of `android/sample` into `build/android-host`, runs Gradle `:sample:testDebugUnitTest` and, when `adb devices` lists a device, `:sample:connectedDebugAndroidTest` with `--continue` (two of the seven sample TESTs fail on purpose), then judges the JUnit XML with `tests/system/android/judge.ps1` (ST-22, 23, 24, 30). Without a device it prints `SKIPPED (no device)` for ST-22/23.
- `viewer` (in `app/viewer`): `npm install`, `npm test` (node --test on `tests/*.test.ts`), the fixture programs in `app/viewer/fixtures/*.cpp` built with MinGW and run into `build/viewer/fixtures/` (`<name>.ktf`, `.report.txt`, `.list.txt`; `KIOTTY_VIEWER_FIXTURES` points there), `cargo test` in `src-tauri`, then `tauri build` → `src-tauri/target/release/kiotty-test-viewer.exe` and the NSIS installer under `bundle/nsis/`. The product version comes from the `x.y.z` line of the top `README.md` (PRULE-006) via `--config build/viewer/version.json`; the manifests keep `0.0.0`.
- `viewer-android`: debug APK for arm64-v8a and armeabi-v7a (`src-tauri/gen/android/.../app-universal-debug.apk`) with `JAVA_HOME`, `ANDROID_HOME`, `NDK_HOME` set; installs and starts it when `adb devices` lists a device. `-NoRun` skips the device.
- `-NoRun` builds only. `-Clean` deletes `build/<toolchain>` first.
- Output goes to `build/<toolchain>/`. Each check program prints `<name>: N passed, M failed` and exits non-zero on failure.

## Tools the script uses

| Tool | Location | Override |
|:--|:--|:--|
| CMake 3.22.1, Ninja, CTest | `%LOCALAPPDATA%\Android\Sdk\cmake\3.22.1\bin` | `ANDROID_SDK_ROOT` |
| MinGW g++ 12 | `C:\msys64\mingw64\bin` | `MINGW_BIN` |
| MSVC | latest Visual Studio (including prerelease) found by `vswhere` | - |
| Android NDK 28.2.13676358 | `<sdk>\ndk\28.2.13676358` | `ANDROID_NDK_ROOT` |
| adb | `<sdk>\platform-tools\adb.exe` | - |
| Java for Gradle | `%ProgramFiles%\Android\Android Studio\jbr` | `KIOTTY_GRADLE_JAVA_HOME` |
| JNI headers for the host DLL | first `%ProgramFiles%\Microsoft\jdk-*\include` (Android Studio's jbr has no headers) | `KIOTTY_JNI_INCLUDE` |
| Gradle | `android/gradlew.bat` (8.14, run with `--offline`) | - |
| Rust (rustup, msvc host + 4 Android targets), Node 26 / npm | PATH | - |

CMake and Ninja are not on PATH on this PC. Do not call `cmake` directly; use the script, or prepend the CMake directory to PATH.

## Build settings (tests/CMakeLists.txt, shared by every check directory)

- Release (`-O2`/`/O2`) with section garbage collection: `-ffunction-sections -fdata-sections -Wl,--gc-sections`, MSVC `/OPT:REF /OPT:ICF`. Metadata collection must survive this.
- RULE-023 flags. MSVC `/W4 /WX /GR- /EHs-c-`.
- Sanitizers: MSVC ASan, Android ASan + UBSan (the script pushes the ASan runtime next to the program and runs it with `LD_LIBRARY_PATH=.`). MinGW has no sanitizer runtime, so MinGW builds run without sanitizers.
- Android programs run under `/data/local/tmp/kiotty_test/<toolchain>/`. A device must be connected (`adb devices`).

## Not covered here

- Linux (GCC, clang) and macOS (clang) have no build environment on this PC. GitHub Actions (`.github/workflows/checks.yml`) builds and runs the same CTest entries there.

## Adding a check program

Add `kiotty_add_check(<name> SOURCES <sources>)` to `tests/unit/CMakeLists.txt`. Use `tests/unit/check.hpp` for assertions, not kiotty-test itself.

## Adding a system case

Write `tests/system/cases/<name>.cmake` (variables are described at the top of `tests/system/run_case.cmake`) and register it with `kiotty_add_system_case(<name> <sample>)` in `tests/system/CMakeLists.txt`. Samples use only the public header; judge only exit code, stdout, stderr and the test file read by `event_dump`.
