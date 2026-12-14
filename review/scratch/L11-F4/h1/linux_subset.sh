#!/bin/sh
# Inside a container with the boost tree at /boost: a subset of diag.cpp (the u32 and i32 blocks, throwing
# and strict), macro on, at the levels given (default -O2).
cd /boost/libs/safe_numbers || exit 2
cxx=g++
echo "== $($cxx --version | head -n 1) $($cxx -dumpmachine)"
for lvl in "$@"; do
    one() {
        n=$1
        if $cxx -std=c++20 $lvl -w -I include -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_CASE=$n -c review/scratch/L11-F4/h1/diag.cpp -o /tmp/d$n.o 2>/tmp/e$n.txt; then echo "$lvl $n BUILDS";
        elif grep -q _compile_assert_fail /tmp/e$n.txt; then echo "$lvl $n diag";
        else echo "$lvl $n OTHER $(grep -m1 error /tmp/e$n.txt | cut -c1-160)"; fi
    }
    k=0
    for n in $(seq 45 66) $(seq 125 142) $(seq 285 302); do
        one $n &
        k=$((k + 1))
        if [ $((k % 6)) -eq 0 ]; then wait; fi
    done
    wait
done
