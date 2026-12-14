#!/bin/sh
# Validator driver for L04-F3-01/min.cpp. Run from the repo root: min.sh [config...]
# Prints, per config: whether the constexpr initializers build, and the exit status of each case.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L04-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
[ $# -ge 1 ] || set -- gcc-O0 gcc-O2 gcc-ubsan clang-O0 clang-O2 clang-ubsan

for cfg in "$@"; do
    echo "=== $cfg"
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/ctl" -DCE_CONTROL > "$out/ctl.log" 2>&1; then
        echo "CE control gcd(i32{MIN + 1}, i32{6}) == 1: builds"
    else
        echo "CE control gcd(i32{MIN + 1}, i32{6}) == 1: DOES NOT BUILD (setup problem)"
    fi
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/ce" -DCE_GCD > "$out/ce.log" 2>&1; then
        echo "CE gcd(i32{MIN}, i32{6}) == 2: builds"
    else
        echo "CE gcd(i32{MIN}, i32{6}) == 2: DOES NOT BUILD:"
        grep -E "error|note: value|overflow|not a constant" "$out/ce.log" | head -3 | cut -c1-200 | sed 's/^/    /'
    fi
    if ! review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" > "$out/build.log" 2>&1; then
        echo "runtime build failed"; head -5 "$out/build.log"; continue
    fi
    for c in 1 2 3 4 5; do
        "$out/min" $c > "$out/run.log" 2>&1
        rc=$?
        printf 'case %s: rc=%s  %s\n' "$c" "$rc" "$(head -1 "$out/run.log" | cut -c1-230)"
    done
    # Machine code of gcd_min_six (case 5), where otool is available
    if command -v otool > /dev/null 2>&1; then
        echo "code of gcd_min_six():"
        otool -tV "$out/min" | awk '/gcd_min_six/ { p = 1; next } p && /^[_a-zA-Z]/ { exit } p { n++; if (n <= 4) print "    " $0 }'
    fi
done
