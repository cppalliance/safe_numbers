#!/bin/sh
# Builds and runs the L04-F2-04 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds (shr<overflow_policy::widen> is rejected); 1: contract violated;
# 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# 1. The program uses shr<widen>. It must not build, and if it does not, a static assertion
#    about the policy must be the reason.
if ! review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1; then
    if grep -qi "static assertion" "$out/build.log" && grep -qi "not supported" "$out/build.log"; then
        echo "shr<overflow_policy::widen> is rejected at compile time"
        exit 0
    fi
    echo "SETUP: the build failed for another reason"
    head -20 "$out/build.log"
    exit 2
fi

# 2. Why does a count of at least the width not complete in constant evaluation?
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/ce" -DSN_CONSTANT_SIDE > "$out/ce.log" 2>&1; then
    echo "constexpr auto r {shr<overflow_policy::widen>(u8{1}, u8{8})}; builds"
elif grep -q "BOOST_SAFE_NUMBERS_UNREACHABLE" "$out/ce.log" && grep -q "__builtin_unreachable" "$out/ce.log"; then
    echo "compiler diagnostic for constexpr auto r {shr<overflow_policy::widen>(u8{1}, u8{8})};"
    grep -E "error|BOOST_SAFE_NUMBERS_UNREACHABLE" "$out/ce.log" | head -4
else
    echo "SETUP: the constant-side build failed for another reason"
    head -20 "$out/ce.log"
    exit 2
fi

"$out/repro"
rc=$?
[ "$rc" -eq 2 ] && exit 2

# 3. UBSan configs only: the call with runtime operands (the sanitizer aborts at the marker)
case "$cfg" in
gcc-ubsan | clang-ubsan | clang-fuzz)
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/rt" -DSN_RUNTIME_SIDE || exit 2
    "$out/rt"
    rt=$?
    if [ "$rt" -ne 0 ]; then
        echo "VIOLATION: shr<overflow_policy::widen>(u8{1}, u8{8}) with runtime operands: sanitizer report above, exit status $rt"
        rc=1
    fi
    ;;
esac
exit "$rc"
