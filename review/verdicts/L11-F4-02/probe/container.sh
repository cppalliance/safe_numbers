#!/bin/bash
# Runs inside a container with the Boost superproject mounted read-only at /work.
# container.sh <g++ command>: min.cpp control and case, then the cold-path probe.
cxx=${1:-g++}
V=/work/libs/safe_numbers/review/verdicts/L11-F4-02
inc="-I /work/libs/safe_numbers/include -I /work"
echo "$($cxx --version | head -1) on $(uname -m)"
try() {
    label=$1; shift
    if $cxx -std=c++20 $inc -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" -o /tmp/a.out > /tmp/log 2>&1; then
        echo "  $label: BUILDS -> $(/tmp/a.out 2>&1 | tr '\n' ' ')"
    elif grep -q '_compile_assert_fail' /tmp/log; then
        echo "  $label: rejected ($(grep -c 'error: call to' /tmp/log) compile-assert errors)"
    else
        echo "  $label: OTHER-FAILURE"; grep -m 3 'error' /tmp/log
    fi
}
for opt in -O1 -O2 -O3; do
    try "$opt min.cpp control (one test)" $opt -DMIN_ONE $V/min.cpp
    try "$opt min.cpp case (two tests)" $opt $V/min.cpp
done
for opt in -O2 -O3; do
    for s in 1 2 3 4; do
        try "$opt cold.cpp SHAPE=$s" $opt -DSHAPE=$s $V/probe/cold.cpp
    done
done
