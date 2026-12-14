#!/bin/sh
# Builds min.cpp as the control and with one signed bitswap call per width, in each config given.
# Run from the repo root. Prints one line per build.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L02-F1-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
for cfg in "$@"; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/control" > "$out/log" 2>&1; then
        "$out/control"; echo "$cfg control: builds, exit $?"
    else
        echo "$cfg control: BUILD FAILED"; head -n 20 "$out/log"
    fi
    for n in 8 16 32 64 128; do
        if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/v$n" -DSN_SIGNED=$n > "$out/log$n" 2>&1; then
            "$out/v$n"; echo "$cfg bitswap(i$n): builds, exit $?"
        else
            echo "$cfg bitswap(i$n): DOES NOT COMPILE ($(grep -c 'error' "$out/log$n") error line(s)): $(grep -m 1 'error' "$out/log$n" | sed 's/^.*error: //' | cut -c1-110)"
        fi
    done
done
