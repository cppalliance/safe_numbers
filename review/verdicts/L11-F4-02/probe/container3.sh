#!/bin/bash
# Runs inside a container with the Boost superproject mounted read-only at /work.
# container3.sh <g++ command>...: reduced set at -O2 for emulated targets.
S=/work/libs/safe_numbers
inc="-I $S/include -I /work"
for cxx in "$@"; do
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
    echo "  min.cpp -O2: control=$(res -O2 -DMIN_ONE $S/review/verdicts/L11-F4-02/min.cpp) case=$(res -O2 $S/review/verdicts/L11-F4-02/min.cpp)"
    for op in 1 2 3; do
        echo "  repro.cpp -O2 SN_OP=$op: one=$(res -O2 -DSN_OP=$op -DSN_LINES=1 $S/review/findings/L11-F4-02/repro.cpp) five=$(res -O2 -DSN_OP=$op -DSN_LINES=5 $S/review/findings/L11-F4-02/repro.cpp)"
    done
done
