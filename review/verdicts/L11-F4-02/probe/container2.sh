#!/bin/bash
# Runs inside a container with the Boost superproject mounted read-only at /work.
# container2.sh <g++ command>: the finding's repro.cpp (part A) and the ops.cpp count sweep.
cxx=${1:-g++}
S=/work/libs/safe_numbers
inc="-I $S/include -I /work"
echo "$($cxx --version | head -1) on $(uname -m)"
res() {
    if $cxx -std=c++20 $inc -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" -o /tmp/a.out > /tmp/log 2>&1; then
        /tmp/a.out > /tmp/run.txt 2>&1
        echo "BUILDS"
    elif grep -q '_compile_assert_fail' /tmp/log; then
        echo "rej($(grep -c 'error: call to' /tmp/log))"
    else
        echo "OTHER"
    fi
}
for opt in -O1 -O2 -O3; do
    for op in 1 2 3; do
        echo "  repro.cpp $opt SN_OP=$op: one=$(res $opt -DSN_OP=$op -DSN_LINES=1 $S/review/findings/L11-F4-02/repro.cpp) five=$(res $opt -DSN_OP=$op -DSN_LINES=5 $S/review/findings/L11-F4-02/repro.cpp)"
    done
done
for opt in -O2; do
    for op in 1 2 3 4 5 6 7 8 9 10; do
        line="  ops.cpp $opt OP=$op:"
        for n in 1 2 3 4 5 8; do
            line="$line $n=$(res $opt -DOP=$op -DSN_COUNT=$n $S/review/verdicts/L11-F4-02/probe/ops.cpp)"
        done
        echo "$line"
    done
done
