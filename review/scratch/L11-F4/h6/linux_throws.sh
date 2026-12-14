#!/bin/sh
# Inside a container with the boost tree at /boost: throws2.cpp at -O2 (and -O1, -O3), macro on.
cd /boost/libs/safe_numbers || exit 2
cxx=${1:-g++}
echo "== $($cxx --version | head -n 1) $($cxx -dumpmachine)"
for o in -O2 -O1 -O3; do
    for op in 1 2 3 5; do
        for where in 1 2 3; do
            for lines in 1 5; do
                if $cxx -std=c++20 $o -w -I include -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_OP=$op -DSN_LINES=$lines -DSN_WHERE=$where review/scratch/L11-F4/h6/throws2.cpp -o /tmp/t 2>/tmp/err.txt; then
                    echo "$o op $op lines $lines where $where: BUILDS; $(/tmp/t)"
                elif grep -q _compile_assert_fail /tmp/err.txt; then
                    echo "$o op $op lines $lines where $where: diag"
                else
                    echo "$o op $op lines $lines where $where: OTHER $(grep -m1 error /tmp/err.txt | cut -c1-160)"
                fi
            done
        done
    done
done
