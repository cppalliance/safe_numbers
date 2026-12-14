#!/bin/sh
# Builds min.cpp with exceptions disabled in config $1 (default gcc-O2), once per variant, and runs it.
# Run from the repo root. Prints one line per variant.
# Exit 0: every variant compiles and returns 0. Exit 1: a variant is rejected at a library `throw`
# (or returns a wrong value). Exit 2: the control fails or the build breaks for another reason.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-HX-03-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
# gcc-noexcept already links review/harness/oracle/noexcept_support.cpp
handler=""
[ "$cfg" = gcc-noexcept ] && handler="-DMIN_EXTERNAL_HANDLER"
rc=0
for v in default MIN_STRICT MIN_CONTROL; do
    def="-D$v"
    [ "$v" = default ] && def="-DMIN_DEFAULT"
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/$v" -fno-exceptions "$def" $handler > "$out/$v.log" 2>&1; then
        if "$out/$v" > "$out/$v.out" 2>&1; then
            echo "$cfg + -fno-exceptions, $v: pass ($(head -n 1 "$out/$v.out"))"
        else
            echo "$cfg + -fno-exceptions, $v: VIOLATION ($(head -n 1 "$out/$v.out"))"
            [ $rc -eq 0 ] && rc=1
        fi
        continue
    fi
    lib=$(grep -E "error: (exception handling disabled|cannot use 'throw' with exceptions disabled)" "$out/$v.log" | grep -c '^include/boost/safe_numbers/')
    other=$(grep 'error:' "$out/$v.log" | grep -v -c '^include/boost/safe_numbers/')
    if [ "$lib" -gt 0 ] && [ "$other" -eq 0 ] && [ "$v" != MIN_CONTROL ]; then
        echo "$cfg + -fno-exceptions, $v: VIOLATION (rejected at $(grep -m 1 'error:' "$out/$v.log" | cut -d: -f1-2))"
        [ $rc -eq 0 ] && rc=1
    else
        echo "$cfg + -fno-exceptions, $v: build-error"
        grep -m 3 'error:' "$out/$v.log"
        rc=2
    fi
done
exit $rc
