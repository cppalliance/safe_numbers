#!/bin/sh
# Inside a 32-bit container with the boost tree at /boost. GCC, -O2, macro on.
# Part 1: the 64-bit and 32-bit forms of diag.cpp must be rejected. Part 2: paths.cpp must compile.
cd /boost/libs/safe_numbers || exit 2
cxx=${CXX:-g++}
echo "== $($cxx --version | head -n 1) $($cxx -dumpmachine)"
F="-std=c++20 -O2 -w -I include -I review/harness -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"
one_diag() {
    n=$1
    if $cxx $F -DSN_CASE=$n -c review/scratch/L11-F4/h1/diag.cpp -o /tmp/d$n.o 2>/tmp/e$n.txt; then echo "diag $n BUILDS";
    elif grep -q _compile_assert_fail /tmp/e$n.txt; then echo "diag $n diag";
    else echo "diag $n OTHER $(grep -m1 error /tmp/e$n.txt | cut -c1-160)"; fi
}
one_path() {
    n=$1
    if $cxx $F -DSN_CASE=$n -c review/scratch/L11-F4/h3/paths.cpp -o /tmp/p$n.o 2>/tmp/pe$n.txt; then echo "path $n builds";
    elif grep -q _compile_assert_fail /tmp/pe$n.txt; then echo "path $n CA-ERROR $(grep -o 'attribute error: .*' /tmp/pe$n.txt | head -n 1)";
    else echo "path $n OTHER $(grep -m1 error /tmp/pe$n.txt | cut -c1-160)"; fi
}
for n in $(seq 45 88) $(seq 125 160) $(seq 205 248) $(seq 285 320); do one_diag $n & if [ $((n % 6)) -eq 0 ]; then wait; fi; done; wait
for n in $(seq 1 22); do one_path $n & if [ $((n % 6)) -eq 0 ]; then wait; fi; done; wait
