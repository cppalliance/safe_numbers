#!/bin/sh
# try.sh <config> <src> <label> [flags...]: build with the macro; report BUILDS (and run) or the
# number of compile-assert errors; any other build failure is reported as OTHER-FAILURE.
cfg=$1; src=$2; label=$3; shift 3
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L11-F4-02.XXXXXX") || exit 2
if review/harness/bin/sn-cxx "$cfg" "$src" -o "$out/a.out" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" > "$out/log" 2>&1; then
    echo "$cfg $label: BUILDS -> $("$out/a.out" 2>&1 | tr '\n' ' ')"
else
    n=$(grep -c '_compile_assert_fail' "$out/log")
    if [ "$n" -gt 0 ]; then
        echo "$cfg $label: rejected ($(grep -c 'error: call to .*_compile_assert_fail' "$out/log") compile-assert errors; $(grep -c 'Undefined symbols\|undefined reference' "$out/log") link)"
    else
        echo "$cfg $label: OTHER-FAILURE"; head -5 "$out/log"
    fi
fi
rm -rf "$out"
