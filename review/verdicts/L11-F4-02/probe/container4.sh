#!/bin/bash
# Runs inside a container with the Boost superproject mounted read-only at /work.
# container4.sh <g++ command>...: min_shift.cpp control and case at -O2 and -O3.
S=/work/libs/safe_numbers
inc="-I $S/include -I /work"
for cxx in "$@"; do
    echo "$($cxx --version | head -1) on $(uname -m)"
    res() {
        if $cxx -std=c++20 $inc -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" -o /tmp/a.out > /tmp/log 2>&1; then
            echo "BUILDS -> $(/tmp/a.out 2>&1 | tr '\n' ' ')"
        elif grep -q '_compile_assert_fail' /tmp/log; then
            echo "rejected ($(grep -c 'error: call to' /tmp/log) compile-assert errors)"
        else
            echo "OTHER-FAILURE"
        fi
    }
    for opt in -O2 -O3; do
        echo "  min_shift.cpp $opt control (one test): $(res $opt -DMIN_ONE $S/review/verdicts/L11-F4-02/min_shift.cpp)"
        echo "  min_shift.cpp $opt case (three tests): $(res $opt $S/review/verdicts/L11-F4-02/min_shift.cpp)"
    done
done
