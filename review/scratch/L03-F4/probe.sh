#!/bin/sh
# usage: probe.sh <src.cpp> <first> <last> [configs...]  (run from the repo root)
# Compiles the source once per CASE with -fsyntax-only and prints compiles / REJECTED per config.
src=$1; first=$2; last=$3; shift 3
cfgs=${*:-"gcc-O2 clang-O2"}
n=$first
while [ "$n" -le "$last" ]; do
    line="case $n:"
    for c in $cfgs; do
        if review/harness/bin/sn-cxx "$c" "$src" -o /dev/null -fsyntax-only -DCASE=$n ${SN_EXTRA:-} > "/tmp/sn-L03-F4-probe-$c-$n.log" 2>&1; then
            line="$line $c=compiles"
        else
            msg=$(grep -m1 "error" "/tmp/sn-L03-F4-probe-$c-$n.log" | sed 's/^.*error: //' | cut -c1-110)
            line="$line $c=REJECTED[$msg]"
        fi
    done
    desc=$(grep -m1 "CASE == $n\b" "$src" | sed 's/^.*\/\/ *//')
    echo "$line  // $desc"
    n=$((n + 1))
done
