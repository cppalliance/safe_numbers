#!/bin/sh
# usage: run_one.sh <name> <config> <flags...>
name=$1; cfg=$2; shift 2
if review/harness/bin/sn-cxx "$cfg" review/harness/fuzz/fuzz_int_ops.cpp -o /tmp/l05f2_modes/$name "$@" > /tmp/l05f2_modes/$name.build 2>&1; then
    /tmp/l05f2_modes/$name 12 77$$ > /tmp/l05f2_modes/$name.log 2>&1
    echo "$name: rc=$? $(tail -1 /tmp/l05f2_modes/$name.log)"
else
    echo "$name: BUILD FAILED: $(grep -m2 'error' /tmp/l05f2_modes/$name.build)"
fi
