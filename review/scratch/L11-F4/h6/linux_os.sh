#!/bin/sh
# Inside a container with the boost tree at /boost: the page's examples with 0 and 1 other use of
# the operator, at -Os, -Og, -O1 and -O2, macro on.
cd /boost/libs/safe_numbers || exit 2
cxx=${1:-g++}
echo "== $($cxx --version | head -n 1)"
for o in -Os -Og -O1 -O2; do
    for op in 1 2 3 4; do
        for uses in 0 1; do
            if $cxx -std=c++20 $o -w -I include -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_OP=$op -DSN_USES=$uses -c review/scratch/L11-F4/h6/multi.cpp -o /tmp/m.o 2>/tmp/err.txt; then
                echo "$o op $op uses $uses: BUILDS"
            elif grep -q _compile_assert_fail /tmp/err.txt; then
                echo "$o op $op uses $uses: diag"
            else
                echo "$o op $op uses $uses: OTHER $(grep -m1 error /tmp/err.txt | cut -c1-160)"
            fi
        done
    done
done
