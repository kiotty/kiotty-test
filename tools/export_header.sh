#!/usr/bin/env sh
set -eu

fail() {
    echo "error: $2" >&2
    exit "$1"
}

[ $# -ge 2 ] && [ $# -le 3 ] || fail 2 "usage: export_header.sh <prefix> <output> [input]"
raw_prefix=$1
output=$2
input=${3:-$(dirname "$0")/../include/kiotty_test.hpp}

name=$(printf '%s' "$raw_prefix" | sed -E 's/_+$//')
printf '%s' "$name" | grep -Eq '^[A-Za-z][A-Za-z0-9]*$' || fail 2 "prefix must start with a letter and contain only letters and digits: $raw_prefix"
lower=$(printf '%s' "$name" | tr '[:upper:]' '[:lower:]')
upper=$(printf '%s' "$name" | tr '[:lower:]' '[:upper:]')

[ -f "$input" ] || fail 2 "input header not found: $input"
directory=$(cd "$(dirname "$input")" && pwd)
file=$(basename "$input")

tag=$(git -C "$directory" describe --exact-match --tags HEAD 2>/dev/null) || fail 1 "HEAD is not on a git tag"
printf '%s' "$tag" | grep -Eq '^v?[0-9]+\.[0-9]+\.[0-9]+$' || fail 1 "tag is not a version: $tag"
git -C "$directory" ls-files --error-unmatch -- "$file" >/dev/null 2>&1 || fail 1 "input header is not tracked by git: $input"
git -C "$directory" diff --quiet HEAD -- "$file" || fail 1 "input header differs from tag $tag: $input"

edge='(^|[^A-Za-z0-9])'
temporary="$output.tmp.$$"
sed -E \
    -e "s/${edge}KT_/\1${upper}_/g" -e "s/${edge}KT_/\1${upper}_/g" \
    -e "s/${edge}kt_/\1${lower}_/g" -e "s/${edge}kt_/\1${lower}_/g" \
    -e "s/${edge}kt([^A-Za-z0-9_]|\$)/\1${lower}\2/g" -e "s/${edge}kt([^A-Za-z0-9_]|\$)/\1${lower}\2/g" \
    -e "s/kiotty-test/${lower}-test/g" -e "s/kiotty_test\.hpp/${lower}_test.hpp/g" \
    "$input" | tr -d '\r' > "$temporary"

if [ "$lower" != "kt" ] && grep -Eq "${edge}(KT_|kt_|kt([^A-Za-z0-9_]|\$))" "$temporary"; then
    rm -f "$temporary"
    fail 1 "some kt names were left unreplaced"
fi
if [ "$lower" != "kiotty" ] && grep -Eq 'kiotty-test|kiotty_test\.hpp' "$temporary"; then
    rm -f "$temporary"
    fail 1 "some kiotty-test names were left unreplaced"
fi
mv "$temporary" "$output"
echo "$output ($tag, prefix ${upper}_)"
