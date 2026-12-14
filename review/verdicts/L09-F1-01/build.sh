#!/bin/sh
# Builds min.cpp in each config given (default gcc-O2 clang-O2). Run from the repo root.
# Per config: the control must build and exit 0; each -DSN_SIGNED=n variant is reported as
# "builds, exit N" or "REJECTED" with the first error line and the count of error lines.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L09-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
[ $# -ge 1 ] || set -- gcc-O2 clang-O2
for cfg in "$@"; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/control" > "$out/log" 2>&1; then
        "$out/control" > "$out/run" 2>&1
        echo "$cfg control: builds, exit $? ($(head -n 1 "$out/run"))"
    else
        echo "$cfg control: BUILD FAILED"
        head -n 20 "$out/log"
    fi
    for n in 1 2 3; do
        if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/s$n" "-DSN_SIGNED=$n" > "$out/log$n" 2>&1; then
            "$out/s$n" > "$out/run$n" 2>&1
            echo "$cfg SN_SIGNED=$n: builds, exit $? ($(head -n 1 "$out/run$n"))"
        else
            count=$(grep -c 'error:' "$out/log$n")
            first=$(grep -m 1 'error:' "$out/log$n" | sed 's/^.*include\/boost\/safe_numbers\///' | cut -c1-170)
            echo "$cfg SN_SIGNED=$n: REJECTED, $count error line(s): $first"
        fi
    done
done
