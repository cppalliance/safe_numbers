#!/bin/sh
# Builds the HX-03 reproducer with exceptions disabled in config $1 (default gcc-noexcept) and runs it.
# Run from the repo root. Exit 0: compiles and runs correctly; 1: the library's operators fail to
# compile because exceptions are disabled (or a wrong value); 2: any other build or setup problem.
cfg=${1:-gcc-noexcept}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-HX-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
extra="-fno-exceptions review/harness/oracle/noexcept_support.cpp"
[ "$cfg" = gcc-noexcept ] && extra=""
# shellcheck disable=SC2086
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" $extra > "$out/build.log" 2>&1; then
    "$out/repro"
    exit $?
fi
if grep -q -E "exception handling disabled|cannot use 'throw' with exceptions disabled" "$out/build.log"; then
    echo "VIOLATION: the library's operators do not compile with exceptions disabled:"
    grep -m 3 -E 'error:' "$out/build.log"
    exit 1
fi
head -n 20 "$out/build.log"
exit 2
