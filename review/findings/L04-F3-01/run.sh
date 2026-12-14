#!/bin/sh
# Builds and runs the L04-F3-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# 1. Why is gcd(i32{MIN}, i32{6}) not a constant expression? Show the compiler's reason.
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/ce" -DSN_CONSTANT_SIDE > "$out/ce.log" 2>&1; then
    echo "constexpr auto r {gcd(i32{MIN}, i32{6})}; builds: the call completes in constant evaluation"
else
    echo "compiler diagnostic for constexpr auto r {gcd(i32{MIN}, i32{6})};"
    grep -E "error|overflow|outside the range|not a constant" "$out/ce.log" | head -4
fi

# 2. Probes and child-process runs
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"
