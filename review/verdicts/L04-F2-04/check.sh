#!/bin/sh
# Validator driver for min.cpp. Run from the repo root: check.sh <config>
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L04-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
cxx=review/harness/bin/sn-cxx

echo "== $cfg"

# Controls: sub, div and mod with widen must be rejected by a static assertion
for op in sub div mod; do
    if "$cxx" "$cfg" "$dir/min.cpp" -o "$out/ctl" -DMIN_CONTROL=$op > "$out/ctl.log" 2>&1; then
        echo "control $op<widen>: BUILDS"
    else
        echo "control $op<widen>: rejected: $(grep -m 1 -o 'Policy is not supported for [a-z]*' "$out/ctl.log")"
    fi
done

# Main mode: building is the violation
if "$cxx" "$cfg" "$dir/min.cpp" -o "$out/main" > "$out/main.log" 2>&1; then
    "$out/main"
    echo "main mode: built, exit $?"
else
    echo "main mode: rejected"
    grep -m 3 -E "error" "$out/main.log"
fi

# Constant evaluation with count == width
if "$cxx" "$cfg" "$dir/min.cpp" -o "$out/ce" -DMIN_CONSTEXPR > "$out/ce.log" 2>&1; then
    echo "constexpr mode: BUILDS"
else
    echo "constexpr mode: rejected:"
    grep -E "error|note" "$out/ce.log" | grep -E "unreachable|UNREACHABLE|constant|2408" | head -5
fi

# Runtime operands with count == width, sanitizer configs only
case "$cfg" in
gcc-ubsan | clang-ubsan | clang-fuzz)
    "$cxx" "$cfg" "$dir/min.cpp" -o "$out/rt" -DMIN_RUNTIME > "$out/rt.log" 2>&1 || { echo "runtime mode: build failed"; head -5 "$out/rt.log"; exit 2; }
    "$out/rt" 2>&1
    echo "runtime mode: exit $?"
    ;;
esac
