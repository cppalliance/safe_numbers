#!/bin/sh
# Builds min.cpp in each config given (default: gcc-O2 clang-O2 gcc-ca gcc-O0 clang-O0), with the
# count domain [40, 50] and the control domain [0, 50], with the macro off and on.
# Run from the repo root. Prints one line per build.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L06-F2-01-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
[ $# -gt 0 ] || set -- gcc-O2 clang-O2 gcc-ca gcc-O0 clang-O0
for cfg in "$@"; do
    for lo in 40U 0U; do
        for m in -U -D; do
            tag="$cfg lo=$lo ${m}BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"
            if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/a" -DMIN_LO=$lo \
                ${m}BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT > "$out/log" 2>&1; then
                "$out/a"; echo "$tag: builds, exit $?"
            else
                echo "$tag: BUILD FAILS: $(grep -o "error: call to .*\|Undefined symbols.*\|_compile_assert_fail[_0-9]*" "$out/log" | head -1)"
            fi
        done
    done
done
