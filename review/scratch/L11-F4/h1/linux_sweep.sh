#!/bin/sh
# Inside a container with the boost tree at /boost: all forms of diag.cpp, macro on, level $2 (default -O2).
cd /boost/libs/safe_numbers || exit 2
cxx=${1:-g++}; lvl=${2:--O2}
echo "== $($cxx --version | head -n 1) $($cxx -dumpmachine) $lvl"
one() {
    n=$1
    if $cxx -std=c++20 $lvl -w -I include -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_CASE=$n -c review/scratch/L11-F4/h1/diag.cpp -o /tmp/d$n.o 2>/tmp/e$n.txt; then echo "$n BUILDS";
    elif grep -q _compile_assert_fail /tmp/e$n.txt; then echo "$n diag";
    else echo "$n OTHER $(grep -m1 error /tmp/e$n.txt | cut -c1-160)"; fi
}
n=1
while [ $n -le 392 ]; do
    one $n &
    if [ $((n % 8)) -eq 0 ]; then wait; fi
    n=$((n + 1))
done
wait
