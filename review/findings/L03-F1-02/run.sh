#!/bin/sh
# Builds and runs the L03-F1-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
# A compiler that rejects the out-of-range tokens satisfies the contract: exit 0.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F1-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
if ! review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1
then
    if grep -q "integer literal is too large to be represented in any integer type" "$out/build.log"
    then
        echo "the compiler rejects the out-of-range tokens: contract holds"
        exit 0
    fi
    cat "$out/build.log"
    exit 2
fi
"$out/repro"
