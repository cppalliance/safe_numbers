#!/bin/sh
# Builds and runs the L04-F2-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F2-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# 1. Why is the call not a constant expression? The compiler must name the unreachable marker.
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/ce" -DSN_CONSTANT_SIDE > "$out/ce.log" 2>&1; then
    echo "constexpr auto r {shl<overflow_policy::widen>(u8{1}, u8{7})}; builds: the call completes in constant evaluation"
else
    if grep -q "BOOST_SAFE_NUMBERS_UNREACHABLE" "$out/ce.log" && grep -q "__builtin_unreachable" "$out/ce.log"; then
        echo "compiler diagnostic for constexpr auto r {shl<overflow_policy::widen>(u8{1}, u8{7})};"
        grep -E "error|BOOST_SAFE_NUMBERS_UNREACHABLE" "$out/ce.log" | head -4
    else
        echo "SETUP: the constant-side build failed for another reason"
        head -20 "$out/ce.log"
        exit 2
    fi
fi

# 2. Probes: which calls complete in constant evaluation
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"
rc=$?
[ "$rc" -eq 2 ] && exit 2

# 3. UBSan configs only: the same call with runtime operands (the sanitizer aborts at the marker)
case "$cfg" in
gcc-ubsan | clang-ubsan | clang-fuzz)
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/rt" -DSN_RUNTIME_SIDE || exit 2
    "$out/rt"
    rt=$?
    if [ "$rt" -ne 0 ]; then
        echo "VIOLATION: shl<overflow_policy::widen>(u8{1}, u8{7}) with runtime operands: sanitizer report above, exit status $rt"
        rc=1
    fi
    ;;
esac
exit "$rc"
