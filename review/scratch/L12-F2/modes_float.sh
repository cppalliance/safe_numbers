#!/bin/sh
# The harness float_ops random driver under extra build modes on the host. Run from the repo root.
# usage: modes_float.sh <seconds>
secs=${1:-10}
run()
{
    cfg=$1; shift
    out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L12-F2-modes.XXXXXX") || exit 2
    if review/harness/bin/sn-cxx "$cfg" review/harness/fuzz/fuzz_float_ops.cpp -o "$out/bin" "$@" > "$out/build.log" 2>&1; then
        r=$("$out/bin" "$secs" 1212 2>&1 | tail -2 | tr '\n' ' ')
        echo "$cfg $*: $r"
    else
        echo "$cfg $*: BUILD FAILED: $(grep -m1 error "$out/build.log")"
    fi
    rm -rf "$out"
}
run gcc-O2 -O3
run gcc-O2 -O1
run gcc-O2 -Os
run gcc-O2 -Og
run gcc-O2 -fno-inline
run gcc-O2 -flto
run gcc-O2 -fsignaling-nans
run gcc-O2 -frounding-math
run gcc-O2 -fno-trapping-math
run gcc-O2 -O3 -mcpu=native -funroll-loops
run gcc-O2 -std=c++23
run gcc-O2 -std=c++26
run gcc-O2 -fnon-call-exceptions
run clang-O2 -O3
run clang-O2 -O1
run clang-O2 -Os
run clang-O2 -Oz
run clang-O2 -flto
run clang-O2 -fno-inline
run clang-O2 -ffp-model=strict
run clang-O2 -ffp-exception-behavior=maytrap
run clang-O2 -frounding-math
run clang-O2 -std=c++23
run clang-O2 -mcpu=native
