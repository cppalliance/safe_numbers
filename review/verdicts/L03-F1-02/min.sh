#!/bin/sh
# Builds and runs min.cpp in config $1 (default gcc-O2), extra flags after. Run from the repo root.
# Exit 0: contract holds (or the compiler rejects the tokens); 1: violated; 2: build problem.
cfg=${1:-gcc-O2}
[ $# -ge 1 ] && shift
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L03-F1-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
if ! review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" "$@" > "$out/build.log" 2>&1
then
    if grep -q "integer literal is too large to be represented in any integer type" "$out/build.log"
    then
        echo "compiler rejects the tokens ($(grep -c 'integer literal is too large' "$out/build.log") errors): contract holds"
        exit 0
    fi
    cat "$out/build.log"
    exit 2
fi
grep -c 'warning:' "$out/build.log" | sed 's/^/build warnings: /'
"$out/min"
