#!/usr/bin/env bash
# Pushes the unit check programs of one Android build directory to the connected device and runs them
# with the NDK ASan runtime next to them, like the build skill does on a real device.
set -euo pipefail

build_directory=$1
architecture=$2
target=/data/local/tmp/kiotty_test/$architecture
runtime=$(ls "$ANDROID_NDK_ROOT"/toolchains/llvm/prebuilt/linux-x86_64/lib/clang/*/lib/linux/libclang_rt.asan-"$architecture"-android.so | head -n 1)

adb wait-for-device
adb shell "rm -rf $target && mkdir -p $target"
adb push "$runtime" "$target/" > /dev/null

checks=$(ctest --test-dir "$build_directory" -N | sed -n 's/.*Test *#[0-9]*: *\([^ ]*\).*/\1/p' | grep -v -e '^compile_' -e '^ST-')
failed=()
for check in $checks; do
  adb push "$build_directory/tests/unit/$check" "$target/" > /dev/null
  output=$(adb shell "cd $target && chmod 755 $check && LD_LIBRARY_PATH=. ./$check; echo exit=\$?" | tr -d '')
  echo "$output"
  if ! grep -q '^exit=0$' <<< "$output"; then
    failed+=("$check")
  fi
done
if [ ${#failed[@]} -gt 0 ]; then
  echo "failed: ${failed[*]}"
  exit 1
fi
echo "all $(echo "$checks" | wc -w) checks passed"
