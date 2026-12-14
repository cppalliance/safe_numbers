#!/bin/sh
# Validator driver for review/verdicts/L09-F1-03/min.cpp. Run from the repo root.
#   review/verdicts/L09-F1-03/run-min.sh <config>
# Prints one line per (macro, probe) cell: "builds, exit N" or the first diagnostic line.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L09-F1-03-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
for macro in off on; do
    if [ "$macro" = on ]; then
        def=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
    else
        def=-UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
    fi
    for probe in 0 1 2 3 4; do
        exe="$out/m-$macro-$probe"
        log="$out/m-$macro-$probe.log"
        if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$exe" $def -DSN_PROBE=$probe > "$log" 2>&1; then
            # probe 4 throws std::domain_error at runtime when it builds, so do not run it
            if [ "$probe" = 4 ]; then
                echo "$cfg macro=$macro probe=$probe: builds (not run)"
            else
                "$exe" > "$out/run.log" 2>&1
                echo "$cfg macro=$macro probe=$probe: builds, exit $? | $(tail -n 1 "$out/run.log")"
            fi
        else
            echo "$cfg macro=$macro probe=$probe: BUILD FAILS | $(grep -m 1 -E 'error:|Undefined symbols|undefined reference|_compile_assert_fail' "$log" | cut -c1-220)"
        fi
    done
done
